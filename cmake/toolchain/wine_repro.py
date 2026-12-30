"""Fail-closed VC6 reproducibility policy, shared by build and measurements.

This is project compiler interaction, not a recovery verdict. /Brepro removes
the time-seeded namespace nonce but also changes predefined macros. Three fresh
preprocessing passes must preserve source-visible text before it may be used.
They run concurrently; an input modified after they start refuses.
"""

from concurrent.futures import ThreadPoolExecutor
from contextlib import contextmanager
from dataclasses import dataclass, field
import hashlib
import os
from pathlib import Path
import re
import tempfile
import time


ROOT_OPTION = "--repro-root="
# VC6 orders some COMDATs by the lengths of the paths it is given: renaming a
# folder or moving the compiler reorders functions in about 40 objects. The
# original's paths are unknown, so every compile sees these fixed names
# instead of the real ones. Changing a length here can change the executable.
VIEW_NAMES = {"libs/jackal": "src/jackal", "libs/caviar": "src/caviar", "libs/uv": "src/uv",
              "libs/zlib": "src/vendor/zlib-1.0.2", "game": "src"}
# Blocks of assembly in files of their own. VC6 sees them beside the file that
# includes them: one more folder to search would change the order as well.
BLOCKS = {"libs/jackal/assembly": "src/jackal", "libs/uv/assembly": "src/uv", "game/assembly": "src"}
VIEW_NAMES = {**BLOCKS, **VIEW_NAMES}
SDK_NAME = "sdkinc"


# These files are part of the libraries, but the order holds only when VC6 finds
# them in the folder it searches first.
VIEW_FILES = {
    "cmake/vc6-include/vc6_compat.h": "src/vc6_compat.h",
    **{f"libs/caviar/{name}.h": f"src/{name}.h" for name in (
        "caviar_projection", "caviar_projection_state", "caviar_render_types")},
    **{f"libs/jackal/{name}.cpp": f"src/{name}.cpp" for name in (
        "gamma", "multidebug", "sound", "sounddevice", "stringstruct")},
    **{f"libs/jackal/{name}.h": f"src/{name}.h" for name in (
        "apopup", "caviar", "crt_random", "gamma", "general", "header_io", "labels", "midi", "multidebug",
        "name_table", "popup", "rectangle_operations", "sound", "sounddevice", "stdafx", "string_table",
        "strings", "table_storage", "time", "vector", "voice", "wave", "wave_device", "word_state")}}
SEARCHED_FIRST = "cmake/vc6-include", "game"


def _view_name(relative):
    name = relative.as_posix()
    if name in VIEW_FILES:
        return VIEW_FILES[name]
    for real, fixed in VIEW_NAMES.items():
        if relative.is_relative_to(real):
            return (Path(fixed) / relative.relative_to(real)).as_posix()
    return name


def _link_view(root, view):
    """Quoted includes can reach siblings outside the /I list, so link everything."""
    divided = {parent.as_posix() for name in (*VIEW_NAMES, *VIEW_FILES) for parent in Path(name).parents}
    shared = {parent.as_posix() for name in (*VIEW_NAMES.values(), *VIEW_FILES.values())
              for parent in Path(name).parents}

    def link(folder):
        for child in folder.iterdir():
            relative = child.relative_to(root)
            target = view / _view_name(relative)
            if child == view:
                continue
            if child.is_dir() and (relative.as_posix() in BLOCKS or relative.as_posix() in divided
                                   or _view_name(relative) in shared):
                link(child)
            else:
                target.parent.mkdir(parents=True, exist_ok=True)
                target.symlink_to(child)

    link(root)

_PATH_OPTIONS = ("/Fo", "/Fd", "/Fa", "/Fe", "/FI", "/I")
_OUTPUT_OPTIONS = ("/Fo", "/Fd", "/Fa", "/Fe")
# Creating a precompiled header changes where VC6 emits some functions. The
# file has no /Fp name, so it stays in the private directory of one compile and
# no later compile can read it. Using one (/Yu, /YX) would hide its inputs.
_CREATED_PCH = re.compile(r"/Yc[A-Za-z0-9_]+\.h")
_LINE = re.compile(rb'^[ \t]*#line[ \t]+[0-9]+[ \t]+"((?:[^"\\]|\\[\\"])*)"[ \t]*\r?\n?$')


