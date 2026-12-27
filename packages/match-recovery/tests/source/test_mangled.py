"""Reading an MSVC mangled name far enough to tell overloads apart."""

import pytest

from match_recovery.source.mangled import arity

# The real overload sets this exists for: in each pair the catalogue's
# spelling and what CL emits disagree about the return type, the constness,
# or both - and agree about the COUNT.
FILEMAP = [("?init@Filemap@@QAEHPADH@Z", "?init@Filemap@@QAEPAV1@PBDH@Z", 2),
           ("?init@Filemap@@QAEHPAD@Z", "?init@Filemap@@QAEPAV1@PBD@Z", 1)]


@pytest.mark.parametrize("catalogued,emitted,count", FILEMAP)
def test_the_two_spellings_agree_on_arity(catalogued, emitted, count):
    assert arity(catalogued) == arity(emitted) == count


def test_void_is_no_arguments_not_one():
    assert arity("?start@Time@@QAEHXZ") == 0
    assert arity("?start@Time@@QAEIXZ") == 0


def test_a_wrong_return_type_does_not_move_the_count():
    """`?map_init@@YAXXZ` says void over a body `src/map.cpp` defines as
    `BOOL __cdecl map_init()`."""
    assert arity("?map_init@@YAXXZ") == arity("?map_init@@YAHXZ") == 0


def test_a_back_referenced_argument_still_counts():
    """MSVC never writes the same composite type twice; the catalogue does."""
    written = ("?set_font@Buffer@@QAEHPAVFont@@PAVFont@@PAVFont@@"
               "PAVFont@@@Z")
    assert arity(written) == arity("?set_font@Buffer@@QAEHPAVFont@@000@Z") == 4


def test_a_callback_argument_is_one_argument():
    """`P6AXH@Z` is a function POINTER, not its arguments spilled inline."""
    assert arity("?start@Time@@QAEIP6AXH@ZHII@Z") == 4
    assert arity("?start@Time@@QAEIP6AXHH@ZHHII@Z") == 5


def test_a_static_member_carries_no_cv_code():
    """Reading three characters after the head would swallow the return type
    of every static member and every free function."""
    assert arity("?f@C@@SAXH@Z") == 1        # static: access + convention
    assert arity("?g@@YAXH@Z") == 1          # free function


def test_a_nonstatic_member_does():
    assert arity("?h@C@@QAEXH@Z") == 1


@pytest.mark.parametrize("bad", [
    "", "not a mangled name", "?f@C@@", "??_GAutoSound@@UAEPAXI",
    "?f@C@@ZZZXH@Z",
])
def test_unreadable_names_say_so_rather_than_guess(bad):
    """None means "cannot tell", which every caller treats as ambiguous.
    A tokeniser that guessed would produce a symbol wrong in a NEW way."""
    assert arity(bad) is None


def test_a_constructor_declares_an_arity_like_anything_else():
    """MSVC marks the ABSENCE of a return type with a bare `@` where the
    type would be, and read as a type it made `_types` fail - so every
    `??0`/`??1` name came back None. That is exactly the population where
    arity is needed: a class's constructors are told apart by nothing else,
    and `??0Font@@QAE@XZ` and `??0Font@@QAE@PADHH@Z` are two definitions on
    two lines of one file."""
    assert arity("??0Font@@QAE@XZ") == 0
    assert arity("??0Font@@QAE@PADHH@Z") == 3
    assert arity("??0Text@@QAE@H@Z") == 1
    assert arity("??1Font@@QAE@XZ") == 0


def test_a_method_still_drops_its_return_type():
    """The `@` only stands in for a return type that is absent; where one is
    present it is still the first of the types and still not an argument."""
    assert arity("?on_mouse_move@Win@@QAEXHHIH@Z") == 4
    assert arity("?set_font@Buffer@@QAEHPAVFont@@000@Z") == 4
    assert arity("?close@Text@@QAEXXZ") == 0


