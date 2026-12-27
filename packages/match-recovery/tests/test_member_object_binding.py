"""Synthetic COFF/CodeView controls for member-backed object identities."""

from dataclasses import replace
import struct

import pytest

from match_recovery.codeview_data import member_data_layout
from match_recovery.model import Origin, Span
from match_recovery.object_source import ObjectBinding, object_targets, parse_objects, read_objects
from match_recovery.pe_coff import Coff
from test_codeview import record


PIN = "a" * 64
UNIT = "code/owner.cc"
PARENT = "_parent"


def udt_types(*, duplicate_field=False, omit_field=False, nested=False, member_type=0x74,
              inherited=False, truncated_base=False):
    if nested:
        inner_fields = record(0x1203, struct.pack("<HHIH", 0x1405, 0, 0x74, 0) + b"\x05value")
        inner = record(0x1005, struct.pack("<HHIIIH", 1, 0, 0x1000, 0, 0, 4) + b"\x05Inner")
        outer_fields = record(0x1203, struct.pack("<HHIH", 0x1405, 0, 0x1001, 4) + b"\x05inner")
        outer = record(0x1005, struct.pack("<HHIIIH", 1, 0, 0x1002, 0, 0, 16) + b"\x05Outer")
        return inner_fields + inner + outer_fields + outer, 0x1003, ("inner", "value")
    if inherited:
        base_fields = record(0x1203, struct.pack("<HHIH", 0x1405, 0, 0x74, 0) + b"\x0abase_child")
        base = record(0x1005, struct.pack("<HHIIIH", 1, 0, 0x1000, 0, 0, 4) + b"\x04Base")
        members = struct.pack("<HHI", 0x1400, 0, 0x1001)
        if not truncated_base:
            members += struct.pack("<H", 0)
            if not omit_field:
                members += struct.pack("<HHIH", 0x1405, 0, member_type, 4) + b"\x05child"
                if duplicate_field:
                    members += struct.pack("<HHIH", 0x1405, 0, member_type, 8) + b"\x05child"
        fields = record(0x1203, members)
        count = 1 + (not omit_field) + duplicate_field
        parent = record(0x1005, struct.pack("<HHIIIH", count, 0, 0x1002, 0, 0, 16) + b"\x06Parent")
        return base_fields + base + fields + parent, 0x1003, ("child",)
    members = b""
    count = 0
    if not omit_field:
        members += struct.pack("<HHIH", 0x1405, 0, member_type, 4) + b"\x05child"
        count += 1
        if duplicate_field:
            members += struct.pack("<HHIH", 0x1405, 0, member_type, 8) + b"\x05child"
            count += 1
    parent = record(0x1005, struct.pack("<HHIIIH", count, 0, 0x1000 if count else 0, 0, 0, 16) + b"\x06Parent")
    return (record(0x1203, members) if count else b"") + parent, 0x1001 if count else 0x1000, ("child",)


