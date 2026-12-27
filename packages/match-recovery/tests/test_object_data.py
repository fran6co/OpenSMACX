"""Synthetic initial storage: declared extents, actual types and target identity."""

from dataclasses import replace
import hashlib
import struct

import pytest

from match_recovery.codeview_data import data_layout, storage_size
from match_recovery.model import Span
from match_recovery.object_source import parse_objects
from match_recovery.pe_coff import Coff, PeImage
from test_binary import pe_fixture
from test_codeview import record


def data_fixture(value=bytes(4), *, type_index=0x74, types=b"", relocations=(), bss=None,
                 definition=b"_g", reference=b"_h", storage=2, debug_kind=None):
    assert 0 < len(definition) <= 8 and 0 < len(reference) <= 8
    kind = (0x1007 if storage == 3 else 0x1008) if debug_kind is None else debug_kind
    debug = struct.pack("<I", 2) + record(kind, struct.pack("<IIH", type_index, 0, 0) + b"\x01g")
    parts = [(b".data", value, relocations, 0xC0300040, len(value)) if bss is None else
             (b".bss", b"", (), 0xC0300080, bss),
             (b".debug$T", struct.pack("<I", 2) + types, (), 0x40000040, 4 + len(types)),
             (b".debug$S", debug, ((12, 0, 11), (16, 0, 10)), 0x40000040, len(debug))]
    tables, chunks, offset = [], [], 20 + 40 * len(parts)
    for name, raw, rels, flags, size in parts:
        relbytes = b"".join(struct.pack("<IIH", *r) for r in rels)
        tables.append(struct.pack("<8sIIIIIIHHI", name, 0, 0, size, offset if raw else 0,
                                  offset + len(raw) if rels else 0, 0, len(rels), 0, flags))
        chunks.append(raw + relbytes)
        offset += len(raw) + len(relbytes)
    symbols = definition.ljust(8, b"\0") + struct.pack("<IhHBB", 0, 1, 0, storage, 0)
    symbols += reference.ljust(8, b"\0") + struct.pack("<IhHBB", 0, 0, 0, 2, 0)
    return struct.pack("<HHIIIHH", 0x14C, len(parts), 0, offset, 2, 0, 0) + b"".join(tables + chunks) + symbols + struct.pack("<I", 4)


def data_image(value=bytes(4), absolute=None):
    raw = bytearray(pe_fixture(value, absolute_site=absolute))
    struct.pack_into("<I", raw, 0x178 + 36, 0xC0000040)
    return bytes(raw)


def test_debug_record_index_keeps_relocation_identity_and_checks_later_records():
    obj = Coff(data_fixture())
    debug = obj.sections[2]
    obj.sections = (*obj.sections[:2], replace(debug, relocations=debug.relocations[::-1]))
    assert data_layout(obj, "_g")["size"] == 4
    obj.sections = (*obj.sections[:2], replace(debug, relocations=((16, 0, 10), (12, 1, 11))))
    with pytest.raises(ValueError, match="exact SECTION/SECREL"):
        data_layout(obj, "_g")
    obj.sections = (*obj.sections[:2], replace(debug, data=debug.data + bytes(2)))
    with pytest.raises(ValueError, match="invalid CodeView symbol record length"):
        data_layout(obj, "_g")


@pytest.mark.parametrize("index", [0, 0x100, 0x503, 0x603, 0x900, 0x9999])
def test_unknown_primitives_and_far_or_64_bit_pointer_modes_are_not_four_bytes(index):
    with pytest.raises(ValueError):
        storage_size(index, [])


def test_virtual_zero_fill_is_not_out_of_image_and_file_tail_can_cross_into_it():
    raw = bytearray(data_image())
    struct.pack_into("<I", raw, 0x180, 1024)
    image = PeImage(bytes(raw), hashlib.sha256(raw).hexdigest())
    assert image.read_initial(Span(0x401200, 0x401204)) == bytes(4)
    assert image.read_initial(Span(0x4011FE, 0x401202)) == bytes(4)
    with pytest.raises(ValueError):
        image.read_initial(Span(0x4013FE, 0x401402))


def test_bounded_object_grammar_and_moving_source_keep_original_interpretation():
    item, = parse_objects("// RECOVERY_OBJECT: v2 0x1000 0x1004 _g 0x2000\n", "code/a.cc", "a" * 64, address_space="custom:address")
    assert item.span == Span(0x1000, 0x1004)
    assert replace(item, unit="elsewhere/b.cpp", line=20).interpretation_id == item.interpretation_id
    for annotation in ("v2 0x1000 0x1000 _g 0x2000", "v2 0x1000 _g", "v1 0x1000 0x1004 _g 0x2000"):
        with pytest.raises(ValueError):
            parse_objects("// RECOVERY_OBJECT: " + annotation, "code/a.cc", "a" * 64, address_space="custom:address")


@pytest.mark.parametrize("name,storage,expected", [
    ("_g", 2, True), ("_g", 3, True), ("_g$S12", 3, True), ("_g$S12", 2, False),
    ("_g$S", 3, False), ("_g$Sx", 3, False), ("_gg$S1", 3, False), ("_g$S1$S2", 3, False)])
def test_vc5_static_suffix_is_accepted_only_on_static_storage(name, storage, expected):
    from match_recovery.pe_coff import static_name_matches
    assert static_name_matches(name, storage, "_g") is expected


def test_long_data_section_name_only_exempts_valid_section_metadata():
    raw = bytearray(data_fixture()[:-4])
    raw[20:28] = b"/4".ljust(8, b"\0")
    struct.pack_into("<I", raw, 12, 4)
    raw += struct.pack("<IIIhHBB", 0, 4, 0, 1, 0, 3, 1)
    raw += struct.pack("<I14x", 4)
    name = b"TABLES$COLOR\0"
    raw += struct.pack("<I", 4 + len(name)) + name
    obj = Coff(bytes(raw))
    assert obj.sections[0].name == "/4"
    assert data_layout(obj, "_g")["size"] == 4
    obj.symbols[1] = replace(obj.symbols[1], section=1, name="TABLES$COLOR")
    with pytest.raises(ValueError, match="overlaps"):
        data_layout(obj, "_g")
    raw[20:28] = b"/999".ljust(8, b"\0")
    with pytest.raises(ValueError, match="section string offset"):
        Coff(bytes(raw))


def common_object(size, type_index=0x74):
    raw = bytearray(data_fixture(type_index=type_index))
    at = struct.unpack_from("<I", raw, 8)[0]
    struct.pack_into("<Ih", raw, at + 8, size, 0)
    return Coff(bytes(raw))


def test_common_allocation_size_must_match_its_type():
    with pytest.raises(ValueError, match="common allocation size"):
        data_layout(common_object(8), "_g")
