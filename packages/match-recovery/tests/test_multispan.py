"""Synthetic section-ownership fixtures; no original executable bytes."""

import struct

import pytest

from match_recovery.pe_coff import Coff


def object_fixture(*, tail=b"\xc3", parent=1, selection=5, extra=None):
    # Each section has a section symbol, its auxiliary definition and a code
    # symbol. Entry relocations refer to the tail symbol (index 5), not bytes.
    specs = [(b".text", b"\xe8\0\0\0\0\xc3", ((1, 5, 20),), 0, 2, 0x60501020),
             (b".text$x", tail, (), parent, selection, 0x60501020)]
    if extra is not None:
        specs.append(extra)
    header_size = 20 + 40 * len(specs)
    headers, payload, symbols = [], bytearray(), bytearray()
    for number, (name, code, relocations, owner, choice, flags) in enumerate(specs, 1):
        raw = code + b"\xcc" * (-len(code) % 16)
        offset = header_size + len(payload)
        payload.extend(raw)
        reloc_offset = header_size + len(payload) if relocations else 0
        for relocation in relocations:
            payload.extend(struct.pack("<IIH", *relocation))
        headers.append(name.ljust(8, b"\0") + struct.pack("<IIIIIIHHI", 0, 0, len(raw), offset,
                                                        reloc_offset, 0, len(relocations), 0, flags))
        symbols.extend(name.ljust(8, b"\0") + struct.pack("<IhHBB", 0, number, 0, 3, 1))
        symbols.extend(struct.pack("<IHHIHB3x", len(raw), len(relocations), 0, 0, owner, choice))
        label = b"_f" if number == 1 else f"$tail{number}".encode()
        symbols.extend(label.ljust(8, b"\0") + struct.pack("<IhHBB", 0, number,
                                                           0x20 if number == 1 else 0,
                                                           2 if number == 1 else 6, 0))
    return (struct.pack("<HHIIIHH", 0x14C, len(specs), 0, header_size + len(payload),
                        len(specs) * 3, 0, 0) + b"".join(headers) + payload + symbols + struct.pack("<I", 4))


@pytest.mark.parametrize("parent", [0, 2, 3, 65535])
def test_invalid_or_cyclic_association_cannot_supply_placement(parent):
    with pytest.raises(ValueError, match="COMDAT"):
        Coff(object_fixture(parent=parent))


def test_transitive_ownership_is_followed_without_using_section_order():
    obj = Coff(object_fixture(parent=3, extra=(b".xdata$x", bytes(16), (), 1, 5, 0x40401040)))
    assert obj.code_sections(obj.function("_f")) == (1, 2)


@pytest.mark.parametrize("offset, value", [(0, 15), (4, 1), (14, 7), (15, 1)])
def test_damaged_section_auxiliary_metadata_is_not_accepted(offset, value):
    data = bytearray(object_fixture())
    symbol_offset, = struct.unpack_from("<I", data, 8)
    # Tail section definition: skip entry's three records plus section symbol.
    data[symbol_offset + 4 * 18 + offset] = value
    with pytest.raises(ValueError, match="COFF|COMDAT"):
        Coff(bytes(data))
