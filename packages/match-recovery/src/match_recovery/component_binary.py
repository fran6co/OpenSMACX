"""Compile each upstream TU once and verify its source-owned image obligations."""

from collections import Counter
from pathlib import Path
from typing import Callable

from .bound_objects import FunctionBinding, check_objects
from .binary import AbsoluteConstant, compare_bound_code
from .components import ToolchainManifest, VendorManifest, local_path
from .fingerprint import input_snapshot
from .import_source import import_targets
from .model import Result
from .pe_coff import Coff, PeImage


def _vendor_literal_bindings(manifest):
    """Vendor literals as TU-qualified literal bindings for ``check_literals``.

    A span named by several units is one linker-folded constant: each unit
    keeps its own private reference, so all of them are declared merged.
    """
    from .literal_source import LiteralBinding
    spans = Counter(item.span for item in manifest.literals)
    return tuple(LiteralBinding(item.origin, item.span, item.symbol, item.unit, index,
                                item.origin, spans[item.span] > 1)
                 for index, item in enumerate(manifest.literals, 1))


def _vendor_associated_bindings(manifest):
    """Vendor switch tables as native associated-data bindings of their owner unit."""
    from .associated_source import AssociatedDataBinding
    units = {binding.origin: binding.unit for binding in manifest.bindings}
    return tuple(AssociatedDataBinding(item.owner, item.span, item.kind, item.dispatch,
                                       units[item.owner], 1)
                 for item in getattr(manifest, "switch_tables", ()))


def _check_functions(manifest, objects, image, errors, import_bindings, section_bases=None,
                     literal_targets=None, external_targets=None):
    if {item.symbol for item in manifest.bindings} & {item.symbol for item in import_bindings}:
        raise ValueError("component symbol is bound as both function and import")
    imports, checked_imports = import_targets(import_bindings, objects, image)
    rows = check_objects(tuple(FunctionBinding(item.origin, item.spans, item.symbol, item.unit)
                               for item in manifest.bindings), objects, image, errors=errors,
                         import_targets=imports, member_functions=isinstance(manifest, ToolchainManifest),
                         section_bases=section_bases, literal_targets=literal_targets,
                         external_targets=external_targets,
                         associated_bindings=_vendor_associated_bindings(manifest))
    return rows, checked_imports


def _virtual_zero_span(image, span):
    """True when ``span`` lies wholly in one writable data section's zero-fill tail."""
    matches = [(region, size, flags) for (region, _, size), flags in zip(image.sections, image.section_flags)
               if region.start <= span.start and span.end <= region.end]
    if len(matches) != 1:
        return False
    region, size, flags = matches[0]
    return (flags & 0xC0000000 == 0xC0000000 and not flags & 0x20000020
            and span.start >= region.start + size)


