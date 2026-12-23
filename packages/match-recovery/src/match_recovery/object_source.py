"""Source-owned original object identities, not inferred address aliases.

An annotation sits beside the owning definition. Its address identifies the
object start, not a pointer variable containing that address. Object extent,
layout, initialization and lifetime remain separate verification obligations.
"""

from dataclasses import asdict, dataclass
from pathlib import Path
import re

from match_recovery.model import Origin, Span, digest, require_text
from match_recovery.components import relative_path
from .source_config import SourceConfiguration
from .pe_coff import static_name_matches


PREFIX = "// RECOVERY_OBJECT:"
PATTERN = re.compile(r"// RECOVERY_OBJECT: v1 (0x[0-9A-Fa-f]+) (\S+)\s*")
BOUNDED = re.compile(r"// RECOVERY_OBJECT: v2 (0x[0-9A-Fa-f]+) (0x[0-9A-Fa-f]+) (\S+) (0x[0-9A-Fa-f]+)\s*")
MEMBER_UNBOUNDED = re.compile(r"// RECOVERY_OBJECT: v3 (0x[0-9A-Fa-f]+) (\S+) member (\S+) (\S+)\s*")
MEMBER_BOUNDED = re.compile(r"// RECOVERY_OBJECT: v3 (0x[0-9A-Fa-f]+) (0x[0-9A-Fa-f]+) (\S+) (0x[0-9A-Fa-f]+) member (\S+) (\S+)\s*")
TARGET_UNBOUNDED = re.compile(r"// RECOVERY_OBJECT: v4 (0x[0-9A-Fa-f]+) (\S+) target (\S+)\s*")
TARGET_BOUNDED = re.compile(r"// RECOVERY_OBJECT: v4 (0x[0-9A-Fa-f]+) (0x[0-9A-Fa-f]+) (\S+) (0x[0-9A-Fa-f]+) target (\S+)\s*")
SLICE_BOUNDED = re.compile(r"// RECOVERY_OBJECT: v5 (0x[0-9A-Fa-f]+) (0x[0-9A-Fa-f]+) (\S+) (0x[0-9A-Fa-f]+) member (\S+) (\S+)\s*")
TARGET_LOCAL_UNBOUNDED = re.compile(r"// RECOVERY_OBJECT: v6 (0x[0-9A-Fa-f]+) (\S+) target local (\S+)\s*")
_MEMBER_SEGMENT = re.compile(r"([A-Za-z_][A-Za-z_0-9]*)(?:\[(0|[1-9][0-9]*)\])?\Z")
_ROOT_ARRAY_SEGMENT = re.compile(r"\[(0|[1-9][0-9]*)\]\Z")
_ROOT_ARRAY_SLICE = re.compile(r"\[(0|[1-9][0-9]*):(0|[1-9][0-9]*)\]\Z")


def array_slice_bounds(member_path):
    """Recognize only a nonempty canonical half-open root-array slice."""
    if not isinstance(member_path, tuple) or len(member_path) != 1 or not isinstance(member_path[0], str):
        return None
    match = _ROOT_ARRAY_SLICE.fullmatch(member_path[0])
    if match is None:
        return None
    begin, end = map(int, match.groups())
    return (begin, end) if begin < end else None


def valid_member_path(member_path) -> bool:
    """Accept legacy member paths or one bounded root-array slice."""
    if not isinstance(member_path, tuple) or not member_path:
        return False
    if array_slice_bounds(member_path) is not None:
        return True
    return all(isinstance(part, str) and (
        _MEMBER_SEGMENT.fullmatch(part) is not None
        or (index == 0 and _ROOT_ARRAY_SEGMENT.fullmatch(part) is not None)
    ) for index, part in enumerate(member_path))