def owner_object(value=None, *, damage=None, duplicate_symbol=False, nested=False,
                 field_size=4, member_type=0x74, data_relocations=(),
                 inherited=False, truncated_base=False):
    value = bytes(16) if value is None else value
    types, type_index, path = udt_types(duplicate_field=damage == "duplicate_field",
                                       omit_field=damage == "missing_field", nested=nested,
                                       inherited=inherited, truncated_base=truncated_base,
                                       member_type=member_type)
    if damage == "wrong_size":
        types = record(0x1203, struct.pack("<HHIH", 0x1405, 0, 0x71, 4) + b"\x05child") + \
                record(0x1005, struct.pack("<HHIIIH", 1, 0, 0x1000, 0, 0, 16) + b"\x06Parent")
        type_index = 0x1001
    elif damage in ("forward_only", "ambiguous_udt"):
        forward = record(0x1005, struct.pack("<HHIIIH", 0, 0x80, 0, 0, 0, 0) + b"\x06Parent")
        field_list = record(0x1203, struct.pack("<HHIH", 0x1405, 0, 0x74, 4) + b"\x05child")
        complete = record(0x1005, struct.pack("<HHIIIH", 1, 0, 0x1001, 0, 0, 16) + b"\x06Parent")
        if damage == "forward_only":
            types, type_index = forward, 0x1000
        else:
            types, type_index = forward + field_list + complete + field_list + complete, 0x1000
    elif damage == "lf_index":
        types = record(0x1203, struct.pack("<H", 0x1404) + bytes(8)) + \
                record(0x1005, struct.pack("<HHIIIH", 1, 0, 0x1000, 0, 0, 16) + b"\x06Parent")
        type_index = 0x1001
    elif damage == "out_of_parent":
        types = record(0x1203, struct.pack("<HHIH", 0x1405, 0, 0x74, 15) + b"\x05child") + \
                record(0x1005, struct.pack("<HHIIIH", 1, 0, 0x1000, 0, 0, 16) + b"\x06Parent")
        type_index = 0x1001
    elif damage == "cyclic":
        types = record(0x1203, struct.pack("<HHIH", 0x1405, 0, 0x1001, 0) + b"\x05child") + \
                record(0x1005, struct.pack("<HHIIIH", 1, 0, 0x1000, 0, 0, 16) + b"\x06Parent")
        type_index = 0x1001
    obj = Coff(__import__("test_object_data").data_fixture(value, type_index=type_index, types=types,
                                                             relocations=data_relocations))
    obj.symbols[0] = replace(obj.symbols[0], name=PARENT)
    if damage == "missing_cv":
        obj.sections = tuple(section for section in obj.sections if section.name != ".debug$T")
    elif damage == "duplicate_parent":
        obj.symbols[2] = replace(obj.symbols[0], index=2)
    elif damage == "missing_parent":
        obj.symbols.pop(0)
    elif duplicate_symbol:
        obj.symbols[2] = replace(obj.symbols[0], index=2, name=PARENT)
    return obj, path


def _field_list(entries):
    raw = b""
    for kind, *values in entries:
        if kind == "member":
            name, type_index, offset = values
            encoded = name.encode("ascii")
            raw += (struct.pack("<HHIH", 0x1405, 0, type_index, offset)
                    + bytes([len(encoded)]) + encoded)
        elif kind == "base":
            type_index, offset = values
            raw += struct.pack("<HHIH", 0x1400, 0, type_index, offset)
        elif kind == "virtual_base":
            type_index, = values
            raw += struct.pack("<HHIIHH", 0x1401, 0, type_index, 0x74, 0, 0)
        else:
            raise AssertionError(kind)
    return record(0x1203, raw)


def _udt(field_index, member_count, size, name):
    encoded = name.encode("ascii")
    return record(0x1005, struct.pack("<HHIIIH", member_count, 0, field_index,
                                      0, 0, size) + bytes([len(encoded)]) + encoded)


def inherited_chain_object(*, parent_entries=None, parent_size=32,
                           base_offset=8, middle_offset=6):
    """Parent -> Middle -> Base, with one four-byte Base::value member."""
    base_fields = _field_list([("member", "value", 0x74, 0)])
    base = _udt(0x1000, 1, 4, "Base")
    middle_fields = _field_list([("base", 0x1001, middle_offset)])
    middle = _udt(0x1002, 1, 16, "Middle")
    entries = [("base", 0x1003, base_offset)] if parent_entries is None else parent_entries
    parent_fields = _field_list(entries)
    parent = _udt(0x1004, len(entries), parent_size, "Parent")
    types = base_fields + base + middle_fields + middle + parent_fields + parent
    obj = Coff(__import__("test_object_data").data_fixture(
        bytes(max(parent_size, 4)), type_index=0x1005, types=types))
    obj.symbols[0] = replace(obj.symbols[0], name=PARENT)
    return obj