def _verify_data_sections(manifest, objects, image, errors, relocation_targets=None, placed_sections=None):
    """Verify full archive section contributions; symbol anchors carry no extents.

    Without ``relocation_targets`` a section must carry no relocations. With
    them (TU-qualified ``(unit, symbol)`` targets, such as freshly checked
    literals or bound function entries), every relocated field must agree with
    its bound target and with an original loader fixup; an unbound target
    leaves the section unknown. A relocation to a static of the same unit
    resolves only through a section of that unit placed by this same pass.

    An uninitialized (.bss) section has no bytes to compare. It is placed only
    when its whole physical COFF size lies in the zero-fill tail of one
    writable original data section; its anchors then give static targets
    whose every use is still compared against the original operands. That is
    a placement, not proof of the original allocation extent or lifetime.

    ``placed_sections`` adds independently placed sections of a unit (for
    example a code section placed by its verified function entry), so a
    compiler-local table such as an SEH scope table may resolve its
    relocations to labels of that unit's own code.
    """
    rows, bases = [], {}

    def uninitialized(item):
        obj = objects.get(item.unit)
        if obj is None or not 1 <= item.section <= len(obj.sections):
            return False
        return bool(obj.sections[item.section - 1].flags & 0x80)

    # Zero-fill placements first, so initialized sections may reference them.
    ordered = sorted(manifest.data_sections, key=lambda item: not uninitialized(item))
    by_item = {}
    for item in ordered:
        row = {"unit": item.unit, "section": item.section, "section_name": item.section_name,
               "address": f"0x{item.span.start:08X}",
               "span": {"start": item.span.start, "end": item.span.end},
               "symbol_offsets": {anchor.name: anchor.offset for anchor in item.symbols},
               "result": Result.UNKNOWN}
        by_item[id(item)] = row
        obj = objects.get(item.unit)
        try:
            if obj is None:
                raise ValueError(errors.get(item.unit, "archive member was not read"))
            if not 1 <= item.section <= len(obj.sections):
                raise ValueError("COFF data section ordinal is absent")
            section = obj.sections[item.section - 1]
            if section.name != item.section_name:
                raise ValueError("COFF data section name differs from the source binding")
            flags = section.flags
            zero_fill = bool(flags & 0x80)
            if zero_fill:
                if (flags & (0x20 | 0x40 | 0x200 | 0x800 | 0x1000 | 0x02000000 | 0x20000000)
                        or flags & 0xC0000000 != 0xC0000000 or section.name.startswith(".tls")
                        or section.data or section.relocations or item.section in obj.associations):
                    raise ValueError("COFF section is not ordinary writable uninitialized data")
                if obj.section_sizes[item.section - 1] != item.span.end - item.span.start:
                    raise ValueError("COFF uninitialized section size differs from its full original span")
                if not _virtual_zero_span(image, item.span):
                    raise ValueError("original span is not wholly in writable zero-fill storage")
            else:
                # An associative COMDAT child (a VC6 SEH scope table) is admitted
                # only beside the code section its verified function entry placed.
                parent = obj.associations.get(item.section)
                associated_child = (flags & 0x1000 and parent is not None
                                    and (item.unit, parent) in (placed_sections or {}))
                if (not flags & 0x40
                        or flags & (0x200 | 0x800 | 0x80 | 0x20 | 0x02000000 | 0x20000000)
                        or (flags & 0x1000 and not associated_child)
                        or section.name.startswith(".tls")):
                    raise ValueError("COFF section is not ordinary initialized non-executable data")
                if len(section.data) != item.span.end - item.span.start:
                    raise ValueError("COFF data section extent differs from its full original span")
            if section.relocations and relocation_targets is None:
                raise ValueError("COFF data section carries unsupported relocation records")
            if section.relocations:
                data, relocations, _ = obj.section_subject(item.section)
                own = {**{key: base for key, base in (placed_sections or {}).items() if key[0] == item.unit},
                       **{key: base for key, base in bases.items() if key[0] == item.unit},
                       (item.unit, item.section): item.span.start}
                targets = {}
                for relocation in relocations:
                    symbol = obj.symbols[int(relocation.target)]
                    name = symbol.name
                    if (item.unit, name) in relocation_targets and relocation_targets[item.unit, name] is not None:
                        targets[str(relocation.target)] = relocation_targets[item.unit, name]
                    elif symbol.storage in (3, 6) and (item.unit, symbol.section) in own:
                        targets[str(relocation.target)] = own[item.unit, symbol.section] + symbol.value
                proof = compare_bound_code(item.span, image.read_initial(item.span), data, relocations,
                                           targets, original_absolute_sites=image.absolute_sites(item.span))
                row["relocations"] = len(relocations)
                if proof["result"] != Result.PASS:
                    row["result"] = proof["result"]
                    row["reason"] = "relocated COFF data section does not match its bound targets and original bytes"
                    rows.append(row)
                    continue
            elif image.absolute_sites(item.span):
                row["result"] = Result.FAIL
                row["reason"] = "original data contribution contains a PE base relocation"
                rows.append(row)
                continue
            if not zero_fill and not section.relocations and image.read_initial(item.span) != section.data:
                row["result"] = Result.FAIL
                row["reason"] = "full COFF data section differs from the pinned original image span"
                rows.append(row)
                continue
            expected = {anchor.name: anchor for anchor in item.symbols}
            actual = [symbol for symbol in obj.symbols.values()
                      if symbol.section == item.section and symbol.index not in obj.auxiliary]
            if {symbol.name for symbol in actual} != set(expected) or len(actual) != len(expected):
                raise ValueError("COFF data section symbol inventory differs from explicit anchors")
            for name, anchor in expected.items():
                matches = [symbol for symbol in actual if symbol.name == name]
                if (len(matches) != 1 or matches[0].storage != anchor.storage
                        or matches[0].value != anchor.offset):
                    raise ValueError(f"COFF data anchor {name!r} differs from its section-relative identity")
                if anchor.storage == 2 and matches[0].type != 0:
                    raise ValueError(f"COFF external data anchor {name!r} is not an ordinary data symbol")
            if zero_fill:
                row["zero_fill"] = True
            row["result"] = Result.PASS
            bases[(item.unit, item.section)] = item.span.start
        except ValueError as error:
            row["reason"] = str(error)
        rows.append(row)
    # Report rows in manifest order, independent of the placement order above.
    rows = [by_item[id(item)] for item in manifest.data_sections]
    return rows, bases


def _ordinary_code_section(obj, item):
    if not 1 <= item.section <= len(obj.sections):
        raise ValueError("COFF code section ordinal is absent")
    section = obj.sections[item.section - 1]
    if section.name != item.section_name:
        raise ValueError("COFF code section name differs from the source binding")
    if (not section.flags & 0x20 or not section.flags & 0x20000000
            or section.flags & (0x40 | 0x80 | 0x200 | 0x800 | 0x02000000)
            or item.comdat_selection is None and section.flags & 0x1000):
        raise ValueError("COFF section is not an ordinary executable code contribution")
    if item.section in obj.associations:
        raise ValueError("associative COMDAT code sections are not whole ordinary contributions")
    if item.comdat_selection is not None:
        if not section.flags & 0x1000 or obj.section_definitions.get(item.section) != (1, 0):
            raise ValueError("code contribution requires a defined root NODUP COMDAT with parent zero")
        for child in obj.associations:
            root = child
            while root in obj.associations:
                root = obj.associations[root]
            if root == item.section and obj.sections[child - 1].flags & 0x20:
                raise ValueError("root NODUP contribution has associated code children")
    if not section.data:
        raise ValueError("COFF code contribution is empty")
    if len(section.data) != item.span.end - item.span.start:
        raise ValueError("COFF code contribution extent differs from its full original span")
    # Parsing every relocation is mandatory even when its target is unknown.
    obj.section_subject(item.section)
    return section


