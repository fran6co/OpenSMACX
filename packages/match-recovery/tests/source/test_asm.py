"""Tests for match_recovery.source.asm.

The hermetic half runs anywhere: fact reading, span extraction, the COFF
reader against a hand-built object, and the clear refusals. The other half
needs the recovery environment (pinned exe, wine, VC6, a configured build)
and skips itself on a box without it; the end-to-end agreement check is a
smoke test, with the ratchet in tools/ keeping the strict machinery.
"""

import struct
from dataclasses import replace
from types import SimpleNamespace
from pathlib import Path

import pytest

from match_recovery.source import read_file
from match_recovery.source import asm
from match_recovery.source.asm import (compare_asm, compiled_asm,
                        original_asm)

# A synthetic caller-supplied flag set; the library selects no environment.
def compiler(*args, **kwargs):
    raise AssertionError("this test must provide its compiler or mock compiled_asm")


FLAGS = "/c /O2 /Gy /GR- /Oy- /GX"

MARKED = """// ORIGINAL: 0x00401000 ?f@C@@QAEXXZ 0x00401000-0x00401008
// size      8 bytes
void C::f() {
}
"""

NO_FACTS = """// ORIGINAL: 0x00401000
void f() {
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


def test_span_refused_without_the_fact(tmp_path):
    with pytest.raises(ValueError, match="no spans"):
        original_asm(record_in(tmp_path, NO_FACTS),
                     Path("/nonexistent/image.exe"))


def test_original_asm_refused_without_the_exe(tmp_path):
    with pytest.raises(ValueError, match="no executable"):
        original_asm(record_in(tmp_path, MARKED),
                     Path("/nonexistent/image.exe"))


def test_compiled_asm_refused_without_the_name_fact(tmp_path):
    with pytest.raises(ValueError, match="no name"):
        compiled_asm(record_in(tmp_path, NO_FACTS), ["cl"], FLAGS, compiler=compiler)


def test_compiler_callable_receives_lossless_arguments_and_supplies_object_bytes(tmp_path):
    record = record_in(tmp_path, MARKED)
    calls = []
    def backend(source, arguments, flags):
        calls.append((source, arguments, flags))
        return tiny_coff(b"\xC3", record.name)
    result = compiled_asm(record, ["environment", "an argument"],
                          '--flag "another argument"', compiler=backend)
    assert result.code == b"\xC3"
    assert calls == [(record.path, ("environment", "an argument"), ("--flag", "another argument"))]


@pytest.mark.parametrize("output", [b"", None, "not bytes"])
def test_invalid_compiler_response_is_not_disassembly(tmp_path, output):
    with pytest.raises(asm.CompileFailed, match="object bytes"):
        compiled_asm(record_in(tmp_path, MARKED), [], "--compile",
                     compiler=lambda *args: output)


@pytest.mark.parametrize("retry,attempts", [(None, 2), (lambda diagnostic: False, 1),
                                          (lambda diagnostic: True, 2)])
def test_error_retry_policy_is_supplied_by_the_environment(tmp_path, monkeypatch, retry, attempts):
    record = record_in(tmp_path, MARKED)
    calls = []
    def failing(*args):
        calls.append(args)
        raise ValueError("compiler refused this source")
    monkeypatch.setattr(asm, "span_refusal", lambda *a: None)
    monkeypatch.setattr(asm, "original_asm", lambda *a: listing(b"\xC3"))
    result = asm.compare_record(record, "image", [], ("--trial=a", "--trial=b"),
                                compiler=failing, retry_compile=retry)
    assert result.verdict == "NO_COMPILE"
    assert result.diagnostic == "compiler refused this source"
    assert len(calls) == attempts


# --------------------------------------------------------------- COFF reader


def tiny_coff(code: bytes, symbol: str) -> bytes:
    """A minimal one-section COFF object carrying one external .text symbol."""
    raw_ptr = 20 + 40
    sym_ptr = raw_ptr + len(code)
    header = struct.pack("<HHIIIHH", 0x14C, 1, 0, sym_ptr, 1, 0, 0)
    section = struct.pack("<8sIIIIIIHHI", b".text\x00\x00\x00", 0, 0,
                          len(code), raw_ptr, 0, 0, 0, 0, 0x60000020)
    sym_bytes = symbol.encode() + b"\x00"
    entry = (b"\x00\x00\x00\x00" + struct.pack("<I", 4)
             + struct.pack("<IhHBB", 0, 1, 0, 2, 0))
    strtab = struct.pack("<I", 4 + len(sym_bytes)) + sym_bytes
    return header + section + code + entry + strtab


def test_coff_function_extracts_and_strips_padding():
    code = b"\x55\x8B\xEC\xC3"
    obj = tiny_coff(code + b"\xCC\xCC\x90\x90", "?f@@YAXXZ")
    assert asm._coff_function_masked(obj, "?f@@YAXXZ")[0] == code


def test_external_coff_subject_refuses_disjoint_original_spans(tmp_path):
    record = record_in(
        tmp_path,
        MARKED.replace("0x00401000-0x00401008",
                       "0x00401000-0x00401004;0x00401010-0x00401014"))
    obj = tiny_coff(b"\xC3", record.name)
    with pytest.raises(ValueError, match="complete function measurement requires one original image span"):
        asm._coff_function_masked(obj, record.name, record.symbol,
                                  spans=record.image_spans)
    with pytest.raises(ValueError, match="complete function comparison requires one original image span"):
        asm.compare_subject(record, "unused.exe", asm.Listing(code=b"\xC3", base=record.address))


def test_compare_record_reports_multispan_refusal_after_all_unsupported_trials(tmp_path, monkeypatch):
    record = record_in(
        tmp_path,
        MARKED.replace("0x00401000-0x00401008",
                       "0x00401000-0x00401004;0x00401010-0x00401014"))
    calls = []
    monkeypatch.setattr(asm, "span_refusal", lambda *args: None)
    monkeypatch.setattr(asm, "original_asm", lambda *args, **kwargs:
                        asm.Listing(code=b"\xC3", base=record.address))
    result = asm.compare_record(
        record, "unused.exe", ["cl"], ("first", "second"),
        compiler=lambda *args, **kwargs: (calls.append(args) or tiny_coff(b"\xC3", record.name)))
    assert result.verdict == "REFUSED"
    assert "one original image span" in result.diagnostic
    assert len(calls) == 2


def test_coff_function_refuses_an_absent_symbol():
    obj = tiny_coff(b"\xC3", "?f@@YAXXZ")
    with pytest.raises(ValueError, match="not found"):
        asm._coff_function_masked(obj, "?g@@YAXXZ")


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


def test_compare_byte_exact():
    result = compare_asm(listing(BODY), listing(BODY))
    assert result.verdict == "BYTE_EXACT"
    assert result.original_instructions == result.compiled_instructions == 4
    assert result.matching_instructions == 4
    assert result.mnemonic_similarity == 1.0
    assert result.first_divergence is None
    assert result.compared_bytes == len(BODY)
    assert result.masked_bytes == 0


def test_compare_shape_exact_names_the_wrong_constant():
    """Same instructions, same registers, one wrong value - the miss that
    names a field offset or a loop bound rather than a wrong idea."""
    other = bytes.fromhex("55" "8BEC" "B802000000" "C3")   # mov eax, 2
    result = compare_asm(listing(BODY), listing(other))
    assert result.verdict == "SHAPE_EXACT"
    assert result.matching_instructions == 3
    assert result.mnemonic_similarity == 1.0
    assert result.first_divergence == 2
    assert result.differing_constants == ((2, "mov", "0x1", "0x2"),)


def test_compare_mnemonic_only_is_the_weaker_statement():
    """Same instruction sequence, a different REGISTER. The constants are
    identical, so this is not SHAPE_EXACT - the allocation is wrong."""
    other = bytes.fromhex("55" "8BEC" "B901000000" "C3")   # mov ecx, 1
    result = compare_asm(listing(BODY), listing(other))
    assert result.verdict == "MNEMONIC_ONLY"
    assert result.mnemonic_similarity == 1.0
    assert result.differing_constants == ()


def test_compare_mismatch_reports_the_divergence():
    # xor eax, eax where the original moves esp into ebp
    other = bytes.fromhex("55" "33C0" "B801000000" "C3")
    result = compare_asm(listing(BODY), listing(other))
    assert result.verdict == "MISMATCH"
    assert result.first_divergence == 1
    assert result.mnemonic_similarity < 1.0
    assert any("xor" in line for line in result.context[1])


def test_compare_ret_keeps_its_pop_count():
    # `ret` and `ret 4` are different instructions; the sequence must say so.
    result = compare_asm(listing(b"\xC3"), listing(bytes.fromhex("C20400")))
    assert result.verdict == "MISMATCH"


def test_compare_length_difference():
    result = compare_asm(listing(BODY), listing(BODY[:-1]))
    assert result.verdict == "MISMATCH"
    assert result.first_divergence == 3
    assert result.original_instructions == 4
    assert result.compiled_instructions == 3


# ------------------------------------------------------- the real thing






# ------------------------------------------- naming the subject in an object


def coff(functions, relocations=()):
    """A one-section COFF object carrying several external .text symbols.

    `functions` is [(symbol, code)] laid out in order; `relocations` is
    [(offset, type)] against the section. Enough to exercise subject
    selection and the relocation mask without a compiler.
    """
    blob, placed = b"", []
    for symbol, code in functions:
        placed.append((symbol, len(blob)))
        blob += code
    n_syms = len(placed)
    raw_ptr = 20 + 40
    reloc_ptr = raw_ptr + len(blob) if relocations else 0
    sym_ptr = raw_ptr + len(blob) + len(relocations) * 10
    header = struct.pack("<HHIIIHH", 0x14C, 1, 0, sym_ptr, n_syms, 0, 0)
    section = struct.pack("<8sIIIIIIHHI", b".text\x00\x00\x00", 0, 0,
                          len(blob), raw_ptr, reloc_ptr, 0,
                          len(relocations), 0, 0x60000020)
    relocs = b"".join(struct.pack("<IIH", at, 0, kind)
                      for at, kind in relocations)
    entries, strtab, offset = b"", b"", 4
    for symbol, value in placed:
        entries += (b"\x00\x00\x00\x00" + struct.pack("<I", offset)
                    + struct.pack("<IhHBB", value, 1, 0, 2, 0))
        strtab += symbol.encode() + b"\x00"
        offset += len(symbol) + 1
    return (header + section + blob + relocs + entries
            + struct.pack("<I", 4 + len(strtab)) + strtab)


def test_a_name_the_compiler_does_not_emit_is_an_error():
    """CL writes `?set_font@Buffer@@QAEHPAVFont@@000@Z` where the catalogue
    writes the type out four times. The lookup does NOT go hunting for a
    near-miss: the annotation is supposed to record what is emitted, and
    saying so is more useful than guessing which neighbour was meant."""
    obj = coff([("?set_font@Buffer@@QAEHPAVFont@@000@Z", b"\xC3")])
    with pytest.raises(ValueError, match="no `symbol` fact"):
        asm._coff_function_masked(
            obj, "?set_font@Buffer@@QAEHPAVFont@@PAVFont@@PAVFont@@PAVFont@@@Z")


def test_shared_section_stops_at_the_next_procedure_but_not_at_a_label():
    first = b"\x40\x48\xc3"
    second = b"\x41\xc3"
    untyped = coff([("first", first[:1]), ("label", first[1:]), ("second", second)])
    symbol_table_at, = struct.unpack_from("<I", untyped, 8)
    typed = bytearray(untyped)
    struct.pack_into("<H", typed, symbol_table_at + 2 * 18 + 14, 0x20)

    assert asm._coff_function_masked(bytes(typed), "first")[0] == first
    assert asm._coff_function_masked(bytes(typed), "second")[0] == second
    assert asm._coff_function_masked(untyped, "first")[0] == first + second


def test_the_underscore_form_still_counts_as_the_same_name():
    """`extern "C"` decorates with a leading underscore and that is the same
    symbol, not a guess about a different one."""
    obj = coff([("_f", b"\xC3")])
    code, _mask = asm._coff_function_masked(obj, "f")
    assert code == b"\xC3"


SHIM = """// ORIGINAL: 0x00401000 ?on_scrolling@BaseWin@@QAEXHH@Z 0x00401000-0x00401004
// symbol    @base_win_on_scrolling_redirect@16
void __fastcall base_win_on_scrolling_redirect(void *self, void *, int a) {
}
"""


def test_the_recorded_symbol_names_the_subject(tmp_path):
    """A redirect shim carries a symbol of its own, and the annotation says
    so - `name` stays what the IMAGE calls the piece."""
    record = record_in(tmp_path, SHIM)
    assert record.name == "?on_scrolling@BaseWin@@QAEXHH@Z"
    assert record.symbol == "@base_win_on_scrolling_redirect@16"
    obj = coff([("@base_win_on_scrolling_redirect@16", b"\xC3")])
    code, _mask = asm._coff_function_masked(obj, record.name, record.symbol)
    assert code == b"\xC3"


def test_a_stale_symbol_fact_is_an_error_not_a_guess(tmp_path):
    """Recorded and absent means the fact is wrong; the lookup must not
    quietly fall through to a name that happens to be nearby."""
    record = record_in(tmp_path, SHIM)
    obj = coff([("?on_scrolling@BaseWin@@QAEXHH@Z", b"\xC3")])
    with pytest.raises(ValueError, match="stale"):
        asm._coff_function_masked(obj, record.name, record.symbol)


def test_region_identifiers_reads_the_definition_head(tmp_path):
    """The migration aid that WRITES the fact above, kept out of the
    measurement path on purpose."""
    record = record_in(tmp_path, SHIM)
    from match_recovery.source.reader import region_identifiers
    assert "base_win_on_scrolling_redirect" in region_identifiers(record)


def test_an_unnamed_subject_says_the_fact_is_missing(tmp_path):
    record = record_in(tmp_path, """// ORIGINAL: 0x00401000 ?f@C@@QAEXXZ 0x00401000-0x00401004