def two_base_owner_object(*, direct_member=False, incomplete=False, virtual=False, unrelated=False,
                          repeated=False, parent_size=32):
    """Parent with independently encoded bases for ambiguity/refusal controls."""
    member_fields = _field_list([("member", "value", 0x74, 0)])
    member_type = _udt(0x1000, 1, 4, "Base")
    second_fields = _field_list([("base", 0x1001, 0)])
    if unrelated:
        second_fields = _field_list([("member", "other", 0x74, 0)])
    second_type = _udt(0x1002, 1, 4, "Second")
    if incomplete:
        second_fields = record(0x1203, b"")
        second_type = record(0x1005, struct.pack("<HHIIIH", 0, 0x80, 0, 0, 0, 0)
                             + b"\x06Second")
    entries = [("base", 0x1001, 0)]
    if virtual:
        entries.append(("virtual_base", 0x1003 if unrelated else 0x1001))
    elif repeated:
        entries.append(("base", 0x1001, 8))
    else:
        entries.append(("base", 0x1003, 8))
    if direct_member:
        entries.append(("member", "value", 0x74, 20))
    parent_fields = _field_list(entries)
    parent = _udt(0x1004, len(entries), parent_size, "Parent")
    types = member_fields + member_type + second_fields + second_type + parent_fields + parent
    obj = Coff(__import__("test_object_data").data_fixture(
        bytes(max(parent_size, 4)), type_index=0x1005, types=types))
    obj.symbols[0] = replace(obj.symbols[0], name=PARENT)
    return obj


def indexed_owner_object(value=None, *, array_size=88, element_type=0x1002,
                         subscript_type=0x75,
                         entry_forward=False, pointer_leaf=False):
    """Parent->entries[2]->words[10] CodeView fixture with explicit extents."""
    word_array = record(0x1003, struct.pack("<IIH", 0x74, subscript_type, 40) + b"\x06words_")
    entry_fields = record(0x1203, struct.pack("<HHIH", 0x1405, 0, 0x1000, 4) + b"\x06words_")
    entry = record(0x1005, struct.pack("<HHIIIH", 1, 0, 0x1001, 0, 0, 44) + b"\x05Entry")
    if entry_forward:
        entry = record(0x1005, struct.pack("<HHIIIH", 0, 0x80, 0, 0, 0, 0) + b"\x05Entry")
    entries = record(0x1003, struct.pack("<IIH", element_type, subscript_type, array_size) + b"\x07entries")
    parent_fields = record(0x1203, struct.pack("<HHIH", 0x1405, 0, 0x1003, 8) + b"\x07entries")
    parent = record(0x1005, struct.pack("<HHIIIH", 1, 0, 0x1004, 0, 0, 100) + b"\x06Parent")
    types = word_array + entry_fields + entry + entries + parent_fields + parent
    if pointer_leaf:
        # Add a regular pointer and a far32 pointer as direct parent fields.
        ptr = record(0x1002, struct.pack("<II", 0x1002, 0xA))
        far_ptr = record(0x1002, struct.pack("<II", 0x1002, 0x4A))
        fields = record(0x1203,
                        struct.pack("<HHIH", 0x1405, 0, 0x1000, 0) + b"\x07pointer" +
                        struct.pack("<HHIH", 0x1405, 0, 0x1001, 4) + b"\x0bfar_pointer")
        parent = record(0x1005, struct.pack("<HHIIIH", 2, 0, 0x1002, 0, 0, 12) + b"\x06Parent")
        types = ptr + far_ptr + fields + parent
        parent_index = 0x1003
        value = bytes(12)
    else:
        parent_index = 0x1005
        value = bytes(100) if value is None else value
    obj = Coff(__import__("test_object_data").data_fixture(value, type_index=parent_index, types=types))
    obj.symbols[0] = replace(obj.symbols[0], name=PARENT)
    return obj


def registry_array_object(value=None, *, array_size=48, element_type=0x1000,
                          subscript_type=0x75):
    """InterfaceRegistry-shaped root array of twelve near32 pointers."""
    pointer = record(0x1002, struct.pack("<II", 0x74, 0xA))
    array = record(0x1003, struct.pack("<IIH", element_type, subscript_type,
                                      array_size) + b"\x11InterfaceRegistry")
    types = pointer + array
    value = bytes(array_size) if value is None else value
    obj = Coff(__import__("test_object_data").data_fixture(
        value, type_index=0x1001, types=types, definition=b"_reg"))
    obj.symbols[0] = replace(obj.symbols[0], name="?InterfaceRegistry@@3PAPAVSubInterface@@A")
    return obj


def zero_member_owner(*, member_offset=0, missing_cv=False):
    """A bounded parent with named DWORD members for offset-zero controls."""
    fields = _field_list([("member", "first", 0x74, member_offset),
                          ("member", "second", 0x74, 8)])
    parent_type = _udt(0x1000, 2, 16, "Parent")
    from test_object_data import data_fixture
    obj = Coff(data_fixture(bytes(16), type_index=0x1001, types=fields + parent_type))
    obj.symbols[0] = replace(obj.symbols[0], name=PARENT)
    if missing_cv:
        obj.sections = tuple(section for section in obj.sections if section.name != ".debug$T")
    return obj