def _code_section_preflight(manifest, objects, image, errors):
    rows, bases, sections = [], {}, {}
    for item in manifest.code_sections:
        row = {"unit": item.unit, "section": item.section, "section_name": item.section_name,
               "address": f"0x{item.span.start:08X}",
               "span": {"start": item.span.start, "end": item.span.end},
               "result": Result.UNKNOWN, "boundary": Result.UNKNOWN,
               "bytes": Result.UNKNOWN, "references": Result.UNKNOWN,
               "callable": False, "link_target": False,
               "entries": [{"symbol": anchor.name, "offset": anchor.offset,
                            "address": None, "result": Result.UNKNOWN,
                            "callable": False, "scoped_reference_target": False,
                            "link_target": False, "function_extent": Result.UNKNOWN}
                           for anchor in item.entries]}
        if item.entries:
            row["entry_inventory"] = Result.UNKNOWN
        obj = objects.get(item.unit)
        try:
            if obj is None:
                raise ValueError(errors.get(item.unit, "archive member was not read"))
            section = _ordinary_code_section(obj, item)
            if item.entries:
                try:
                    actual = [symbol for symbol in obj.symbols.values()
                              if symbol.section == item.section and symbol.storage == 2]
                    if any((symbol.type & 0x30) != 0x20 for symbol in actual):
                        raise ValueError("code contribution defines an external non-function symbol")
                    if len({symbol.name for symbol in actual}) != len(actual):
                        raise ValueError("code contribution has duplicate external function symbol names")
                    expected = {anchor.name: anchor for anchor in item.entries}
                    if {symbol.name for symbol in actual} != set(expected) or len(actual) != len(expected):
                        raise ValueError("COFF external function inventory differs from explicit code-entry anchors")
                    for anchor in item.entries:
                        all_named = [symbol for symbol in obj.symbols.values()
                                     if symbol.name == anchor.name]
                        if len(all_named) != 1:
                            raise ValueError(f"COFF code entry {anchor.name!r} is not unique across its member")
                        symbol = all_named[0]
                        if (symbol.section != item.section or symbol.storage != 2
                                or (symbol.type & 0x30) != 0x20):
                            raise ValueError(f"COFF code entry {anchor.name!r} is not a defined external function in its section")
                        anchor = expected[symbol.name]
                        if symbol.value != anchor.offset or not 0 <= symbol.value < len(section.data):
                            raise ValueError(f"COFF code entry {symbol.name!r} differs from its section-relative anchor")
                    row["entry_inventory"] = Result.PASS
                except ValueError as error:
                    row["entry_inventory"] = Result.FAIL
                    row["entry_reason"] = str(error)
                    for entry in row["entries"]:
                        entry.update(result=Result.FAIL, reason=str(error))
            mapped = [(index, region, flags) for index, (region, _, _) in enumerate(image.sections)
                      if region.start <= item.span.start and item.span.end <= region.end
                      for flags in (image.section_flags[index],)]
            if len(mapped) != 1 or mapped[0][2] & 0x20000020 != 0x20000020:
                raise ValueError("original full code contribution is not uniquely backed by executable image bytes")
            raw = image.read(item.span)
            sites = image.absolute_sites(item.span)
            code, relocations, alignment = obj.section_subject(item.section)
            proof = compare_bound_code(item.span, raw, code, relocations, {},
                                       original_absolute_sites=sites, alignment=alignment)
            row.update({key: proof[key] for key in ("boundary", "bytes", "references", "result")})
            row["relocations"] = proof.get("relocations", [])
            for relocation in row["relocations"]:
                relocation["symbol"] = obj.symbols[int(relocation["target"])].name
            row["differing_offsets"] = proof.get("differing_offsets", [])
            row["nonrelocation_bytes"] = (Result.FAIL if proof.get("differing_offsets")
                                           else Result.PASS if proof["boundary"] == Result.PASS
                                           else Result.UNKNOWN)
            row["highlow_offsets"] = sorted(sites)
            row["reason"] = "preflight establishes whole-section placement and nonrelocation bytes only"
            sections[(item.unit, item.section)] = (obj, section, item)
            if (proof["boundary"] == Result.PASS and proof["bytes"] != Result.FAIL
                    and proof["references"] != Result.FAIL):
                bases[(item.unit, item.section)] = item.span.start
        except ValueError as error:
            row["reason"] = str(error)
        rows.append(row)
    return rows, bases, sections


def _source_function_bases(manifest, objects, function_rows):
    """Only already-declared exclusive function identities can supply targets."""
    by_identity = {row.get("entity_id"): row for row in function_rows}
    bases = {}
    for binding in manifest.bindings:
        row = by_identity.get(binding.origin.entity_id, {})
        if row.get("boundary") != Result.PASS or row.get("bytes") == Result.FAIL:
            continue
        obj = objects.get(binding.unit)
        if obj is None:
            continue
        try:
            symbol = obj.function(binding.symbol, comdat=False)
        except ValueError:
            continue
        base = binding.origin.address - symbol.value
        key = (binding.unit, symbol.section)
        if key in bases and bases[key] != base:
            raise ValueError("conflicting original placement of a COFF section")
        bases[key] = base
    return bases


