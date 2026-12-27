"""Source-owned COFF import identities; original slot addresses are derived.

An import declaration binds an emitted pointer symbol to a DLL export name or
ordinal. It never aliases a recovered body to a system function or establishes
the candidate link's selected DLL/version. Those require separate link/ABI proof.
"""

from dataclasses import dataclass
from pathlib import Path
import re

from .components import relative_path


PREFIX = "// RECOVERY_IMPORT:"
PATTERN = re.compile(r"// RECOVERY_IMPORT: v1 (\S+) (\S+) (name:\S+|ordinal:[0-9]+)\s*")


@dataclass(frozen=True)
class ImportBinding:
    symbol: str
    module: str
    name: str | None
    ordinal: int | None
    path: str
    line: int


def parse_imports(text: str, path: str) -> tuple[ImportBinding, ...]:
    relative_path(path)
    bindings = []
    for line, source_line in enumerate(text.splitlines(), 1):
        if not source_line.lstrip().startswith(PREFIX):
            continue
        match = PATTERN.fullmatch(source_line.strip())
        if match is None or any(not 33 <= ord(char) <= 126 for token in match.groups() for char in token):
            raise ValueError(f"invalid import annotation at {path}:{line}")
        symbol, module, export = match.groups()
        name = export[5:] if export.startswith("name:") else None
        ordinal = None if name is not None else int(export[8:])
        if ordinal is not None and ordinal > 0xFFFF:
            raise ValueError(f"import ordinal exceeds 16 bits at {path}:{line}")
        bindings.append(ImportBinding(symbol, module, name, ordinal, path, line))
    return tuple(bindings)


def read_imports(root: Path, *, inputs=None) -> tuple[ImportBinding, ...]:
    root = root.resolve()
    from .source_inventory import source_file_texts
    source, source_rows = source_file_texts(root, inputs)
    bindings = []
    for relative, text in source_rows:
        if not source.is_seed(relative):
            bindings.extend(parse_imports(text, relative))
    if len({item.symbol for item in bindings}) != len(bindings):
        raise ValueError("duplicate source import symbol binding")
    return tuple(bindings)
