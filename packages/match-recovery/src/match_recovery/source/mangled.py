"""Reading an MSVC mangled name far enough to tell two overloads apart.

Not a demangler. The one question here is ARITY - how many arguments a name
declares - because that is what distinguishes an overload set when nothing
else does:

    ?init@Filemap@@QAEHPADH@Z     the catalogue's spelling: 2 arguments
    ?init@Filemap@@QAEPAV1@PBDH@Z what CL emits:            2 arguments
    ?init@Filemap@@QAEHPAD@Z                                1 argument

The catalogue is wrong about the return type (`H` against `PAV1@`) AND the
constness (`PAD` against `PBD`), so neither the whole name nor the argument
list matches textually. The COUNT does, on all ten overload sets this tree
has, which is why arity and not equality is what this answers.

WHY THAT IS ENOUGH AND NO MORE. A fuller reader would have to model MSVC's
back-reference tables, and `tools/recovery_symbols.py` records what that
costs: it carries measured bugs about the return type taking no slot, about
a callback's arguments sharing the enclosing table, and about `PAV1@` being
a name back-reference inside a written-out type. Every one of those is a way
to be confidently wrong. Counting types needs the tokeniser but none of the
tables, so this stops there - and returns None wherever it is unsure, which
every caller treats as "cannot tell".
"""

from __future__ import annotations

import re

# One-character argument codes. MSVC never back-references these.
_PRIMITIVE = set("XDCEFGHIJKMNOZ")
# `P`/`Q`/`R`/`S` are pointers, `A`/`B` references; each is followed by a CV
# code and then the type pointed at. `U`/`V`/`T` open a user-defined type.
_INDIRECTION = set("PQRSAB")
_USER_DEFINED = set("UVT")
_FUNCTION_POINTER = "P6"

# `?name@Class@@` or `?name@@` - everything up to the first `@@`, which is
# where the qualifier chain closes. NOT the last: a `PAUSprite@@` argument
# carries one too.
_HEAD = re.compile(r"^\?{1,2}[^@]*@(?:[^@]+@)*@")

# After the head: an access code, then for a NONSTATIC member a CV code, then
# the calling convention. Statics and free functions carry no CV code, so
# reading three characters there would swallow the return type.
_NONSTATIC = set("ABEFIJMNQRUV")
_STATIC = set("CDKLST")


# What a name is BUILT AROUND, under whatever decoration it carries.
# `?name@Class@@...` is named by `name`; `??0Class@@...`, `??1` and friends
# have no name of their own and are named by the CLASS; `_WinMain@16` and
# `@thunk@16` are a plain identifier under stdcall or fastcall decoration.
_IDENTIFIER = re.compile(
    r"^\?\?(?:_[A-Za-z]|[0-9A-Za-z])(?P<ctor>[A-Za-z_]\w*)@"
    r"|^\?(?P<member>[A-Za-z_]\w*)@"
    r"|^[_@]?(?P<plain>[A-Za-z_]\w*?)(?:@\d+)?$")


def identifier(mangled: str) -> str:
    """The name a person would use for this piece, or "".

    A LOOKUP NEEDS THIS because nobody types a mangled name. `WinMain` is
    `_WinMain@16` in this map - stdcall decoration, where the leading
    underscore is not part of the name and a word-boundary match therefore
    misses it - and `Buffer::set_font` is
    `?set_font@Buffer@@QAEHPAVFont@@000@Z`.

    Returns "" rather than guessing when the shape is unrecognised, which
    every caller reads as "cannot tell".
    """
    match = _IDENTIFIER.match((mangled or "").strip())
    if match is None:
        return ""
    return (match.group("ctor") or match.group("member")
            or match.group("plain") or "")


# WHAT `??` INTRODUCES, for the forms this image actually carries. Counted
# across the catalogue: 802 `??__F`, 407 `??__E`, 271 `??_G`, and the plain
# `??0` / `??1` pairs. Operators exist in MSVC's table and do not appear here,
# so they are not guessed at - an unknown form returns "" like everything else
# this module cannot read.
_SPECIAL = {
    "0": "{scope}::{name}",
    "1": "{scope}::~{name}",
    "_G": "{scope}::`scalar deleting destructor'",
    "_E": "{scope}::`vector deleting destructor'",
    "__E": "`dynamic initializer for '{scope}''",
    "__F": "`dynamic atexit destructor for '{scope}''",
}