_INLINE_OVERRIDE_WARNING = (
    b"Command line warning D4025 : overriding '/Ob2' with '/Ob1'\r\n")
_DEBUG_INLINE_OVERRIDE_WARNING = (
    b"Command line warning D4025 : overriding '/Ob0' with '/Ob1'\r\n")
_SEPARATE_VALUE_OPTIONS = frozenset(
    option.lower() for option in (
        *_PATH_OPTIONS, "/D", "/U", "/Tc", "/Tp", "/Fp", "/Fi",
        "/Fr", "/FR", "/F", "/wd", "/we", "/wo", "/Zm"))


def _explicit_inline_override_warning(arguments):
    """Bind each observed D4025 diagnostic to its exact ordered argv pair."""
    inline = []
    iterator = iter(arguments)
    for raw in iterator:
        word = "/" + raw[1:] if raw.startswith("-") else raw
        if word.lower() in _SEPARATE_VALUE_OPTIONS:
            next(iterator, None)
            continue
        if word.lower().startswith("/ob"):
            inline.append(word)
    return {("/Ob2", "/Ob1"): _INLINE_OVERRIDE_WARNING,
            ("/Ob0", "/Ob1"): _DEBUG_INLINE_OVERRIDE_WARNING}.get(tuple(inline))


def preprocessing_stderr_is_expected(stderr: bytes, source_name: str,
                                     arguments) -> bool:
    """Allow empty/filename-only stderr and measured, option-bound overrides.

    Compiler diagnostics are machine output: accepted forms are byte-exact and
    deliberately do not normalize line endings or whitespace.
    """
    if stderr == b"":
        return True
    filename = os.fsencode(source_name)
    echo = filename + b"\r\n"
    if stderr in (echo, filename + b"\n"):
        return True
    warning = _explicit_inline_override_warning(arguments)
    if warning is None:
        return False
    return stderr in (warning, warning + echo)


def _path(value, cwd):
    if len(value) > 1 and value[1] == ":":
        if value[0].lower() != "z":
            raise ValueError("reproducible compilation supports POSIX or Wine Z: paths only")
        value = value[2:].replace("\\", "/")
    path = Path(value)
    return path if path.is_absolute() else cwd / path


def _preprocess_arguments(arguments):
    return [word for word in arguments if word not in ("/c", "-c")
            and not word.startswith(_OUTPUT_OPTIONS) and not _CREATED_PCH.fullmatch(word)] + ["/E"]


def _preprocessed(data, cwd):
    """Strip only parsed line metadata; never rewrite code/literal filenames."""
    text, files = [], set()
    for line in data.splitlines(keepends=True):
        match = _LINE.fullmatch(line)
        if match:
            name = re.sub(rb'\\([\\"])', rb'\1', match[1])
            path = _path(os.fsdecode(name).replace("\\", "/"), cwd)
            if not path.is_file():
                raise ValueError("unobserved preprocessor file: " + str(path))
            files.add(path)
        elif line.lstrip().startswith(b"#line"):
            raise ValueError("unsupported preprocessor line metadata: " + repr(line[:240]))
        else:
            text.append(line)
    if not files:
        raise ValueError("preprocessor supplied no observed input files")
    return b"".join(text), files


def _snapshot(files):
    return {str(path): (str(path.resolve()), hashlib.sha256(path.read_bytes()).hexdigest())
            for path in files}


def _configuration(tool, arguments):
    roots = [word[len(ROOT_OPTION):] for word in arguments if word.startswith(ROOT_OPTION)]
    if not roots:
        return None
    if tool != "cl" or len(roots) != 1 or not roots[0]:
        raise ValueError("one explicit reproducible source root is supported only for cl")
    root = Path(roots[0])
    if not root.is_absolute() or root.resolve() != root or not root.is_dir():
        raise ValueError("reproducible source root must be a canonical absolute directory")
    if any(value for key, value in os.environ.items() if key.upper() in ("CL", "_CL_")):
        raise ValueError("reproducible compilation refuses implicit CL options")
    return root, [word for word in arguments if not word.startswith(ROOT_OPTION)]