def bound_object(start, *, size=4, path=("child",), symbol="old_child", parent=PARENT, pin=PIN):
    origin = Origin(pin, "pe:va", start)
    return ObjectBinding(origin, symbol, UNIT, 1, Span(start, start + size), origin,
                         parent, tuple(path))


def test_direct_parent_and_member_bindings_resolve_one_atomic_target():
    obj, _ = owner_object(inherited=True)
    parent = ObjectBinding(Origin(PIN, "pe:va", 0x401000), PARENT, UNIT, 1)
    child = bound_object(0x401004)
    targets, reports = object_targets((parent, child), {UNIT: obj})
    assert targets[PARENT] == 0x401000
    assert [row["definition"] for row in reports] == ["pass", "pass"]
    assert member_data_layout(obj, PARENT, ("child",))["member_offset"] == 4


def test_same_start_member_with_nonzero_codeview_offset_refuses_direct_parent():
    obj = zero_member_owner(member_offset=4)
    start = 0x401000
    origin = Origin(PIN, "pe:va", start)
    parent = ObjectBinding(origin, PARENT, UNIT, 1, Span(start, start + 16), origin)
    child = ObjectBinding(origin, "old_first", UNIT, 2,
                          parent_symbol=PARENT, member_path=("first",))
    targets, reports = object_targets((parent, child), {UNIT: obj})
    assert PARENT not in targets
    assert [row["definition"] for row in reports] == ["unknown", "unknown"]


def test_offset_zero_target_refuses_when_codeview_is_missing():
    obj = zero_member_owner(missing_cv=True)
    start = 0x401000
    origin = Origin(PIN, "pe:va", start)
    parent = ObjectBinding(origin, PARENT, UNIT, 1, Span(start, start + 16), origin)
    child = ObjectBinding(origin, "old_first", UNIT, 2,
                          parent_symbol=PARENT, member_path=("first",))
    targets, reports = object_targets((parent, child), {UNIT: obj})
    assert PARENT not in targets
    assert [row["definition"] for row in reports] == ["unknown", "unknown"]


def test_offset_zero_group_refuses_conflicting_member_implied_parent_bases():
    obj = zero_member_owner()
    start = 0x401000
    origin = Origin(PIN, "pe:va", start)
    parent = ObjectBinding(origin, PARENT, UNIT, 1, Span(start, start + 16), origin)
    first = ObjectBinding(origin, "old_first", UNIT, 2,
                          parent_symbol=PARENT, member_path=("first",))
    second_origin = Origin(PIN, "pe:va", start + 9)
    second = ObjectBinding(second_origin, "old_second", UNIT, 3,
                           parent_symbol=PARENT, member_path=("second",))
    targets, reports = object_targets((parent, first, second), {UNIT: obj})
    assert PARENT not in targets
    assert [row["definition"] for row in reports] == ["unknown", "unknown", "unknown"]


def test_source_reader_accepts_only_one_offset_zero_child_for_bounded_parent(tmp_path):
    (tmp_path / "recovery").mkdir()
    (tmp_path / "src").mkdir()
    (tmp_path / "recovery" / "project.json").write_text(
        '{"schema_version":1,"source":{"image_pin":"recovery/pinned.exe",'
        '"address_space":"pe:va","roots":["src"]}}'
    )
    (tmp_path / "src" / "owner.cc").write_text(
        "// RECOVERY_OBJECT: v2 0x401000 0x401010 _parent 0x401000\n"
        "// RECOVERY_OBJECT: v3 0x401000 old_first member _parent first\n"
    )
    rows = read_objects(tmp_path, PIN)
    assert len(rows) == 2 and rows[0].span == Span(0x401000, 0x401010)
    assert rows[1].origin == rows[0].origin and rows[1].parent_symbol == "_parent"

    (tmp_path / "src" / "owner.cc").write_text(
        "// RECOVERY_OBJECT: v2 0x401000 0x401010 _parent 0x401000\n"
        "// RECOVERY_OBJECT: v3 0x401000 old_first member _other first\n"
    )
    with pytest.raises(ValueError):
        read_objects(tmp_path, PIN)


