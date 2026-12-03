"""Upstream-source components resolve compiled literals only through checked original spans."""

from dataclasses import replace
import hashlib
import json
import struct

import pytest

from match_recovery.component_binary import verify_component
from match_recovery.component_source import parse_component, render_component
from match_recovery.components import (SourceFile, VendorBinding, VendorLiteral, VendorManifest)
from match_recovery.model import Component, Delivery, Origin, Ownership, Span, canonical
from test_literal_data import NAME, literal_object
from test_pooled_string_constants import image_with_literal


def case(*, target=0x402000, start=0x402000, contents=b"rb\0", literal_units=("f.c",), twice=False):
    image = image_with_literal(b"\xa1" + struct.pack("<I", target) + b"\x90" * 11, b"rb", twice=twice)
    pin = hashlib.sha256(image).hexdigest()
    origin = Origin(pin, "pe:va", 0x401000)
    literals = tuple(VendorLiteral(unit, NAME, Origin(pin, "pe:va", start),
                                   Span(start, start + len(contents)), "operand read at the use site")
                     for unit in literal_units)
    manifest = VendorManifest(
        Component("fixture", Ownership.THIRD_PARTY, Delivery.UPSTREAM_SOURCE, ("synthetic",), "1"),
        "vendor", "https://invalid.test/fixture", "a" * 64, "f.c",
        (SourceFile("f.c", "f.c"), SourceFile("g.c", "g.c")), "c", ("f.c", "g.c"), ("/Gy",),
        (VendorBinding(origin, (Span(0x401000, 0x401010),), "_f", "f.c", "synthetic"),), literals)
    return manifest, image


def verify(tmp_path, manifest, image, contents=b"rb\0"):
    return verify_component(tmp_path, manifest, image, lambda *_: literal_object(contents))


def test_checked_literal_resolves_the_compiled_relocation(tmp_path):
    manifest, image = case()
    report = verify(tmp_path, manifest, image)
    row, = report["literals"]
    assert row["definition"] == row["content"] == "pass"
    function, = report["functions"]
    assert function["result"] == function["references"] == "pass"


def test_without_a_literal_binding_the_reference_stays_unknown(tmp_path):
    manifest, image = case()
    report = verify(tmp_path, replace(manifest, literals=()), image)
    assert "literals" not in report
    assert report["functions"][0]["result"] == "unknown"


def test_wrong_original_operand_fails(tmp_path):
    manifest, image = case(target=0x402003, twice=True)
    assert verify(tmp_path, manifest, image)["functions"][0]["result"] == "fail"


def test_literal_content_mismatch_never_resolves(tmp_path):
    manifest, image = case()
    report = verify(tmp_path, manifest, image, contents=b"rx\0")
    assert report["literals"][0]["content"] == "fail"
    assert report["functions"][0]["result"] == "unknown"


def test_literal_extent_that_misses_the_compiled_size_never_resolves(tmp_path):
    manifest, image = case(contents=b"rb\0X")
    report = verify(tmp_path, manifest, image)
    assert report["literals"][0]["content"] == "fail"
    assert report["functions"][0]["result"] == "unknown"


def test_one_folded_constant_may_be_named_by_several_units(tmp_path):
    manifest, image = case(literal_units=("f.c", "g.c"))
    report = verify(tmp_path, manifest, image)
    assert [row["content"] for row in report["literals"]] == ["pass", "pass"]
    assert report["functions"][0]["result"] == "pass"


def test_manifest_roundtrips_and_omits_an_empty_literal_list():
    manifest, _ = case()
    assert VendorManifest.from_dict(json.loads(canonical(manifest.to_dict()))) == manifest
    assert parse_component(render_component(manifest)) == manifest
    bare = replace(manifest, literals=())
    assert "literals" not in bare.to_dict()
    assert VendorManifest.from_dict(json.loads(canonical(bare.to_dict()))) == bare
    with pytest.raises(ValueError, match="empty vendor literal list"):
        VendorManifest.from_dict({**json.loads(canonical(bare.to_dict())), "literals": []})


@pytest.mark.parametrize("damage", ["unit", "duplicate", "function_name", "image", "span"])
def test_manifest_refuses_ambiguous_or_foreign_literals(damage):
    manifest, _ = case()
    literal, = manifest.literals
    with pytest.raises(ValueError):
        if damage == "unit":
            replace(manifest, literals=(replace(literal, unit="h.c"),))
        elif damage == "duplicate":
            replace(manifest, literals=(literal, replace(literal, evidence="again")))
        elif damage == "function_name":
            replace(manifest, literals=(replace(literal, symbol="_f"),))
        elif damage == "image":
            other = replace(literal.origin, image_sha256="b" * 64)
            replace(manifest, literals=(replace(literal, origin=other),))
        else:
            replace(literal, span=Span(0x402001, 0x402003))
