"""System imports are independently named slots, not borrowed call operands."""

import hashlib
import struct

import pytest

from match_recovery.pe_coff import PeImage
from match_recovery.import_source import parse_imports
from test_binary import pe_fixture


def image_imports(*, lookup=True, bound=False, ordinal=False):
    raw = bytearray(pe_fixture(b"\xff\x15\x60\x11\x40\0\xc3", absolute_site=2))
    # Descriptor pair at RVA 0x1120, lookup at 0x1150, IAT at 0x1160.
    struct.pack_into("<II", raw, 0x98 + 104, 0x1120, 40)
    struct.pack_into("<IIIII", raw, 0x320, 0x1150 if lookup else 0,
                     123 if bound else 0, 0, 0x1180, 0x1160)
    target = 0x80000007 if ordinal else 0x11A0
    struct.pack_into("<II", raw, 0x350, target, 0)
    struct.pack_into("<II", raw, 0x360, 0x71234567 if bound else target, 0)
    raw[0x380:0x389] = b"DEMO.dll\0"
    raw[0x3A0:0x3A8] = b"\x02\0Paint\0"
    return bytes(raw)


def pe(raw):
    return PeImage(raw, hashlib.sha256(raw).hexdigest())


@pytest.mark.parametrize("lookup,bound", [(True, False), (True, True), (False, False)])
def test_import_identity_comes_from_lookup_and_address_is_the_slot(lookup, bound):
    item, = pe(image_imports(lookup=lookup, bound=bound)).imports()
    assert (item.module, item.name, item.ordinal, item.address) == ("DEMO.dll", "Paint", None, 0x401160)


def test_ordinal_is_not_a_hint_or_a_synthesized_export_name():
    item, = pe(image_imports(ordinal=True)).imports()
    assert item.name is None and item.ordinal == 7 and item.address == 0x401160


def test_bound_address_without_lookup_cannot_become_an_import_name():
    with pytest.raises(ValueError, match="bound.*lookup"):
        pe(image_imports(lookup=False, bound=True)).imports()


@pytest.mark.parametrize("offset,value", [
    (0x98 + 108, 20),  # No terminating descriptor within the declared directory.
    (0x320 + 12, 0),  # Missing module name.
    (0x320 + 16, 0),  # Missing IAT.
    (0x320, 0x11FC),  # No complete terminated lookup table.
    (0x350, 0x80010007),  # Reserved ordinal bits.
    (0x350, 0x2000),  # Unbacked name.
    (0x360, 0x11A2),  # Unbound lookup/IAT disagreement.
    (0x364, 1),  # Different termination in IAT.
    (0x98 + 104, 0),  # Directory size without an RVA.
])
def test_corrupt_import_metadata_is_not_an_empty_or_partial_success(offset, value):
    raw = bytearray(image_imports())
    struct.pack_into("<I", raw, offset, value)
    if offset == 0x320:
        struct.pack_into("<I", raw, 0x3FC, 0x11A0)
    with pytest.raises(ValueError):
        pe(bytes(raw)).imports()


@pytest.mark.parametrize("payload", [b"\xff\0", b"\0", b"A" * 128])
def test_module_names_must_be_nonempty_terminated_ascii(payload):
    raw = bytearray(image_imports())
    raw[0x380:0x380 + len(payload)] = payload
    with pytest.raises(ValueError):
        pe(bytes(raw)).imports()


def test_overlapping_import_address_tables_are_refused():
    raw = bytearray(image_imports())
    struct.pack_into("<II", raw, 0x98 + 104, 0x1120, 60)
    raw[0x334:0x348] = raw[0x320:0x334]
    raw[0x348:0x35C] = bytes(20)
    # Move the shared lookup out of the enlarged descriptor array.
    struct.pack_into("<I", raw, 0x320, 0x1170)
    struct.pack_into("<I", raw, 0x334, 0x1170)
    struct.pack_into("<II", raw, 0x370, 0x11A0, 0)
    with pytest.raises(ValueError, match="overlapping.*import"):
        pe(bytes(raw)).imports()


def test_absent_directory_is_empty_but_truncated_optional_header_is_not():
    assert pe(pe_fixture()).imports() == ()
    raw = bytearray(pe_fixture())
    struct.pack_into("<I", raw, 0x98 + 92, 17)
    with pytest.raises(ValueError):
        pe(bytes(raw)).imports()


DECLARATION = "// RECOVERY_IMPORT: v1 _g DEMO.dll name:Paint\n"


def binding(text=DECLARATION):
    return parse_imports(text, "code/system.h")[0]


@pytest.mark.parametrize("text", [DECLARATION.replace("v1", "v2"),
                                 DECLARATION.replace("name:Paint", "Paint"),
                                 DECLARATION.replace("name:Paint", "name:"),
                                 DECLARATION.replace("name:Paint", "ordinal:65536"),
                                 DECLARATION.replace("Paint", "Pa\0int"),
                                 DECLARATION.replace("Paint", "Páint")])
def test_invalid_source_imports_refuse_instead_of_becoming_unmapped(text):
    with pytest.raises(ValueError, match="import"):
        binding(text)


def with_second_import(raw, module):
    raw = bytearray(raw) + bytearray(512)
    struct.pack_into("<IIII", raw, 0x180, 1024, 0x1000, 1024, 512)
    struct.pack_into("<II", raw, 0x98 + 104, 0x1120, 60)
    struct.pack_into("<I", raw, 0x320, 0x1170)
    struct.pack_into("<II", raw, 0x370, 0x11A0, 0)
    struct.pack_into("<IIIII", raw, 0x334, 0x1200, 0, 0, 0x1220, 0x1210)
    raw[0x348:0x35C] = bytes(20)
    struct.pack_into("<II", raw, 0x400, 0x11A0, 0)
    struct.pack_into("<II", raw, 0x410, 0x11A0, 0)
    raw[0x420:0x420 + len(module) + 1] = module.encode("ascii") + b"\0"
    return bytes(raw)


def test_partial_import_slot_overlap_is_not_mistaken_for_two_independent_slots():
    raw = bytearray(with_second_import(image_imports(bound=True), "OTHER.dll"))
    # A bound second IAT starts two bytes into the first slot. Both can be
    # read from file bytes and have terminated lookup tables, but the loader
    # would overwrite overlapping pointer storage.
    struct.pack_into("<I", raw, 0x334 + 4, 123)
    struct.pack_into("<I", raw, 0x334 + 16, 0x1162)
    with pytest.raises(ValueError, match="overlapping.*import"):
        pe(bytes(raw)).imports()