def _extent_rows(*lines):
    from match_recovery.object_source import validate_object_extent_ownership
    rows = parse_objects("\n".join(lines), "src/owner.cc", PIN, address_space="pe:va")
    validate_object_extent_ownership(rows)
    return rows


PARENT_V2 = "// RECOVERY_OBJECT: v2 0x401000 0x401010 _parent 0x402000"


def test_bounded_members_may_nest_inside_their_bounded_direct_parent():
    rows = _extent_rows(
        PARENT_V2,
        "// RECOVERY_OBJECT: v3 0x401004 0x401008 old_a 0x402004 member _parent a",
        "// RECOVERY_OBJECT: v3 0x401008 0x401010 old_b 0x402008 member _parent b",
        "// RECOVERY_OBJECT: v3 0x401000 old_c member _parent c",
        "// RECOVERY_OBJECT: v3 0x40100C old_d member _parent d",
        "// RECOVERY_OBJECT: v2 0x401010 0x401014 _next 0x402010",
    )
    assert [row.span for row in rows if row.parent_symbol] == [
        Span(0x401004, 0x401008), Span(0x401008, 0x401010), None, None]


@pytest.mark.parametrize("lines,reason", [
    # The member escapes its parent's extent.
    (("// RECOVERY_OBJECT: v3 0x40100C 0x401014 old_a 0x402004 member _parent a",), "overlap"),
    # Bounded siblings inside one parent still may not overlap.
    (("// RECOVERY_OBJECT: v3 0x401004 0x40100C old_a 0x402004 member _parent a",
      "// RECOVERY_OBJECT: v3 0x401008 0x401010 old_b 0x402008 member _parent b"), "overlap"),
    # Another parent's member is not nested here.
    (("// RECOVERY_OBJECT: v3 0x401004 0x401008 old_a 0x402004 member _other a",), "overlap"),
    # A member never restates its whole parent extent.
    (("// RECOVERY_OBJECT: v3 0x401000 0x401010 old_a 0x402004 member _parent a",), "same original start"),
    # An offset-zero member stays unbounded; a bounded one is not nested.
    (("// RECOVERY_OBJECT: v3 0x401000 0x401004 old_a 0x402004 member _parent a",), "same original start"),
])
def test_nested_member_extent_damage_refuses(lines, reason):
    with pytest.raises(ValueError, match=reason):
        _extent_rows(PARENT_V2, *lines)


def test_bounded_member_follows_renamed_parent_by_emitted_symbol():
    parent = "// RECOVERY_OBJECT: v4 0x401000 0x401010 _parent 0x402000 target _real"
    child = "// RECOVERY_OBJECT: v3 0x401004 0x401008 old_a 0x402004 member _real a"
    for pair in ((parent, child), (child, parent)):
        assert len(_extent_rows(*pair)) == 2
    with pytest.raises(ValueError, match="overlap"):
        _extent_rows(parent, child.replace("0x401008", "0x401014"))


def test_member_of_unbounded_or_stale_parent_is_not_nested():
    with pytest.raises(ValueError, match="overlap"):
        _extent_rows("// RECOVERY_OBJECT: v1 0x401000 _parent",
                     "// RECOVERY_OBJECT: v2 0x400FF0 0x401010 _outer 0x402000",
                     "// RECOVERY_OBJECT: v3 0x401004 0x401008 old_a 0x402004 member _parent a")
    with pytest.raises(ValueError):
        _extent_rows("// RECOVERY_OBJECT: v4 0x401000 0x401010 _parent 0x402000 target _real",
                     "// RECOVERY_OBJECT: v3 0x401004 0x401008 old_a 0x402004 member _parent a")


def test_nested_member_in_another_unit_is_not_nested():
    from match_recovery.object_source import validate_object_extent_ownership
    parent, = parse_objects(PARENT_V2, "src/owner.cc", PIN, address_space="pe:va")
    member, = parse_objects("// RECOVERY_OBJECT: v3 0x401004 0x401008 old_a 0x402004 member _parent a",
                            "src/other.cc", PIN, address_space="pe:va")
    with pytest.raises(ValueError, match="overlap"):
        validate_object_extent_ownership((parent, member))