@dataclass(frozen=True)
class ObjectBinding:
    origin: Origin
    symbol: str
    unit: str
    line: int
    span: Span | None = None
    evidence: Origin | None = None
    parent_symbol: str | None = None
    member_path: tuple[str, ...] = ()
    target_symbol: str | None = None
    target_local: bool = False

    def __post_init__(self):
        relative_path(self.unit)
        require_text(self.symbol, "object symbol")
        if type(self.target_local) is not bool:
            raise ValueError("object target scope must be a boolean")
        if (self.span is None) != (self.evidence is None):
            raise ValueError("bounded object requires original evidence")
        if not isinstance(self.member_path, tuple):
            raise ValueError("object member path must be an immutable tuple")
        if (self.parent_symbol is None) != (not self.member_path):
            raise ValueError("member-backed object requires both parent symbol and member path")
        if self.parent_symbol is not None:
            require_text(self.parent_symbol, "parent object symbol")
            if not valid_member_path(self.member_path):
                raise ValueError("object member path must contain names and canonical fixed indices")
            if array_slice_bounds(self.member_path) is not None and self.span is None:
                raise ValueError("array slice object requires original bounds and evidence")
        if self.target_symbol is not None:
            require_text(self.target_symbol, "target object symbol")
            if self.parent_symbol is not None:
                raise ValueError("object target alias cannot be combined with a member owner")
        if self.target_local and (self.target_symbol is None or self.parent_symbol is not None
                                  or self.span is not None):
            raise ValueError("TU-local target requires an unbounded direct target alias")
        if self.span is not None:
            if self.span.start != self.origin.address:
                raise ValueError("object extent must begin at its original identity")
            if (self.evidence.image_sha256, self.evidence.address_space) != (self.origin.image_sha256, self.origin.address_space):
                raise ValueError("object evidence belongs to another original")

    @property
    def interpretation(self):
        if self.span is None:
            raise ValueError("unbounded object has no initializer interpretation")
        return {"kind": "object_initial_data", "origin": asdict(self.origin),
                "span": asdict(self.span), "symbol": self.symbol,
                "original_evidence": asdict(self.evidence)}

    @property
    def interpretation_id(self):
        value = self.interpretation
        return digest({"entity_id": self.evidence.entity_id, "value": value})

    @property
    def emitted_symbol(self) -> str:
        """Current COFF definition name; ``symbol`` remains historical."""
        return self.parent_symbol or self.target_symbol or self.symbol


def parse_objects(text: str, path: str, pin: str, *, address_space: str) -> tuple[ObjectBinding, ...]:
    """Parse current or historical object identities without reading live files."""
    relative_path(path)
    bindings = []
    for line, source_line in enumerate(text.splitlines(), 1):
        if not source_line.lstrip().startswith(PREFIX):
            continue
        match = TARGET_LOCAL_UNBOUNDED.fullmatch(source_line.strip())
        if match:
            start, symbol, target = match.groups()
            bindings.append(ObjectBinding(Origin(pin, address_space, int(start, 16)), symbol, path, line,
                                          target_symbol=target, target_local=True))
            continue
        match = BOUNDED.fullmatch(source_line.strip())
        if match:
            start, end, symbol, evidence = match.groups()
            bindings.append(ObjectBinding(Origin(pin, address_space, int(start, 16)), symbol, path, line,
                                          Span(int(start, 16), int(end, 16)), Origin(pin, address_space, int(evidence, 16))))
            continue
        match = TARGET_BOUNDED.fullmatch(source_line.strip())
        if match:
            start, end, symbol, evidence, target = match.groups()
            bindings.append(ObjectBinding(Origin(pin, address_space, int(start, 16)), symbol, path, line,
                                          Span(int(start, 16), int(end, 16)),
                                          Origin(pin, address_space, int(evidence, 16)),
                                          target_symbol=target))
            continue
        match = TARGET_UNBOUNDED.fullmatch(source_line.strip())
        if match:
            start, symbol, target = match.groups()
            bindings.append(ObjectBinding(Origin(pin, address_space, int(start, 16)), symbol, path, line,
                                          target_symbol=target))
            continue
        match = MEMBER_BOUNDED.fullmatch(source_line.strip())
        if match:
            start, end, symbol, evidence, parent, member_path = match.groups()
            if array_slice_bounds((member_path,)) is not None:
                raise ValueError("array slice object requires version 5")
            bindings.append(ObjectBinding(Origin(pin, address_space, int(start, 16)), symbol, path, line,
                                          Span(int(start, 16), int(end, 16)), Origin(pin, address_space, int(evidence, 16)),
                                          parent, tuple(member_path.split("."))))
            continue
        match = MEMBER_UNBOUNDED.fullmatch(source_line.strip())
        if match:
            start, symbol, parent, member_path = match.groups()
            if array_slice_bounds((member_path,)) is not None:
                raise ValueError("array slice object requires version 5")
            bindings.append(ObjectBinding(Origin(pin, address_space, int(start, 16)), symbol, path, line,
                                          parent_symbol=parent, member_path=tuple(member_path.split("."))))
            continue
        match = SLICE_BOUNDED.fullmatch(source_line.strip())
        if match:
            start, end, symbol, evidence, parent, member_path = match.groups()
            if array_slice_bounds((member_path,)) is None:
                raise ValueError("version 5 requires one canonical nonempty root-array slice")
            bindings.append(ObjectBinding(Origin(pin, address_space, int(start, 16)), symbol, path, line,
                                          Span(int(start, 16), int(end, 16)),
                                          Origin(pin, address_space, int(evidence, 16)),
                                          parent, (member_path,)))
            continue
        match = PATTERN.fullmatch(source_line.strip())
        if match is None:
            raise ValueError(f"invalid object annotation at {path}:{line}")
        bindings.append(ObjectBinding(Origin(pin, address_space, int(match[1], 16)), match[2], path, line))
    result = tuple(bindings)
    validate_object_symbol_ownership(result)
    return result


