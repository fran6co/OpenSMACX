"""The read -> write -> read loop.

Synthetic fixtures exercise the annotation grammar without a project checkout.
The application's integration suite separately checks its complete source tree.
"""

from pathlib import Path

import ast
import sys

import pytest

from match_recovery import source as source_records

from match_recovery.source import DecompilationState, Mode, State, function_line, grammar, read_text, reader


FIXTURE = Path("fixture.cpp")


def record(address, line, mode=Mode.BODY, state=State.IMPLEMENTED,
           name="", spans=(), **kwargs):
    return DecompilationState(address=address, mode=mode, state=state,
                              path=FIXTURE, line=line, name=name,
                              image_spans=spans, **kwargs)


# ------------------------------------------------------------- round trips

BODY = """// ORIGINAL: 0x00401000
void __cdecl f() {
    return;
}
"""


def test_comment_closer_in_a_string_does_not_invent_a_region_opener():
    text = ('// ORIGINAL: 0x00401000 ?f@@YAHXZ 0x00401000-0x00401006\n'
            'const char *label = "*/";\nint f() { return 0; }\n')
    row, = read_text(text, FIXTURE)
    assert not row.extract_error
    assert row.region == text


def test_extraction_does_not_borrow_braces_from_an_unterminated_comment():
    text = ('/*\n// ORIGINAL: 0x00401000 ?f@@YAHXZ 0x00401000-0x00401006\n'
            'not code: int f() { return 0; }\n')
    row, = read_text(text, FIXTURE)
    assert row.extract_error and not row.region


@pytest.mark.parametrize("between,close", [
    ("*/\n/*\n// ", "\n*/"),
    ("*/ /*\n// ", "\n*/"),
    ("*/\n/* ", " */"),
    ("*/\n// ", ""),
    ("*/ /* ", " */"),
    ("*/ // ", ""),
])
def test_missing_header_homed_body_cannot_borrow_next_annotation(between, close):
    text = ("/*\n// ORIGINAL: 0x00401000 ?f@@YAHXZ 0x00401000-0x00401006 BYTE_EXACT\n"
            "// body src/inline.h\nProse: f() { return 0; }\n"
            + between + "ORIGINAL: 0x00401010 ?g@@YAHXZ 0x00401010-0x00401016"
            + close + "\nint g() { return 1; }\n")
    first, second = read_text(text, FIXTURE)
    assert not first.extract_error and not first.region
    assert first.body == "src/inline.h" and first.byte_exact
    assert not second.extract_error
    assert second.region.endswith("int g() { return 1; }\n")


def test_missing_body_in_line_comments_cannot_borrow_next_annotation():
    text = ("// ORIGINAL: 0x00401000 ?f@@YAHXZ 0x00401000-0x00401006\n"
            "// ORIGINAL: 0x00401010 ?g@@YAHXZ 0x00401010-0x00401016\n"
            "int g() { return 1; }\n")
    first, second = read_text(text, FIXTURE)
    assert first.extract_error and not first.region
    assert not second.extract_error
    assert second.region.endswith("int g() { return 1; }\n")


# ------------------------------------------- write trusts the records it gets

# ------------------------------------------------- remove is a statement


# ----------------------------------------------------------------- refusals


def test_a_line_number_is_1_based_and_the_record_says_so():
    """Refused at construction, not at the two entry points that remembered
    to ask: `lines[line - 1]` on a zero silently addresses the LAST line, so
    a record that could do that must not exist in the first place."""
    with pytest.raises(ValueError, match="1-based"):
        record(0x409000, line=0)
    with pytest.raises(ValueError, match="1-based"):
        record(0x409000, line=-1)


# ------------------------------------------------- new annotations: insert


# ----------------------------------------------------- function_line

FIND_ME = """// a line comment mentioning find_me( in prose
/* find_me( inside a block comment
   still inside */
void find_me(int a);

void caller() {
    find_me(1);
    if (find_me(2)) {
        other();
    }
}

void find_me(int a) {
    const char *s = "find_me( in a string";
}
"""