void __fastcall some_other_spelling(void *self) {
}
""")
    obj = coff([("@some_other_spelling@4", b"\xC3")])
    with pytest.raises(ValueError, match="no `symbol` fact"):
        asm._coff_function_masked(obj, record.name, record.symbol)


def test_object_relocations_become_a_mask():
    # `push imm32` with a DIR32 relocation on the immediate at offset 1.
    obj = coff([("?f@@YAXXZ", b"\x68\x00\x00\x00\x00\xC3")],
               relocations=((1, 0x0006),))
    code, mask = asm._coff_function_masked(obj, "?f@@YAXXZ")
    assert code == b"\x68\x00\x00\x00\x00\xC3"
    assert mask == frozenset({1, 2, 3, 4})


# --------------------------------------------------- discounting relocations


def test_relocated_bytes_do_not_count_as_a_divergence():
    """The image's linked address against the object's zeros is not a
    difference in the source, and this is the pair that used to read
    MNEMONIC_ONLY."""
    image = b"\x68\x74\x81\x9B\x00\xC3"          # push 0x009B8174
    obj = b"\x68\x00\x00\x00\x00\xC3"            # push 0 + a relocation
    mask = frozenset({1, 2, 3, 4})
    left = listing(image)
    right = listing(obj, mask)
    # Without the mask the same pair is only SHAPE_EXACT: the four relocated
    # bytes read as a wrong CONSTANT, which is not a difference in the source.
    assert compare_asm(left, listing(obj)).verdict == "SHAPE_EXACT"
    result = compare_asm(left, right)
    assert result.verdict == "BYTE_EXACT"
    assert result.masked_bytes == 4
    assert result.compared_bytes == 2


def test_a_real_difference_survives_the_mask():
    """Masking discounts relocated bytes, not the instruction around them."""
    image = b"\x68\x74\x81\x9B\x00\xC3"
    obj = b"\xB8\x00\x00\x00\x00\xC3"            # mov eax, imm32, not push
    mask = frozenset({1, 2, 3, 4})
    assert compare_asm(listing(image), listing(obj, mask)).verdict == "MISMATCH"


def test_masked_return_operand_still_affects_mnemonic_similarity():
    original = listing(b"\xc2\x04\x00")
    compiled = listing(b"\xc2\x08\x00", frozenset({1, 2}))

    result = compare_asm(original, compiled)
    assert result.verdict == "BYTE_EXACT"
    assert result.matching_instructions == 1
    assert result.mnemonic_similarity == 0.0


def test_padding_is_stripped_from_both_sides():
    """A catalogued span may include COMDAT padding; the object's is already
    stripped, so the image's must be too or the lengths never agree."""
    body = b"\x55\x8B\xEC\xC3"
    obj = coff([("?f@@YAXXZ", body + b"\xCC\xCC")])
    code, _mask = asm._coff_function_masked(obj, "?f@@YAXXZ")
    assert code == body