def preprocessing_probe(tool, arguments):
    """IDE /E probes observe the ordinary compiler, not reproducible objects.

    Keep their cwd, external temporary source and macros intact. /Be and /Bd
    are diagnostic switches used by IDEs; opaque compiler forwarding and file
    outputs are not a preprocessing-only escape from the object guard.
    """
    configured = _configuration(tool, arguments)
    if configured is None:
        return None
    _, ordinary = configured
    # A standalone /I or /D consumes its next word: '/I /E' must not be
    # mistaken for preprocessing and let an ordinary compile escape its guard.
    # Classify the actual forwarded argv, after removing wrapper metadata.
    words = []
    iterator = iter(ordinary)
    valued = (*_PATH_OPTIONS, "/D", "/U", "/Tc", "/Tp", "/Fp", "/Fi",
              "/Fr", "/FR", "/F", "/wd", "/we", "/wo", "/Zm")
    for raw in iterator:
        word = "/" + raw[1:] if raw.startswith("-") else raw
        words.append(word)
        if word in valued:
            next(iterator, None)
    if not any(word in ("/E", "/EP") for word in words) or "/c" in words:
        return None
    for raw in ordinary:
        word = "/" + raw[1:] if raw.startswith("-") else raw
        if (word.startswith(("/Y", "/Fp", "/Fo", "/Fd", "/Fa", "/Fe", "/Fi", "/Fr", "/FR", "/d", "@"))
                or (word.startswith("/B") and word not in ("/Be", "/Bd"))
                or word in ("/P", "/link", "/Zs")):
            raise ValueError("unsupported preprocessing probe option: " + raw)
    return ordinary