def _code_section_targets(manifest, objects, section_bases, function_rows, import_rows, absolute_rows,
                         data_start_rows=(), code_entry_addresses=None, data_symbol_targets=None,
                         dependency_targets=None):
    data_starts = {row["symbol"]: row for row in data_start_rows
                   if row.get("start_identity") == Result.PASS
                   and row.get("scoped_reference_target") is True}
    function_addresses = {}
    entry_names = {anchor.name for section in manifest.code_sections for anchor in section.entries}
    for row in function_rows:
        # A function row that shares an explicitly inventoried code-entry name
        # cannot bootstrap that entry while its parent/reference result is
        # unknown. Its entry route becomes available only after full PASS.
        if row.get("symbol") in entry_names and not (
                row.get("boundary") == Result.PASS and row.get("bytes") == Result.PASS
                and row.get("references") == Result.PASS and row.get("result") == Result.PASS):
            continue
        if (row.get("result") != Result.FAIL and row.get("boundary") == Result.PASS
                and row.get("bytes") in (Result.PASS, Result.UNKNOWN)
                and (row.get("bytes") == Result.PASS
                     or row.get("differing_offsets") == [])
                and row.get("references") in (Result.PASS, Result.UNKNOWN)):
            function_addresses.setdefault(row["symbol"], []).append(int(row["address"], 16))
    import_addresses = {}
    for row in import_rows:
        if row.get("identity") == Result.PASS and row.get("address") is not None:
            import_addresses.setdefault(row["symbol"], []).append(int(row["address"], 16))
    absolute_values = {}
    for item, row in zip(manifest.absolute_symbols, absolute_rows, strict=True):
        if row["result"] == Result.PASS:
            absolute_values.setdefault(item.symbol, []).append(AbsoluteConstant(item.value))
    code_references = {}
    for item in manifest.code_sections:
        obj = objects.get(item.unit)
        if obj is None:
            continue
        try:
            _, relocations, _ = obj.section_subject(item.section)
        except ValueError:
            continue
        code_references.setdefault(item.unit, set()).update(int(relocation.target)
                                                              for relocation in relocations)
    targets_by_member = {}
    code_entry_addresses = code_entry_addresses or {}
    for unit, obj in objects.items():
        targets = {}
        symbol_name_counts = Counter(symbol.name for symbol in obj.symbols.values())
        for index, symbol in obj.symbols.items():
            point = data_starts.get(symbol.name)
            if point is not None:
                # These are data points, never callees, weak aliases, imports,
                # inferred section bases or COMMON allocation extents. Only
                # the exact owning record or an ordinary undefined EXTERNAL
                # may use the already qualified source start.
                ordinary = (symbol.storage == 2 and symbol.type == 0 and index not in obj.auxiliary)
                owner = unit == point["unit"]
                undefined = symbol.section == 0 and symbol.value == 0
                data_references = all(kind == 6 for section in obj.sections if section.flags & 0x20
                                      for _, target, kind in section.relocations if target == index)
                if ordinary and (owner or undefined) and data_references:
                    targets[str(index)] = int(point["address"], 16)
                continue
            if symbol.section > 0:
                base = section_bases.get((unit, symbol.section))
                section = obj.sections[symbol.section - 1]
                if base is not None and 0 <= symbol.value < len(section.data):
                    targets[str(index)] = base + symbol.value
            elif symbol.section < 0:
                values = absolute_values.get(symbol.name, [])
                if (symbol.section == -1 and len(values) == 1 and symbol.storage == 2
                        and symbol.value == values[0].value):
                    targets[str(index)] = values[0]
            elif symbol.section == 0 and symbol.value == 0 and symbol.storage == 2:
                choices = function_addresses.get(symbol.name, []) + import_addresses.get(symbol.name, [])
                choices += absolute_values.get(symbol.name, [])
                address = (data_symbol_targets or {}).get(symbol.name)
                if address is not None:
                    # An external defined in another member's qualified data
                    # section: only an ordinary undefined record whose every
                    # code reference is DIR32 may use it, and never when any
                    # function, import or absolute binding also claims the name.
                    ordinary = symbol.type == 0 and index not in obj.auxiliary
                    data_references = all(kind == 6 for section in obj.sections if section.flags & 0x20
                                          for _, target, kind in section.relocations if target == index)
                    if ordinary and data_references and not choices:
                        targets[str(index)] = address
                    continue
                # Entry anchors add only scoped code-reference targets.  They
                # never shadow an existing function, import or absolute binding,
                # and only a unique ordinary undefined function can consume one.
                entry = code_entry_addresses.get(symbol.name)
                if (entry is not None and not choices
                        and index in code_references.get(unit, set())
                        and symbol.type == 0x20 and index not in obj.auxiliary):
                    if symbol_name_counts[symbol.name] == 1:
                        targets[str(index)] = entry
                        continue
                if len(choices) == 1:
                    targets[str(index)] = choices[0]
                elif not choices and symbol.name in (dependency_targets or {}):
                    # Another freshly verified component (an import thunk)
                    # supplies the entry; it never shadows a local binding.
                    targets[str(index)] = dependency_targets[symbol.name]
        targets_by_member[unit] = targets
    return targets_by_member


