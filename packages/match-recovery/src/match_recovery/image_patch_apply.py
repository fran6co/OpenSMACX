"""Apply the declared post-link image patches to a freshly linked executable.

The shipped image carries bytes written over the linked file after the build
(`RECOVERY_IMAGE_PATCH`, see `source/image_patch.py`). The source is the code
as it was compiled, so a faithful build has the same second step: this module
writes each declared patch form over the bytes the linker placed.

The source declarations are the only list. For every declaration:

- its function is the one mapped record whose span holds it; the record's
  emitted symbol must be exactly one function row of the link's own MAP
  (which is validated against the executable), giving the built address;
- the built bytes from the function's start must decode to complete
  instructions that begin at the span's first byte and end at its last (the
  comparator's `covering_run` rule), no base relocation field may cross a
  span edge, and the bytes must not already be the patch;
- a `nop-jmp` destination must lie inside the same function and land on the
  start of an instruction that decodes whole inside the function's extent;
  it moves with the function.

Then the declared bytes are written at `built address + span offset`. The
relocation table is left alone, as the original patcher left it: an absolute
field of the replaced instructions keeps its stale HIGHLOW entry. Optional PE metadata operations are separate from instruction patches.
They preserve file size and leave the linked input untouched.

Patches are independent. Each declaration is verified and written on its own,
so one function whose body is still being reworked does not withhold the
patches of the others. The report's `result` says which image the output is:

- `pass`: every declared patch was written (or nothing is declared; the output
  is then a copy); `refused` is empty;
- `partial`: the output holds the patches listed under `patches` and lacks
  those listed under `refused`, each with its reason. It is not the reproduced
  image, and the report (`complete: false`) is the only place that says so;
- `fail`: nothing could be written (every declared patch refused, or the
  inputs themselves were unusable: unreadable file, MAP that does not describe
  the executable). No output is written and a previous one is removed, so a
  stale file never stands in for this link's.

The output is written to a temporary sibling and renamed into place; an IO
error removes both, so a half-written file never survives. The linked
executable itself is never modified; the patched file is a separate output,
because the MAP, the link observation and the debugger sidecar describe the
linker's product, and a second run must still see the compiled instructions
it has to verify.
"""

from __future__ import annotations

import hashlib
import struct
from pathlib import Path

from .model import Span
from .msvc_link_map import parse_link_map
from .pe_coff import PeImage
from .source.image_patch import (FORM_NOP_JMP, PREFIX, covering_run, parse_image_patches,
                                 patches_for_spans)
from .source.reader import read_file
from .source_config import SourceConfiguration


def _scan_declarations(root: Path) -> tuple[list[tuple], list[dict]]:
    """`(record, patch)` pairs with exactly one owner, and a refusal row for every other declaration."""
    root = root.resolve()
    configuration = SourceConfiguration.read(root)
    found, orphans = [], []
    for path in configuration.files(root):
        relative = path.relative_to(root).as_posix()
        raw = path.read_bytes()
        if configuration.is_seed(relative) or PREFIX.encode() not in raw:
            continue
        patches = parse_image_patches(raw.decode("utf-8", errors="replace"))
        owners = {patch: [] for patch in patches}
        for record in read_file(path):
            spans = tuple(getattr(record, "image_spans", ()) or ())
            for patch in patches_for_spans(patches, spans) if spans else ():
                owners[patch].append(record)
        for patch, records in owners.items():
            if len(records) != 1:
                orphans.append({"source": f"{relative}:{patch.line}", "declared": patch.describe(),
                                "reason": f"{relative}: image patch {patch.describe()} is inside "
                                          f"{len(records)} mapped functions, expected exactly one"})
            else:
                found.append((records[0], patch))
    return sorted(found, key=lambda item: item[1].start), orphans


def declared_patches(root: Path) -> list[tuple]:
    """Every `(record, patch)` the configured, non-seed source declares.

    A declaration outside every mapped span, or inside more than one, refuses:
    each patch belongs to exactly one function.
    """
    found, orphans = _scan_declarations(Path(root))
    if orphans:
        raise ValueError(orphans[0]["reason"])
    return found


def _file_offset(image: PeImage, span: Span) -> int:
    matches = [(region, offset) for region, offset, size in image.sections
               if region.start <= span.start and span.end <= region.start + size]
    if len(matches) != 1:
        raise ValueError("built span is not uniquely backed by file bytes")
    region, offset = matches[0]
    return offset + span.start - region.start