def test_a_mask_never_reshapes_the_body_it_describes():
    """`0x004E0F80` is seven instructions in the image, and an early version
    reported nine: it zeroed the image at the OBJECT's relocation offsets
    and re-disassembled, splitting instructions that were never there.
    Nothing is re-disassembled now - `_agree` compares an instruction's own
    bytes - so the count a reader is given is always the body's own.
    """
    image = bytes.fromhex("E89BAF0C00" "E856490E00" "E8A14A0E00"
                          "6A01" "E8FAA1F8FF" "59" "C3")
    obj = bytes.fromhex("56" "8BF1" "E800000000" "E800000000")
    left = listing(image, base=0x004E0F80)
    right = listing(obj, frozenset({4, 5, 6, 7, 9, 10, 11, 12}), 0x004E0F80)
    assert len(left.lines) == 7
    result = compare_asm(left, right)
    assert result.verdict == "MISMATCH"
    assert result.original_instructions == 7, \
        "the mask reshaped the image's own listing"


def test_byte_equality_decides_not_the_rendered_text():
    """A pair that agrees on every unmasked byte is BYTE_EXACT even though
    the rendered lines differ - the verdict reads the bytes."""
    image = bytes.fromhex("A1 74819B00 C3".replace(" ", ""))
    obj = bytes.fromhex("A1 00000000 C3".replace(" ", ""))
    mask = frozenset({1, 2, 3, 4})
    left, right = listing(image), listing(obj, mask)
    assert left.lines != right.lines          # the text differs
    assert compare_asm(left, right).verdict == "BYTE_EXACT"