def test_rebound_direct_parent_and_member_bindings_still_require_one_verified_base():
    obj, _ = owner_object(inherited=True)
    parent = ObjectBinding(Origin(PIN, "pe:va", 0x401000), "old_parent", UNIT, 1,
                           target_symbol=PARENT)
    child = bound_object(0x401004)
    targets, reports = object_targets((parent, child), {UNIT: obj})
    assert targets[PARENT] == 0x401000
    assert [row["target_symbol"] for row in reports] == [PARENT, PARENT]
    wrong_parent = replace(parent, origin=Origin(PIN, "pe:va", 0x402000))
    targets, reports = object_targets((wrong_parent, child), {UNIT: obj})
    assert PARENT not in targets
    assert [row["definition"] for row in reports] == ["unknown", "unknown"]


def test_parent_address_mismatch_and_unavailable_layout_refuse_the_whole_group():
    obj, _ = owner_object()
    parent = ObjectBinding(Origin(PIN, "pe:va", 0x402000), PARENT, UNIT, 1)
    child = bound_object(0x401004)
    targets, reports = object_targets((parent, child), {UNIT: obj})
    assert PARENT not in targets and [row["definition"] for row in reports] == ["unknown", "unknown"]

    unavailable, _ = owner_object(damage="missing_cv")
    parent = ObjectBinding(Origin(PIN, "pe:va", 0x401000), PARENT, UNIT, 1)
    targets, reports = object_targets((parent, child), {UNIT: unavailable})
    assert PARENT not in targets and [row["definition"] for row in reports] == ["unknown", "unknown"]


def test_ambiguous_or_truncated_inherited_layout_stays_unknown_for_both_identities():
    parent = ObjectBinding(Origin(PIN, "pe:va", 0x401000), PARENT, UNIT, 1)
    child = bound_object(0x401004)
    for obj, _ in (owner_object(damage="duplicate_field", inherited=True),
                   owner_object(damage="truncated_base", inherited=True, truncated_base=True)):
        targets, reports = object_targets((parent, child), {UNIT: obj})
        assert PARENT not in targets
        assert [row["definition"] for row in reports] == ["unknown", "unknown"]


def test_direct_and_inherited_member_lookup_preserves_extent_checks():
    obj, _ = owner_object(inherited=True)
    assert member_data_layout(obj, PARENT, ("child",))["member_offset"] == 4
    assert member_data_layout(obj, PARENT, ("base_child",))["member_offset"] == 0
    out_of_bounds, _ = owner_object(damage="out_of_parent")
    with pytest.raises(ValueError, match="outside its owning UDT"):
        member_data_layout(out_of_bounds, PARENT, ("child",))


def test_inherited_member_uses_accumulated_nonzero_multilevel_base_offsets():
    obj = inherited_chain_object(base_offset=8, middle_offset=6)
    layout = member_data_layout(obj, PARENT, ("value",))
    assert (layout["member_offset"], layout["offset"], layout["size"]) == (14, 14, 4)


def test_direct_member_hides_same_named_inherited_and_virtual_members():
    obj = two_base_owner_object(direct_member=True, virtual=True)
    layout = member_data_layout(obj, PARENT, ("value",))
    assert (layout["member_offset"], layout["size"]) == (20, 4)


def test_unrelated_virtual_base_does_not_hide_nonvirtual_member():
    obj = two_base_owner_object(virtual=True, unrelated=True)
    layout = member_data_layout(obj, PARENT, ("value",))
    assert (layout["member_offset"], layout["size"]) == (0, 4)
    with pytest.raises(ValueError, match="virtual base offset"):
        member_data_layout(obj, PARENT, ("other",))


@pytest.mark.parametrize("obj,reason", [
    (two_base_owner_object(), "ambiguous"),
    (two_base_owner_object(repeated=True), "ambiguous"),
    (two_base_owner_object(incomplete=True), "complete same-stream UDT"),
    (two_base_owner_object(virtual=True), "virtual base offset"),
    (inherited_chain_object(base_offset=20), "base lies outside"),
])
def test_inherited_lookup_refuses_ambiguous_incomplete_virtual_and_out_of_extent_bases(obj, reason):
    with pytest.raises(ValueError, match=reason):
        member_data_layout(obj, PARENT, ("value",))


