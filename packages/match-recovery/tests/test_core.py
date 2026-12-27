from dataclasses import replace

import pytest

from match_recovery.model import Component, Delivery, Origin, Ownership, Span, canonical, digest


PIN = "a" * 64
def test_identity_separates_images_and_overlays():
    origin = Origin(PIN, "overlay:0", 0x1000)
    assert len({origin.entity_id, replace(origin, address_space="overlay:1").entity_id,
                replace(origin, image_sha256="c" * 64).entity_id}) == 3
    assert origin.entity_id == Origin(PIN, "overlay:0", 0x1000).entity_id


@pytest.mark.parametrize("address", [-1, True, 1.5, "123"])
def test_reject_invalid_addresses(address):
    with pytest.raises(ValueError):
        Origin(PIN, "va", address)


@pytest.mark.parametrize("bounds", [(1, 1), (2, 1), (-1, 1), (True, 2)])
def test_reject_invalid_extents(bounds):
    with pytest.raises(ValueError):
        Span(*bounds)


def test_canonical_encoding_is_deterministic_and_rejects_nan():
    assert digest({"b": 1, "a": 2}) == digest({"a": 2, "b": 1})
    with pytest.raises(ValueError):
        canonical({"confidence": float("nan")})
    assert canonical(frozenset({"b", "a"})) == canonical(["a", "b"])
    with pytest.raises(ValueError):
        canonical({1: "ambiguous", "1": "key"})


@pytest.mark.parametrize(("owner", "delivery", "workflow"), [
    (Ownership.APPLICATION, Delivery.RECOVERED_SOURCE, "recover"),
    (Ownership.THIRD_PARTY, Delivery.UPSTREAM_SOURCE, "verify_dependency"),
    (Ownership.RUNTIME, Delivery.TOOLCHAIN, "verify_dependency"),
    (Ownership.SYSTEM, Delivery.SYSTEM_IMPORT, "verify_dependency"),
    (Ownership.GENERATED, Delivery.GENERATED, "recover_owner"),
    (Ownership.UNKNOWN, Delivery.UNRESOLVED, "identify"),
    (Ownership.THIRD_PARTY, Delivery.UNRESOLVED, "resolve_dependency"),
])
def test_classification_selects_workflow_not_exemption(owner, delivery, workflow):
    assert Component("component", owner, delivery, ("observation",)).workflow == workflow


def test_classification_requires_evidence():
    with pytest.raises(ValueError):
        Component("library", Ownership.THIRD_PARTY, Delivery.UPSTREAM_SOURCE, ())
