"""MASM-dialect sources: one annotation grammar, `;` comments, assembled bodies."""

from pathlib import Path

from match_recovery.source.model import Mode
from match_recovery.source.reader import read_text

MODULE = """; header prose
        .386
; ORIGINAL: 0x00401000 sub_401000 0x00401000-0x00401004;0x00402000-0x00402001 FILE
; symbol    ?f@@YAXXZ
; TRIED: kept as a note
?f@@YAXXZ PROC PUBLIC
        mov al, ';'          ; a quoted semicolon is data
        ret
?f@@YAXXZ ENDP
; ORIGINAL: 0x00401010 sub_401010 0x00401010-0x00401011 FILE
?g@@YAXXZ PROC PUBLIC
        ret
?g@@YAXXZ ENDP
        END
"""


def test_assembler_comments_carry_the_one_grammar():
    records = read_text(MODULE, Path("/tree/src/module.asm"))
    assert [(row.address, row.mode, row.line) for row in records] == [
        (0x00401000, Mode.FILE, 3), (0x00401010, Mode.FILE, 10)]
    first = records[0]
    assert first.symbol == "?f@@YAXXZ"
    assert first.image_spans == ((0x00401000, 0x00401004), (0x00402000, 0x00402001))
    assert first.ruled_out == ("kept as a note",)


def test_semicolon_comments_are_not_annotations_in_cpp():
    assert read_text(MODULE, Path("/tree/src/module.cpp")) == []


BODY_MODULE = """; ORIGINAL: 0x00401000 sub_401000 0x00401000-0x00401004
; symbol    ?f@@YAXXZ
?f@@YAXXZ PROC PUBLIC
        ret
?f@@YAXXZ ENDP
; ORIGINAL: 0x00401010 sub_401010 0x00401010-0x00401011
?g@@YAXXZ PROC PUBLIC
        ret
?g@@YAXXZ ENDP
"""


def test_a_body_marker_owns_its_procedure_up_to_the_next_marker():
    first, second = read_text(BODY_MODULE, Path("/tree/src/module.asm"))
    assert first.mode is Mode.BODY and not first.extract_error
    assert "?f@@YAXXZ ENDP" in first.region and "?g@@YAXXZ" not in first.region
    assert "?g@@YAXXZ ENDP" in second.region
