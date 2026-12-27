"""Synthetic external BSS/COMMON points, with complete physical archive controls."""

import hashlib
import json
import struct

import pytest

from match_recovery.components import (
    CodeEntryAnchor, ToolchainBssDataStart, ToolchainCommonDataStart, ToolchainCodeSectionBinding,
    ToolchainManifest)
from match_recovery.model import Component, Delivery, Origin, Ownership, Span, canonical
from test_toolchain_components import archive, pe_data_fixture


def obj(sections=(), symbols=(), relocations=()):
    """Regular physical COFF, including BSS declared size without file bytes."""
    cursor = 20 + 40 * len(sections)
    headers, bodies = [], []
    for number, (name, data, size, flags) in enumerate(sections, 1):
        rels = [row for row in relocations if row[0] == number]
        encoded = b"".join(struct.pack("<IIH", off, sym, kind) for _, off, sym, kind in rels)
        headers.append(name.encode().ljust(8, b"\0") + struct.pack(
            "<IIIIIIHHI", 0, 0, size, cursor if data else 0,
            cursor + len(data) if rels else 0, 0, len(rels), 0, flags))
        bodies.append(data + encoded)
        cursor += len(data) + len(encoded)
    names = bytearray(struct.pack("<I", 4))
    records = []
    for name, value, section, type_, storage, aux in symbols:
        encoded = name.encode()
        if len(encoded) > 8:
            encoded = struct.pack("<II", 0, len(names))
            names.extend(name.encode() + b"\0")
        records.append(encoded.ljust(8, b"\0") + struct.pack(
            "<IhHBB", value, section, type_, storage, len(aux) // 18) + aux)
    struct.pack_into("<I", names, 0, len(names))
    header = struct.pack("<HHIIIHH", 0x14C, len(sections), 0, cursor,
                         sum(1 + len(row[-1]) // 18 for row in symbols), 0, 0)
    return header + b"".join(headers + bodies + records) + names


def case(kind="bss", *, same_member=False, addend=8, extra=(), provider=None,
         reference_type=0, relocation_kind=6):
    image = bytearray(pe_data_fixture(bytes(48)))
    struct.pack_into("<I", image, 0x178 + 36, 0x60000020)
    struct.pack_into("<II", image, 0x178 + 40 + 16, 0, 0)  # .data virtual zero tail
    image[512:518] = b"\xa1" + (0x402000 + addend).to_bytes(4, "little") + b"\xc3"
    image = bytes(image)
    pin = hashlib.sha256(image).hexdigest()
    owner = "code.obj" if same_member else "data.obj"
    symbols = [("_entry", 0, 1, 0x20, 2, b""), ("_alias", 0, 1, 0x20, 2, b"")]
    sections = [(".text", b"\xa1" + addend.to_bytes(4, "little") + b"\xc3", 6, 0x60500020)]
    if same_member:
        sections.append((".bss", b"", 32, 0xC0300080))
        symbols.append(("_state", 0 if kind == "bss" else 4,
                        2 if kind == "bss" else 0, reference_type, 2, b""))
    else:
        symbols.append(("_state", 0, 0, reference_type, 2, b""))
    code = obj(sections, symbols, [(1, 1, 2, relocation_kind)])
    members = [("code.obj/", code)]
    if not same_member:
        provider = provider if provider is not None else obj(
            [(".bss", b"", 32, 0xC0300080)],
            [("_state", 0 if kind == "bss" else 4, 1 if kind == "bss" else 0, 0, 2, b"")])
        members.append(("data.obj/", provider))
    members.extend(extra)
    raw = archive(members)
    origin = Origin(pin, "pe:va", 0x402000)
    start = (ToolchainBssDataStart(owner, "_state", origin, 2 if same_member else 1,
                                 ".bss", 0, 32, "independent writer and loader evidence")
             if kind == "bss" else ToolchainCommonDataStart(
                 owner, "_state", origin, 4, "independent counter read/write evidence"))
    section = ToolchainCodeSectionBinding("code.obj", 1, ".text", Origin(pin, "pe:va", 0x401000),
        Span(0x401000, 0x401006), "independent complete contribution boundary",
        (CodeEntryAnchor("_entry", 0, "independent entry"),
         CodeEntryAnchor("_alias", 0, "independent coentry")))
    manifest = ToolchainManifest(Component("runtime-starts", Ownership.RUNTIME, Delivery.TOOLCHAIN,
        ("synthetic dependency",), "test"), hashlib.sha256(raw).hexdigest(),
        "synthetic provenance", code_sections=(section,), data_starts=(start,))
    return manifest, image, raw


@pytest.mark.parametrize("value", [None, False, 0, "", {}])
def test_start_array_schema_is_strict(value):
    manifest, _, _ = case()
    data = json.loads(canonical(manifest.to_dict()))
    data["data_starts"] = value
    with pytest.raises(ValueError, match="data_starts must be an array"):
        ToolchainManifest.from_dict(data)