# VC6 file-scope data in an unnamed namespace carries the source filename as
# an opaque scope component. Keep every path/nonce character: this is name
# reading, not the separate unchanged-replica identity normalization. Limit
# this addition to ordinary data names and the observed global-data prefix;
# E/H scalars, the observed PAD/PAE/PAG pointer spellings, and untemplated
# U/V names cover the evidenced data trailers. These do not distinguish an
# array from a pointer or establish its extent; this reads only the name.
# Unnamed functions, classes and template name heads remain unsupported.
_VC6_ANONYMOUS_DATA = re.compile(
    r"\?(?P<name>[A-Za-z_]\w*)@"
    r"(?P<scope>\?%(?:[A-Za-z]:)?[\\/]?"
    r"(?:[A-Za-z_0-9.-]+[\\/])*[A-Za-z_0-9.-]+\.[A-Za-z_0-9]+)"
    r"@@3(?:[EH]|PA[DEG]|[UV][A-Za-z_]\w*(?:@@|@1@))[ABCD]", re.ASCII)


# VC6 local data uses an additional underscore, a lexical-scope component and
# an entire ordinary cdecl free-function name. The scope component is a
# single decimal digit, the zero form `@`, or the encoded multi-digit form
# `[B-P][A-P]*@`. Recognize the observed class objects, integer scalars,
# and character and integer arrays. This retains the complete
# opaque identity; it does not infer a C++
# expression, class, array extent, or storage lifetime.
_VC6_LOCAL_SCOPE = r"(?:\?[0-9]\?|\?@\?|\?[B-P][A-P]*@\?)"
_VC6_LOCAL_FUNCTION = r"(?P<function>\?[A-Za-z_]\w*@@YA[A-Za-z_0-9@]+Z)"
_VC6_LOCAL_DATA = re.compile(
    r"_\?[A-Za-z_]\w*@" + _VC6_LOCAL_SCOPE + _VC6_LOCAL_FUNCTION +
    r"(?:@4(?:PAV|V)[A-Za-z_]\w*@@A|@4QAY0(?:[0-9]|[A-P]+@)\$\$CBDA"
    r"|@4QB[DH]B|@4PADA|@4PAY0(?:[0-9]|[B-P][A-P]*@)DA|@4[HI]A)", re.ASCII)
# Character arrays and signed integer locals occur inside ordinary
# public thiscall members. Keep this envelope separate: recognizing it does
# not extend the free-function class-object or newer array encodings above.
# The complete enclosing signature is checked by arity before admitting the
# opaque identity. Neither reader resolves a local into a source expression
# or infers the array's bounds, contents or lifetime.
_VC6_MEMBER_LOCAL_DATA = re.compile(
    r"_\?[A-Za-z_]\w*@" + _VC6_LOCAL_SCOPE +
    r"(?P<function>\?[A-Za-z_]\w*@[A-Za-z_]\w*@@QAE[A-Za-z_0-9@]+Z)"
    r"@4(?:QBDB|PADA|HA)", re.ASCII)
# VC6's observed double-constant identity uses an 80-bit hexadecimal spelling.
# Keep it opaque; reading this name neither decodes a value nor proves storage
# bounds, pooling, or which instruction selects it.
_VC6_REAL_DATA = re.compile(r"__real@8@[0-9a-f]{20}", re.ASCII)
# Once a name is followed by the local-scope introducer, malformed encodings
# must not fall through to `_components` and become a partial ordinary name.
_LOCAL_SCOPE_HEAD = re.compile(r"^_?\?[A-Za-z_]\w*@\?(?!\$)", re.ASCII)