def test_inherited_lookup_refuses_cyclic_base_graphs():
    parent_fields = _field_list([("base", 0x1003, 0)])
    parent = _udt(0x1000, 1, 16, "Parent")
    base_fields = _field_list([("base", 0x1001, 0)])
    base = _udt(0x1002, 1, 16, "Base")
    types = parent_fields + parent + base_fields + base
    obj = Coff(__import__("test_object_data").data_fixture(
        bytes(16), type_index=0x1001, types=types))
    obj.symbols[0] = replace(obj.symbols[0], name=PARENT)
    with pytest.raises(ValueError, match="cyclic"):
        member_data_layout(obj, PARENT, ("missing",))


def test_parent_binding_requires_same_unit_and_original_address_domain():
    child = bound_object(0x401004)
    other_unit = ObjectBinding(Origin(PIN, "pe:va", 0x401000), PARENT, "other/owner.cc", 1)
    with pytest.raises(ValueError, match="translation unit"):
        object_targets((child, other_unit), {})
    foreign = ObjectBinding(Origin("b" * 64, "pe:va", 0x401000), PARENT, UNIT, 1)
    with pytest.raises(ValueError, match="address domains"):
        object_targets((child, foreign), {})


def test_disagreeing_original_parent_bases_refuse_instead_of_last_binding_wins():
    fields = record(0x1203, struct.pack("<HHIH", 0x1405, 0, 0x74, 4) + b"\x05first" +
                    struct.pack("<HHIH", 0x1405, 0, 0x74, 8) + b"\x06second")
    parent = record(0x1005, struct.pack("<HHIIIH", 2, 0, 0x1000, 0, 0, 16) + b"\x06Parent")
    from test_object_data import data_fixture
    obj = Coff(data_fixture(bytes(16), type_index=0x1001, types=fields + parent))
    obj.symbols[0] = replace(obj.symbols[0], name=PARENT)
    rows = (bound_object(0x401004, symbol="old_first"),
            bound_object(0x401009, symbol="old_second", path=("second",)))
    targets, reports = object_targets(rows, {UNIT: obj})
    assert PARENT not in targets and [r["definition"] for r in reports] == ["unknown", "unknown"]


def test_codeview_member_type_extent_is_not_inferred_from_source_or_neighbor():
    obj, path = owner_object(damage="wrong_size")
    assert member_data_layout(obj, PARENT, path)["size"] == 2


@pytest.mark.parametrize("damage", ["missing_field", "duplicate_field", "missing_cv", "duplicate_parent",
                                    "missing_parent", "forward_only", "ambiguous_udt", "lf_index",
                                    "cyclic", "out_of_parent"])
def test_missing_ambiguous_or_unsupported_codeview_evidence_stays_unknown(damage):
    obj, path = owner_object(damage=damage)
    with pytest.raises(ValueError):
        member_data_layout(obj, PARENT, path)


def test_nested_path_and_bad_path_are_resolved_or_refused_strictly():
    obj, path = owner_object(nested=True)
    layout = member_data_layout(obj, PARENT, path)
    assert layout["member_offset"] == 4 and layout["size"] == 4
    with pytest.raises(ValueError):
        member_data_layout(obj, PARENT, ("inner", "missing"))
    with pytest.raises(ValueError):
        member_data_layout(obj, PARENT, ("inner", "value", "extra"))


def test_root_array_registry_slot_resolves_from_codeview_and_keeps_parent_identity():
    parent = "?InterfaceRegistry@@3PAPAVSubInterface@@A"
    historical = "?BattleWinInitReceiver@@3PAVBattleWin@@A"
    child = ObjectBinding(Origin(PIN, "pe:va", 0x7AE818), historical, UNIT, 1,
                         parent_symbol=parent, member_path=("[10]",))
    owner = ObjectBinding(Origin(PIN, "pe:va", 0x7AE7F0), parent, UNIT, 2,
                          Span(0x7AE7F0, 0x7AE820),
                          Origin(PIN, "pe:va", 0x7AE7F0))
    obj = registry_array_object()
    layout = member_data_layout(obj, parent, ("[10]",))
    assert (layout["member_offset"], layout["offset"], layout["size"]) == (40, 40, 4)
    targets, reports = object_targets((owner, child), {UNIT: obj})
    assert targets[parent] == 0x7AE7F0
    assert {row["symbol"]: row["definition"] for row in reports} == {
        parent: "pass", historical: "pass"}


