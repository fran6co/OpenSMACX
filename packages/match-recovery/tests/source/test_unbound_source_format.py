"""Source-core format contract for bodyless original mappings."""

from pathlib import Path

import pytest

from match_recovery.source import read_text


HOST = Path("src/unbound_functions.h")
@pytest.mark.parametrize("marker", [
    "// ORIGINAL: 0x00401000 UNBOUND",
    "// ORIGINAL: 0x00401000 ?f@@YAHXZ UNBOUND",
    "// ORIGINAL: 0x00401000 ?f@@YAHXZ 0x00401000-0x00401000 UNBOUND",
    "// ORIGINAL: 0x00401000 ?f@@YAHXZ 0x00401010-0x00401018 UNBOUND",
    "// ORIGINAL: 0x00401000 ?f@@YAHXZ 0x00401010-0x00401018;0x00401008-0x00401009 UNBOUND",
])
def test_unbound_requires_nonempty_valid_identity_extent(marker):
    with pytest.raises(ValueError, match="UNBOUND"):
        read_text(marker + "\n", HOST)


@pytest.mark.parametrize("tail", [
    "UNBOUN", "UNBOUND FILE", "UNBOUND EXCLUDED S1", "UNBOUND UNBOUND",
    "FILE UNBOUND", "EXCLUDED S1 UNBOUND", "UNBOUND FUTURE_MODE",
])
def test_unbound_typos_duplicates_and_mixed_modes_fail_closed(tail):
    marker = f"// ORIGINAL: 0x00401000 ?f@@YAHXZ 0x00401000-0x00401008 {tail}\n"
    with pytest.raises(ValueError, match="UNBOUND"):
        read_text(marker, HOST)


@pytest.mark.parametrize("fact", ["symbol ?f@@YAHXZ", "body src/f.cpp", "compile_context src/f.cpp"])
def test_unbound_rejects_current_emission_candidate_facts(fact):
    text = ("// ORIGINAL: 0x00401000 ?f@@YAHXZ 0x00401000-0x00401008 UNBOUND\n"
            f"// {fact}\n")
    with pytest.raises(ValueError, match="UNBOUND"):
        read_text(text, HOST)


def test_unbound_rejects_role_and_fragment_relations():
    role = ("// RECOVERY_ROLE: SCAFFOLD temporary adapter\n"
            "// ORIGINAL: 0x00401000 ?f@@YAHXZ 0x00401000-0x00401008 UNBOUND\n")
    with pytest.raises(ValueError, match="UNBOUND"):
        read_text(role, HOST)
    fragment = ("// ORIGINAL: 0x00401000 ?f@@YAHXZ 0x00401000-0x00401008 UNBOUND\n"
                '// RECOVERY_FRAGMENT: v1 {"parent_address":"0x00401000",'
                '"parent_symbol":"?f@@YAHXZ","reason":"test","evidence":["test"]}\n')
    with pytest.raises(ValueError, match="FILE"):
        read_text(fragment, HOST)
