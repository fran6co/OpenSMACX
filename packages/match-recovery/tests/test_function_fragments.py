"""Source-owned non-callable fragments and fail-closed measurement controls."""

import sys
import struct
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[3]

from match_recovery.source import read_text
from match_recovery.source.model import FunctionFragmentRelation  # noqa: E402
from match_recovery.model import Origin, Span  # noqa: E402
from match_recovery.components import ToolchainBinding, ToolchainManifest  # noqa: E402
from match_recovery.model import Component, Delivery, Ownership  # noqa: E402
from match_recovery.pe_coff import Coff, PeImage  # noqa: E402
sys.path.insert(0, str(ROOT / "packages/match-recovery/tests"))
from test_binary import coff_fixture, pe_fixture  # noqa: E402
from test_claim_integrity import git, commit, configuration  # noqa: E402
from test_match_check import database as configure_database  # noqa: E402


PARENT = 0x00401000
CHILD = 0x00401001
SYMBOL = "_parent"
UNIT = Path("src/fixture.cpp")


def source(*, relation=True, parent_context="", child_context=""):
    text = "// ORIGINAL: 0x00401000 parent 0x00401000-0x00401001 FILE\n"
    if parent_context:
        text += f"// compile_context {parent_context}\n"
    text += "// symbol    _parent\n"
    text += "// ORIGINAL: 0x00401001 tail 0x00401001-0x00401002 FILE BYTE_EXACT\n"
    if relation:
        text += ('// RECOVERY_FRAGMENT: v1 {"parent_address":"0x00401000",'
                 '"parent_symbol":"_parent","reason":"terminal tail is owned by parent",'
                 '"evidence":["pinned:adjacent-tail"]}\n')
    if child_context:
        text += f"// compile_context {child_context}\n"
    return text


def test_reader_retains_distinct_child_identity_claim_and_typed_parent_relation():
    rows = read_text(source(), UNIT)
    assert len(rows) == 2
    parent, child = rows
    assert (child.address, child.image_spans, child.byte_exact) == (
        CHILD, ((CHILD, CHILD + 1),), True)
    assert child.function_fragment == FunctionFragmentRelation(
        PARENT, SYMBOL, "terminal tail is owned by parent", ("pinned:adjacent-tail",))
    assert parent.function_fragment is None


@pytest.mark.parametrize("bad", [
    '{"parent_address":"0x00402000","parent_symbol":"_parent",'
    '"reason":"x","evidence":[],"extra":1}',
    '{"parent_address":"0x00401000","parent_symbol":"_other",'
    '"reason":"x","evidence":["e"]}',
    '{"parent_address":"0x00401000","parent_symbol":"_parent",'
    '"reason":"x","evidence":[]}',
    '{"parent_address":"0x00401000","parent_address":"0x00401000",'
    '"parent_symbol":"_parent","reason":"x","evidence":["e"]}',
    '{"parent_address":"0x00401000","parent_symbol":"_parent",'
    '"reason":"x","evidence":[NaN]}',
])
def test_reader_rejects_malformed_or_unproven_relations(bad):
    text = source(relation=False) + "// RECOVERY_FRAGMENT: v1 " + bad + "\n"
    # The final case has a mismatched parent symbol; the first is extra data;
    # the middle has an empty evidence list.
    with pytest.raises(ValueError):
        read_text(text, UNIT)


def test_reader_rejects_duplicate_parent_address_candidates():
    text = (
        "// ORIGINAL: 0x00401000 parent 0x00401000-0x00401001 FILE\n"
        "// symbol _parent\nvoid parent() {}\n"
        "// ORIGINAL: 0x00401000 duplicate 0x00401000-0x00401001 FILE\n"
        "// symbol _other\nvoid other() {}\n"
        "// ORIGINAL: 0x00401001 tail 0x00401001-0x00401002 FILE BYTE_EXACT\n"
        '// RECOVERY_FRAGMENT: v1 {"parent_address":"0x00401000",'
        '"parent_symbol":"_parent","reason":"tail",'
        '"evidence":["fixture"]}\n')
    with pytest.raises(ValueError, match="one earlier non-fragment FILE mapping"):
        read_text(text, UNIT)