def _same_start_parent_member(rows: tuple[ObjectBinding, ...]) -> bool:
    """Recognize one bounded direct parent and its explicit offset-zero child."""
    if len(rows) != 2:
        return False
    parents = [row for row in rows if row.parent_symbol is None]
    children = [row for row in rows if row.parent_symbol is not None]
    if len(parents) != 1 or len(children) != 1:
        return False
    parent, child = parents[0], children[0]
    return (
        parent.span is not None
        and parent.target_symbol is None
        and child.span is None
        and child.target_symbol is None
        and child.unit == parent.unit
        and (child.origin.image_sha256, child.origin.address_space, child.origin.address)
            == (parent.origin.image_sha256, parent.origin.address_space, parent.origin.address)
        and child.parent_symbol == parent.symbol == parent.emitted_symbol
        and child.symbol != parent.symbol
    )


def _nested_member_parent(row: ObjectBinding, rows: tuple[ObjectBinding, ...]):
    """Return the bounded direct parent that wholly contains a bounded member.

    Only a member-backed binding qualifies, and only inside the one bounded,
    direct parent emitted in the same unit and original. A rename must
    use the current external symbol in the member declaration. Anything
    else is an ordinary top-level extent.
    """
    if row.parent_symbol is None or row.span is None:
        return None
    parents = [item for item in rows if item.parent_symbol is None
               and item.emitted_symbol == row.parent_symbol]
    if len(parents) != 1:
        return None
    parent = parents[0]
    if (parent.span is None or parent.target_local
            or parent.emitted_symbol != row.parent_symbol or parent.unit != row.unit
            or (parent.origin.image_sha256, parent.origin.address_space)
            != (row.origin.image_sha256, row.origin.address_space)):
        return None
    # Strictly interior start: an offset-zero member keeps the narrower
    # unbounded same-start rule, so it never restates the parent's identity.
    if not parent.span.start < row.span.start < row.span.end <= parent.span.end:
        return None
    return parent


def validate_object_extent_ownership(bindings) -> None:
    """Validate bounded extents and member starts, narrowly allowing nesting.

    One explicit, unbounded v3 child may share a start with a bounded direct
    parent only when that child is the parent's offset-zero member. A bounded
    member starting after its bounded direct parent's start may lie entirely
    inside that parent's extent; such members must not overlap each other.
    All other duplicate starts and bounded-span overlaps remain invalid.
    """
    rows = tuple(bindings)
    nested = {id(row): parent for row in rows
              if (parent := _nested_member_parent(row, rows)) is not None}
    starts = {}
    for row in rows:
        starts.setdefault(row.origin.entity_id, []).append(row)
    for same_start in starts.values():
        if len(same_start) > 1 and not _same_start_parent_member(tuple(same_start)):
            raise ValueError("multiple objects claim the same original start address")

    spans = sorted(row.span for row in rows if row.span is not None and id(row) not in nested)
    if any(left.end > right.start for left, right in zip(spans, spans[1:])):
        raise ValueError("original object extents overlap")
    by_parent = {}
    for row in rows:
        if id(row) in nested:
            by_parent.setdefault(id(nested[id(row)]), []).append(row.span)
    for members in by_parent.values():
        members.sort()
        if any(left.end > right.start for left, right in zip(members, members[1:])):
            raise ValueError("original object extents overlap")


