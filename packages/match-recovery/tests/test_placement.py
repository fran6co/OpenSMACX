from types import SimpleNamespace

from match_recovery.msvc_link_map import Public
from match_recovery.placement import _groups, _observe


def test_spacing_ignores_uniform_displacement_and_keeps_missing_neighbors():
    mapping = SimpleNamespace(publics=[
        Public("a", 1, 0, 100, True, "lib:x.cpp.obj"),
        Public("b", 1, 4, 104, True, "lib:x.cpp.obj"),
    ], statics=[])
    rows = _observe(mapping, [("functions", "src/x.cpp", s, a, False)
                              for s, a in [("b", 24), ("a", 20), ("missing", 22)]])
    group, = _groups(rows[:2])
    assert group["state"] == "shifted_together" and group["uniform_shift"] == 80
    assert group["same_spacing"] == 1 and group["all_owner_names_match"]
    incomplete, = _groups(rows)
    assert incomplete["state"] == "unresolved" and incomplete["same_spacing"] == 0
    rows[0]["linked"] += 1
    assert next(_groups(rows[:2]))["state"] == "internal_differences"


def test_private_names_are_scoped_and_ambiguous_addresses_are_never_selected():
    mapping = SimpleNamespace(publics=[Public("v", 2, 0, 123, False, "y.obj")],
                              statics=[Public("v", 2, 4, 127, False, "x.obj"),
                                       Public("v", 2, 8, 131, False, "y.obj")])
    targets = [("objects", "x.cpp", "v", 127, True),
               ("objects", "z.cpp", "v", 123, True),
               ("objects", "x.cpp", "v", 123, False)]
    rows = _observe(mapping, targets)
    assert [r["status"] for r in rows] == ["placed", "missing", "placed"]
    assert not rows[2]["owner_name_matches"]
    mapping.statics.append(Public("v", 2, 12, 135, False, "x.obj"))
    assert _observe(mapping, targets)[0]["status"] == "ambiguous"
