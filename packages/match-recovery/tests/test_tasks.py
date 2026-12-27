from dataclasses import asdict


from match_recovery.model import Origin, canonical, digest


def test_origin_entity_id_cache_does_not_change_identity_serialization():
    origin = Origin("a" * 64, "pe:va", 0x401000)
    encoded_before = canonical(origin)
    fields_before = asdict(origin)
    digest_before = digest(origin)
    expected = "entity-" + digest_before
    assert origin.entity_id == expected
    assert origin.entity_id == expected
    assert canonical(origin) == encoded_before
    assert asdict(origin) == fields_before
    assert digest(origin) == digest_before