def _data_section_symbol_targets(manifest, objects, data_rows, archive_data):
    """External data symbols defined in a passing ``data_sections`` binding.

    Each name must be anchored as external (storage 2) in exactly one passing
    binding, be one ordinary non-function COFF record at that anchor, have
    exactly one ordinary provider in the complete archive inventory (the
    bound member) and no weak, import or alias route, and must not be claimed
    by any other declared namespace. Anything else is left unresolved.
    """
    from .component_data_starts import archive_providers
    from .coff_inventory import inventory_archive
    if archive_data is None or not manifest.data_sections:
        return {}, []
    inventory = inventory_archive(archive_data)
    blocked = ({item.symbol for item in manifest.absolute_symbols}
               | {item.symbol for item in manifest.data_starts}
               | {binding.symbol for binding in manifest.bindings}
               | {anchor.name for section in manifest.code_sections for anchor in section.entries})
    passing = {(row["unit"], row["section"]) for row in data_rows if row.get("result") == Result.PASS}
    anchored = {}
    for item in manifest.data_sections:
        for anchor in item.symbols:
            if anchor.storage == 2:
                anchored.setdefault(anchor.name, []).append((item, anchor))
    targets, rows = {}, []
    for name, owners in sorted(anchored.items()):
        row = {"symbol": name, "result": Result.UNKNOWN, "address": None}
        try:
            if len(owners) != 1:
                raise ValueError("external data symbol is anchored in more than one data section")
            item, anchor = owners[0]
            row["unit"] = item.unit
            if name in blocked:
                raise ValueError("external data symbol is claimed by another declared namespace")
            if (item.unit, item.section) not in passing:
                raise ValueError("defining data section binding does not pass")
            if inventory["result"] != Result.PASS:
                raise ValueError("incomplete archive symbol inventory cannot prove provider uniqueness")
            declarations, blockers = archive_providers(inventory, name)
            if blockers or len(declarations) != 1:
                raise ValueError("external data symbol requires one unambiguous ordinary archive provider")
            if declarations[0]["member"] != item.unit or declarations[0]["occurrence"] != 0:
                raise ValueError("external data provider differs from the bound member")
            obj = objects.get(item.unit)
            named = [symbol for symbol in obj.symbols.values() if symbol.name == name] if obj else []
            if (len(named) != 1 or named[0].storage != 2 or named[0].type != 0
                    or named[0].index in obj.auxiliary or named[0].section != item.section
                    or named[0].value != anchor.offset):
                raise ValueError("external data symbol is not one ordinary record at its anchor")
            targets[name] = item.span.start + anchor.offset
            row.update(result=Result.PASS, address=f"0x{targets[name]:08X}")
        except ValueError as error:
            row["reason"] = str(error)
        rows.append(row)
    return targets, rows


def _qualified_code_entries(manifest, rows, archive_result, declared_imports=(), import_rows=()):
    """Return only globally unambiguous entries from fully passing parents."""
    if archive_result != Result.PASS:
        return {}
    candidates = {}
    imported_names = ({item.symbol for item in declared_imports}
                      | {row.get("symbol") for row in import_rows if row.get("symbol")})
    # Imports are supplied by the caller rather than necessarily stored on the
    # manifest; all source-declared non-code namespaces can still be blocked
    # here regardless of whether their current evidence is PASS or UNKNOWN.
    blocked_names = (imported_names
                     | {item.symbol for item in manifest.absolute_symbols}
                     | {item.symbol for item in manifest.data_starts}
                     | {anchor.name for section in manifest.data_sections
                        for anchor in section.symbols})
    function_bindings = {}
    for binding in manifest.bindings:
        function_bindings.setdefault(binding.symbol, []).append(binding)
    for item, row in zip(manifest.code_sections, rows, strict=True):
        if not (row.get("boundary") == Result.PASS and row.get("bytes") == Result.PASS
                and row.get("references") == Result.PASS and row.get("result") == Result.PASS
                and row.get("entry_inventory") == Result.PASS
                and len(row.get("entries", ())) == len(item.entries)):
            continue
        for anchor, entry in zip(item.entries, row["entries"], strict=True):
            if not (entry.get("result") == Result.PASS and entry.get("callable") is True
                    and entry.get("scoped_reference_target") is True
                    and entry.get("link_target") is False
                    and entry.get("function_extent") == Result.UNKNOWN
                    and entry.get("symbol") == anchor.name
                    and entry.get("offset") == anchor.offset
                    and entry.get("address") == item.span.start + anchor.offset):
                continue
            if anchor.name in blocked_names:
                continue
            declared_functions = function_bindings.get(anchor.name, ())
            if declared_functions and not (len(declared_functions) == 1
                    and declared_functions[0].unit == item.unit
                    and declared_functions[0].origin.address == entry["address"]):
                continue
            candidates.setdefault(anchor.name, []).append(
                (item.unit, item.origin.entity_id, entry["address"]))
    qualified = {}
    for name, owners in candidates.items():
        # Repeated aliases collapse only when the exact source owner and
        # original identity agree.  Equal addresses alone do not establish
        # that two independently owned entries are the same target.
        unique = set(owners)
        if len(unique) == 1:
            qualified[name] = next(iter(unique))[2]
    return qualified