def _drop_template_arguments(text: str) -> str | None:
    """`ClassList@@QAE...` for `?$ClassList@VSessionStruct@@@@QAE...`.

    A class-template scope `?$Name@<argument types>@` names the template, not
    an instantiation spelling the source can show; its arguments are skipped
    with the type reader. Unreadable arguments return None.
    """
    out, index = [], 0
    while True:
        start = text.find("?$", index)
        if start < 0:
            out.append(text[index:])
            return "".join(out)
        name_end = text.find("@", start + 2)
        if name_end < 0:
            return None
        out.append(text[index:start] + text[start + 2:name_end + 1])
        cursor = name_end + 1
        while cursor < len(text) and text[cursor] != "@":
            after = _end_of_type(text, cursor)
            if after is None or after <= cursor:
                return None
            cursor = after
        if cursor >= len(text):
            return None
        index = cursor + 1


def _components(text: str) -> list[str] | None:
    """The `@`-separated name pieces before the `@@` that closes them.

    A DIGIT IS A BACK-REFERENCE to a piece already seen, which is how MSVC
    spells a repeated scope. A class-template scope contributes its template
    name. Anything else unrecognised returns None rather than a guess.
    """
    if "?$" in text:
        text = _drop_template_arguments(text)
        if text is None:
            return None
    out: list[str] = []
    for piece in text.split("@"):
        if piece == "":
            return out or None
        if piece.isdigit():
            index = int(piece)
            if index >= len(out):
                return None
            out.append(out[index])
        elif re.match(r"^[A-Za-z_?$][\w?$]*$", piece):
            out.append(piece)
        else:
            return None
    return None                        # never reached the closing `@@`


def qualified_name(mangled: str) -> str:
    """`Palette::get_rgbquad` for `?get_rgbquad@Palette@@QAEHPAURGBQUAD@@HH@Z`.

    STILL NOT A DEMANGLER, and deliberately not: no return type, no argument
    list, no calling convention. Those need MSVC's back-reference tables,
    which the module comment above explains is where confident wrongness
    comes from. A qualified NAME needs only the scope chain, which is
    unambiguous.

    Returns "" when the shape is unrecognised - the same contract as
    `identifier`, and every caller reads it as "cannot tell".
    """
    mangled = (mangled or "").strip()
    if _VC6_REAL_DATA.fullmatch(mangled):
        return mangled
    anonymous_data = _VC6_ANONYMOUS_DATA.fullmatch(mangled)
    if anonymous_data is not None:
        return anonymous_data["scope"] + "::" + anonymous_data["name"]
    local_data = (_VC6_LOCAL_DATA.fullmatch(mangled)
                  or _VC6_MEMBER_LOCAL_DATA.fullmatch(mangled))
    if local_data is not None and arity(local_data["function"]) is not None:
        return mangled
    if _LOCAL_SCOPE_HEAD.match(mangled):
        # A missing underscore must not fall through to the ordinary scope
        # reader, which would discard the enclosing overload and data trailer.
        return ""
    if not mangled.startswith("?"):
        # `_WinMain@16` and `@thunk@16` are decoration, not mangling.
        return identifier(mangled)
    if mangled.startswith("??"):
        for code in sorted(_SPECIAL, key=len, reverse=True):
            if not mangled.startswith("??" + code):
                continue
            pieces = _components(mangled[2 + len(code):])
            if not pieces:
                return ""
            # `??0Inner@Outer@@` is `Outer::Inner::Inner`: the scope chain
            # reads outermost-first, and a constructor repeats the innermost
            # piece as its own name.
            scope = "::".join(reversed(pieces))
            return _SPECIAL[code].format(scope=scope, name=pieces[0])
        return ""
    pieces = _components(mangled[1:])
    if not pieces:
        return ""
    return "::".join(reversed(pieces))


def _end_of_type(text: str, index: int) -> int | None:
    """The index just past ONE encoded type, or None if unrecognised."""
    if index >= len(text):
        return None
    if text[index:index + 2] == _FUNCTION_POINTER:
        # `P6<conv><return><arguments>@Z`, closing `XZ` when there are none.
        after = _end_of_type(text, index + 3)
        if after is None:
            return None
        if text[after:after + 2] == "XZ":
            return after + 2
        while after < len(text) and text[after] != "@":
            after = _end_of_type(text, after)
            if after is None:
                return None
        return after + 2 if text[after:after + 2] == "@Z" else None
    while index < len(text) and text[index] in _INDIRECTION:
        if text[index:index + 2] == _FUNCTION_POINTER:
            return _end_of_type(text, index)          # a POINTER to one
        index += 1                                   # P, PA, PAP, AAV ...
        if index < len(text) and text[index] in "ABCD":
            index += 1                               # the CV code
    if index >= len(text):
        return None
    code = text[index]
    if code.isdigit():                               # already back-referenced
        return index + 1
    if code in _USER_DEFINED:
        if text[index + 1:index + 2].isdigit():
            # `PAV1@`: the type is written out but its NAME is a
            # back-reference, so it closes on ONE `@`.
            return index + 3 if text[index + 2:index + 3] == "@" else None
        close = text.find("@@", index)
        return close + 2 if close != -1 else None
    if code in _PRIMITIVE:
        return index + 1
    if code == "_":                                  # _J, _K, _N, _W
        return index + 2
    return None


