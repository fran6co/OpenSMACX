"""Source-owned identities for compiler-generated tables, never copied tables."""

from dataclasses import asdict, dataclass
from pathlib import Path
import re

from match_recovery.components import relative_path
from match_recovery.model import Origin, Span, digest, require_text


PREFIX = "// RECOVERY_GENERATED:"
PATTERN = re.compile(r"// RECOVERY_GENERATED: v1 (vtable|vbtable) (0x[0-9a-fA-F]+) (\?|0x[0-9a-fA-F]+) (\S+) (0x[0-9a-fA-F]+)")
_TRIGRAPH = re.compile(r"\?\?[=/'()!<>-]")
_MARKER_WORDS = ("RECOVERY_", "ORIGINAL:", "LEVER:", "TRIED:", "DEFERRED:", "UNRECOVERABLE:")


def _validate_generated_symbol(symbol: str, source_kind: str) -> None:
    prefix = {"vtable": "??_7", "vbtable": "??_8"}.get(source_kind)
    if prefix is None:
        raise ValueError("unsupported generated source kind")
    if not isinstance(symbol, str) or not symbol.startswith(prefix):
        raise ValueError(f"{source_kind} interpretation requires an exact {prefix} symbol")
    if (not symbol or any(char.isspace() or ord(char) < 0x20 or 0x7F <= ord(char) <= 0x9F
                          for char in symbol)
            or "/" in symbol or "\\" in symbol or _TRIGRAPH.search(symbol)
            or any(marker in symbol for marker in _MARKER_WORDS)):
        raise ValueError("generated symbol is not one annotation-safe token")


@dataclass(frozen=True)
class GeneratedBinding:
    origin: Origin
    span: Span | None
    symbol: str
    evidence: Origin
    path: str
    line: int
    source_kind: str = "vtable"

    @property
    def interpretation(self):
        kind = {"vtable": "compiler_generated_vtable", "vbtable": "compiler_generated_vbtable"}[self.source_kind]
        return {"kind": kind, "origin": asdict(self.origin),
                "span": asdict(self.span) if self.span is not None else None,
                "symbol": self.symbol, "original_evidence": asdict(self.evidence)}

    @property
    def interpretation_id(self):
        return digest({"entity_id": self.evidence.entity_id, "value": self.interpretation})

    def __post_init__(self):
        require_text(self.symbol, "generated symbol")
        relative_path(self.path)
        if self.source_kind not in ("vtable", "vbtable"):
            raise ValueError("unsupported generated source kind")
        _validate_generated_symbol(self.symbol, self.source_kind)
        if self.span is not None and self.span.start != self.origin.address:
            raise ValueError("table extent must start at its original identity")
        if (self.evidence.image_sha256, self.evidence.address_space) != (self.origin.image_sha256, self.origin.address_space):
            raise ValueError("table evidence belongs to another original")


def parse_generated(text: str, path: str, pin: str, *, address_space: str) -> tuple[GeneratedBinding, ...]:
    """Parse supplied source; the configured reader selects product versus seed."""
    relative_path(path)
    bindings = []
    for line, source_line in enumerate(text.splitlines(), 1):
        if not source_line.lstrip().startswith(PREFIX):
            continue
        match = PATTERN.fullmatch(source_line.strip())
        if not match:
            raise ValueError(f"invalid generated binding at {path}:{line}")
        source_kind, start, end, symbol, evidence = match.groups()
        start, evidence = int(start, 16), int(evidence, 16)
        span = None if end == "?" else Span(start, int(end, 16))
        bindings.append(GeneratedBinding(Origin(pin, address_space, start), span, symbol,
                                          Origin(pin, address_space, evidence), path, line, source_kind))
    return tuple(bindings)


def read_generated(root: Path, pin: str, *, inputs=None) -> tuple[GeneratedBinding, ...]:
    root = root.resolve()
    from .source_inventory import source_file_texts
    configuration, source_rows = source_file_texts(root, inputs)
    bindings = []
    for relative, text in source_rows:
        if configuration.is_seed(relative):
            continue
        bindings.extend(parse_generated(text, relative, pin,
                                        address_space=configuration.address_space))
    if (len({row.symbol for row in bindings}) != len(bindings)
            or len({row.origin.entity_id for row in bindings}) != len(bindings)):
        raise ValueError("duplicate generated symbol or original table start")
    return tuple(bindings)