def _verify_code_section_references(manifest, objects, image, rows, bases, function_rows,
                                    import_rows, absolute_rows, archive_result, data_start_rows=(),
                                    declared_imports=(), data_symbol_targets=None, dependency_targets=None):
    # Compute a bounded fixed point. Every round reads the prior round's
    # immutable results, so manifest/archive order cannot bootstrap a cycle.
    # Recreate rows from preflight each time to withdraw any seed that ceases
    # to qualify after newly resolved references are checked.
    import copy
    preflight = copy.deepcopy(rows)
    code_entries = {}
    previous_signature = None
    limit = sum(len(item.entries) for item in manifest.code_sections) + 2
    for _ in range(limit):
        current = copy.deepcopy(preflight)
        targets_by_member = _code_section_targets(
            manifest, objects, bases, function_rows, import_rows, absolute_rows,
            data_start_rows, code_entries, data_symbol_targets, dependency_targets)
        for item, row in zip(manifest.code_sections, current, strict=True):
            obj = objects.get(item.unit)
            if obj is None or row.get("boundary") != Result.PASS or row.get("bytes") == Result.FAIL:
                continue
            try:
                code, relocations, alignment = obj.section_subject(item.section)
                proof = compare_bound_code(item.span, image.read(item.span), code, relocations,
                                           targets_by_member.get(item.unit, {}),
                                           original_absolute_sites=image.absolute_sites(item.span),
                                           alignment=alignment)
                for relocation in proof.get("relocations", []):
                    relocation["symbol"] = obj.symbols[int(relocation["target"])].name
                row.update({key: proof[key] for key in ("boundary", "bytes", "references", "result")})
                row["relocations"] = proof.get("relocations", [])
                row["nonrelocation_bytes"] = (Result.FAIL if proof.get("differing_offsets")
                                               else Result.PASS if proof["boundary"] == Result.PASS
                                               else Result.UNKNOWN)
                row.pop("reason", None)
            except ValueError as error:
                row.update(result=Result.UNKNOWN, reason=str(error))
        for item, row in zip(manifest.code_sections, current, strict=True):
            parent_pass = (archive_result == Result.PASS and row.get("boundary") == Result.PASS
                           and row.get("bytes") == Result.PASS
                           and row.get("references") == Result.PASS
                           and row.get("result") == Result.PASS
                           and row.get("entry_inventory") == Result.PASS)
            if parent_pass:
                for entry in row["entries"]:
                    entry.update(address=item.span.start + entry["offset"], result=Result.PASS,
                                 callable=True, scoped_reference_target=True, link_target=False,
                                 function_extent=Result.UNKNOWN)
            elif row.get("entry_inventory") == Result.FAIL:
                continue
            else:
                for entry in row["entries"]:
                    entry.update(result=Result.UNKNOWN, callable=False,
                                 scoped_reference_target=False, link_target=False,
                                 function_extent=Result.UNKNOWN)
        next_entries = _qualified_code_entries(manifest, current, archive_result,
                                               declared_imports, import_rows)
        signature = tuple(sorted(next_entries.items()))
        rows = current
        if signature == previous_signature or next_entries == code_entries:
            break
        previous_signature = signature
        code_entries = next_entries
    else:
        # Refuse rather than returning partial passes or weakening any known
        # preflight/reference contradiction if the defensive bound is reached.
        raise ValueError("code-entry routing did not converge within bounded rounds")
    return rows


def verify_component(root: Path, manifest: VendorManifest, image_data: bytes,
                     compile_source: Callable[[Path, tuple[str, ...]], bytes], *, import_bindings=(),
                     dependency_targets=None) -> dict:
    """Compile a pinned vendor source and compare its bound functions.

    ``dependency_targets`` maps external function symbols defined by another
    freshly verified component (for example CRT entries of the toolchain
    runtime) to their bound original entries. They resolve only names this
    component does not itself bind or define as data.
    """
    pins = {binding.origin.image_sha256 for binding in manifest.bindings}
    spaces = {binding.origin.address_space for binding in manifest.bindings}
    if len(pins) != 1 or spaces != {"pe:va"}:
        raise ValueError("i386 component verification requires one PE virtual-address image")
    image = PeImage(image_data, pins.pop())
    source = local_path(root, manifest.source_root)
    inputs = tuple(manifest.source_root + "/" + item.path for item in manifest.files)
    before = input_snapshot(root, inputs, manifest.to_dict())
    objects, errors = {}, {}
    for unit in manifest.units:
        try:
            objects[unit] = Coff(compile_source(local_path(source, unit), manifest.flags))
        except (OSError, ValueError) as error:
            errors[unit] = str(error)
    literal_targets, literal_rows = {}, []
    if manifest.literals:
        from .literal_data import check_literals
        literal_targets, literal_rows = check_literals(_vendor_literal_bindings(manifest), objects,
                                                       image, errors=errors)
    data_rows, section_bases, data_targets = [], {}, {}
    if manifest.data_sections:
        # Bound sections place their own unit's statics; their external
        # anchors are the only cross-unit data targets.
        # Bound function entries are independent original placements of their
        # own unit's code; data tables (function-pointer arrays) may use them.
        function_targets = {(binding.unit, binding.symbol): binding.origin.address
                            for binding in manifest.bindings}
        data_rows, section_bases = _verify_data_sections(manifest, objects, image, errors,
                                                         relocation_targets={**function_targets,
                                                                             **literal_targets})
        passing = {(row["unit"], row["section"]) for row in data_rows if row["result"] == Result.PASS}
        section_bases = {key: base for key, base in section_bases.items() if key in passing}
        data_targets = {anchor.name: item.span.start + anchor.offset
                        for item in manifest.data_sections if (item.unit, item.section) in passing
                        for anchor in item.symbols if anchor.storage == 2}
    own_names = ({binding.symbol for binding in manifest.bindings} | {item.symbol for item in manifest.literals}
                 | {anchor.name for item in manifest.data_sections for anchor in item.symbols}
                 | {item.symbol for item in import_bindings})
    external_targets = {**{name: address for name, address in (dependency_targets or {}).items()
                           if name not in own_names}, **data_targets}
    rows, checked_imports = _check_functions(manifest, objects, image, errors, import_bindings,
                                             section_bases=section_bases or None,
                                             literal_targets=literal_targets,
                                             external_targets=external_targets)
    results = [row["result"] for row in rows] + [row["result"] for row in data_rows]
    if input_snapshot(root, inputs, manifest.to_dict()) != before:
        raise ValueError("component sources changed during measurement; retry at a stable checkpoint")
    overall = (Result.FAIL if Result.FAIL in results else
               Result.UNKNOWN if not results or Result.UNKNOWN in results else Result.PASS)
    return {"component_id": manifest.component.component_id, "check": "binary_references",
            "result": overall, "functions": rows, "import_bindings": checked_imports,
            "compile_attempts": len(manifest.units),
            "counts": dict(sorted(Counter(results).items())),
            "unresolved_symbols": sorted({relocation["symbol"] for row in rows
                                           for relocation in row.get("relocations", [])
                                           if relocation["result"] == Result.UNKNOWN}),
            "unmeasurable": [{"address": row["address"], "symbol": row["symbol"], "reason": row["reason"]}
                              for row in rows if "reason" in row],
            "application_recoveries": 0, "structure_verification": Result.UNKNOWN,
            "runtime_verification": Result.UNKNOWN,
            **({"literals": literal_rows} if literal_rows else {}),
            **({"data_sections": data_rows} if data_rows else {})}


