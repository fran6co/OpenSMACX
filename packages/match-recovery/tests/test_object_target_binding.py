"""Direct emitted-name aliases retain the original object identity."""

from dataclasses import replace

import pytest

from match_recovery.model import Origin, Span
from match_recovery.object_source import ObjectBinding, object_targets, parse_objects
from match_recovery.pe_coff import Coff
from test_object_data import data_fixture


PIN = "a" * 64


def test_v4_parses_unbounded_and_bounded_roots_without_changing_interpretation():
    text = ("// RECOVERY_OBJECT: v4 0x00401000 _old target _new\n"
            "// RECOVERY_OBJECT: v4 0x00402000 0x00402004 _old_bounded 0x00403000 target _new_bounded\n")
    unbounded, bounded = parse_objects(text, "src/data.cpp", PIN, address_space="pe:va")
    assert (unbounded.symbol, unbounded.target_symbol, unbounded.span) == ("_old", "_new", None)
    assert (bounded.symbol, bounded.emitted_symbol) == ("_old_bounded", "_new_bounded")
    assert bounded.span == Span(0x402000, 0x402004)
    assert bounded.interpretation["symbol"] == "_old_bounded"
    assert "target_symbol" not in bounded.interpretation
    assert bounded.interpretation_id == replace(bounded, target_symbol="_another").interpretation_id


def test_member_and_direct_target_forms_are_mutually_exclusive():
    origin = Origin(PIN, "pe:va", 0x401000)
    with pytest.raises(ValueError, match="cannot be combined"):
        ObjectBinding(origin, "_old", "src/data.cpp", 1,
                      parent_symbol="_parent", member_path=("field",), target_symbol="_new")
    with pytest.raises(ValueError, match="invalid object annotation"):
        parse_objects("// RECOVERY_OBJECT: v4 0x00401000 _old member _parent field target _new\n",
                      "src/data.cpp", PIN, address_space="pe:va")


@pytest.mark.parametrize("damage", ["function_type", "code_section", "undefined", "shared_common", "duplicate"])
def test_alias_target_requires_one_external_ordinary_data_definition(damage):
    obj = Coff(data_fixture(definition=b"_actual"))
    current = obj.symbols[0]
    objects = {"src/global.cpp": obj}
    if damage == "function_type":
        obj.symbols[0] = replace(current, type=0x20)
    elif damage == "code_section":
        obj.sections = (replace(obj.sections[0], flags=obj.sections[0].flags | 0x20), *obj.sections[1:])
    elif damage == "undefined":
        obj.symbols[0] = replace(current, section=0, value=0)
    elif damage == "shared_common":
        obj.symbols[0] = replace(current, section=0, value=4)
        objects["src/other.c"] = obj
    elif damage == "duplicate":
        obj.symbols[2] = replace(current)
    origin = Origin(PIN, "pe:va", 0x401000)
    binding = ObjectBinding(origin, "_legacy", "src/global.cpp", 1,
                            target_symbol="_actual")
    targets, rows = object_targets((binding,), objects)
    assert targets == {} and rows[0]["definition"] == "unknown"


def test_alias_target_accepts_a_common_allocation_of_one_unit():
    obj = Coff(data_fixture(definition=b"_actual"))
    obj.symbols[0] = replace(obj.symbols[0], section=0, value=4)
    binding = ObjectBinding(Origin(PIN, "pe:va", 0x401000), "_legacy", "src/global.c", 1,
                            target_symbol="_actual")
    targets, rows = object_targets((binding,), {binding.unit: obj})
    assert targets["_actual"] == 0x401000 and rows[0]["definition"] == "pass"