def read_objects(root: Path, pin: str, *, inputs=None) -> tuple[ObjectBinding, ...]:
    root = root.resolve()
    from .source_inventory import source_file_texts
    configuration, source_rows = source_file_texts(root, inputs)
    bindings = []
    for relative, text in source_rows:
        if configuration.is_seed(relative):
            continue
        bindings.extend(parse_objects(text, relative, pin, address_space=configuration.address_space))
    if len({item.symbol for item in bindings}) != len(bindings):
        raise ValueError("duplicate original object symbol binding")
    validate_object_extent_ownership(bindings)
    owners = {}
    for item in bindings:
        if item.parent_symbol is not None:
            owner = owners.setdefault(item.parent_symbol, item.unit)
            if owner != item.unit:
                raise ValueError("member parent symbol is bound from multiple source units")
    validate_object_symbol_ownership(bindings)
    return tuple(bindings)


def validate_object_symbol_ownership(bindings) -> None:
    """Keep historical object IDs distinct from current member owner symbols.

    A member binding's old ``symbol`` remains an independent original
    identity, while ``parent_symbol`` names the current emitted COFF owner.
    Reusing one token across those roles would redirect a relocation that
    historically named the old child to the unrelated parent object. Multiple
    children may share a parent, but only from the same source unit.
    """
    rows = tuple(bindings)
    historical = [row.symbol for row in rows]
    if len(set(historical)) != len(historical):
        raise ValueError("duplicate original object symbol binding")
    member_ids = {row.symbol for row in rows if row.parent_symbol is not None}
    parent_units = {}
    for row in rows:
        if row.parent_symbol is None:
            continue
        owner = parent_units.setdefault(row.parent_symbol, row.unit)
        if owner != row.unit:
            raise ValueError("member parent symbol is bound from multiple source units")
    # A direct original identity can anchor its own emitted parent object.
    # Historical child names still cannot alias any emitted member owner.
    aliases = member_ids & set(parent_units)
    if aliases:
        raise ValueError("historical object identity conflicts with an emitted member owner: "
                         + sorted(aliases)[0])
    emitted = {}
    same_unit_emitted = {}
    historical = {row.symbol: row for row in rows}
    for row in rows:
        name = row.emitted_symbol
        unit_prior = same_unit_emitted.setdefault((row.unit, name), row)
        if unit_prior is not row:
            if row.target_local or unit_prior.target_local:
                raise ValueError("TU-local object target collides with another same-unit object owner")
            if not (row.parent_symbol == name or unit_prior.parent_symbol == name
                    or (row.parent_symbol == unit_prior.emitted_symbol == name)):
                raise ValueError("one current object target in a translation-unit scope is bound to multiple original objects")
        if not row.target_local:
            prior = emitted.setdefault(name, row)
            if prior.unit != row.unit:
                raise ValueError("current object owner must remain in one translation unit")
            if prior is not row:
                # A parent binding and its children deliberately share a COFF
                # definition; unrelated direct roots and sibling roots do not.
                if not (row.parent_symbol == name or prior.parent_symbol == name
                        or (row.parent_symbol == prior.emitted_symbol == name)):
                    raise ValueError("one current object target is bound to multiple original objects")
        old = historical.get(name)
        same_parent_anchor = (old is not None and old is not row
                             and old.parent_symbol is None and old.emitted_symbol == name
                             and old.unit == row.unit and row.parent_symbol == name)
        if old is not None and old is not row and not same_parent_anchor:
            if old.unit != row.unit:
                raise ValueError("current object owner must remain in one translation unit")
            raise ValueError("current object target conflicts with another historical object identity")
    for parent, unit in parent_units.items():
        direct = [row for row in rows if row.parent_symbol is None and row.emitted_symbol == parent]
        if direct and (len(direct) != 1 or direct[0].unit != unit):
            raise ValueError("direct parent object identity must share the member owner's translation unit")
        if direct and any((row.origin.image_sha256, row.origin.address_space) !=
                          (direct[0].origin.image_sha256, direct[0].origin.address_space)
                          for row in rows if row.parent_symbol == parent):
            raise ValueError("direct parent and member identities belong to different original address domains")