@dataclass
class ReproducibleCompile:
    root: Path
    cwd: Path
    source: Path
    original: list[str]
    stable: list[str]
    inputs: dict = field(default_factory=dict)

    @classmethod
    def read(cls, tool, arguments, cwd):
        configured = _configuration(tool, arguments)
        if configured is None:
            return None
        root, arguments = configured
        if not any(word in ("/c", "-c") for word in arguments):
            raise ValueError("reproducible compilation requires compile-only /c")
        stable, original, sources = [], [], []
        iterator = iter(arguments)
        for raw in iterator:
            word = "/" + raw[1:] if raw.startswith("-") else raw
            if _CREATED_PCH.fullmatch(raw):
                original.append(raw)
                stable.append(raw)
                continue
            if word.startswith(("/Y", "/Fp", "/B", "/d", "/Fi", "/Tc", "/Tp", "/Fr", "/FR", "@")) or word in ("/E", "/EP", "/P", "/Zi", "/ZI", "/link", "/F", "/Zs"):
                raise ValueError("unsupported reproducible compiler option: " + raw)
            prefix = next((part for part in _PATH_OPTIONS if word.startswith(part)), None)
            if prefix:
                value = word[len(prefix):] or next(iterator, "")
                if not value:
                    raise ValueError("missing compiler path argument: " + word)
                resolved = str(_path(value, cwd).absolute())
                original.append(prefix + value)
                stable.append(prefix + resolved)
            elif Path(raw).suffix.lower() in (".cpp", ".c", ".cxx") and _path(raw, cwd).is_file():
                source = _path(raw, cwd)
                if source.resolve() != source or not source.is_relative_to(root):
                    raise ValueError("reproducible source must be canonical and inside its explicit root")
                sources.append(source)
                original.append(raw)
                stable.append(source.relative_to(root).as_posix())
            elif not raw.startswith(("/", "-")):
                raise ValueError("unsupported reproducible compiler input: " + raw)
            else:
                original.append(raw)
                stable.append(raw)
        if len(sources) != 1 or not any(word.startswith("/Fo") for word in stable):
            raise ValueError("reproducible compilation requires one source and an explicit object output")
        return cls(root, cwd, sources[0], original, stable)

    @contextmanager
    def vc6_directory(self, sdk_include=None):
        """Keep VC6's absolute input path lengths independent of the checkout.

        Even with identical relative argv, changing the length of the current
        directory changes weak symbol and COMDAT ordering in e.g. apopup.cpp.
        Give each invocation a private, fixed-width view of the same inputs.
        Outputs stay absolute and depfiles use the ordinary preprocessing pass.
        """
        stable = []
        for word in self.stable:
            if word == self.source.relative_to(self.root).as_posix():
                word = _view_name(Path(word))
            elif word == "/I" + str(self.root / SEARCHED_FIRST[0]):
                stable += ["/I" + _view_name(Path(folder)) for folder in SEARCHED_FIRST]
                continue
            elif word in ("/I" + str(self.root / SEARCHED_FIRST[1]), "/I" + str(self.root / "libs")):
                continue  # already there; the view shows the libraries inside the game folder
            elif word in ["/I" + str(self.root / folder) for folder in BLOCKS]:
                continue
            elif sdk_include is not None and word == "/I" + str(sdk_include):
                word = "/I" + SDK_NAME
            elif word.startswith("/I") and Path(word[2:]).is_relative_to(self.root):
                relative = Path(word[2:]).relative_to(self.root)
                if relative.parts and ".." not in relative.parts:
                    word = "/I" + _view_name(relative)
            elif word.startswith("/FI"):
                # CL searches the source directory then /I for forced headers.
                # An absolute spelling would bypass #pragma once through the alias.
                folders = [Path(other[2:]) for other in self.stable if other.startswith("/I" + str(self.root))
                           and Path(word[3:]).is_relative_to(other[2:])]
                if folders:
                    word = "/FI" + Path(word[3:]).relative_to(max(folders, key=lambda path: len(path.parts))).as_posix()
            stable.append(word)
        with tempfile.TemporaryDirectory(dir="/tmp", prefix="vc6-build") as directory:
            view = Path(directory)
            _link_view(self.root, view)
            if sdk_include is not None:
                (view / SDK_NAME).symlink_to(sdk_include)
            yield view, ["/I" + str(view / SDK_NAME) if word == "/I" + SDK_NAME else word for word in stable]

    def verify(self, preprocess, *, parse_preprocessed=_preprocessed, view=None,
               stable_options=("/Brepro",)):
        """The callback receives argv/cwd and returns unmodified stdout bytes.

        It must be thread-safe: the three passes run concurrently. A write
        that lands before they start is seen identically by all of them; one
        that lands later may reach only some reads, so any observed input
        modified (mtime) or replaced (ctime) since the start refuses. The
        content snapshot taken afterwards still guards the real compile.
        """
        directory, stable = view or (self.root, self.stable)
        passes = [(_preprocess_arguments(self.original), self.cwd),
                  *((_preprocess_arguments(stable) + list(extra), directory)
                    for extra in ((), stable_options))]
        started = time.time_ns()
        with ThreadPoolExecutor(len(passes)) as pool:
            pending = [pool.submit(preprocess, words, directory) for words, directory in passes]
        outputs = [future.result() for future in pending]
        ordinary, files = parse_preprocessed(outputs[0], self.cwd)
        files.add(self.source)
        self.inputs = _snapshot(files)
        for path in files:
            status = path.stat()
            if max(status.st_mtime_ns, status.st_ctime_ns) >= started:
                raise ValueError("compiler inputs changed during reproducibility verification: " + str(path))
        for data in outputs[1:]:
            text, observed = parse_preprocessed(data, directory)
            if text != ordinary or {path.resolve() for path in observed} != {path.resolve() for path in files}:
                raise ValueError("reproducible compilation changes preprocessing or observed inputs")
        self.check_inputs()
        return [*stable, *stable_options]

    def check_inputs(self):
        if not self.inputs or _snapshot(Path(name) for name in self.inputs) != self.inputs:
            raise ValueError("compiler inputs changed during reproducibility verification")

    def write_depfile(self, path, target):
        def escape(value):
            return str(value).replace("$", "$$").replace("\\", "\\\\").replace(" ", "\\ ").replace("#", "\\#")
        destination = _path(path, self.cwd)
        destination.parent.mkdir(parents=True, exist_ok=True)
        continuation = " " + chr(92) + "\n  "
        destination.write_text(escape(target) + ":" + "".join(continuation + escape(name) for name in sorted(self.inputs)) + "\n")