def test_differing_lengths_are_never_byte_exact():
    a = b"\x90\xC3"
    b = b"\x90\x90\xC3"
    assert compare_asm(listing(a), listing(b)).verdict == "MISMATCH"


# ------------------------------------------------- results, not exceptions


def test_a_body_that_will_not_build_is_a_tier(tmp_path, monkeypatch):
    """NO_COMPILE is what a recovery pass most wants to act on, so it comes
    back as a verdict carrying the compiler's own words - not a traceback."""
    record = record_in(tmp_path, MARKED)
    def refuse(*args, **kwargs):
        raise asm.CompileFailed("x.cpp(3) : error C2065: 'g_x' : undeclared")
    monkeypatch.setattr(asm, "compiled_asm", refuse)
    monkeypatch.setattr(asm, "original_asm",
                        lambda *a, **k: listing(b"\xC3"))
    monkeypatch.setattr(asm, "span_refusal", lambda *a, **k: None)
    result = asm.compare_record(record, "exe", ["cl"], ("/c /O2",), compiler=compiler)
    assert result.verdict == "NO_COMPILE"
    assert "C2065" in result.diagnostic


def test_a_lying_annotation_is_still_an_error(tmp_path, monkeypatch):
    """A stale `symbol` fact is a defect in the annotation, not a fact about
    the body; reporting it as NO_COMPILE would blame the wrong thing."""
    record = record_in(tmp_path, MARKED)
    def stale(*args, **kwargs):
        raise ValueError("?f@C@@QAEXXZ: ... the fact is stale")
    monkeypatch.setattr(asm, "compiled_asm", stale)
    monkeypatch.setattr(asm, "original_asm",
                        lambda *a, **k: listing(b"\xC3"))
    monkeypatch.setattr(asm, "span_refusal", lambda *a, **k: None)
    with pytest.raises(ValueError, match="stale"):
        asm.compare_record(record, "exe", ["cl"], ("/c /O2",), compiler=compiler)


def test_compare_source_compiles_the_candidate_not_the_tree(tmp_path,
                                                            monkeypatch):
    """The candidate is the parameter, and that is what makes an
    edit-measure loop possible: the question is posed without editing the
    tree, so a failed experiment is not a dirty checkout."""
    record = record_in(tmp_path, MARKED)
    candidate = tmp_path / "candidate.cpp"
    candidate.write_text("void f() {}\n")
    compiled = []
    compiler = lambda source, *a, **k: compiled.append(source) or b"object"
    monkeypatch.setattr(asm, "subject_asm",
                        lambda *a, **k: listing(b"\xC3"))
    monkeypatch.setattr(asm, "original_asm",
                        lambda *a, **k: listing(b"\xC3"))
    monkeypatch.setattr(asm, "span_refusal", lambda *a, **k: None)

    asm.compare_source(record, "exe", candidate, ["cl"], ("/c /O2",), compiler=compiler)
    asm.compare_record(record, "exe", ["cl"], ("/c /O2",), compiler=compiler)
    assert compiled == [candidate, record.path]


SELFMOD = """// ORIGINAL: 0x00666F68 ?f@@YAXXZ 0x00666F68-0x00666F70
void f() {
}
"""










# --------------------------------------------- a command, not a permission








