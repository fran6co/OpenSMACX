"""Standalone CodeView types for a body object compiled without debug records.

A measured function body keeps the object compiled with its exact measured
flags. Bounded data dependencies in that same object still need standalone
CodeView types (`/Z7`) for their extents. A second, debug-typed compile of the
same unit may supply them only after this module proves that it is the same
object apart from its `.debug$S`/`.debug$T` records: every other section,
relocation identity, symbol, COMDAT selection/ownership and weak edge must be
equal under an explicit section renumbering. The renumbering may reorder
COMDAT sections, paired by the external names they define (`/Z7` can emit
compiler thunks in another order); the comparison then verifies the pairing. Line-number fields that debug
records add (section-definition line counts, function-definition links and
`.bf`/`.lf`/`.ef` symbols) and the label symbols `/Z7` adds for named C++
`goto` labels (storage class 6, `$label$N`, defined in a code section, with
no auxiliary record and no relocation from any non-debug section) are the only
tolerated differences. Compiler-numbered `$L<n>` labels (storage class 6, in a
code section, no auxiliary record) that no non-debug section relocates are
not linkable content in either object; `/Z7` adds such scope labels for its
CodeView records, so both sides drop them before comparing. Anything else refuses; the plain object then remains
without type evidence.

Layout readers resolve a measured extent in the twin and translate only its
section number back into the plain object's numbering.
"""

from __future__ import annotations

from dataclasses import dataclass


@dataclass(frozen=True)
class DebugTypeTwin:
    twin: object
    section_map: tuple[tuple[int, int], ...]  # (twin section, plain section)

    def plain_section(self, twin_section: int) -> int:
        for twin, plain in self.section_map:
            if twin == twin_section:
                return plain
        raise ValueError("debug-typed twin layout names an unmapped section")

    def remap(self, layout: dict) -> dict:
        return {**layout, "section": self.plain_section(layout["section"])}


def has_debug_records(obj) -> bool:
    return any(section.name.startswith(".debug$") and section.name != ".debug$F"
               for section in obj.sections)


def attached_twin(obj):
    """Return the proved twin only for a plain object without its own records."""
    witness = getattr(obj, "debug_type_twin", None)
    if witness is None or has_debug_records(obj):
        return None
    if type(witness) is not DebugTypeTwin:
        raise ValueError("unsupported debug-typed twin evidence")
    return witness