def _recheck_toolchain_functions(manifest, objects, image, errors, import_bindings, rows, data_rows,
                                 section_bases, function_bases, absolute_rows, code_rows,
                                 dependency_targets=None):
    """Second pass: give function rows the targets the first pass qualified.

    Function rows are compared before absolute symbols and code-section
    entries are qualified, and data sections are placed before any code
    section is. This pass adds exactly the targets published to applications
    (member-verified absolute constants, callable code-section entries) and
    re-places data sections whose relocations name labels of a code section
    placed by a verified function entry (VC6 SEH scope tables). Every field
    is still compared against the original operands.
    """
    from .binary import AbsoluteConstant
    bound = {binding.symbol for binding in manifest.bindings}
    externals = {name: address for name, address in (dependency_targets or {}).items() if name not in bound}
    for row in absolute_rows:
        if row["result"] == Result.PASS:
            externals[row["symbol"]] = AbsoluteConstant(int(str(row["value"]), 16))
    for section in code_rows:
        if not all(section.get(key) == Result.PASS
                   for key in ("result", "boundary", "bytes", "references", "entry_inventory")):
            continue
        for row in section.get("entries", ()):
            if (row.get("result") == Result.PASS and row.get("callable") is True
                    and row.get("scoped_reference_target") is True and row.get("link_target") is False
                    and row.get("function_extent") == Result.UNKNOWN):
                value = (int(str(row["address"]), 16) if isinstance(row.get("address"), str)
                         else row.get("address"))
                if type(value) is int:
                    if externals.get(row["symbol"], value) != value:
                        externals.pop(row["symbol"])
                        continue
                    externals[row["symbol"]] = value
    data_rows, placed = _verify_data_sections(manifest, objects, image, errors, relocation_targets={},
                                              placed_sections=function_bases)
    placed = {key: base for key, base in placed.items()
              if next(row for row in data_rows if (row["unit"], row["section"]) == key)["result"] == Result.PASS}
    rows, _ = _check_functions(manifest, objects, image, errors, import_bindings,
                               section_bases={**section_bases, **placed}, external_targets=externals)
    return rows, data_rows, {**section_bases, **placed}


