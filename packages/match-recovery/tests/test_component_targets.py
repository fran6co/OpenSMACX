"""Freshly verified toolchain components may publish scoped relocation targets."""

import base64
import hashlib
import json

import pytest

from match_recovery.application_binary import select_bindings
from match_recovery.component_source import render_component
from match_recovery.component_targets import component_targets
from match_recovery.records import canonical
from test_toolchain_components import data_component, dependency  # noqa: F401  shared pytest fixtures


def entity(address, symbol, component=None, seed=False):
    candidate = {"symbol": symbol, "seed": seed, "component": component, "spans": [], "path": "src/a.cpp"}
    return {"entity_id": f"entity-{address}", "origin": {"address": address, "image_sha256": "0" * 64,
                                                         "address_space": "pe:va", "entity_id": f"entity-{address}"},
            "conflicts": False, "candidates": [candidate]}


def test_reserved_names_resolve_only_through_fresh_component_targets():
    view = {"groups": [{"entities": [entity(0x401000, "_product"), entity(0x646178, "_fread", component="vc6-runtime")]}]}
    # Without fresh verification the annotation resolves nothing.
    _, _, externals = select_bindings(view, frozenset())
    assert externals == {"_product": 0x401000}
    # With it, the reserved dependency name resolves at its verified origin.
    _, _, externals = select_bindings(view, frozenset(), component_targets={"_fread": 0x646178})
    assert externals == {"_product": 0x401000, "_fread": 0x646178}


def test_product_conflict_refuses_component_resolution():
    view = {"groups": [{"entities": [
        entity(0x401000, "_fread"),
        entity(0x646178, "_fread", component="vc6-runtime")]}]}
    _, _, externals = select_bindings(view, frozenset(), component_targets={"_fread": 0x646178})
    assert "_fread" not in externals


def test_disagreeing_product_binding_stays_unresolved():
    view = {"groups": [{"entities": [entity(0x646178, "_fread")]}]}
    _, _, externals = select_bindings(view, frozenset(), component_targets={"_fread": 0x645598})
    assert "_fread" not in externals


def alias_view():
    first = entity(0x646178, "_first", component="runtime")
    second = dict(first["candidates"][0], symbol="_alias")
    first["candidates"].append(second)
    return {"groups": [{"entities": [first]}]}


def test_dependency_alias_does_not_borrow_unverified_sibling_or_wrong_origin():
    view = alias_view()
    _, _, unresolved = select_bindings(view, frozenset())
    assert unresolved == {}
    _, _, partial = select_bindings(view, frozenset(), component_targets={"_first": 0x646178})
    assert partial == {"_first": 0x646178}
    _, _, wrong = select_bindings(view, frozenset(), component_targets={"_first": 0x646180})
    assert wrong == {}


@pytest.mark.parametrize("damage", [
    "product", "component", "path", "spans", "context", "fragment", "unbound", "conflicts", "name",
])
def test_alias_shape_never_hides_a_competing_or_unsupported_interpretation(damage):
    view = alias_view()
    owner = view["groups"][0]["entities"][0]
    candidate = owner["candidates"][1]
    if damage == "product":
        candidate["component"] = None
    elif damage == "component":
        candidate["component"] = "different-runtime"
    elif damage == "path":
        candidate["path"] = "src/other.recovery.h"
    elif damage == "spans":
        candidate["spans"] = [{"start": 0x646178, "end": 0x646179}]
    elif damage == "context":
        candidate["context_path"] = "src/provider.cpp"
    elif damage == "fragment":
        candidate["function_fragment"] = {"unsupported": True}
    elif damage == "unbound":
        candidate["unbound"] = True
    elif damage == "conflicts":
        owner["conflicts"] = True
    elif damage == "name":
        candidate["symbol"] = "_first"
    declared = {item["symbol"]: 0x646178 for item in owner["candidates"]}
    _, _, targets = select_bindings(view, frozenset(), component_targets=declared)
    assert targets == {}