@pytest.mark.parametrize("array_size,path", [(48, ("[12]",)), (46, ("[11]",))])
def test_root_array_index_uses_declared_extent_and_refuses_out_of_bounds(array_size, path):
    if path == ("[11]",):
        # A partial twelve-element pointer array is malformed, not a smaller
        # inferred array of eleven elements.
        with pytest.raises(ValueError, match="array storage extent"):
            member_data_layout(registry_array_object(array_size=array_size),
                               "?InterfaceRegistry@@3PAPAVSubInterface@@A", path)
    else:
        with pytest.raises(ValueError, match="outside CodeView array extent"):
            member_data_layout(registry_array_object(array_size=array_size),
                               "?InterfaceRegistry@@3PAPAVSubInterface@@A", path)


@pytest.mark.parametrize("path", [("[010]",), ("child", "[0]"), ("[-1]",)])
def test_root_array_path_requires_canonical_index_only_at_first_segment(path):
    with pytest.raises(ValueError, match="canonical fixed indices"):
        ObjectBinding(Origin(PIN, "pe:va", 0x401000), "old", UNIT, 1,
                      parent_symbol=PARENT, member_path=path)


def test_root_array_pointer_element_is_selected_but_never_dereferenced():
    parent = "?InterfaceRegistry@@3PAPAVSubInterface@@A"
    obj = registry_array_object()
    layout = member_data_layout(obj, parent, ("[10]",))
    assert layout["size"] == 4
    assert layout["type_index"] == 0x1000
    with pytest.raises(ValueError):
        member_data_layout(obj, parent, ("[10]", "field"))


@pytest.mark.parametrize("path", [
    ("entries[2]",),                 # beyond the fresh array count
    ("entries[1]", "words_[10]"),   # byte extent yields ten elements
])
def test_fixed_array_indices_outside_declared_element_count_are_refused(path):
    with pytest.raises(ValueError, match="outside CodeView array extent"):
        member_data_layout(indexed_owner_object(), PARENT, path)


def test_indexed_array_refuses_invalid_extent_pointer_far_pointer_and_forward_element():
    with pytest.raises(ValueError, match="array storage extent"):
        member_data_layout(indexed_owner_object(array_size=87), PARENT, ("entries[0]",))
    for name in ("pointer_", "far_pointer_"):
        with pytest.raises(ValueError):
            member_data_layout(indexed_owner_object(pointer_leaf=True), PARENT, (name + "[0]",))
    with pytest.raises(ValueError):
        member_data_layout(indexed_owner_object(entry_forward=True), PARENT, ("entries[0]",))


@pytest.mark.parametrize("subscript_type", [0x40, 0x403])
def test_indexed_array_rejects_nonintegral_or_pointer_subscript_metadata(subscript_type):
    with pytest.raises(ValueError, match="subscript type is not integral"):
        member_data_layout(indexed_owner_object(subscript_type=subscript_type), PARENT,
                           ("entries[0]",))


@pytest.mark.parametrize("path", [
    ("entries[-1]",), ("entries[+1]",), ("entries[01]",),
    ("entries[]",), ("entries[ 1]",), ("entries[1]suffix",),
])
def test_member_binding_rejects_malformed_negative_or_noncanonical_fixed_indices(path):
    origin = Origin(PIN, "pe:va", 0x401000)
    with pytest.raises(ValueError, match="canonical fixed indices"):
        ObjectBinding(origin, "old", UNIT, 1, parent_symbol=PARENT, member_path=path)


def test_member_rehome_to_scalar_parent_does_not_publish_native_target():
    from test_object_data import data_fixture

    scalar_parent = Coff(data_fixture(bytes(4), type_index=0x74, definition=b"_state"))
    parent = ObjectBinding(Origin(PIN, "pe:va", 0x401000), "_state", UNIT, 1)
    child = replace(bound_object(0x401004), parent_symbol="_state")
    targets, reports = object_targets((parent, child), {UNIT: scalar_parent})
    assert "_state" not in targets
    assert [row["definition"] for row in reports] == ["unknown", "unknown"]