def test_one_instruction_of_another_size_does_not_disable_the_mask():
    """The bug this replaced. Discounting used to need both bodies to be
    the same LENGTH, so a single instruction differing by a byte withdrew
    the mask from everything - measured on `_WinMain@16`, 459 bytes against
    458, reporting 35 of 141 instructions agreeing where 138 do.

    Here: `push <global>` twice, then a `mov` that is 3 bytes on one side
    and 2 on the other. The pushes are relocated on both sides and must
    still agree; only the `mov` may differ.
    """
    image = bytes.fromhex("68 74819B00  68 78819B00  8B4510"
                          .replace(" ", ""))
    obj = bytes.fromhex("68 00000000  68 00000000  8BC7"
                        .replace(" ", ""))
    relocated = frozenset({1, 2, 3, 4, 6, 7, 8, 9})
    left = asm.Listing(code=image, base=0x401000, mask=relocated)
    right = asm.Listing(code=obj, base=0x401000, mask=relocated)
    assert len(left.code) != len(right.code)          # 13 against 12
    result = compare_asm(left, right)
    assert result.original_instructions == 3
    assert result.matching_instructions == 2, \
        "the two relocated pushes agree; only the mov differs"
    assert result.first_divergence == 2
    # Same instruction sequence, one operand a register where the other is
    # memory - which is what `_WinMain@16` scores, for the same reason.
    assert result.verdict == "MNEMONIC_ONLY"


def test_a_tie_on_tier_is_decided_on_agreement(tmp_path, monkeypatch):
    """Keeping the first of four MISMATCHes reports a diagnostic nobody can
    act on: 0x00612B80 gave 0 of 35 under the frame-pointer set and 35 of 35
    without it, and the first was what came back."""
    record = record_in(tmp_path, MARKED)
    monkeypatch.setattr(asm, "compiled_asm", lambda *a, **k: listing(b"\xC3"))
    monkeypatch.setattr(asm, "original_asm", lambda *a, **k: listing(b"\xC3"))
    monkeypatch.setattr(asm, "span_refusal", lambda *a, **k: None)
    agreement = iter([(0, 0.4), (35, 0.9), (1, 0.5), (1, 0.5)])
    def measured(*a, **k):
        matching, similarity = next(agreement)
        return asm.AsmComparison(
            verdict=asm.Tier.MISMATCH, original_instructions=35,
            matching_instructions=matching, mnemonic_similarity=similarity)
    monkeypatch.setattr(asm, "compare_asm", measured)
    result = asm.compare_record(record, "exe", ["cl"],
                                ("/Oy-", "/Oy", "/O1", "/O1 /Oy"), compiler=compiler)
    assert result.matching_instructions == 35


# ------------------------------------------- the jump table rides the COMDAT


def a_listing(code, base=0x00401000, mask=frozenset(), code_bytes=None):
    return asm.Listing(code=code, base=base, mask=mask, code_bytes=code_bytes)


# `xor eax, eax; ret` - two instructions, three bytes, ending on a `ret`.
TAIL_BODY = b"\x33\xC0\xC3"
JUMP_TABLE = b"\x10\x20\x40\x00\x01\x02"


def test_a_data_tail_is_compared_as_bytes_not_decoded(tmp_path):
    """Decoding a jump table as instructions desynchronises everything after
    it: the object holds zeros where the image holds linked addresses, so
    the two sides do not even agree where one instruction ends."""
    original = a_listing(TAIL_BODY + JUMP_TABLE, code_bytes=len(TAIL_BODY))
    compiled = a_listing(TAIL_BODY + JUMP_TABLE)
    result = asm.compare_asm(original, compiled)
    assert result.verdict == "BYTE_EXACT"
    assert result.compiled_instructions == 2      # the table was not decoded
    assert result.data_bytes == len(JUMP_TABLE)
    assert result.data_divergence is None


def test_a_wrong_jump_table_is_not_a_match():
    """The tail is part of the answer. A body whose instructions all agree
    and whose table does not has not reproduced the function - and cutting
    the tail off instead of comparing it would call this BYTE_EXACT."""
    original = a_listing(TAIL_BODY + JUMP_TABLE, code_bytes=len(TAIL_BODY))
    compiled = a_listing(TAIL_BODY + b"\x10\x20\x40\x00\x02\x01")
    result = asm.compare_asm(original, compiled)
    assert result.verdict != "BYTE_EXACT"
    assert result.data_divergence == len(TAIL_BODY) + 4


def test_a_relocated_table_entry_is_discounted_like_any_other():
    """A jump table is four-byte addresses the linker writes, so the object
    holds zeros and the image holds the targets."""
    entry = frozenset(range(len(TAIL_BODY), len(TAIL_BODY) + 4))
    original = a_listing(TAIL_BODY + JUMP_TABLE, code_bytes=len(TAIL_BODY))
    compiled = a_listing(TAIL_BODY + b"\x00\x00\x00\x00\x01\x02", mask=entry)
    assert asm.compare_asm(original, compiled).verdict == "BYTE_EXACT"


def test_complete_extent_with_relocated_table_needs_no_data_boundary():
    body = b"\x33\xC0\xC3"
    image = body + struct.pack("<II", 0x4010A1, 0x401020) + b"\x00\x01"
    obj = body + bytes(8) + b"\x00\x01"
    mask = frozenset(range(len(body), len(body) + 8))
    original, compiled = a_listing(image), a_listing(obj, mask=mask)
    assert len(original.instructions) != len(compiled.instructions)
    result = asm.compare_asm(original, compiled)
    assert result.verdict == "BYTE_EXACT"
    assert result.compared_bytes == len(image) - len(mask)
    assert result.masked_bytes == len(mask)
    # A byte verdict neither rewrites the actual disassembly nor invents a
    # code/data boundary or proves the relocated targets.
    assert result.original_instructions == len(original.instructions)
    assert result.compiled_instructions == len(compiled.instructions)
    assert result.data_bytes == 0
    assert "decoding" in result.diagnostic


