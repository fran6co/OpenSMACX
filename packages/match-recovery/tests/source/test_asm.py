"""Tests for match_recovery.source.asm.

The hermetic half runs anywhere: fact reading, span extraction, the COFF
reader against a hand-built object, and the clear refusals. The other half
needs the recovery environment (pinned exe, wine, VC6, a configured build)
and skips itself on a box without it; the end-to-end agreement check is a
smoke test, with the ratchet in tools/ keeping the strict machinery.
"""


import pytest

from match_recovery.source import read_file
from match_recovery.source import asm

# A synthetic caller-supplied flag set; the library selects no environment.
def compiler(*args, **kwargs):
    raise AssertionError("this test must provide its compiler or mock compiled_asm")


MARKED = """// ORIGINAL: 0x00401000 ?f@C@@QAEXXZ 0x00401000-0x00401008
// size      8 bytes
void C::f() {
}
"""

def record_in(tmp_path, text):
    """A record anchored to a real file - asm functions read record.path."""
    path = tmp_path / "x.cpp"
    path.write_text(text)
    return read_file(path)[0]


def test_record_carries_name_and_spans(tmp_path):
    record = record_in(tmp_path, MARKED)
    assert record.name == "?f@C@@QAEXXZ"
    assert record.image_spans == ((0x00401000, 0x00401008),)


# --------------------------------------------------------------- COFF reader


# ------------------------------------------------------- listing comparison

# push ebp; mov ebp, esp; mov eax, 1; ret - four instructions, nine bytes.
# Built from BYTES rather than from hand-written listing text: the text is
# what capstone renders, so asserting against text I typed asserts against
# my own transcription.
BODY = bytes.fromhex("55" "8BEC" "B801000000" "C3")


def listing(code: bytes, mask: frozenset[int] = frozenset(),
            base: int = 0x00401000) -> asm.Listing:
    return asm.Listing(code=code, base=base, mask=mask)


def test_lines_are_derived_from_the_bytes():
    """A listing renders; it does not carry a rendering."""
    lines = listing(BODY).lines
    assert len(lines) == 4
    assert lines[0].startswith("0x00401000")
    assert lines[0].endswith("push ebp")


def test_the_rendering_is_cached_and_the_bytes_are_not_writable():
    """Derived state is only safe while the thing it derives from is fixed."""
    one = listing(BODY)
    assert one.lines is one.lines            # rendered once, not per access
    with pytest.raises(Exception):           # FrozenInstanceError
        one.code = b"\x90"                   # type: ignore[misc]


def test_a_listing_is_its_bytes_not_its_text():
    """Two listings of the same body at the same address are the same
    listing - which a `list` subclass carrying rendered lines could not
    say, because it had two representations to disagree about."""
    assert listing(BODY) == listing(BODY)
    assert listing(BODY) != listing(BODY, frozenset({0}))
    assert len({listing(BODY), listing(BODY)}) == 1


# ------------------------------------------------------- the real thing






# ------------------------------------------- naming the subject in an object


# --------------------------------------------------- discounting relocations


# ------------------------------------------------- results, not exceptions


# --------------------------------------------- a command, not a permission








# ------------------------------------------- the jump table rides the COMDAT