def test_reader_rejects_fragment_identity_not_at_its_slice_start():
    text = (
        "// ORIGINAL: 0x00401000 parent 0x00401000-0x00401001 FILE\n"
        "// symbol _parent\nvoid parent() {}\n"
        "// ORIGINAL: 0x00401001 tail 0x00401002-0x00401003 FILE BYTE_EXACT\n"
        '// RECOVERY_FRAGMENT: v1 {"parent_address":"0x00401000",'
        '"parent_symbol":"_parent","reason":"tail",'
        '"evidence":["fixture"]}\n')
    with pytest.raises(ValueError, match="adjacent extent"):
        read_text(text, UNIT)


def test_relation_requires_immediate_following_child_marker():
    text = source(relation=False)
    text += "// intervening\n"
    text += ('// RECOVERY_FRAGMENT: v1 {"parent_address":"0x00401000",'
             '"parent_symbol":"_parent","reason":"tail", "evidence":["e"]}\n')
    with pytest.raises(ValueError, match="immediately follow"):
        read_text(text, UNIT)


def test_reader_rejects_fragment_parent_chains():
    text = (
        "// ORIGINAL: 0x00401000 parent 0x00401000-0x00401001 FILE\n"
        "// symbol _parent\n"
        "// ORIGINAL: 0x00401001 child 0x00401001-0x00401002 FILE\n"
        '// RECOVERY_FRAGMENT: v1 {"parent_address":"0x00401000",'
        '"parent_symbol":"_parent","reason":"tail", "evidence":["e"]}\n'
        "// ORIGINAL: 0x00401002 grandchild 0x00401002-0x00401003 FILE\n"
        '// RECOVERY_FRAGMENT: v1 {"parent_address":"0x00401001",'
        '"parent_symbol":"child","reason":"nested tail", "evidence":["e"]}\n'
    )
    with pytest.raises(ValueError, match="non-fragment FILE mapping"):
        read_text(text, UNIT)


def associated_parent_coff():
    """Two valid COMDATs, with the mapped function in an associative child."""
    section_names = (b".text$R", b".text$C")
    raw_sections = (b"\xcc" * 16, b"\x90\xc3" + b"\xcc" * 14)
    section_table = 20
    raw_offsets = (section_table + 2 * 40, section_table + 2 * 40 + 16)
    symbol_offset = section_table + 2 * 40 + sum(map(len, raw_sections))
    headers = []
    for index, (name, code, offset) in enumerate(zip(section_names, raw_sections,
                                                       raw_offsets, strict=True)):
        headers.append(name.ljust(8, b"\0") + struct.pack(
            "<IIIIIIHHI", 0, 0, len(code), offset, 0, 0, 0, 0, 0x60501020))

    symbols = bytearray()
    for index, (name, selection, parent_number) in enumerate((
            (section_names[0], 2, 0), (section_names[1], 5, 1))):
        symbols.extend(name.ljust(8, b"\0"))
        symbols.extend(struct.pack("<IhHBB", 0, index + 1, 0, 3, 1))
        aux = struct.pack("<IHHIHB", 16, 0, 0, 0, parent_number, selection)
        symbols.extend(aux + bytes(3))
    symbols.extend(b"_f".ljust(8, b"\0"))
    symbols.extend(struct.pack("<IhHBB", 0, 2, 0x20, 2, 0))
    file_header = struct.pack("<HHIIIHH", 0x14C, 2, 0, symbol_offset, 5, 0, 0)
    return (file_header + b"".join(headers) + b"".join(raw_sections)
            + bytes(symbols) + struct.pack("<I", 4))