def _local_data_symbol(obj, name):
    """One named static data definition, never an entire section placement."""
    matches = [symbol for symbol in obj.symbols.values()
               if static_name_matches(symbol.name, symbol.storage, name)]
    if len(matches) != 1:
        return None
    symbol, = matches
    if (symbol.storage != 3 or not 0 < symbol.section <= len(obj.sections) or symbol.type & 0x20
            or obj.auxiliary.get(symbol.index)):
        return None
    section = obj.sections[symbol.section - 1]
    if (section.flags & 0xC0 not in (0x40, 0x80)
            or section.flags & (0x20 | 0x1000 | 0x20000000)
            or symbol.section in obj.associations
            or symbol.name == section.name
            or not 0 <= symbol.value < obj.section_sizes[symbol.section - 1]):
        return None
    return symbol


def local_object_targets(bindings: tuple[ObjectBinding, ...], objects: dict) -> tuple[dict, list]:
    """Resolve ordinary static roots only inside their source owner.

    Unbounded roots establish only the declared symbol start. Bounded roots
    additionally require a fresh same-TU CodeView storage extent equal to the
    declared original span. Neither route establishes section placement,
    initializer correctness or lifetime. Unbounded member identities
    additionally require fresh same-TU member layout and a consistent
    group-derived parent start. Keep this namespace separate from external
    targets: another TU's same spelling is never a definition witness.
    Bounded members retain their existing separate proof route.
    """
    validate_object_symbol_ownership(bindings)
    member_owners = {(row.unit, row.parent_symbol) for row in bindings if row.parent_symbol is not None}
    targets, reports = {}, []
    for binding in bindings:
        key = (binding.unit, binding.emitted_symbol)
        if binding.parent_symbol is not None or key in member_owners:
            continue
        report = {"symbol": binding.symbol, "target_symbol": binding.emitted_symbol,
                  "unit": binding.unit, "address": f"0x{binding.origin.address:08X}",
                  "definition": "unknown"}
        reports.append(report)
        obj = objects.get(binding.unit)
        local_symbol = None if obj is None else _local_data_symbol(obj, binding.emitted_symbol)
        if local_symbol is None:
            report["reason"] = "no unique ordinary static data definition in the source owner"
            continue
        if binding.span is not None:
            if binding.span.end > 0x100000000:
                report["reason"] = "bounded local object span exceeds the i386 address domain"
                continue
            try:
                from .codeview_data import data_layout
                layout = data_layout(obj, binding.emitted_symbol)
            except ValueError as error:
                report["reason"] = f"bounded local data requires one directly bound CodeView definition: {error}"
                continue
            original_size = binding.span.end - binding.span.start
            section_number = layout["section"]
            symbol_offset = layout["offset"]
            storage_size = layout["size"]
            if (type(section_number) is not int or not 0 < section_number <= len(obj.sections)
                    or type(symbol_offset) is not int or type(storage_size) is not int
                    or section_number != local_symbol.section or symbol_offset != local_symbol.value
                    or symbol_offset < 0
                    or storage_size <= 0 or storage_size != original_size
                    or symbol_offset + storage_size > obj.section_sizes[section_number - 1]):
                report["reason"] = "bounded local object does not match its unique CodeView storage extent"
                continue
            bounded_layout = layout
        else:
            bounded_layout = None
        address = binding.origin.address
        if type(address) is not int or not 0 <= address <= 0xFFFFFFFF:
            report["reason"] = "local data start is outside the i386 address domain"
            continue
        targets[key] = address
        if bounded_layout is None:
            report.update({"definition": "pass", "linkage": "translation_unit_local", "extent": "unbounded",
                           "limitations": ["Source-bound symbol start only; no section placement, initializer, allocation, lifetime or linked-selection proof."]})
        else:
            report.update({"definition": "pass", "linkage": "translation_unit_local", "extent": "bounded",
                           "original_span": {"start": binding.span.start, "end": binding.span.end},
                           "compiler_storage": bounded_layout,
                           "limitations": ["Same-TU CodeView proves the ordinary static symbol and its storage size matches the declared original span; no original-to-section placement, initializer, allocation, lifetime or linked-selection proof."]})

    # Member rows are grouped by their explicitly named TU-local parent. This
    # path deliberately accepts only unbounded v3 rows; a bounded member needs
    # the separate original-span proof performed by object_targets.
    groups = {}
    for binding in bindings:
        if binding.parent_symbol is not None:
            groups.setdefault((binding.unit, binding.parent_symbol), []).append(binding)
    for (unit, parent), rows in groups.items():
        unbounded = [row for row in rows if row.span is None]
        if not unbounded:
            continue
        report_rows = []
        for row in unbounded:
            report = {"symbol": row.symbol, "target_symbol": parent, "unit": unit,
                      "address": f"0x{row.origin.address:08X}", "definition": "unknown",
                      "parent_symbol": parent, "member_path": ".".join(row.member_path)}
            report_rows.append((row, report))
            reports.append(report)

        reason = None
        obj = objects.get(unit)
        layouts = None
        if obj is None:
            reason = "no compiled object for the member source owner"
        elif len(unbounded) != len(rows):
            reason = "member group includes bounded rows outside the local unbounded proof route"
        elif _local_data_symbol(obj, parent) is None:
            reason = "no unique ordinary TU-local static parent data definition"
        else:
            try:
                from .codeview_data import member_data_layout
                layouts = [member_data_layout(obj, parent, row.member_path) for row in unbounded]
                domains = {(row.origin.image_sha256, row.origin.address_space) for row in unbounded}
                bases = [row.origin.address - layout["member_offset"]
                         for row, layout in zip(unbounded, layouts)]
                if len(domains) != 1:
                    raise ValueError("member identities belong to different original image/address-space domains")
                if any(layout["section"] != layouts[0]["section"]
                       or layout["symbol_offset"] != layouts[0]["symbol_offset"]
                       or layout["parent_size"] != layouts[0]["parent_size"]
                       for layout in layouts):
                    raise ValueError("member paths do not resolve to one static parent definition and layout")
                if (len(set(bases)) != 1 or type(bases[0]) is not int
                        or not 0 <= bases[0] < 2**32
                        or type(layouts[0]["parent_size"]) is not int
                        or layouts[0]["parent_size"] <= 0
                        or bases[0] + layouts[0]["parent_size"] > 2**32):
                    raise ValueError("member identities do not imply one in-range parent base and layout extent")

                # A direct parent identity, when present, anchors the member
                # group exactly as in object_targets. Its image/address-space
                # identity and start must agree with the member-derived base.
                anchors = [row for row in bindings if row.unit == unit
                           and row.parent_symbol is None and row.emitted_symbol == parent]
                if len(anchors) > 1:
                    raise ValueError("member group has multiple direct parent anchors")
                if anchors:
                    anchor = anchors[0]
                    if ((anchor.origin.image_sha256, anchor.origin.address_space) != next(iter(domains))
                            or anchor.origin.address != bases[0]):
                        raise ValueError("direct parent anchor disagrees with member-derived parent identity")
            except (KeyError, ValueError) as error:
                reason = str(error)
            else:
                targets[(unit, parent)] = bases[0]
                for (row, report), layout in zip(report_rows, layouts):
                    report.update({"definition": "pass", "linkage": "translation_unit_local",
                                   "extent": "unbounded", "original_parent": f"0x{bases[0]:08X}",
                                   "member_offset": layout["member_offset"],
                                   "parent_layout_size": layout["parent_size"],
                                   "limitations": ["TU-local parent symbol start derived from the full member path and same-TU layout; no allocation, lifetime or linked-selection proof."]})
        if reason is not None:
            for _, report in report_rows:
                report["reason"] = reason

        # Report a direct parent anchor through this same local group result;
        # the direct-object loop above intentionally skips names shared with a
        # member owner.
        for anchor in (row for row in bindings if row.unit == unit
                       and row.parent_symbol is None and row.emitted_symbol == parent):
            report = {"symbol": anchor.symbol, "target_symbol": parent, "unit": unit,
                      "address": f"0x{anchor.origin.address:08X}", "definition": "unknown"}
            reports.append(report)
            if reason is None:
                report.update({"definition": "pass", "linkage": "translation_unit_local",
                               "extent": "bounded" if anchor.span is not None else "unbounded",
                               "limitations": ["Direct parent start is anchored by the unbounded member layout group; allocation and lifetime are not established."]})
                if anchor.span is not None:
                    report["original_span"] = {"start": anchor.span.start, "end": anchor.span.end}
            else:
                report["reason"] = reason
    return targets, reports