def test_function_line_skips_comments_calls_and_declarations():
    assert function_line(FIND_ME, "find_me") == 13


QUALIFIED = """int StringStruct::close(int x) {
    return 0;
}

BasePop::BasePop() {
    init();
}
"""


def test_function_line_finds_members_and_constructors():
    assert function_line(QUALIFIED, "StringStruct::close") == 1
    assert function_line(QUALIFIED, "BasePop::BasePop") == 5


def test_function_line_refuses_ambiguity_and_absence():
    two = "void dup() {\n}\nvoid dup() {\n}\n"
    with pytest.raises(ValueError, match="2 definitions"):
        function_line(two, "dup")
    with pytest.raises(ValueError, match="0 definitions"):
        function_line(two, "absent")


# ------------------------------------------------------------- the loop




# ------------------------------------------------------- the layering check


def test_layering_accepts_the_package_as_it_stands():
    assert layering() >= 5


def test_layering_refuses_a_reader_that_grows_a_dependency(tmp_path):
    """The check has teeth: a stdlib-only reader importing capstone fails.

    Written because a check nobody has seen fail is a comment. This is the
    exact edit the rule exists to stop - `reader` reaching for something that
    must be installed - and it must be reported, not tolerated.
    """
    (tmp_path / "reader.py").write_text("import capstone\n")
    with pytest.raises(AssertionError, match="standard library"):
        layering(tmp_path)


def test_layering_refuses_an_undeclared_dependency(tmp_path):
    """A module outside the reader set still may not import anything it likes."""
    (tmp_path / "asm.py").write_text("import pefile\n")
    with pytest.raises(AssertionError, match="_MAY_IMPORT"):
        layering(tmp_path)


def test_layering_allows_what_it_declares(tmp_path):
    (tmp_path / "asm.py").write_text("import capstone\nimport struct\n")
    assert layering(tmp_path) == 1


# ------------------------------------------- what `python -m decomp` was
#
# These were `decomp/__main__.py`, run as `uv run python -m decomp`. Every
# one of them is an assertion about the package, and this module already
# imported three of them - a test suite reaching into an entry point for its
# own checks, which is the wrong way round. There is one way to run the
# package's checks now, and it is the one that was always running them.



# WHAT EACH MODULE MAY IMPORT, and the reason the table exists rather than a
# sentence in `pyproject.toml`. The package used to claim it was standard
# library throughout; `asm` disassembles, so that claim was already false and
# capstone is a declared dependency now. The invariant worth keeping is
# NARROWER and is the one people actually rely on: reading an annotation costs
# nothing but Python. A promise nobody checks decays into a comment; this is
# the check.
_STDLIB_ONLY = ("model", "grammar", "reader", "writer")
# `calls` reads the operands capstone decoded, so it needs the same
# dependency for the type constants and nothing else.
_MAY_IMPORT = {"asm": frozenset({"capstone"}),
               "eh_regions": frozenset({"capstone"}),
               "calls": frozenset({"capstone"})}


