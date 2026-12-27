"""Physical shared-entry tests; section correspondence is not function bounds."""


import pytest

from match_recovery.pe_coff import Coff
from test_linked_code_region import physical
from test_linked_initializers import update_artifact


def shared(root, *, entry=8, other=24, map_damage=None, private=False):
    context = physical(root, anchor=entry, external=(("_other", other, 32, 2),), cross_section=private)
    mapping = (context.directory / "app.map").read_text()
    mapping = mapping.replace(" 0001:00000100 _helper 00401100 f helper.obj\n",
        f" 0001:{0x100 + entry:08x} _helper {0x401100 + entry:08x} f helper.obj\n")
    row = f" 0001:{0x100 + other:08x} _other {0x401100 + other:08x} f helper.obj\n"
    if map_damage == "missing":
        row = ""
    elif map_damage == "owner":
        row = row.replace("helper.obj", "entry.obj")
    elif map_damage == "type":
        row = row.replace(" f helper.obj", " helper.obj")
    elif map_damage == "conflict":
        row = f" 0001:{0x104 + other:08x} _other {0x401104 + other:08x} f helper.obj\n"
    elif map_damage == "duplicate":
        row += row
    elif map_damage == "absolute":
        row = " 0000:00000000 _other 00000000 f helper.obj\n"
    mapping = mapping.replace(" entry point at", row + " entry point at")
    update_artifact(context, "app.map", mapping.encode())
    context.graph_roots = [{"owner": "helper.obj", "symbol": "_helper"}]
    return context


def test_strict_function_api_still_rejects_shared_ordinary_sections(tmp_path):
    context = shared(tmp_path / "strict")
    obj = Coff((context.directory / "helper.obj").read_bytes())
    for name in ("_helper", "_other"):
        with pytest.raises(ValueError, match="code COMDAT"):
            obj.function(name)