def object_targets(bindings: tuple[ObjectBinding, ...], objects: dict) -> tuple[dict, list]:
    """Require the owner's compiled definition before resolving object references."""
    from .codeview_data import is_common
    validate_object_symbol_ownership(bindings)
    targets, reports = {}, []
    emitted = {}
    for binding in bindings:
        symbol = binding.emitted_symbol
        if binding.target_local:
            # Explicit v6 aliases are resolved only through the separate
            # (unit, name) storage-class-3 route below.
            continue
        identity = ("owner", binding.unit, symbol)
        if symbol in emitted and emitted[symbol] != identity:
            raise ValueError("one emitted object symbol is bound to multiple original object identities")
        emitted[symbol] = identity
    groups = {}
    for binding in bindings:
        if binding.parent_symbol is not None:
            groups.setdefault((binding.unit, binding.parent_symbol), []).append(binding)
    bad_groups = set()
    resolved_groups = {}
    for (unit, parent), rows in groups.items():
        obj = objects.get(unit)
        if obj is None:
            continue
        try:
            from .codeview_data import member_data_layout
            layouts = [member_data_layout(obj, parent, row.member_path) for row in rows]
            bases = [row.origin.address - layout["member_offset"] for row, layout in zip(rows, layouts)]
            if any(layout["section"] != layouts[0]["section"] or layout["symbol_offset"] != layouts[0]["symbol_offset"]
                   or layout["parent_size"] != layouts[0]["parent_size"]
                   for layout in layouts):
                raise ValueError("member bindings do not resolve to one parent definition")
            if (len(set(bases)) != 1 or not 0 <= bases[0] < 2**32
                    or bases[0] + layouts[0]["parent_size"] > 2**32):
                raise ValueError("member bindings do not imply one original parent base")
            resolved_groups[(unit, parent)] = (bases[0], layouts)
        except ValueError:
            bad_groups.add((unit, parent))
    direct_parents = {(row.unit, row.emitted_symbol): row for row in bindings
                      if row.parent_symbol is None and any(
                          member.unit == row.unit and member.parent_symbol == row.emitted_symbol
                          for member in bindings)}
    # A directly bound parent anchors the whole member group. Refuse its
    # target too if fresh member layout is missing or implies another base.
    for group, direct in direct_parents.items():
        resolved = resolved_groups.get(group)
        if group in bad_groups or resolved is None or resolved[0] != direct.origin.address:
            bad_groups.add(group)
    for binding in bindings:
        obj = objects.get(binding.unit)
        target_symbol = binding.emitted_symbol
        if binding.target_local:
            reports.append({"symbol": binding.symbol, "target_symbol": target_symbol,
                            "unit": binding.unit, "address": f"0x{binding.origin.address:08X}",
                            "definition": "unknown",
                            **({"reason": "owner object was not compiled"} if obj is None else {})})
            continue
        if obj is None:
            continue  # The task does not prove objects owned by uncompiled TUs.
        matches = [symbol for symbol in obj.symbols.values() if symbol.name == target_symbol
                   and symbol.storage == 2 and (symbol.section > 0 or is_common(symbol)) and not symbol.type & 0x20]
        if matches and is_common(matches[0]) and any(
                other.name == target_symbol and other.storage == 2 and (other.section > 0 or is_common(other))
                for unit, peer in objects.items() if unit != binding.unit for other in peer.symbols.values()):
            matches = []  # The linker may take another unit's definition or larger size.
        valid = len(matches) == 1 and (is_common(matches[0])
                                       or not obj.sections[matches[0].section - 1].flags & 0x20)
        address = binding.origin.address
        if binding.parent_symbol is not None:
            group = (binding.unit, binding.parent_symbol)
            valid = valid and group not in bad_groups and group in resolved_groups
            if valid:
                address = resolved_groups[group][0]
        elif (binding.unit, binding.emitted_symbol) in direct_parents:
            group = (binding.unit, binding.emitted_symbol)
            valid = valid and group not in bad_groups and group in resolved_groups
        reports.append({"symbol": binding.symbol, "target_symbol": binding.emitted_symbol, "unit": binding.unit,
                        "address": f"0x{binding.origin.address:08X}",
                        "definition": "pass" if valid else "unknown",
                        **({"parent_symbol": binding.parent_symbol, "member_path": ".".join(binding.member_path),
                           "original_parent": f"0x{address:08X}"} if binding.parent_symbol is not None else {})})
        if valid:
            if binding.parent_symbol is None:
                targets[binding.emitted_symbol] = binding.origin.address
            else:
                old = targets.setdefault(binding.parent_symbol, address)
                if old != address:
                    targets.pop(binding.parent_symbol, None)
                    reports[-1]["definition"] = "unknown"
    return targets, reports


