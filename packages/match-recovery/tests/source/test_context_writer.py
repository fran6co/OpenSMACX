from pathlib import Path


from match_recovery.source import read_text


def parsed(raw):
    rows = read_text(raw.decode(), Path("src/owner.cpp"))
    assert len(rows) == 1
    return rows[0]


def test_context_prose_with_or_without_path_is_not_treated_as_a_fact():
    raw = (b"// ORIGINAL: 0x00401000 _f 0x00401000-0x00401004\n"
           b"// context from the first token rather than behind a file read. This\n"
           b"// context from src/legacy.cpp in ordinary prose.\n"
           b"void f() {}\n")
    assert parsed(raw).context == ""