def _types(text: str) -> list[str] | None:
    """`text` split into whole encoded types, or None if it does not."""
    out, index = [], 0
    while index < len(text):
        end = _end_of_type(text, index)
        if end is None:
            return None
        out.append(text[index:end])
        index = end
    return out


def arity(mangled: str) -> int | None:
    """How many arguments `mangled` declares, or None if it cannot be read.

    `X` alone is `void`, which is no arguments rather than one of them.
    """
    mangled = (mangled or "").strip()
    head = _HEAD.match(mangled)
    if head is None or not mangled.endswith("Z"):
        return None
    tail = mangled[head.end():]
    if not tail:
        return None
    access = tail[0]
    if access in _NONSTATIC:
        skip = 3                       # access, CV, convention
    elif access in _STATIC or access == "Y":
        skip = 2                       # access, convention
    else:
        return None
    body = tail[skip:-1]               # drop the trailing `Z`
    if body.endswith("@"):             # `@Z` closes an argument list
        body = body[:-1]
    # A CONSTRUCTOR OR DESTRUCTOR HAS NO RETURN TYPE, and MSVC marks the
    # absence with a bare `@` where the type would be: `??0Font@@QAE@XZ` is
    # `QAE` then `@` then the arguments. Read as a return type, that `@`
    # made `_types` fail and every `??0`/`??1` name came back None - which
    # is exactly the population where arity is needed, because a class's
    # constructors are distinguished by nothing else. `??0Font@@QAE@XZ` and
    # `??0Font@@QAE@PADHH@Z` are two definitions on two lines of one file.
    returns = True
    if body.startswith("@"):
        body, returns = body[1:], False
    types = _types(body)
    if types is None or not types:
        return None
    arguments = types[1:] if returns else types
    if arguments == ["X"]:
        return 0                       # `void` is no arguments
    return len(arguments)


# SIGNATURE PARTS, for one question only: does a corrected emitted symbol
# differ from the current one in nothing but return type, calling convention
# or static storage? Still not a demangler. The argument list is compared as
# text, which is sound only when the return types put no NAME into MSVC's
# name back-reference table (and no callback argument into the argument
# table): a written-out `PAVFoo@@` return shifts every later `V2@` in the
# arguments. Those returns are reported as unsound, never compared.
_MEMBER_ACCESS = {**{code: "private" for code in "ABCDEF"},
                  **{code: "protected" for code in "IJKLMN"},
                  **{code: "public" for code in "QRSTUV"}}
_MEMBER_KIND = ("normal", "normal", "static", "static", "virtual", "virtual")
_CONVENTIONS = {"A": "__cdecl", "C": "__pascal", "E": "__thiscall",
                "G": "__stdcall", "I": "__fastcall"}
# A return type whose spelling enters nothing into either back-reference
# table: primitives and pointer/reference chains to primitives or to an
# already-numbered name, optionally as a by-value `?A` class return.
_TABLE_NEUTRAL_RETURN = re.compile(
    r"(?:\?[AB])?(?:[PQRSAB][ABCD])*(?:[XDCEFGHIJKMNOZ]|_[A-Z]|[UVT][0-9]@)")
_PLAIN_DECORATION = re.compile(
    r"(?P<prefix>[_@]?)(?P<name>[A-Za-z_$][\w$]*?)(?:@(?P<bytes>\d+))?")