def emitted_object_symbols(bindings) -> frozenset[str]:
    """Historical IDs plus globally scoped emitted names for reservation."""
    return frozenset(symbol for binding in bindings
                     for symbol in (binding.symbol,
                                    None if binding.target_local else binding.emitted_symbol)
                     if symbol is not None)


def require_disjoint_object_symbols(bindings, *other_namespaces) -> frozenset[str]:
    """Refuse aliases between old object IDs/current owners and peer namespaces."""
    validate_object_symbol_ownership(bindings)
    symbols = emitted_object_symbols(bindings)
    # Explicit TU-local emitted names stay out of external target maps, but we
    # conservatively reserve them against every other source namespace. This
    # refuses cross-kind aliases until those namespaces carry per-TU scope too.
    namespace_symbols = symbols | {row.emitted_symbol for row in bindings if row.target_local}
    for namespace in other_namespaces:
        overlap = namespace_symbols & set(namespace)
        if overlap:
            raise ValueError("object symbol conflicts with another source namespace: " + sorted(overlap)[0])
    return symbols


def referenced_symbol_units(owners: dict[str, str], objects: dict) -> frozenset[str]:
    """Schedule declared owners named by actual external COFF relocations."""
    required = set()
    for obj in objects.values():
        for section in obj.sections:
            for _, index, kind in section.relocations:
                if kind not in (6, 20):
                    continue
                symbol = obj.symbols[index]
                if symbol.storage == 2 and symbol.name in owners:
                    required.add(owners[symbol.name])
    return frozenset(required)


def referenced_object_units(bindings: tuple[ObjectBinding, ...], objects: dict) -> frozenset[str]:
    """Find declared owners of actual external relocation references.

    This schedules read-only compilation, not target resolution or task editing
    authorization. Bare symbol declarations, local symbols and weak-external
    fallbacks cannot select a source owner. Callers retain definition checks and
    compile each dependency under the same source overlay and flag trial.
    """
    validate_object_symbol_ownership(bindings)
    owners = {}
    for binding in bindings:
        if binding.target_local:
            continue
        symbol = binding.emitted_symbol
        owner = owners.setdefault(symbol, binding.unit)
        if owner != binding.unit:
            raise ValueError("object relocation symbol has multiple declared source owners")
    if len({binding.symbol for binding in bindings}) != len(bindings):
        raise ValueError("duplicate original object symbol binding")
    return referenced_symbol_units(owners, objects)