@pytest.mark.parametrize("damage", ("opcode", "selector", "truncated", "extra"))
def test_unpartitioned_relocated_table_rejects_unmasked_extent_damage(damage):
    body = b"\x33\xC0\xC3"
    image = body + struct.pack("<II", 0x4010A1, 0x401020) + b"\x00\x01"
    obj = bytearray(body + bytes(8) + b"\x00\x01")
    if damage == "opcode":
        obj[0] = 0x31
    elif damage == "selector":
        obj[-1] = 0x02
    elif damage == "truncated":
        del obj[-1]
    else:
        obj.append(0x90)
    mask = frozenset(range(len(body), len(body) + 8))
    assert asm.compare_asm(a_listing(image), a_listing(bytes(obj), mask=mask)).verdict != "BYTE_EXACT"


def test_different_undecodable_suffixes_are_not_byte_exact():
    # Both suffixes are incomplete instruction prefixes. Decoding only RET
    # must not hide a differing byte in the mapped contribution.
    original, compiled = a_listing(b"\xC3\x0F"), a_listing(b"\xC3\x66")
    assert len(original.instructions) == len(compiled.instructions) == 1
    assert asm.compare_asm(original, compiled).verdict != "BYTE_EXACT"


def test_the_split_declines_when_the_extent_is_not_a_boundary():
    """Landing mid-instruction means the shipped extent is not where this
    body's code ends, so nothing has been proved about the tail."""
    # `xor eax, eax` is two bytes; an extent of 1 falls inside it.
    compiled = a_listing(TAIL_BODY + JUMP_TABLE)
    assert asm._split_at(compiled, 1).code_bytes is None


def test_the_split_declines_when_the_body_does_not_end_there():
    """A body that merely STARTS the same way must not be called a match:
    without this the split manufactures BYTE_EXACT out of the first N bytes
    of something longer, which is the failure the ratchet exists for."""
    # `xor eax, eax` at offset 0..1, then more code - no terminator at 2.
    longer = b"\x33\xC0\x33\xC9\xC3"
    assert asm._split_at(a_listing(longer), 2).code_bytes is None
    # ... and with a `ret` exactly there, it is taken.
    assert asm._split_at(a_listing(TAIL_BODY + JUMP_TABLE), 3).code_bytes == 3


# `jmp [eax*4 + table]; xor eax, eax; ret; mov edi, edi` then a two-entry
# jump table at +12, as VC6 lays it: the `mov edi, edi` is the `npad` that
# aligns the table, and the table's words are zeros the linker fills.
SWITCH_CODE = b"\xFF\x24\x85" + bytes(4) + b"\x33\xC0\xC3\x8B\xFF"
SWITCH_OBJECT = SWITCH_CODE + bytes(8)


def a_switch_object(table_label=12, case_label=7):
    """A one-section COFF object for `_f` whose relocations are VC6's: the
    `jmp` reaches its table FORWARD through a label of its own section, and
    the table's entries point BACK at a case label."""
    def symbol(name, value, section, storage):
        return name.encode().ljust(8, b"\0") + struct.pack("<IhHBB", value, section, 0, storage, 0)
    symbols = [symbol("_f", 0, 1, 2), symbol("$L1", table_label, 1, 6),
               symbol("$L2", case_label, 1, 6)]
    relocations = [(3, 1), (12, 2), (16, 2)]               # (field, symbol)
    at = 60 + len(SWITCH_OBJECT)
    table = at + 10 * len(relocations)
    header = struct.pack("<HHIIIHH", 0x14C, 1, 0, table, len(symbols), 0, 0)
    section = b".text\0\0\0" + struct.pack("<IIIIIIHHI", 0, 0, len(SWITCH_OBJECT), 60, at,
                                           0, len(relocations), 0, 0x60501020)
    return (header + section + SWITCH_OBJECT
            + b"".join(struct.pack("<IIH", field, index, 6) for field, index in relocations)
            + b"".join(symbols) + struct.pack("<I", 4))


def test_the_object_names_its_own_table_start():
    """The first table byte is the lowest FORWARD self-section DIR32 target;
    the table's own entries point back and do not count."""
    record = SimpleNamespace(symbol="_f", name="f")
    obj = bytearray(a_switch_object())
    assert asm._object_table_start(obj, record, len(SWITCH_OBJECT)) == 12
    obj[:] = a_switch_object(table_label=14)
    assert asm._object_table_start(obj, record, len(SWITCH_OBJECT)) == 14
    assert asm._object_table_start(a_switch_object(), record, len(SWITCH_OBJECT)) == 12


def test_internal_code_label_does_not_shorten_an_exact_body():
    body = b"\x75\x01\xc3\x33\xc0\xc3"
    for tail in (b"", bytes(8)):
        compiled = replace(a_listing(body + tail), table_start=3)
        split = asm._split_at(compiled, len(body))
        assert split.instruction_bytes == len(body)
        assert split.data == tail