@pytest.mark.parametrize("path", [
    "src/unit.cpp", "other/unit.cpp", "unit.cpp", "src/../unit.cpp",
    "src/unit.cpp123", "src/unit.cpp456", r"C:\project\unit.cpp",
])
@pytest.mark.parametrize("encoding", ["EA", "HA", "PADA", "PAEA", "PAGA", "UPayload@1@A", "VBuffer@@A"])
def test_vc6_anonymous_data_keeps_the_entire_encoded_scope(path, encoding):
    from match_recovery.source.mangled import qualified_name
    assert qualified_name("?Global@?%" + path + "@@3" + encoding) == "?%" + path + "::Global"


def test_vc6_anonymous_data_does_not_merge_path_or_nonce_spellings():
    from match_recovery.source.mangled import qualified_name
    paths = ["src/unit.cpp", "other/unit.cpp", "src/../unit.cpp",
             "unit.cpp", "unit.cpp123", "unit.cpp456", r"src\unit.cpp"]
    assert len({qualified_name("?Global@?%" + path + "@@3HA") for path in paths}) == len(paths)


@pytest.mark.parametrize("symbol", [
    "?Global@?%@@3HA", "?Global@?%unit@@3HA", "?Global@?%src/@@3HA",
    "?Global@?%src/unit.cpp@3HA", "?Global@?%src/unit.cpp@@",
    "?Global@?%src/unit.cpp@@3", "?Global@?%src/unit.cpp@@3A",
    "?Global@?%src/unit.cpp@@3@@A", "?Global@?%src/unit.cpp@@3?@@A",
    "?Global@?%src/unit.cpp@@3$@@A", "?Global@?%src/unit.cpp@@30A",
    "?Global@?%src/unit.cpp@@3_NA", "?Global@?%src/unit.cpp@@3DA",
    "?Global@?%src/unit.cpp@@3U@@A", "?Global@?%src/unit.cpp@@3V?@@A",
    "?Global@?%src/unit.cpp@@3H@@A", "?Global@?%src/unit.cpp@@3EPayload@@A",
    "?Global@?%src/unit.cpp@@3UPayload@2@A",
    "?Global@?%src/unit.cpp@@3U?$Payload@H@@A",
    "?Global@?%src/unit.cpp@@3HAjunk", "?Global@?%src/unit.cpp@@3H\nA",
    "?Global@?%src/unit.cpp@@3PAE", "?Global@?%src/unit.cpp@@3PAEAjunk",
    "?Global@?%src/unit.cpp@@3PAG", "?Global@?%src/unit.cpp@@3PAGAjunk",
    "?Global@?%src/unit.cpp@@3PAGZ", "?Global@?%src/unit.cpp@@3PBG A",
    "?Global@?%src/unit.cpp@@3PAD", "?Global@?%src/unit.cpp@@3PADAjunk",
    "?Global@?%src/unit.cpp@@3PAXA", "?Global@?%src/unit.cpp@@3PAG\nA",
    "?Global@?%src/unit.cpp@@3P6AHXZEA", "?Global@?%src/unit.cpp@@3PAU@@A",
    "?Global@?%src/un it.cpp@@3HA", "?Global@?%src/unit%.cpp@@3HA",
    "?Global@?%src/unit.cpp@Outer@@3HA",
    "?Global@Inner@?%src/unit.cpp@@3HA",
    "??$Global@H@?%src/unit.cpp@@3HA",
    "?Global@?$Owner@H@?%src/unit.cpp@@3HA",
    "?Global@?%src/unit.cpp@@2HA",
])
def test_unsupported_anonymous_data_shapes_still_have_no_qualified_name(symbol):
    from match_recovery.source.mangled import qualified_name
    assert qualified_name(symbol) == ""


def test_local_data_block_overload_name_and_trailer_are_distinct():
    from match_recovery.source.mangled import qualified_name
    symbols = [
        "_?saved@?1??work@@YAHHHH@Z@4PAVBuffer@@A",
        "_?saved@?2??work@@YAHHHH@Z@4PAVBuffer@@A",
        "_?saved@?1??work@@YAHMH@Z@4PAVBuffer@@A",
        "_?saved@?1??other@@YAHHHH@Z@4PAVBuffer@@A",
        "_?saved@?1??work@@YAHHHH@Z@4VBuffer@@A",
        "_?saved@?1??work@@YAHHHH@Z@4PAVOther@@A",
    ]
    assert {qualified_name(symbol) for symbol in symbols} == set(symbols)