def verify_toolchain(manifest: ToolchainManifest, image_data: bytes, archive_data: bytes, *, import_bindings=(),
                     dependency_targets=None) -> dict:
    """Verify explicitly bounded functions in a pinned precompiled library.

    Archive directory indexes are not a final-link witness. Only the selected
    member bytes are read; no object is extracted, compiled, or executed.
    Missing dependency bindings remain unknown, never operand-derived aliases.
    ``dependency_targets`` maps external symbols to entries that another
    freshly verified component qualified (system import thunks); they resolve
    only names no binding, import or absolute of this component claims.
    """
    import hashlib
    from .coff_archive import CoffArchive
    # The manifest and all later native stages must see the same import
    # namespace even when callers supply a one-shot iterable.
    import_bindings = tuple(import_bindings)
    imported_symbols = {item.symbol for item in import_bindings}
    external_data_symbols = {anchor.name for section in manifest.data_sections
                             for anchor in section.symbols if anchor.storage == 2}
    if external_data_symbols & imported_symbols:
        raise ValueError("component symbol is bound as both external data and import")
    if {item.symbol for item in manifest.data_starts} & imported_symbols:
        raise ValueError("component symbol is bound as both data start and import")
    pins = {binding.origin.image_sha256 for binding in manifest.bindings}
    pins.update(item.origin.image_sha256 for item in manifest.data_sections)
    pins.update(item.origin.image_sha256 for item in manifest.code_sections)
    pins.update(item.origin.image_sha256 for item in manifest.data_starts)
    spaces = {binding.origin.address_space for binding in manifest.bindings}
    spaces.update(item.origin.address_space for item in manifest.data_sections)
    spaces.update(item.origin.address_space for item in manifest.code_sections)
    spaces.update(item.origin.address_space for item in manifest.data_starts)
    if len(pins) != 1 or spaces != {"pe:va"}:
        raise ValueError("i386 toolchain verification requires one PE virtual-address image")
    image = PeImage(image_data, pins.pop())
    actual = hashlib.sha256(archive_data).hexdigest()
    archive_result = Result.PASS if actual == manifest.archive_sha256 else Result.FAIL
    objects, errors, rows, checked_imports = {}, {}, [], []
    members = sorted({binding.unit for binding in manifest.bindings}
                     | {item.unit for item in manifest.absolute_symbols}
                     | {item.unit for item in manifest.data_sections}
                     | {item.unit for item in manifest.data_starts}
                     | {item.unit for item in manifest.code_sections})
    data_rows, section_bases = [], {}
    code_rows = []
    if archive_result == Result.PASS:
        archive = CoffArchive(archive_data)
        for member in members:
            try:
                objects[member] = Coff(archive.member(member))
            except ValueError as error:
                errors[member] = str(error)
        data_rows, section_bases = _verify_data_sections(manifest, objects, image, errors)
        section_bases = {key: base for key, base in section_bases.items()
                         if next(row for row in data_rows
                                 if (row["unit"], row["section"]) == key)["result"] == Result.PASS}
    from .component_data_starts import verify_data_starts
    start_rows, start_inventory = verify_data_starts(
        manifest, objects, image, archive_data if archive_result == Result.PASS else None, errors)
    code_rows, code_bases, _ = _code_section_preflight(manifest, objects, image, errors)
    if archive_result == Result.PASS:
        rows, checked_imports = _check_functions(manifest, objects, image, errors, import_bindings,
                                                 section_bases=section_bases)
    else:
        rows, checked_imports = [], []
    absolute_rows = []
    for item in manifest.absolute_symbols:
        row = {"symbol": item.symbol, "unit": item.unit, "value": f"0x{item.value:08X}",
               "result": Result.UNKNOWN}
        obj = objects.get(item.unit)
        if obj is None:
            row["reason"] = errors.get(item.unit, "archive member was not read")
        else:
            matches = [symbol for symbol in obj.symbols.values() if symbol.name == item.symbol]
            absolutes = [symbol for symbol in matches if symbol.section == -1]
            if len(matches) != 1 or not absolutes:
                row["reason"] = "member does not define exactly one absolute symbol"
            elif absolutes[0].value != item.value or absolutes[0].storage != 2:
                row["reason"] = "member defines a different absolute value"
            else:
                row["result"] = Result.PASS
        absolute_rows.append(row)
    function_bases = _source_function_bases(manifest, objects, rows)
    qualified_bases = {**section_bases, **code_bases}
    for key, base in function_bases.items():
        if key in qualified_bases and qualified_bases[key] != base:
            raise ValueError("conflicting original placement of a COFF section")
        qualified_bases[key] = base
    data_symbol_targets, data_symbol_rows = _data_section_symbol_targets(
        manifest, objects, data_rows, archive_data if archive_result == Result.PASS else None)
    code_rows = _verify_code_section_references(manifest, objects, image, code_rows,
                                                qualified_bases, rows, checked_imports,
                                                absolute_rows, archive_result, start_rows,
                                                import_bindings, data_symbol_targets,
                                                dependency_targets=dependency_targets)
    if archive_result == Result.PASS and any(row.get("result") == Result.UNKNOWN for row in rows):
        rows, data_rows, section_bases = _recheck_toolchain_functions(
            manifest, objects, image, errors, import_bindings, rows, data_rows, section_bases,
            function_bases, absolute_rows, code_rows, dependency_targets)
    outcomes = ({row["result"] for row in rows} | {archive_result}
                | {row["result"] for row in absolute_rows} | {row["result"] for row in data_rows}
                | {row["result"] for row in code_rows}
                | {row["result"] for row in start_rows}
                | {entry["result"] for row in code_rows for entry in row.get("entries", [])})
    required_rows = bool(rows or data_rows or code_rows)
    overall = (Result.FAIL if Result.FAIL in outcomes else Result.UNKNOWN
               if Result.UNKNOWN in outcomes or not required_rows else Result.PASS)
    report = {"component_id": manifest.component.component_id, "check": "toolchain_binary_references",
            "result": overall, "archive": {"result": archive_result, "sha256": actual},
            "functions": rows, "absolute_symbols": absolute_rows, "data_sections": data_rows,
            "code_sections": code_rows,
            "import_bindings": checked_imports,
            "counts": dict(sorted(Counter(row["result"] for row in rows).items())),
            "data_section_counts": dict(sorted(Counter(row["result"] for row in data_rows).items())),
            "code_section_counts": dict(sorted(Counter(row["result"] for row in code_rows).items())),
            "code_entry_counts": dict(sorted(Counter(entry["result"] for row in code_rows
                                                       for entry in row.get("entries", [])).items())),
            "selected_members": members, "member_errors": errors,
            "member_reads": len(members) if archive_result == Result.PASS else 0, "compile_attempts": 0,
            "unresolved_symbols": sorted({relocation["symbol"] for row in rows + code_rows
                                           for relocation in row.get("relocations", [])
                                           if relocation["result"] == Result.UNKNOWN}),
            "application_recoveries": 0, "structure_verification": Result.UNKNOWN,
            "runtime_verification": Result.UNKNOWN, "link_verification": Result.UNKNOWN,
            "persisted": False, "ready_for_collection": False,
            "limitations": ["selected original bindings only, not whole-library identification or coverage",
                            "original extents and symbol interpretations require independent source evidence",
                            "archive indexes, linker member selection, ABI and runtime behavior remain unproved",
                            "import identities use explicit source DLL/export declarations, not original operands or candidate link selection",
                            "unbound external functions, static data and undeclared imports remain unresolved",
                            "full-section external data anchors publish only named starts, not extents, linked selection, allocation or lifetime",
                            "this report does not publish targets into application acceptance"]}
    if data_symbol_rows:
        report["data_section_symbols"] = data_symbol_rows
    if manifest.data_starts:
        report.update(data_starts=start_rows, data_start_inventory=start_inventory,
                      data_start_counts=dict(sorted(Counter(row["result"] for row in start_rows).items())))
        report["limitations"].append(
            "data starts resolve only ordinary internal code-section data references; original extent, content, allocation, selection and lifetime remain unknown")
    return report