def test_original_extent_can_land_on_an_internal_return():
    # The first case returns at +8. The other case and its return precede
    # a one-byte alignment nop and the table at +12.
    body = SWITCH_CODE[:7] + b"\xc3\x33\xc0\xc3\x90"
    compiled = replace(a_listing(body + bytes(8)), table_start=12)
    split = asm._split_at(compiled, 8)
    assert split.code_bytes == 11
    assert [i.mnemonic for i in split.instructions] == ["jmp", "ret", "xor", "ret"]
    assert split.data == body[11:] + bytes(8)
    damaged = replace(split, code=split.code[:-1] + b"\x01")
    assert asm.compare_asm(damaged, compiled).verdict != "BYTE_EXACT"


def test_the_split_follows_the_object_when_the_extent_misses():
    """A body a few bytes longer than the shipped one keeps its table out of
    the instructions: the object's table start is the boundary, and the
    `npad` before it is data, where the catalogued span leaves the image's."""
    compiled = replace(a_listing(SWITCH_OBJECT), table_start=12)
    split = asm._split_at(compiled, 8)        # the original's code is 8 bytes
    assert split.code_bytes == 10
    assert [i.mnemonic for i in split.instructions] == ["jmp", "xor", "ret"]
    # ... and the extent, when it does end the body, is still the boundary.
    assert asm._split_at(compiled, 10).code_bytes == 10


@pytest.mark.parametrize("start", (11, 9))
def test_the_object_boundary_keeps_the_guard(start):
    """Mid-instruction, or after something that is not a terminator, the
    object's word proves nothing about the tail and the split declines."""
    compiled = replace(a_listing(SWITCH_OBJECT), table_start=start)
    assert asm._split_at(compiled, 8).code_bytes is None


def test_an_object_split_body_of_another_length_is_not_a_match():
    """Accounting only: a body whose code is longer than the shipped one is
    a MISMATCH even though its table now sits on the data side."""
    shipped = b"\xFF\x24\x85" + bytes(4) + b"\xC3"
    original = a_listing(shipped + b"\x8B\xFF\x8B\xFF" + bytes(8), code_bytes=len(shipped))
    compiled = replace(a_listing(SWITCH_OBJECT), table_start=12)
    result = asm.compare_asm(original, compiled)
    assert result.verdict != "BYTE_EXACT"
    assert result.compiled_instructions == 3


def test_a_multi_span_section_names_its_own_table_start():
    """An EH root's whole section is its region, so its relocations name
    the table start directly, as `_object_table_start` does for a symbol."""
    parsed = asm.Coff(a_switch_object())
    code, relocations, _alignment = parsed.section_subject(1)
    assert asm._section_table_start(parsed, 1, code, relocations) == 12


def test_an_eh_region_of_another_length_keeps_its_tables_as_data():
    """A two-span body whose root is a few bytes longer than the shipped one
    splits at its object's table start, so the table is compared as data
    and the instruction count is the body's - still never a match."""
    from match_recovery.model import Span
    parsed = asm.Coff(a_switch_object())
    code, relocations, _alignment = parsed.section_subject(1)
    shipped = b"\xFF\x24\x85" + bytes(4) + b"\xC3"
    image_bytes = shipped + b"\x8B\xFF\x8B\xFF" + bytes(8)
    image = SimpleNamespace(
        read=lambda span: image_bytes[span.start - 0x401000:span.end - 0x401000],
        absolute_sites=lambda span: frozenset())
    region = SimpleNamespace(original=Span(0x401000, 0x401000 + len(shipped)), section=1,
                             code=code, relocations=relocations)
    candidate = asm.RegionCandidate(a_switch_object(), "_f", FLAGS, ())
    (original, compiled), = asm.eh_region_listings(candidate, (region,), image)
    assert compiled.code_bytes == 10 and original.code_bytes == len(shipped)
    assert len(original.code) == len(compiled.code)
    result = asm.compare_regions(((original, compiled),))
    assert result.verdict != "BYTE_EXACT"
    assert result.compiled_instructions == 3


def test_a_body_with_no_tail_is_unchanged():
    original = a_listing(TAIL_BODY)
    compiled = a_listing(TAIL_BODY)
    result = asm.compare_asm(original, compiled)
    assert result.verdict == "BYTE_EXACT"
    assert result.data_bytes == 0


def test_a_shorter_candidate_can_still_be_the_closer_one(tmp_path,
                                                          monkeypatch):
    """`matching_instructions` is POSITIONAL, so a candidate one instruction
    short scores near zero however right the rest is. Ranking on it picked
    the answer that kept its length over the answer that was closer."""
    record = record_in(tmp_path, MARKED)
    monkeypatch.setattr(asm, "compiled_asm", lambda *a, **k: listing(b"\xC3"))
    monkeypatch.setattr(asm, "original_asm", lambda *a, **k: listing(b"\xC3"))
    monkeypatch.setattr(asm, "span_refusal", lambda *a, **k: None)
    scores = iter([(34, 0.838), (2, 0.930)])
    def measured(*a, **k):
        matching, similarity = next(scores)
        return asm.AsmComparison(
            verdict=asm.Tier.MISMATCH, original_instructions=99,
            matching_instructions=matching, mnemonic_similarity=similarity)
    monkeypatch.setattr(asm, "compare_asm", measured)
    result = asm.compare_record(record, "exe", ["cl"], ("/O2", "/O1"), compiler=compiler)
    assert result.mnemonic_similarity == 0.930


