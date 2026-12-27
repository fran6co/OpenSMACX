"""Debug-typed twins supply data extents only for a provably identical object."""

import struct

import pytest

from match_recovery.codeview_data import data_layout
from match_recovery.pe_coff import Coff
from test_member_object_binding import udt_types

TEXT, DATA, DEBUG, DEBUG_CHILD = 0x60301020 | 0x1000, 0xC0300040, 0x42100048, 0x42101048


def build(parts, symbols):
    return Coff(build_bytes(parts, symbols))


def build_bytes(parts, symbols):
    """parts: (name, raw, relocations, flags); symbols: (name, value, section, type, storage, aux)."""
    strings = b""
    table = b""
    for name, value, section, kind, storage, aux in symbols:
        encoded = name.encode()
        if len(encoded) > 8:
            raw_name = struct.pack("<II", 0, 4 + len(strings))
            strings += encoded + b"\0"
        else:
            raw_name = encoded.ljust(8, b"\0")
        assert len(aux) % 18 == 0
        table += raw_name + struct.pack("<IhHBB", value, section, kind, storage, len(aux) // 18) + aux
    headers, chunks, offset = [], [], 20 + 40 * len(parts)
    for name, raw, rels, flags in parts:
        relbytes = b"".join(struct.pack("<IIH", *rel) for rel in rels)
        headers.append(struct.pack("<8sIIIIIIHHI", name.encode(), 0, 0, len(raw), offset if raw else 0,
                                   offset + len(raw) if rels else 0, 0, len(rels), 0, flags))
        chunks.append(raw + relbytes)
        offset += len(raw) + len(relbytes)
    count = sum(1 + len(aux) // 18 for *_, aux in symbols)
    return (struct.pack("<HHIIIHH", 0x14C, len(parts), 0, offset, count, 0, 0)
            + b"".join(headers + chunks) + table + struct.pack("<I", 4 + len(strings)) + strings)


def section_aux(length, relocs=0, *, lines=0, checksum=0, parent=0, selection=0):
    return struct.pack("<IHHIHB", length, relocs, lines, checksum, parent, selection) + bytes(3)


TYPES, TYPE_INDEX, PATH = udt_types()
VALUE = bytes(16)


def plain_object(*, value=VALUE, label="$L3", reference="_h", extra=()):
    # Sections: 1 .text COMDAT, 2 .data
    parts = [(".text", b"\xc3", (), TEXT), (".data", value, ((0, 3, 6),), DATA)]
    symbols = [(".text", 0, 1, 0, 3, section_aux(1, selection=2)),       # 0, 1
               ("_f", 0, 1, 0x20, 2, b""),                               # 2
               (reference, 0, 0, 0, 2, b""),                             # 3
               ("_parent", 0, 2, 0, 2, b""),                             # 4
               (label, 0, 1, 0, 6, b""),                                 # 5
               *extra]
    return build(parts, symbols)


THUNK_A, THUNK_B = ("_thunk_a", b"\xc3"), ("_thunk_b", b"\x90\xc3")


def test_type_section_refusal_names_the_refused_twin():
    plain = plain_object()
    plain.debug_type_twin_refusal = "debug-typed twin changes the COFF symbol table"
    with pytest.raises(ValueError, match=r"standalone CodeView type section \(debug-typed twin refused: "
                                         r"debug-typed twin changes the COFF symbol table\)"):
        data_layout(plain, "_parent")
