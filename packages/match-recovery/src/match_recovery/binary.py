"""Strict byte/reference proof over independently bounded original code.

Target adapters supply relocation records and explicit source-to-image bindings.
An unresolved target is unknown, never a byte mask that can yield success.
"""

from dataclasses import dataclass
from enum import StrEnum

from .model import require_text


class RelocationKind(StrEnum):
    ABSOLUTE32 = "absolute32"
    RELATIVE32 = "relative32"


@dataclass(frozen=True)
class Relocation:
    offset: int
    kind: RelocationKind
    target: str

    def __post_init__(self):
        if type(self.offset) is not int or self.offset < 0:
            raise ValueError("relocation offset must be nonnegative")
        if not isinstance(self.kind, RelocationKind):
            raise ValueError("unsupported relocation kind")
        require_text(self.target, "relocation target")