def _project(tmp_path, manifest, archive_path, image):
    (tmp_path / "recovery").mkdir()
    header = render_component(manifest)
    (tmp_path / "src").mkdir()
    (tmp_path / "src/vendor").mkdir()
    (tmp_path / "src/vendor/test.recovery.h").write_text(header)
    config = {"image_pin": "src/IMAGE_PIN", "address_space": "pe:va",
              "seed_roots": ["src/unrecovered"], "symbol_format": "msvc"}
    (tmp_path / "recovery/project.json").write_text(json.dumps({
        "schema_version": 1,
        "source": {"image_pin": "src/IMAGE_PIN", "address_space": "pe:va",
                   "roots": ["src"], "seed_roots": ["src/unrecovered"]},
        "components": {"toolchain_archives": {"runtime": str(archive_path)}}}))
    snapshot = {"image_sha256": hashlib.sha256(image).hexdigest(), "source_configuration": config,
                "records": [],
                "files": {"src/vendor/test.recovery.h":
                          {"content_base64": base64.b64encode(header.encode()).decode()}}}
    return snapshot


def test_component_targets_publish_only_freshly_passing_origins(tmp_path, dependency):
    manifest, image, raw = dependency
    archive = tmp_path / "runtime.lib"
    archive.write_bytes(raw)
    snapshot = _project(tmp_path, manifest, archive, image)
    targets, reports = component_targets(tmp_path, snapshot, image)
    assert targets == {"_f": 0x401000}
    assert len(reports) == 1 and reports[0]["result"] == "pass"


def test_component_targets_publish_external_data_only_after_full_section_pass(tmp_path):
    manifest, image, raw = data_component(double_storage=2)
    archive = tmp_path / "runtime.lib"
    archive.write_bytes(raw)
    snapshot = _project(tmp_path, manifest, archive, image)
    targets, reports = component_targets(tmp_path, snapshot, image)
    assert targets == {"_f": 0x401000, "_DoubleFormat": 0x402000}
    assert reports[0]["data_sections"][0]["result"] == "pass"


def test_static_data_section_anchors_never_become_component_targets(tmp_path):
    manifest, image, raw = data_component()
    archive = tmp_path / "runtime.lib"
    archive.write_bytes(raw)
    snapshot = _project(tmp_path, manifest, archive, image)
    targets, _ = component_targets(tmp_path, snapshot, image)
    assert "_DoubleFormat" not in targets
    assert "_FloatFormat" not in targets


def test_damaged_data_section_does_not_publish_external_anchor(tmp_path):
    damaged = b"X" + bytes(range(1, 48))
    manifest, image, raw = data_component(section_bytes=damaged, double_storage=2)
    archive = tmp_path / "runtime.lib"
    archive.write_bytes(raw)
    snapshot = _project(tmp_path, manifest, archive, image)
    targets, reports = component_targets(tmp_path, snapshot, image)
    assert "_DoubleFormat" not in targets
    assert reports[0]["data_sections"][0]["result"] != "pass"


def test_external_data_target_yields_to_conflicting_product_origin(tmp_path):
    manifest, image, raw = data_component(double_storage=2)
    archive = tmp_path / "runtime.lib"
    archive.write_bytes(raw)
    snapshot = _project(tmp_path, manifest, archive, image)
    snapshot["records"] = [{"candidate_kind": "source", "path": "src/product.cpp",
                            "entity_id": "product-double-format",
                            "emitted_symbol_hint": "_DoubleFormat",
                            "catalogued_symbol": "_DoubleFormat",
                            "origin": {"address": 0x402004}}]
    targets, _ = component_targets(tmp_path, snapshot, image)
    assert targets == {"_f": 0x401000}


def test_external_data_name_participates_in_cross_component_namespace_validation(dependency):
    from dataclasses import replace
    from match_recovery.component_source import parse_component_entries

    data_manifest, _, _ = data_component(double_storage=2)
    function_manifest, _, _ = dependency
    binding = replace(function_manifest.bindings[0], symbol="_DoubleFormat")
    function_manifest = replace(function_manifest,
                                component=replace(function_manifest.component,
                                                  component_id="other-runtime"),
                                bindings=(binding,))
    with pytest.raises(ValueError, match="target symbol is declared by multiple components"):
        parse_component_entries({"src/data.recovery.h": render_component(data_manifest),
                                 "src/function.recovery.h": render_component(function_manifest)})


def test_failed_verification_publishes_nothing(tmp_path, dependency):
    from dataclasses import replace
    manifest, image, raw = dependency
    manifest = replace(manifest, archive_sha256="0" * 64)
    archive = tmp_path / "runtime.lib"
    archive.write_bytes(raw)
    snapshot = _project(tmp_path, manifest, archive, image)
    targets, reports = component_targets(tmp_path, snapshot, image)
    assert targets == {}
    assert reports and reports[0]["result"] != "pass"


