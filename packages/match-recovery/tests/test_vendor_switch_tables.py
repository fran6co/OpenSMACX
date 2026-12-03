"""Upstream-source components compare compiler switch tables after a code-only binding."""

from dataclasses import replace
import hashlib
import json

import pytest

from match_recovery.component_binary import verify_component
from match_recovery.component_source import parse_component, render_component
from match_recovery.components import SourceFile, VendorBinding, VendorManifest, VendorSwitchTable
from match_recovery.model import Component, Delivery, Origin, Ownership, Span, canonical
from test_associated_binary import BASE, BODY, _coff_fixture, _pe_fixture, _table_start


def case(**coff):
    image = _pe_fixture()
    pin = hashlib.sha256(image).hexdigest()
    table = BASE + _table_start()
    tables = (
        VendorSwitchTable("switch_targets", Origin(pin, "pe:va", BASE), Origin(pin, "pe:va", BASE + 13),
                          Span(table, table + 4), "jump table read by the dispatch"),
        VendorSwitchTable("switch_selector", Origin(pin, "pe:va", BASE), Origin(pin, "pe:va", BASE + 7),
                          Span(table + 4, table + 5), "selector table read before the dispatch"),
    )
    manifest = VendorManifest(
        Component("fixture", Ownership.THIRD_PARTY, Delivery.UPSTREAM_SOURCE, ("synthetic",), "1"),
        "vendor", "https://invalid.test/fixture", "a" * 64, "f.c", (SourceFile("f.c", "f.c"),), "c",
        ("f.c",), ("/Gy",),
        (VendorBinding(Origin(pin, "pe:va", BASE), (Span(BASE, BASE + len(BODY)),), "_f", "f.c",
                       "code-only body"),),
        switch_tables=tables)
    return manifest, image, _coff_fixture(**coff)


def verify(tmp_path, manifest, image, coff):
    return verify_component(tmp_path, manifest, image, lambda *_: coff)


def test_declared_tables_compare_with_the_code_only_binding(tmp_path):
    report = verify(tmp_path, *case())
    function, = report["functions"]
    assert function["result"] == function["boundary"] == function["references"] == "pass"
    assert function["source_body_span"] == {"start": BASE, "end": BASE + len(BODY)}


def test_without_tables_the_compiled_comdat_misses_the_extent(tmp_path):
    manifest, image, coff = case()
    report = verify(tmp_path, replace(manifest, switch_tables=()), image, coff)
    assert report["functions"][0]["boundary"] == "fail"


@pytest.mark.parametrize("damage", [{"cell_addend": 4}, {"selector_byte": 1}])
def test_table_damage_never_passes(tmp_path, damage):
    assert verify(tmp_path, *case(**damage))["functions"][0]["result"] != "pass"


def test_manifest_roundtrips_and_omits_an_empty_table_list():
    manifest, _, _ = case()
    assert VendorManifest.from_dict(json.loads(canonical(manifest.to_dict()))) == manifest
    assert parse_component(render_component(manifest)) == manifest
    bare = replace(manifest, switch_tables=())
    assert "switch_tables" not in bare.to_dict()
    with pytest.raises(ValueError, match="empty vendor switch-table list"):
        VendorManifest.from_dict({**json.loads(canonical(bare.to_dict())), "switch_tables": []})


def test_tables_must_follow_a_bound_owner_body():
    manifest, _, _ = case()
    first, second = manifest.switch_tables
    pin = first.owner.image_sha256
    with pytest.raises(ValueError, match="not a bound function entry"):
        replace(manifest, switch_tables=(replace(first, owner=Origin(pin, "pe:va", BASE + 1)),))
    with pytest.raises(ValueError, match="outside its owner"):
        replace(manifest, switch_tables=(replace(first, dispatch=Origin(pin, "pe:va", BASE + len(BODY))),))
    with pytest.raises(ValueError, match="must follow"):
        replace(manifest, switch_tables=(replace(first, span=Span(BASE + 4, BASE + 8)),))
    with pytest.raises(ValueError, match="duplicate vendor switch-table dispatch"):
        replace(manifest, switch_tables=(first, replace(second, dispatch=first.dispatch)))
    with pytest.raises(ValueError, match="overlaps"):
        replace(manifest, switch_tables=(first, replace(second, span=Span(first.span.start, first.span.end + 1))))