def signature_parts(mangled: str) -> dict | None:
    """Split a decorated function name into comparable parts, or None.

    Unknown forms (templates, operators other than the special members,
    far/based members, thunks, data) return None, which callers must read as
    "cannot tell", never as "equal".
    """
    mangled = (mangled or "").strip()
    if not mangled.startswith("?"):
        plain = _PLAIN_DECORATION.fullmatch(mangled)
        if plain is None:
            return None
        prefix, size = plain["prefix"], plain["bytes"]
        if prefix == "@":
            if size is None:
                return None
            convention = "__fastcall"
        elif size is not None:
            if prefix != "_":
                return None
            convention = "__stdcall"
        else:
            convention = "__cdecl" if prefix == "_" else "undecorated"
        return {"form": "c", "qualified": plain["name"], "access": "global",
                "kind": "global", "this_cv": None, "convention": convention,
                "returns": None, "return_neutral": True,
                "parameters": None if size is None else f"@{size}"}
    if "?$" in mangled:
        return None
    head = _HEAD.match(mangled)
    qualified = qualified_name(mangled)
    if head is None or not qualified or not mangled.endswith("Z"):
        return None
    tail = mangled[head.end():]
    if len(tail) < 3:
        return None
    code, index = tail[0], 1
    if code == "Y":
        access, kind = "global", "global"
    elif code in _MEMBER_ACCESS:
        offset = "ABCDEFIJKLMNQRSTUV".index(code) % 6
        if offset % 2:
            return None                 # far members: not this toolchain
        access, kind = _MEMBER_ACCESS[code], _MEMBER_KIND[offset]
    else:
        return None
    this_cv = None
    if kind in ("normal", "virtual"):
        this_cv = tail[index]
        if this_cv not in "ABCD":
            return None
        index += 1
    convention = _CONVENTIONS.get(tail[index])
    if convention is None:
        return None
    index += 1
    if tail[index:index + 1] == "@":
        returns, after = "", index + 1          # constructor/destructor
    else:
        start = index
        if tail[index:index + 2] in ("?A", "?B"):
            index += 2
        after = _end_of_type(tail, index)
        if after is None:
            return None
        returns = tail[start:after]
    parameters = tail[after:]
    if not parameters or arity(mangled) is None:
        return None
    return {"form": "c++", "qualified": qualified, "access": access, "kind": kind,
            "this_cv": this_cv, "convention": convention, "returns": returns,
            "return_neutral": returns == "" or bool(_TABLE_NEUTRAL_RETURN.fullmatch(returns)),
            "parameters": parameters}


# Differences a signature correction may make without an explicit identity
# override. `kind` only between ordinary and static members; `this_cv` only
# as the consequence of that change (a static member has no `this`).
CORRECTABLE_PARTS = ("returns", "convention", "kind")


def signature_differences(old: str, new: str) -> dict:
    """Classify how `new` differs from `old`.

    Returns {"parts": [...changed part names...], "identity": [...changes
    outside return type / convention / static storage...], "readable": bool}.
    An unreadable or table-unsound pair reports everything as an identity
    difference so that only an explicit override can accept it.
    """
    left, right = signature_parts(old), signature_parts(new)
    if left is None or right is None:
        return {"readable": False, "parts": [], "identity": ["unreadable decoration"]}
    parts = [key for key in ("form", "qualified", "access", "kind", "this_cv", "convention",
                             "returns", "parameters") if left[key] != right[key]]
    identity = [key for key in parts if key not in CORRECTABLE_PARTS + ("this_cv",)]
    if "kind" in parts and {left["kind"], right["kind"]} != {"normal", "static"}:
        identity.append("kind")
    if "this_cv" in parts and "kind" not in parts:
        identity.append("this_cv")
    if ("returns" in parts and not (left["return_neutral"] and right["return_neutral"])
            and "parameters" not in identity):
        # The argument text cannot be trusted to mean the same types.
        identity.append("parameters")
    if (left["form"] == right["form"] == "c" and "parameters" in parts
            and None in (left["parameters"], right["parameters"])):
        # Only stdcall/fastcall C decorations carry an argument size, so a
        # convention change from or to cdecl reveals no argument change.
        identity.remove("parameters")
    return {"readable": True, "parts": parts, "identity": sorted(set(identity))}