def test_local_array_reader_accepts_the_retained_real_symbol_shape():
    from match_recovery.source.mangled import qualified_name
    symbol = "_?part_speech@?HL@??parse_string@@YAHPAD0@Z@4QAY0BE@$$CBDA"
    assert qualified_name(symbol) == symbol


@pytest.mark.parametrize("symbol", [
    "?path@?7??exec@Movie@@QAEHPAD@Z@4QBDB",  # missing local-data prefix
    "_?path@?07??exec@Movie@@QAEHPAD@Z@4QBDB",
    "_?path@?7??exec@Movie@@QAEHW@Z@4QBDB",  # unreadable signature
    "_?path@?7??exec@@QAEHPAD@Z@4QBDB",       # no member owner
    "_?path@?7??exec@Movie@@YAHHPAD@Z@4QBDB", # not a member signature
    "_?path@?7??exec@Movie@@QAEHPAD@Z@3QBDB",
    "_?path@?7??exec@Movie@@QAEHPAD@Z@4QBDA",
    "_?path@?7??exec@Movie@@QAEHPAD@Z@4PADB",
    "_?path@?7??exec@Movie@@QAEHPAD@Z@4QBDBextra",
    "_?path@?7??exec@Movie@@QAEHPAD@Z@4QBDB\nextra",
    "_?path@?7???0Movie@@QAE@XZ@4QBDB",       # constructor not covered
    "_?path@?7??exec@?$Movie@H@@QAEHPAD@Z@4QBDB",
])
def test_unsupported_member_local_array_forms_refuse(symbol):
    from match_recovery.source.mangled import qualified_name
    assert qualified_name(symbol) == ""


@pytest.mark.parametrize("symbol", [
    "__real@8@3fff800000000000000", "__real@8@3fff80000000000000000",
    "__real@8@3fff800000000000000z", "__real@4@3fff8000000000000000",
    "__real@8@3fff8000000000000000extra", "_real@8@3fff8000000000000000",
    "_?key@?1??phrase@@YAPADHH@Z@4QBDBextra",
    "_?rates@?1??cost@@YAHHHH@Z@4QBH", "_?dot@?1??save@@YAHPAD@Z@4PAD",
    "_?key@?1??phrase@@YAPADHH@Z@4QBDA",
])
def test_malformed_legacy_array_and_real_data_envelopes_refuse(symbol):
    from match_recovery.source.mangled import qualified_name
    assert qualified_name(symbol) == ""


@pytest.mark.parametrize("symbol", [
    "_?tokens@?AL@??parse_tokens@@YAHPAD0@Z@4QAY0BE@$$CBDA",
    "_?tokens@?HL??parse_tokens@@YAHPAD0@Z@4QAY0BE@$$CBDA",
    "_?tokens@?HL@??parse_tokens@@YAHPAD0@Z@3QAY0BE@$$CBDA",
    "_?tokens@?HL@??parse_tokens@@YAHPAD0@Z@4QAY0BQ@$$CBDA",
    "_?tokens@?HL@??parse_tokens@@YAHPAD0@Z@4QAY1BE@$$CBDA",
    "_?tokens@?HL@??parse_tokens@@YAHPAD0@Z@4QAY0BE$$CBDA",
    "_?tokens@?HL@??parse_tokens@@YAHPAD0@Z@4QAY0BE@$$CBDAextra",
    "?tokens@?HL@??parse_tokens@@YAHPAD0@Z@4QAY0BE@$$CBDA",
    "?tokens@?AL@??parse_tokens@@YAHPAD0@Z@4QAY0BE@$$CBDA",
    "?tokens@?HL??parse_tokens@@YAHPAD0@Z@4QAY0BE@$$CBDA",
    "?tokens@?01??parse_tokens@@YAHPAD0@Z@4QAY0BE@$$CBDA",
])
def test_unsupported_local_char_array_envelopes_refuse(symbol):
    from match_recovery.source.mangled import qualified_name
    assert qualified_name(symbol) == ""