def _built_address(record, mapping) -> tuple[str, int]:
    names = [name for name in dict.fromkeys((getattr(record, "symbol", None), record.name)) if name]
    rows = [row for row in (*mapping.publics, *(mapping.statics or ()))
            if row.symbol in names and row.function and row.segment]
    addresses = {row.address for row in rows}
    if len(addresses) != 1:
        raise ValueError(f"MAP places {' / '.join(names) or '?'} at {len(addresses)} function addresses, "
                         "expected exactly one")
    return rows[0].symbol, addresses.pop()


def plan_patch(record, patch, image: PeImage, mapping) -> dict:
    """One verified write: `{"offset", "bytes", ...}`; raises ValueError to refuse."""
    from .source.asm import _decode, _render

    spans = [span for span in record.image_spans if span[0] <= patch.start and patch.end <= span[1]]
    if len(spans) != 1 or spans[0][0] != record.address:
        raise ValueError("the patched span is not in the function's entry span")
    original_start, original_end = spans[0]
    symbol, built = _built_address(record, mapping)
    start, end = patch.start - original_start, patch.end - original_start
    reach = end
    target = None
    if patch.form == FORM_NOP_JMP:
        if not original_start <= patch.jmp_target < original_end:
            raise ValueError("the declared jump leaves its function; only an in-function "
                             "destination moves with the built function")
        target = patch.jmp_target - original_start
        # The destination instruction must decode whole: read to the end of
        # the function's extent (clipped to the file-backed bytes), never just
        # to the destination's first byte, which truncates every destination
        # longer than one byte and drops it from the decoded starts.
        reach = max(reach, original_end - original_start)
        backed = [region.start + size - built for region, _offset, size in image.sections
                  if region.start <= built < region.start + size]
        if len(backed) != 1:
            raise ValueError("built span is not uniquely backed by file bytes")
        reach = min(reach, backed[0])
        if reach < end or reach <= target:
            raise ValueError("built span is not uniquely backed by file bytes")
    code = image.read(Span(built, built + reach))
    instructions = _decode(code, built)
    extents = [(instruction.address - built, instruction.size) for instruction in instructions]
    run = covering_run(extents, start, end)
    if run is None:
        raise ValueError("no run of complete built instructions covers exactly that span")
    if target is not None and target not in {offset for offset, _size in extents}:
        raise ValueError("the jump destination is not a built instruction start")
    current = code[start:end]
    expected = patch.expected  # position-independent: nops, or E9 with a relative displacement
    if current == expected or set(current) == {0x90}:
        raise ValueError("the built bytes already hold the patch; the input is not the linker's output")
    crossing = sorted(site for site in image.relocations
                      if site < built + start < site + 4 or site < built + end < site + 4)
    if crossing:
        raise ValueError("a base relocation field crosses the span edge at "
                         + ", ".join(f"0x{site:08X}" for site in crossing))
    stale = sorted(site for site in image.relocations if built + start <= site < built + end)
    return {"function": f"0x{record.address:08X}", "symbol": symbol,
            "source": f"{Path(record.path).name}:{patch.line}",
            "declared": patch.describe(),
            "built_start": f"0x{built + start:08X}", "built_end": f"0x{built + end:08X}",
            "offset": _file_offset(image, Span(built + start, built + end)),
            "replaced_bytes": current.hex(),
            "replaced_instructions": [_render(instructions[index]) for index in run],
            "written_bytes": expected.hex(),
            "base_relocations_left_in_span": [f"0x{site:08X}" for site in stale],
            "bytes": expected}


def _timestamp_offsets(image: PeImage) -> dict[str, int]:
    """Locate the PE32 COFF timestamp and optional IMAGE_EXPORT_DIRECTORY timestamp."""
    pe, = struct.unpack_from("<I", image.data, 0x3C)
    offsets = {"coff": pe + 8}
    if image.directories and image.directories[0] != (0, 0):
        rva, size = image.directories[0]
        if not rva or size < 40:
            raise ValueError("invalid PE export directory")
        start = image.base + rva
        export = _file_offset(image, Span(start, start + 40))
        headers_end = pe + 24 + struct.unpack_from("<H", image.data, pe + 20)[0] + 40 * len(image.sections)
        if export < headers_end:
            raise ValueError("PE export directory overlaps headers")
        offsets["export"] = export + 4
    return offsets


