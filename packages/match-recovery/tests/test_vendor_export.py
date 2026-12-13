from dataclasses import replace
import pytest
from match_recovery.component_targets import _vendor_exports
from test_vendor_literals import case, literal_object


@pytest.mark.parametrize("damage", ["none", "duplicate", "archive", "reference"])
def test_vendor_target_requires_unique_external_and_fresh_proof(tmp_path, monkeypatch, damage):
    manifest, image = case()
    if damage != "duplicate":
        manifest = replace(manifest, units=("f.c",))
    if damage == "reference":
        manifest = replace(manifest, literals=())
    monkeypatch.setattr("match_recovery.components.source_integrity",
                        lambda *_: {"result": "fail" if damage == "archive" else "pass"})

    class Compiler:
        initial = None

        def __init__(self, root):
            assert damage != "archive"

        def snapshot(self):
            return self.initial

        def __call__(self, *_):
            return literal_object(b"rb\0")

    monkeypatch.setattr("match_recovery.compiler.Compiler", Compiler)
    exports, report = _vendor_exports(tmp_path, manifest, None, image, (), {})
    assert exports == ({"_f": 0x401000} if damage == "none" else {})
