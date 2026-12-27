from pathlib import Path

import pytest

from match_recovery.source.reader import read_text


MARKER = ("// ORIGINAL: 0x00401000 ?f@Widget@@QAEHH@Z "
          "0x00401000-0x00401010\n// body src/widget.h\n")


def test_external_body_fact_never_claims_following_marker_tu_code():
    source = ("/*\n// ORIGINAL: 0x00401000 ?f@Widget@@QAEHH@Z "
              "0x00401000-0x00401010\n// body src/widget.h\n"
              "Prose: f() { return 0; }\n*/\n"
              "void unrelated() { f(); }\n")
    row, = read_text(source, Path("src/owner.cpp"))
    assert row.body == "src/widget.h"
    assert row.region == ""
    assert row.extract_error == ""


def test_external_body_reader_does_not_open_declared_file(monkeypatch):
    def forbidden(*_args, **_kwargs):
        raise AssertionError("read_text must not read an external body path")

    monkeypatch.setattr(Path, "read_text", forbidden)
    row, = read_text(MARKER + "void unrelated() { return; }\n",
                     Path("src/owner.cpp"))
    assert row.body == "src/widget.h"
    assert row.region == ""
    assert row.extract_error == ""


@pytest.mark.parametrize('host', ['src/owner.cpp', '/project/src/nested/src/owner.cpp'])
def test_explicit_body_fact_never_guesses_same_file_from_path_suffix(host):
    source = ("// ORIGINAL: 0x00401000 ?f@@YAHXZ 0x00401000-0x00401010\n"
              "// body src/owner.cpp\nint f() { return 1; }\n")
    row, = read_text(source, Path(host))
    assert row.body == "src/owner.cpp"
    assert not row.region
    assert not row.extract_error