def _resource_tail(image: PeImage, text: str) -> tuple[int, int, bytes]:
    """Append a UTF-16 text fragment outside the resource directory."""
    if not text or "\0" in text or image.section_names.count(".rsrc") != 1 or len(image.directories) < 3:
        raise ValueError("expected text and one resource section")
    index = image.section_names.index(".rsrc")
    span, raw, capacity = image.sections[index]
    rva, size = image.directories[2]
    pe, = struct.unpack_from("<I", image.data, 0x3C)
    table = pe + 24 + struct.unpack_from("<H", image.data, pe + 20)[0]
    field = table + 40 * index + 8
    if (image.base + rva != span.start or size < 16
            or struct.unpack_from("<I", image.data, field)[0] != size
            or image.section_flags[index] & 0x20000000):
        raise ValueError("expected the resource directory to fill a non-executable section")
    payload = text.encode("utf-16le")
    start = raw + size
    end = start + len(payload)
    if (raw < table + 40 * len(image.sections) or end > raw + capacity
            or any(image.data[start:end])
            or any(i != index and n and a < end and start < a + n
                   for i, (_, a, n) in enumerate(image.sections))):
        raise ValueError("resource tail requires unused space within the raw section")
    return field, start, payload


def apply_image_patches(root: Path, exe: Path, map_path: Path, out: Path, *,
                        pe_timestamp: int | None = None, resource_tail: str | None = None) -> dict:
    """Write `out` = `exe` with every declared patch that verifies; never touches `exe`.

    See the module text for `result` (`pass`, `partial`, `fail`).
    """
    exe, out = Path(exe).resolve(), Path(out).resolve()
    if out == exe:
        raise ValueError("the patched image is a separate output; it cannot replace the linked executable")
    report = {"operation": "apply-image-patches", "input": str(exe), "output": str(out),
              "patches": [], "refused": []}
    temporary = out.with_name(out.name + ".tmp")

    def fail(reason: str | None = None) -> dict:
        if reason is not None:
            report["refused"].append({"reason": reason})
        for path in (temporary, out):
            try:
                path.unlink(missing_ok=True)
            except OSError as error:
                report["refused"].append({"reason": f"could not remove {path.name}: {error}"})
        report["patches"] = []          # nothing is written, so nothing was applied
        report.update(result="fail", written=False, complete=False)
        return report

    try:
        data = exe.read_bytes()
        report["input_sha256"] = hashlib.sha256(data).hexdigest()
        declared, orphans = _scan_declarations(Path(root))
        report["refused"].extend(orphans)
        report["declared"] = len(declared) + len(orphans)
        if declared or pe_timestamp is not None or resource_tail is not None:
            image = PeImage(data, report["input_sha256"])
        if pe_timestamp is not None:
            if type(pe_timestamp) is not int or not 0 <= pe_timestamp <= 0xFFFFFFFF:
                raise ValueError("PE timestamp must be an unsigned 32-bit value")
            offsets = _timestamp_offsets(image)
        if resource_tail is not None:
            field, start, payload = _resource_tail(image, resource_tail)
        if declared:
            mapping = parse_link_map(Path(map_path).read_bytes())
            mapping.validate(image)
    except (OSError, ValueError) as error:
        return fail(str(error))
    patched = bytearray(data)
    for record, patch in declared:
        try:
            row = plan_patch(record, patch, image, mapping)
        except ValueError as error:
            report["refused"].append({"function": f"0x{record.address:08X}",
                                      "source": f"{Path(record.path).name}:{patch.line}",
                                      "declared": patch.describe(), "reason": str(error)})
            continue
        raw = row.pop("bytes")
        patched[row["offset"]:row["offset"] + len(raw)] = raw
        report["patches"].append(row)
    if len(patched) != len(data):
        return fail("a patch changed the file size")
    if report["refused"] and not report["patches"]:
        return fail()
    if pe_timestamp is not None:
        for offset in offsets.values():
            if any(row["offset"] < offset + 4 and offset < row["offset"] + len(row["written_bytes"]) // 2
                   for row in report["patches"]):
                return fail("PE timestamp overlaps a declared instruction patch")
            struct.pack_into("<I", patched, offset, pe_timestamp)
        report["pe_timestamp"] = {"value": pe_timestamp, "offsets": offsets}
    if resource_tail is not None:
        patched[start:start + len(payload)] = payload
        struct.pack_into("<I", patched, field, image.directories[2][1] + len(payload))
        report["resource_tail"] = {"offset": start, "size": len(payload)}
    try:
        temporary.write_bytes(bytes(patched))
        temporary.replace(out)
    except OSError as error:
        return fail(f"could not write the output: {error}")
    report.update(result="partial" if report["refused"] else "pass", written=True,
                  complete=not report["refused"],
                  output_sha256=hashlib.sha256(bytes(patched)).hexdigest(),
                  changed_bytes=sum(a != b for a, b in zip(data, patched)))
    return report