def layering(root: Path | None = None) -> int:
    """Every module's module-level imports, held to what it may depend on.

    Returns the number of modules checked. Two rules, and the second is the
    one that keeps the first honest.

    WHAT a module may import comes from `_MAY_IMPORT`, with the readers held
    to the standard library so that reading an annotation needs nothing
    installed.

    WHERE it may import it is: at module level, always. A lazy import is a
    dependency that does not show up in the import block, so it escapes the
    rule above and moves its own failure from startup into the middle of a
    measurement - `asm` hid capstone in `_disasm` for exactly as long as the
    package claimed to be standard library throughout. Declared dependencies
    are imported like anything else.
    """
    checked = 0
    root = root or Path(source_records.__file__).resolve().parent
    for path in sorted(root.glob("*.py")):
        module = path.stem
        if module == "__main__":
            continue
        allowed = _MAY_IMPORT.get(module, frozenset())
        tree = ast.parse(path.read_text())
        top = {id(node) for node in ast.walk(tree)
               if isinstance(node, (ast.Import, ast.ImportFrom))
               and any(node is child for child in tree.body)}
        for node in ast.walk(tree):
            if not isinstance(node, (ast.Import, ast.ImportFrom)):
                continue
            assert id(node) in top, (
                f"{path.name} line {node.lineno} imports inside a function; "
                f"every import in this package belongs at module level, so "
                f"that what a module costs to import is what it says it does")

            if isinstance(node, ast.Import):
                roots = [alias.name.split(".")[0] for alias in node.names]
            elif isinstance(node, ast.ImportFrom):
                if node.level:            # `from .model import ...`
                    continue
                roots = [(node.module or "").split(".")[0]]
            else:
                continue
            for name in roots:
                if name in sys.stdlib_module_names or name in allowed:
                    continue
                assert module not in _STDLIB_ONLY, (
                    f"{path.name} imports {name!r} at module level; "
                    f"{module} is one of the readers and must stay standard "
                    f"library so that reading an annotation needs nothing "
                    f"installed")
                raise AssertionError(
                    f"{path.name} imports {name!r} at module level, which "
                    f"_MAY_IMPORT does not allow for {module}")
        checked += 1
    assert checked, "no modules checked - the glob found nothing"
    return checked


def test_a_body_fact_must_name_a_path_not_a_word():
    """`FACT_LINE`'s own comment records this lesson for `calls`: a wrapped
    sentence re-flowed onto its own line begins `// ` plus a word, and the
    key alone cannot tell prose from a fact. `body needs.` is one token and
    is the tail of a sentence in src/recovered/units/005e8fa5.cpp."""
    prose = reader.read_text(
        "// ORIGINAL: 0x00401000 ?f@@YAXXZ 0x00401000-0x00401008\n"
        "// body needs.\n", Path("x.cpp"))
    assert prose[0].body == ""
    real = reader.read_text(
        "// ORIGINAL: 0x00401000 ?f@@YAXXZ 0x00401000-0x00401008\n"
        "// body      src/thing.h\n", Path("x.cpp"))
    assert real[0].body == "src/thing.h"


# ------------------------------------------------- qualified_name

@pytest.mark.parametrize("mangled, expected", [
    ("?get_rgbquad@Palette@@QAEHPAURGBQUAD@@HH@Z", "Palette::get_rgbquad"),
    ("?init_class@Win@@SAHPAD@Z", "Win::init_class"),
    ("??0Buffer@@QAE@XZ", "Buffer::Buffer"),
    ("??1Buffer@@QAE@XZ", "Buffer::~Buffer"),
    ("??0Inner@Outer@@QAE@XZ", "Outer::Inner::Inner"),
    ("??1Inner@Outer@@QAE@XZ", "Outer::Inner::~Inner"),
    ("??_GBuffer@@UAEPAXI@Z", "Buffer::`scalar deleting destructor'"),
    ("??__Eg_PALETTE1@@YAXXZ", "`dynamic initializer for 'g_PALETTE1''"),
    ("??__FTxt@@YAXXZ", "`dynamic atexit destructor for 'Txt''"),
    ("?f@A@B@@QAEXXZ", "B::A::f"),
    ("_WinMain@16", "WinMain"),
    ("sub_628180", "sub_628180"),
])
def test_qualified_name_reads_the_scope_chain(mangled, expected):
    from match_recovery.source.mangled import qualified_name
    assert qualified_name(mangled) == expected


@pytest.mark.parametrize("mangled", [
    "??2@YAPAXI@Z",          # operator new: a form this image does not carry
    "?1bad@@YAXXZ",          # a piece that is neither a name nor a digit
    "",
])
def test_qualified_name_says_it_cannot_tell(mangled):
    """The module's contract everywhere: "" rather than a guess. MSVC's
    operator table is real and simply does not appear in this image, so
    inventing entries for it would be untested code that reads as fact."""
    from match_recovery.source.mangled import qualified_name
    assert qualified_name(mangled) == ""