def test_missing_configuration_publishes_nothing(tmp_path, dependency):
    manifest, image, raw = dependency
    snapshot = _project(tmp_path, manifest, tmp_path / "unused.lib", image)
    (tmp_path / "recovery/project.json").write_text(json.dumps({"schema_version": 1}))
    targets, reports = component_targets(tmp_path, snapshot, image)
    assert targets == {} and reports == []


def test_invalid_configuration_refuses(tmp_path, dependency):
    manifest, image, raw = dependency
    snapshot = _project(tmp_path, manifest, tmp_path / "unused.lib", image)
    (tmp_path / "recovery/project.json").write_text(
        json.dumps({"schema_version": 1, "components": {"toolchain_archives": {"x": ""}}}))
    with pytest.raises(ValueError, match="archive paths"):
        component_targets(tmp_path, snapshot, image)


def test_failed_extent_rows_never_publish(tmp_path, monkeypatch, dependency):
    from match_recovery import component_targets as module
    manifest, image, raw = dependency
    archive = tmp_path / "runtime.lib"
    archive.write_bytes(raw)
    snapshot = _project(tmp_path, manifest, archive, image)
    from match_recovery.model import Result
    def stub(unused_manifest, unused_image, unused_raw, *, import_bindings=(), dependency_targets=None):
        return {"result": Result.FAIL, "archive": {"result": Result.PASS},
                "functions": [
                    {"symbol": "_ok", "result": Result.PASS, "boundary": Result.PASS,
                     "bytes": Result.PASS, "references": Result.PASS, "address": "0x00401000"},
                    {"symbol": "_deep", "result": Result.UNKNOWN, "boundary": Result.PASS,
                     "bytes": Result.UNKNOWN, "differing_offsets": [],
                     "references": Result.UNKNOWN, "address": "0x00401006"},
                    {"symbol": "_wrong", "result": Result.FAIL, "boundary": Result.PASS,
                     "bytes": Result.FAIL, "references": Result.FAIL, "address": "0x00401010"},
                    {"symbol": "_aggregate_failure", "result": Result.FAIL,
                     "boundary": Result.PASS, "bytes": Result.PASS,
                     "references": Result.PASS, "address": "0x00401020"}]}
    monkeypatch.setattr(module, "verify_toolchain", stub)
    targets, reports = component_targets(tmp_path, snapshot, image)
    assert targets == {"_ok": 0x401000, "_deep": 0x401006}
    assert reports[0]["functions"][2]["symbol"] not in targets


def test_pinned_function_aliases_need_direct_verified_uncontested_target(tmp_path):
    import struct
    from match_recovery.component_targets import _function_aliases

    def member(name, mode=3):
        data = (struct.pack("<HHIIIHH", 0, 1, 0, 60, 4, 0, 0)
                + b".text".ljust(40, b"\0")
                + struct.pack("<8sIhHBB", b"@comp.id", 1, -1, 0, 3, 0)
                + struct.pack("<8sIhHBB", b"target", 0, 0, 0, 2, 0)
                + struct.pack("<8sIhHBB", b"alias", 0, 0, 0, 105, 1)
                + struct.pack("<II10xI", 1, mode, 4))
        return f"{name+'/':16}{0:12}{0:6}{0:6}{0:8}{len(data):<10}`\n".encode() + data

    def pin(body):
        raw = b"!<arch>\n" + body
        (tmp_path / "test.lib").write_bytes(raw)
        return {"path": "test.lib", "sha256": hashlib.sha256(raw).hexdigest()}

    config = pin(member("a"))
    known = {"target": 123}
    assert _function_aliases(tmp_path, config, known, set()) == {"alias": 123}
    assert not _function_aliases(tmp_path, config, {}, set())
    assert not _function_aliases(tmp_path, config, known, {"alias"})
    fallback = pin(member("a", 2))
    with pytest.raises(ValueError, match="pin mismatch"):
        _function_aliases(tmp_path, config, known, set())
    with pytest.raises(ValueError, match="invalid or duplicate"):
        _function_aliases(tmp_path, fallback, known, set())
    with pytest.raises(ValueError, match="invalid or duplicate"):
        _function_aliases(tmp_path, pin(member("a") + member("b")), known, set())