def test_a_subject_one_invocation_does_not_emit_is_not_the_end(tmp_path,
                                                                monkeypatch):
    """An `inline` function is folded into its callers under /O2 and emitted
    as its own COMDAT under /Ob0, so which flag sets can answer for it is a
    property of the INVOCATION. Raising aborted the whole search on the
    first set - `say_num` is that shape, and the image has it both ways."""
    record = record_in(tmp_path, MARKED)
    tries = iter([ValueError("not found among the object's .text symbols"),
                  listing(b"\xC3")])
    def maybe(*args, **kwargs):
        got = next(tries)
        if isinstance(got, ValueError):
            raise got
        return got
    monkeypatch.setattr(asm, "compiled_asm", maybe)
    monkeypatch.setattr(asm, "original_asm", lambda *a, **k: listing(b"\xC3"))
    monkeypatch.setattr(asm, "span_refusal", lambda *a, **k: None)
    monkeypatch.setattr(asm, "compare_subject",
                        lambda *a, **k: asm.AsmComparison(
                            verdict=asm.Tier.BYTE_EXACT))
    result = asm.compare_record(record, "exe", ["cl"], ("/O2", "/O2 /Ob0"), compiler=compiler)
    assert result.verdict == "BYTE_EXACT"


def test_a_subject_no_invocation_emits_is_still_an_error(tmp_path,
                                                          monkeypatch):
    """The stale-fact case this must still catch: an annotation naming a
    symbol nothing produces is a defect in the annotation."""
    record = record_in(tmp_path, MARKED)
    def absent(*args, **kwargs):
        raise ValueError("?f@@YAXXZ: the fact is stale")
    monkeypatch.setattr(asm, "compiled_asm", absent)
    monkeypatch.setattr(asm, "original_asm", lambda *a, **k: listing(b"\xC3"))
    monkeypatch.setattr(asm, "span_refusal", lambda *a, **k: None)
    with pytest.raises(ValueError, match="stale"):
        asm.compare_record(record, "exe", ["cl"], ("/O2", "/O2 /Ob0"), compiler=compiler)


def section_image(tmp_path):
    """Synthetic PE section metadata; no application image or compiler needed."""
    data = bytearray(0x200)
    data[:2] = b"MZ"
    struct.pack_into("<I", data, 0x3C, 0x80)
    data[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", data, 0x84, 0x14C, 1, 0, 0, 0, 0xE0, 0)
    struct.pack_into("<H", data, 0x98, 0x10B)
    struct.pack_into("<I", data, 0x98 + 28, 0x400000)
    struct.pack_into("<8sIIIIIIHHI", data, 0x178, b".text", 0x1000, 0x1000,
                     0x1000, 0x200, 0, 0, 0, 0, 0x60000020)
    path = tmp_path / "synthetic.exe"
    path.write_bytes(data)
    return path


def test_a_folded_tail_belongs_to_no_single_body(tmp_path):
    a = record_in(tmp_path, MARKED)
    shared = asm.shared_spans([a, a.__class__(**{**a.__dict__,
                                                "address": 0x00402000})])
    assert a.image_spans[0] in shared
    assert asm.span_refusal(a, section_image(tmp_path), shared) == "SHARED_TAIL"



def test_an_ordinary_span_is_not_refused(tmp_path):
    assert asm.span_refusal(record_in(tmp_path, MARKED), section_image(tmp_path)) is None


def two_section_image(tmp_path, *, second_flags=0x60000020):
    path = section_image(tmp_path)
    data = bytearray(path.read_bytes())
    struct.pack_into("<H", data, 0x86, 2)
    struct.pack_into("<8sIIIIIIHHI", data, 0x178 + 40, b".cold", 0x1000, 0x2000,
                     0x1000, 0x1200, 0, 0, 0, 0, second_flags)
    path.write_bytes(data)
    return path


def test_shared_secondary_span_is_not_ignored(tmp_path):
    row = record_in(tmp_path, MARKED)
    row.image_spans += ((0x402000, 0x402015),)
    assert asm.span_refusal(row, two_section_image(tmp_path),
                            frozenset({row.image_spans[1]})) == asm.Tier.SHARED_TAIL


def test_writable_executable_secondary_span_is_not_ignored(tmp_path):
    row = record_in(tmp_path, MARKED)
    row.image_spans += ((0x402000, 0x402015),)
    assert asm.span_refusal(row, two_section_image(tmp_path, second_flags=0xE0000020)) == asm.Tier.REFUSED


def test_writable_executable_refusal_precedes_other_shared_span(tmp_path):
    row = record_in(tmp_path, MARKED)
    row.image_spans += ((0x402000, 0x402015),)
    assert asm.span_refusal(row, two_section_image(tmp_path, second_flags=0xE0000020),
                            frozenset({row.image_spans[0]})) == asm.Tier.REFUSED


def test_span_entering_writable_executable_section_is_refused(tmp_path):
    row = record_in(tmp_path, MARKED)
    row.image_spans = ((0x401FF0, 0x402015),)
    assert asm.span_refusal(row, two_section_image(tmp_path, second_flags=0xE0000020)) == asm.Tier.REFUSED


@pytest.mark.parametrize("spans", [
    ((0x401000, 0x401000),),
    ((0x401008, 0x401000),),
    ((0x401000, 0x401008), (0x401004, 0x401010)),
    ((0x401000, 0x401008), (0x401000, 0x401008)),
])
def test_invalid_or_self_overlapping_spans_are_refused(tmp_path, spans):
    row = record_in(tmp_path, MARKED)
    row.image_spans = spans
    assert asm.span_refusal(row, section_image(tmp_path)) == asm.Tier.REFUSED


def test_two_ordinary_disjoint_spans_are_not_preemptively_refused(tmp_path):
    row = record_in(tmp_path, MARKED)
    row.image_spans += ((0x402000, 0x402015),)
    assert asm.span_refusal(row, two_section_image(tmp_path)) is None
