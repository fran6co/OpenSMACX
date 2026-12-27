"""Upstream-source components resolve compiled literals only through checked original spans."""

from dataclasses import replace
import hashlib
import struct

import pytest

from match_recovery.components import (SourceFile, VendorBinding, VendorLiteral, VendorManifest)
from match_recovery.model import Component, Delivery, Origin, Ownership, Span
from test_literal_data import NAME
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
