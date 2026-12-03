"""Pinned upstream components, separate from application recovery accounting.

Source integrity is one check, not a substitute for binary/ABI verification.
Manifests are source annotations and contain no compiler output or image bytes.
Archive inspection never extracts paths onto the filesystem. Per-file hashes
and verification reports are derived outputs, not part of the manifest.
"""

from __future__ import annotations

from dataclasses import asdict, dataclass
import hashlib
from pathlib import Path, PurePosixPath
import tarfile
from typing import Any

from .model import Component, Delivery, Origin, Ownership, Result, Span, require_digest, require_text
from .coff_archive import CoffArchive
from .coff_inventory import short_import
from .pe_coff import PeImage


def relative_path(value: str) -> str:
    require_text(value, "relative path")
    path = PurePosixPath(value)
    if (path.is_absolute() or ".." in path.parts or "\\" in value
            or ":" in value or str(path) != value or value == "."):
        raise ValueError(f"expected a normalized relative path: {value}")
    return value


def archive_member_identity(value: str) -> str:
    """Validate an opaque archive key, never a path to extract or open."""
    if not isinstance(value, str) or not value:
        raise ValueError("archive member identity must be nonempty text")
    try:
        value.encode("ascii")
    except UnicodeEncodeError as error:
        raise ValueError("archive member identity must be ASCII") from error
    if any(ord(char) < 32 or ord(char) == 127 for char in value):
        raise ValueError("archive member identity contains a control character")
    if "\\" in value:
        raise ValueError("archive member identity must use canonical forward slashes")
    return value


def local_path(root: Path, value: str) -> Path:
    path = root / relative_path(value)
    if not path.resolve().is_relative_to(root.resolve()):
        raise ValueError(f"component input resolves outside its root: {value}")
    return path


def _fields(value: Any, required: set[str], label: str) -> dict:
    if not isinstance(value, dict) or set(value) != required:
        raise ValueError(f"invalid {label} fields; expected {sorted(required)}")
    return value


def _list(value: Any, label: str) -> list:
    if not isinstance(value, list):
        raise ValueError(f"{label} must be an array")
    return value


@dataclass(frozen=True)
class SourceFile:
    path: str
    archive_member: str

    def __post_init__(self):
        relative_path(self.path)
        relative_path(self.archive_member)


@dataclass(frozen=True)
class VendorBinding:
    origin: Origin
    spans: tuple[Span, ...]
    symbol: str
    unit: str
    evidence: str

    def __post_init__(self):
        require_text(self.symbol, "symbol")
        relative_path(self.unit)
        require_text(self.evidence, "binding evidence")
        if not self.spans or self.spans[0].start != self.origin.address:
            raise ValueError("binding must have an independently recorded entry span")


@dataclass(frozen=True)
class SystemImportBinding:
    """One original loader thunk backed by one physical SDK short-import record."""
    origin: Origin
    spans: tuple[Span, ...]
    symbol: str
    unit: str
    occurrence: int
    import_symbol: str
    evidence: str

    def __post_init__(self):
        require_text(self.symbol, "public source symbol")
        archive_member_identity(self.unit)
        if type(self.occurrence) is not int or self.occurrence < 0:
            raise ValueError("short-import physical occurrence must be a nonnegative integer")
        require_text(self.import_symbol, "RECOVERY_IMPORT symbol")
        require_text(self.evidence, "binding evidence")
        if len(self.spans) != 1 or self.spans[0].start != self.origin.address:
            raise ValueError("system import requires one complete original entry span")
        if self.spans[0].end - self.spans[0].start != 6:
            raise ValueError("i386 import thunk span must be exactly six bytes")


@dataclass(frozen=True)
class SystemImportManifest:
    """Pinned SDK short-import records backing loader-generated original thunks.

    This verifies the original thunk and import-library record only. It does not
    identify the OS DLL implementation, prove ABI/runtime compatibility, or
    establish current-link archive selection.
    """
    component: Component
    archive_sha256: str
    license_evidence: str
    bindings: tuple[SystemImportBinding, ...]

    def __post_init__(self):
        if (self.component.ownership != Ownership.SYSTEM
                or self.component.delivery != Delivery.SYSTEM_IMPORT):
            raise ValueError("system-import manifests require system/system-import classification")
        require_digest(self.archive_sha256)
        require_text(self.license_evidence, "system import archive provenance")
        if not self.bindings:
            raise ValueError("system import manifest bindings must be nonempty")
        if len({row.origin.entity_id for row in self.bindings}) != len(self.bindings):
            raise ValueError("duplicate original system-import identity")
        if len({row.symbol for row in self.bindings}) != len(self.bindings):
            raise ValueError("duplicate current public symbol in system-import manifest")
        if len({row.import_symbol for row in self.bindings}) != len(self.bindings):
            raise ValueError("one RECOVERY_IMPORT declaration cannot back multiple original thunks")
        origins = [row.origin for row in self.bindings]
        if any(row.address_space != "pe:va" for row in origins):
            raise ValueError("system-import bindings require PE virtual addresses")
        if len({row.image_sha256 for row in origins}) != 1:
            raise ValueError("system-import bindings must use one pinned image")
        spans = sorted(span for row in self.bindings for span in row.spans)
        if any(left.end > right.start for left, right in zip(spans, spans[1:])):
            raise ValueError("system-import original spans overlap")

    def to_dict(self) -> dict:
        return {"schema_version": 1, "kind": "system_import_component", **asdict(self)}

    @classmethod
    def from_dict(cls, value: dict) -> SystemImportManifest:
        allowed = {"schema_version", "kind", "component", "archive_sha256", "license_evidence", "bindings"}
        _fields(value, allowed, "system import manifest")
        if type(value["schema_version"]) is not int or value["schema_version"] != 1:
            raise ValueError("unsupported system import manifest schema")
        if value["kind"] != "system_import_component":
            raise ValueError("not a system import component manifest")
        component = _fields(value["component"], {"component_id", "ownership", "delivery", "evidence", "version"}, "component")
        if component["version"] is not None:
            require_text(component["version"], "component version")
        owner = Component(component["component_id"], Ownership(component["ownership"]),
                          Delivery(component["delivery"]), tuple(_list(component["evidence"], "component evidence")),
                          component["version"])
        bindings = []
        for item in _list(value["bindings"], "bindings"):
            _fields(item, {"origin", "spans", "symbol", "unit", "occurrence", "import_symbol",
                           "evidence"}, "system import binding")
            origin = Origin(**_fields(item["origin"], {"image_sha256", "address_space", "address"}, "origin"))
            spans = tuple(Span(**_fields(span, {"start", "end"}, "span"))
                          for span in _list(item["spans"], "spans"))
            bindings.append(SystemImportBinding(origin, spans, item["symbol"], item["unit"],
                item["occurrence"], item["import_symbol"], item["evidence"]))
        return cls(owner, value["archive_sha256"], value["license_evidence"], tuple(bindings))

    def verify(self, image_data: bytes, archive_data: bytes, import_bindings) -> dict:
        """Qualify source-owned ORIGINAL records against fresh original inputs."""
        import hashlib
        from collections import Counter
        from .model import Result
        pin = self.bindings[0].origin.image_sha256
        image = PeImage(image_data, pin)
        archive_actual = hashlib.sha256(archive_data).hexdigest()
        archive_ok = archive_actual == self.archive_sha256
        archive = CoffArchive(archive_data) if archive_ok else None
        imports, import_error = (), None
        try:
            imports = image.imports()
        except ValueError as error:
            import_error = str(error)
        rows = []
        imports_by_symbol = {}
        for binding in import_bindings:
            if binding.symbol in imports_by_symbol:
                raise ValueError("duplicate RECOVERY_IMPORT source binding")
            imports_by_symbol[binding.symbol] = binding
        for binding in self.bindings:
            span = binding.spans[0]
            row = {"entity_id": binding.origin.entity_id, "address": f"0x{span.start:08X}",
                   "symbol": binding.symbol, "unit": binding.unit, "occurrence": binding.occurrence,
                   "bytes": Result.UNKNOWN, "boundary": Result.UNKNOWN, "references": Result.UNKNOWN}
            try:
                if not archive_ok:
                    raise ValueError("pinned system import archive digest mismatch")
                if import_error:
                    raise ValueError(import_error)
                source_import = imports_by_symbol.get(binding.import_symbol)
                if source_import is None:
                    raise ValueError("bound RECOVERY_IMPORT symbol is absent from source snapshot")
                matching_slots = [slot for slot in imports if slot.module.casefold() == source_import.module.casefold()
                                  and slot.name == source_import.name and slot.ordinal == source_import.ordinal]
                if len(matching_slots) != 1:
                    raise ValueError("RECOVERY_IMPORT must identify one original loader module/export slot")
                raw = image.read(span)
                if raw[:2] != b"\xff\x25":
                    row["bytes"] = Result.FAIL
                    raise ValueError("original bytes are not an i386 indirect-jump thunk")
                if len(raw) != 6:
                    row["bytes"] = Result.FAIL
                    raise ValueError("original thunk does not have a six-byte extent")
                import struct
                operand, = struct.unpack_from("<I", raw, 2)
                if operand != matching_slots[0].address:
                    row["references"] = Result.FAIL
                    raise ValueError("original thunk target differs from the independent loader slot")
                if image.absolute_sites(span) != frozenset({2}):
                    row["references"] = Result.FAIL
                    raise ValueError("original thunk requires exactly one HIGHLOW fixup on its absolute operand")
                backed = [(index, region, flags) for index, (region, _, _) in enumerate(image.sections, 1)
                          if region.start <= span.start and span.end <= region.end
                          for flags in (image.section_flags[index - 1],)]
                if len(backed) != 1 or backed[0][2] & 0x20000020 != 0x20000020:
                    row["boundary"] = Result.FAIL
                    raise ValueError("original six-byte thunk is not uniquely backed by executable image storage")
                records = archive.members.get(binding.unit, ())
                if binding.occurrence >= len(records):
                    raise ValueError("physical short-import member occurrence is absent")
                record = records[binding.occurrence]
                record_sha256 = hashlib.sha256(record).hexdigest()
                imported = short_import(record)
                if imported["type"] != "code":
                    row["bytes"] = Result.FAIL
                    raise ValueError("physical archive record is not a short code import")
                if (imported["module"].casefold() != source_import.module.casefold()
                        or imported["name"] != source_import.name or imported["ordinal"] != source_import.ordinal):
                    row["references"] = Result.FAIL
                    raise ValueError("physical short import disagrees with RECOVERY_IMPORT module/export identity")
                row.update(bytes=Result.PASS, boundary=Result.PASS, references=Result.PASS,
                           archive_record_sha256=record_sha256,
                           limitation="physical original thunk + SDK short import only")
                row["import"] = {"module": source_import.module, "name": source_import.name,
                                 "ordinal": source_import.ordinal, "address": f"0x{operand:08X}"}
                row["physical_record"] = {"member": binding.unit, "occurrence": binding.occurrence,
                                           "sha256": record_sha256, "symbol": imported["symbol"]}
                row["archive_selection"] = Result.UNKNOWN
            except ValueError as error:
                row["reason"] = str(error)
            rows.append(row)
        outcomes = [Result.PASS if archive_ok else Result.FAIL]
        outcomes.extend(row[dimension] for row in rows for dimension in ("bytes", "boundary", "references"))
        result = Result.FAIL if Result.FAIL in outcomes else Result.UNKNOWN if Result.UNKNOWN in outcomes else Result.PASS
        return {"component_id": self.component.component_id, "check": "system_import_original_thunks",
                "result": result, "archive": {"result": Result.PASS if archive_ok else Result.FAIL,
                "sha256": archive_actual}, "functions": rows,
                "counts": dict(sorted(Counter(row["bytes"] for row in rows).items())),
                "application_recoveries": 0, "link_verification": Result.UNKNOWN,
                "dll_implementation": Result.UNKNOWN, "runtime_verification": Result.UNKNOWN,
                "ready_for_collection": False,
                "limitations": ["source mapping covers original loader thunk and pinned short-import record only",
                                "selected SDK link input, generated link thunk, DLL implementation, ABI and runtime remain unknown",
                                "this dependency result adds no application-function coverage"]}


@dataclass(frozen=True)
class ToolchainBinding:
    """Original function mapping to an exact, opaque COFF archive member key."""
    origin: Origin
    spans: tuple[Span, ...]
    symbol: str
    unit: str
    evidence: str

    def __post_init__(self):
        require_text(self.symbol, "symbol")
        archive_member_identity(self.unit)
        require_text(self.evidence, "binding evidence")
        if not self.spans or self.spans[0].start != self.origin.address:
            raise ValueError("binding must have an independently recorded entry span")


@dataclass(frozen=True)
class VendorLiteral:
    """One compiled literal's original placement, read from its use site.

    The span is the whole original storage. It is checked against the fresh
    compiled literal bytes before any relocation may use it; the binding
    itself grants no content, selection or lifetime claim.
    """
    unit: str
    symbol: str
    origin: Origin
    span: Span
    evidence: str

    def __post_init__(self):
        relative_path(self.unit)
        require_text(self.symbol, "literal symbol")
        require_text(self.evidence, "literal evidence")
        if (self.origin.address_space != "pe:va" or self.span.start != self.origin.address
                or self.span.end <= self.span.start):
            raise ValueError("vendor literal requires a nonempty original PE span at its origin")


@dataclass(frozen=True)
class VendorSwitchTable:
    """One compiler switch table that the original stores after a bound body.

    ``owner`` names the bound function entry and ``dispatch`` the original
    instruction that reads the table. The span is the original table storage;
    the function's own code-only span is unchanged. Verification interprets it
    with the native associated-data proof (bounded selector, in-body targets),
    never as an extended function extent or a data-section placement.
    """
    kind: str
    owner: Origin
    dispatch: Origin
    span: Span
    evidence: str

    def __post_init__(self):
        if self.kind not in ("switch_targets", "switch_selector"):
            raise ValueError("unsupported vendor switch-table kind")
        if type(self.owner) is not Origin or type(self.dispatch) is not Origin or type(self.span) is not Span:
            raise ValueError("vendor switch table requires typed origins and span")
        if ((self.owner.image_sha256, self.owner.address_space)
                != (self.dispatch.image_sha256, self.dispatch.address_space)
                or self.owner.address_space != "pe:va"):
            raise ValueError("vendor switch table owner and dispatch belong to different originals")
        if self.span.end <= self.span.start:
            raise ValueError("vendor switch table requires a nonempty original span")
        require_text(self.evidence, "switch-table evidence")


@dataclass(frozen=True)
class VendorManifest:
    component: Component
    source_root: str
    archive_url: str
    archive_sha256: str
    license_file: str
    files: tuple[SourceFile, ...]
    language: str
    units: tuple[str, ...]
    flags: tuple[str, ...]
    bindings: tuple[VendorBinding, ...]
    literals: tuple[VendorLiteral, ...] = ()
    data_sections: tuple["ToolchainDataSectionBinding", ...] = ()
    switch_tables: tuple[VendorSwitchTable, ...] = ()

    def __post_init__(self):
        if self.component.delivery != Delivery.UPSTREAM_SOURCE:
            raise ValueError("vendor manifests describe upstream-source delivery")
        if self.component.ownership not in (Ownership.THIRD_PARTY, Ownership.RUNTIME):
            raise ValueError("upstream reuse is not an exemption for application code")
        relative_path(self.source_root)
        require_text(self.archive_url, "upstream URL")
        require_digest(self.archive_sha256)
        relative_path(self.license_file)
        names = {item.path for item in self.files}
        if not names or len(names) != len(self.files):
            raise ValueError("source pins must be nonempty and unique")
        if len({item.archive_member for item in self.files}) != len(self.files):
            raise ValueError("upstream archive members must be unique")
        if self.license_file not in names:
            raise ValueError("the license notice must be among pinned source files")
        if self.language not in ("c", "c++"):
            raise ValueError("unsupported source language")
        if not self.units or len(set(self.units)) != len(self.units) or not set(self.units) <= names:
            raise ValueError("translation units must be unique pinned sources")
        for flag in self.flags:
            require_text(flag, "compiler flag")
        identities = {binding.origin.entity_id for binding in self.bindings}
        if len(identities) != len(self.bindings):
            raise ValueError("duplicate original component binding")
        if any(binding.unit not in self.units for binding in self.bindings):
            raise ValueError("original binding names an unbuilt translation unit")
        if any(item.unit not in self.units for item in self.literals):
            raise ValueError("vendor literal names an unbuilt translation unit")
        if len({(item.unit, item.symbol) for item in self.literals}) != len(self.literals):
            raise ValueError("duplicate vendor literal binding")
        if {item.symbol for item in self.literals} & {item.symbol for item in self.bindings}:
            raise ValueError("vendor literal symbol is also a function binding")
        if any(item.origin.image_sha256 not in {binding.origin.image_sha256 for binding in self.bindings}
               for item in self.literals):
            raise ValueError("vendor literal belongs to another original image")
        pins = {binding.origin.image_sha256 for binding in self.bindings}
        for item in self.data_sections:
            if type(item) is not ToolchainDataSectionBinding:
                raise ValueError("vendor data sections require typed section bindings")
            relative_path(item.unit)
            if item.unit not in self.units:
                raise ValueError("vendor data section names an unbuilt translation unit")
            if item.origin.image_sha256 not in pins:
                raise ValueError("vendor data section belongs to another original image")
        if len({(item.unit, item.section) for item in self.data_sections}) != len(self.data_sections):
            raise ValueError("duplicate vendor data-section placement")
        owners = {binding.origin: binding for binding in self.bindings}
        for item in self.switch_tables:
            if type(item) is not VendorSwitchTable:
                raise ValueError("vendor switch tables require typed bindings")
            VendorSwitchTable.__post_init__(item)
            owner = owners.get(item.owner)
            if owner is None:
                raise ValueError("vendor switch table owner is not a bound function entry")
            if len(owner.spans) != 1 or not owner.spans[0].start <= item.dispatch.address < owner.spans[0].end:
                raise ValueError("vendor switch-table dispatch lies outside its owner's single body span")
            if item.span.start < owner.spans[0].end:
                raise ValueError("vendor switch table must follow its owner's code-only body")
        if len({item.dispatch for item in self.switch_tables}) != len(self.switch_tables):
            raise ValueError("duplicate vendor switch-table dispatch")
        spans = sorted([item.span for item in self.data_sections] + [item.span for item in self.literals]
                       + [item.span for item in self.switch_tables]
                       + [span for binding in self.bindings for span in binding.spans])
        if any(left.end > right.start and left != right for left, right in zip(spans, spans[1:])):
            raise ValueError("vendor data-section span overlaps another binding")
        external = [anchor.name for item in self.data_sections for anchor in item.symbols
                    if anchor.storage == 2]
        if (len(set(external)) != len(external)
                or set(external) & ({item.symbol for item in self.bindings}
                                    | {item.symbol for item in self.literals})):
            raise ValueError("vendor external data symbols conflict with another binding")

    def to_dict(self) -> dict:
        value = {"schema_version": 1, "kind": "vendor_component", **asdict(self)}
        # Manifests without these optional lists keep their historical serialization.
        for name in ("literals", "data_sections", "switch_tables"):
            if not value[name]:
                del value[name]
        return value

    @classmethod
    def from_dict(cls, value: dict) -> VendorManifest:
        required = {"schema_version", "kind", "component", "source_root", "archive_url",
                    "archive_sha256", "license_file", "files", "language", "units",
                    "flags", "bindings"}
        if (not isinstance(value, dict) or not required <= set(value)
                or set(value) - required - {"literals", "data_sections", "switch_tables"}):
            raise ValueError(f"invalid vendor manifest fields; expected {sorted(required)}")
        if type(value["schema_version"]) is not int or value["schema_version"] != 1:
            raise ValueError("unsupported vendor manifest schema")
        if value["kind"] != "vendor_component":
            raise ValueError("not a vendor component manifest")
        component = _fields(value["component"], {"component_id", "ownership", "delivery",
                                                "evidence", "version"}, "component")
        if component["version"] is not None:
            require_text(component["version"], "component version")
        owner = Component(component["component_id"], Ownership(component["ownership"]),
                          Delivery(component["delivery"]),
                          tuple(_list(component["evidence"], "component evidence")), component["version"])
        files = tuple(SourceFile(**_fields(item, {"path", "archive_member"}, "source file"))
                      for item in _list(value["files"], "files"))
        bindings = []
        for item in _list(value["bindings"], "bindings"):
            _fields(item, {"origin", "spans", "symbol", "unit", "evidence"}, "binding")
            origin = Origin(**_fields(item["origin"], {"image_sha256", "address_space", "address"}, "origin"))
            spans = tuple(Span(**_fields(span, {"start", "end"}, "span"))
                          for span in _list(item["spans"], "spans"))
            bindings.append(VendorBinding(origin, spans, item["symbol"], item["unit"], item["evidence"]))
        if "literals" in value and not value["literals"]:
            raise ValueError("an empty vendor literal list is omitted, not serialized")
        if "data_sections" in value and not value["data_sections"]:
            raise ValueError("an empty vendor data-section list is omitted, not serialized")
        if "switch_tables" in value and not value["switch_tables"]:
            raise ValueError("an empty vendor switch-table list is omitted, not serialized")
        switch_tables = []
        for item in _list(value.get("switch_tables", []), "switch_tables"):
            _fields(item, {"kind", "owner", "dispatch", "span", "evidence"}, "vendor switch table")
            switch_tables.append(VendorSwitchTable(
                item["kind"],
                Origin(**_fields(item["owner"], {"image_sha256", "address_space", "address"}, "origin")),
                Origin(**_fields(item["dispatch"], {"image_sha256", "address_space", "address"}, "origin")),
                Span(**_fields(item["span"], {"start", "end"}, "span")), item["evidence"]))
        data_sections = []
        for item in _list(value.get("data_sections", []), "data_sections"):
            _fields(item, {"unit", "section", "section_name", "origin", "span", "symbols", "evidence"},
                    "data-section binding")
            data_sections.append(ToolchainDataSectionBinding(
                item["unit"], item["section"], item["section_name"],
                Origin(**_fields(item["origin"], {"image_sha256", "address_space", "address"}, "origin")),
                Span(**_fields(item["span"], {"start", "end"}, "data-section span")),
                tuple(DataSymbolAnchor(**_fields(anchor, {"name", "offset", "storage"}, "data symbol anchor"))
                      for anchor in _list(item["symbols"], "data-section symbols")),
                item["evidence"]))
        literals = []
        for item in _list(value.get("literals", []), "literals"):
            _fields(item, {"unit", "symbol", "origin", "span", "evidence"}, "vendor literal")
            literals.append(VendorLiteral(
                item["unit"], item["symbol"],
                Origin(**_fields(item["origin"], {"image_sha256", "address_space", "address"}, "origin")),
                Span(**_fields(item["span"], {"start", "end"}, "span")), item["evidence"]))
        return cls(owner, value["source_root"], value["archive_url"], value["archive_sha256"],
                   value["license_file"], files, value["language"],
                   tuple(_list(value["units"], "units")), tuple(_list(value["flags"], "flags")), tuple(bindings),
                   tuple(literals), tuple(data_sections), tuple(switch_tables))


@dataclass(frozen=True)
class ToolchainManifest:
    """A pinned precompiled library, not reconstructed application source.

    Binding.unit is an exact archive member identity, not a filesystem path.
    Archive location is supplied by the environment/CLI, not committed here.
    """
    component: Component
    archive_sha256: str
    license_evidence: str
    bindings: tuple[VendorBinding | ToolchainBinding, ...] = ()
    absolute_symbols: tuple[AbsoluteSymbolBinding, ...] = ()
    data_sections: tuple[ToolchainDataSectionBinding, ...] = ()
    code_sections: tuple[ToolchainCodeSectionBinding, ...] = ()
    data_starts: tuple[ToolchainBssDataStart | ToolchainCommonDataStart, ...] = ()

    def __post_init__(self):
        if (self.component.delivery != Delivery.TOOLCHAIN
                or self.component.ownership not in (Ownership.RUNTIME, Ownership.THIRD_PARTY)):
            raise ValueError("toolchain manifests require a runtime or third-party toolchain dependency")
        require_digest(self.archive_sha256)
        require_text(self.license_evidence, "toolchain license/provenance evidence")
        identities = {item.origin.entity_id for item in self.bindings}
        if len(identities) != len(self.bindings):
            raise ValueError("toolchain original bindings must be unique")
        if not (self.bindings or self.data_sections or self.code_sections or self.data_starts):
            raise ValueError("toolchain manifest needs an original function or section binding")
        if (not isinstance(self.data_starts, tuple) or any(
                type(item) not in (ToolchainBssDataStart, ToolchainCommonDataStart)
                for item in self.data_starts)):
            raise ValueError("data starts must be an immutable tuple of typed bindings")
        if len({item.symbol for item in self.bindings}) != len(self.bindings):
            raise ValueError("toolchain symbol bindings must be unique")
        if len({item.symbol for item in self.absolute_symbols}) != len(self.absolute_symbols):
            raise ValueError("toolchain absolute symbol bindings must be unique")
        if {item.symbol for item in self.absolute_symbols} & {item.symbol for item in self.bindings}:
            raise ValueError("toolchain symbols cannot be both function and absolute bindings")
        for item in self.bindings:
            archive_member_identity(item.unit)
            ordered = sorted(item.spans)
            if any(left.end > right.start for left, right in zip(ordered, ordered[1:])):
                raise ValueError("toolchain function spans overlap")
        for item in self.data_sections:
            archive_member_identity(item.unit)
        section_rows = self.data_sections + self.code_sections
        if len({(item.unit, item.section) for item in section_rows}) != len(section_rows):
            raise ValueError("duplicate toolchain section placement")
        section_ids = {item.origin.entity_id for item in section_rows}
        if len(section_ids) != len(section_rows):
            raise ValueError("duplicate toolchain section identity")
        entry_symbols = {}
        for section in self.code_sections:
            for anchor in section.entries:
                if anchor.name in entry_symbols:
                    raise ValueError("toolchain code-entry symbols must be unique")
                entry_symbols[anchor.name] = (section, anchor)
        if set(entry_symbols) & {item.symbol for item in self.absolute_symbols}:
            raise ValueError("toolchain code-entry symbols cannot also be absolute bindings")
        overlap_bindings = {}
        for binding in self.bindings:
            anchored = entry_symbols.get(binding.symbol)
            if anchored is None:
                continue
            section, anchor = anchored
            if (binding.unit == section.unit and binding.origin.image_sha256 == section.origin.image_sha256
                    and binding.origin.address_space == section.origin.address_space
                    and binding.origin.address == section.span.start + anchor.offset
                    and all(section.span.start <= span.start < span.end <= section.span.end
                            for span in binding.spans)):
                overlap_bindings[binding.origin.entity_id] = (binding, section, anchor)
            else:
                raise ValueError("toolchain function and code-entry symbol declarations conflict")
        if identities & section_ids:
            for identity in identities & section_ids:
                binding = next(item for item in self.bindings if item.origin.entity_id == identity)
                section = next(item for item in section_rows if item.origin.entity_id == identity)
                if (not isinstance(section, ToolchainCodeSectionBinding)
                        or overlap_bindings.get(identity, (None, None, None))[0] != binding
                        or overlap_bindings[identity][1] != section):
                    raise ValueError("one original identity cannot be both a function and a section")
        origins = [item.origin for item in self.bindings] + [item.origin for item in section_rows]
        origins.extend(item.origin for item in self.data_starts)
        if any(origin.address_space != "pe:va" for origin in origins):
            raise ValueError("toolchain bindings require PE virtual addresses")
        if len({origin.image_sha256 for origin in origins}) != 1:
            raise ValueError("toolchain bindings must refer to one pinned image")
        spans = [(span, "binding", item, None) for item in self.bindings for span in item.spans]
        spans.extend((item.span, "section", item, None) for item in section_rows)
        for index, (left, left_kind, left_owner, _) in enumerate(spans):
            for right, right_kind, right_owner, _ in spans[index + 1:]:
                if left.end <= right.start or right.end <= left.start:
                    continue
                if left_kind == right_kind == "binding" and left_owner == right_owner:
                    continue
                allowed = False
                if left_kind == "binding" and right_kind == "section":
                    binding, section = left_owner, right_owner
                elif left_kind == "section" and right_kind == "binding":
                    binding, section = right_owner, left_owner
                else:
                    binding = section = None
                if binding is not None and isinstance(section, ToolchainCodeSectionBinding):
                    relation = overlap_bindings.get(binding.origin.entity_id)
                    allowed = (relation is not None and relation[0] == binding
                               and relation[1] == section and section.span.start <= left.start
                               and left.end <= section.span.end and section.span.start <= right.start
                               and right.end <= section.span.end)
                if not allowed:
                    raise ValueError("toolchain function/data-section spans overlap")
        external_data_names = [anchor.name for item in self.data_sections
                               for anchor in item.symbols if anchor.storage == 2]
        occupied_names = ({item.symbol for item in self.bindings}
                          | {item.symbol for item in self.absolute_symbols}
                          | set(entry_symbols)
                          | {anchor.name for item in self.data_sections for anchor in item.symbols})
        start_names = [item.symbol for item in self.data_starts]
        if len(set(start_names)) != len(start_names) or set(start_names) & occupied_names:
            raise ValueError("toolchain data-start symbols conflict with another binding")
        if len(set(external_data_names)) != len(external_data_names):
            raise ValueError("toolchain external data symbols conflict with another binding")
        if set(external_data_names) & ({item.symbol for item in self.bindings}
                                       | {item.symbol for item in self.absolute_symbols}
                                       | set(entry_symbols)):
            raise ValueError("toolchain external data symbols conflict with another binding")
        if len({item.origin.entity_id for item in self.data_starts}) != len(self.data_starts):
            raise ValueError("toolchain data-start identities must be unique; aliases are unsupported")
        for item in self.data_starts:
            if any(span.start <= item.origin.address < span.end for span, *_ in spans):
                raise ValueError("toolchain data start overlaps a declared function or section")

    def to_dict(self) -> dict:
        data = asdict(self)
        if not self.data_starts:
            data.pop("data_starts")
        else:
            for row, item in zip(data["data_starts"], self.data_starts, strict=True):
                row["kind"] = "bss" if isinstance(item, ToolchainBssDataStart) else "common"
        if not self.code_sections:
            data.pop("code_sections")
        else:
            for row, item in zip(data["code_sections"], self.code_sections, strict=True):
                if item.comdat_selection is None:
                    row.pop("comdat_selection")
                if not item.entries:
                    row.pop("entries")
        return {"schema_version": 1, "kind": "toolchain_component", **data}

    @classmethod
    def from_dict(cls, value: dict) -> ToolchainManifest:
        allowed = {"schema_version", "kind", "component", "archive_sha256",
                   "license_evidence", "bindings", "absolute_symbols", "data_sections", "code_sections", "data_starts"}
        required = allowed - {"data_sections", "code_sections", "data_starts"}
        if not isinstance(value, dict) or not required <= set(value) or set(value) - allowed:
            raise ValueError(f"invalid toolchain manifest fields; expected required {sorted(required)}")
        if type(value["schema_version"]) is not int or value["schema_version"] != 1:
            raise ValueError("unsupported toolchain manifest schema")
        if value["kind"] != "toolchain_component":
            raise ValueError("not a toolchain component manifest")
        component = _fields(value["component"], {"component_id", "ownership", "delivery",
                                                "evidence", "version"}, "component")
        if component["version"] is not None:
            require_text(component["version"], "component version")
        owner = Component(component["component_id"], Ownership(component["ownership"]),
                          Delivery(component["delivery"]),
                          tuple(_list(component["evidence"], "component evidence")), component["version"])
        bindings = []
        for item in _list(value["bindings"], "bindings"):
            _fields(item, {"origin", "spans", "symbol", "unit", "evidence"}, "binding")
            origin = Origin(**_fields(item["origin"], {"image_sha256", "address_space", "address"}, "origin"))
            spans = tuple(Span(**_fields(span, {"start", "end"}, "span"))
                          for span in _list(item["spans"], "spans"))
            try:
                binding = VendorBinding(origin, spans, item["symbol"], item["unit"], item["evidence"])
            except ValueError:
                binding = ToolchainBinding(origin, spans, item["symbol"], item["unit"], item["evidence"])
            bindings.append(binding)
        absolutes = []
        for item in _list(value.get("absolute_symbols") or [], "absolute_symbols"):
            _fields(item, {"symbol", "value", "unit", "evidence"}, "absolute symbol binding")
            declared = item["value"]
            declared = int(str(declared), 16) if isinstance(declared, str) else declared
            absolutes.append(AbsoluteSymbolBinding(item["symbol"], declared, item["unit"], item["evidence"]))
        data_sections = []
        for item in _list(value.get("data_sections", []), "data_sections"):
            _fields(item, {"unit", "section", "section_name", "origin", "span", "symbols", "evidence"},
                    "data-section binding")
            origin = Origin(**_fields(item["origin"], {"image_sha256", "address_space", "address"}, "origin"))
            span = Span(**_fields(item["span"], {"start", "end"}, "data-section span"))
            symbols = tuple(DataSymbolAnchor(**_fields(anchor, {"name", "offset", "storage"}, "data symbol anchor"))
                            for anchor in _list(item["symbols"], "data-section symbols"))
            data_sections.append(ToolchainDataSectionBinding(item["unit"], item["section"],
                               item["section_name"], origin, span, symbols, item["evidence"]))
        code_sections = []
        for item in _list(value.get("code_sections", []), "code_sections"):
            fields = {"unit", "section", "section_name", "origin", "span", "evidence", "entries",
                      "comdat_selection"}
            if (not isinstance(item, dict) or set(item) - fields
                    or not fields - {"entries", "comdat_selection"} <= set(item)):
                raise ValueError("invalid code-section binding fields")
            origin = Origin(**_fields(item["origin"], {"image_sha256", "address_space", "address"}, "origin"))
            span = Span(**_fields(item["span"], {"start", "end"}, "code-section span"))
            entries = tuple(CodeEntryAnchor(**_fields(anchor, {"name", "offset", "evidence"},
                                                       "code-entry anchor"))
                            for anchor in _list(item.get("entries", []), "code-section entries"))
            code_sections.append(ToolchainCodeSectionBinding(item["unit"], item["section"],
                                item["section_name"], origin, span, item["evidence"], entries,
                                item.get("comdat_selection")))
        data_starts = []
        for item in _list(value.get("data_starts", []), "data_starts"):
            kind = item.get("kind") if isinstance(item, dict) else None
            common = {"kind", "unit", "symbol", "origin", "evidence"}
            if kind == "bss":
                _fields(item, common | {"section", "section_name", "offset", "section_size"}, "BSS data start")
                cls_ = ToolchainBssDataStart
            elif kind == "common":
                _fields(item, common | {"common_size"}, "COMMON data start")
                cls_ = ToolchainCommonDataStart
            else:
                raise ValueError("unsupported toolchain data-start kind")
            args = {key: val for key, val in item.items() if key != "kind"}
            args["origin"] = Origin(**_fields(item["origin"], {"image_sha256", "address_space", "address"}, "origin"))
            data_starts.append(cls_(**args))
        return cls(owner, value["archive_sha256"], value["license_evidence"], tuple(bindings),
                   tuple(absolutes), tuple(data_sections), tuple(code_sections), tuple(data_starts))


ComponentManifest = VendorManifest | ToolchainManifest | SystemImportManifest


@dataclass(frozen=True)
class AbsoluteSymbolBinding:
    """An absolute linker constant a pinned archive member defines.

    The member must define the symbol in COFF section -1 (IMAGE_SYM_ABSOLUTE)
    with exactly this value; the value is what every link resolves it to, so a
    verified binding may resolve reference fields byte-exactly. It is never a
    function extent or an image address.
    """
    symbol: str
    value: int
    unit: str
    evidence: str

    def __post_init__(self):
        require_text(self.symbol, "absolute symbol name")
        if type(self.value) is not int or not 0 <= self.value < 2**32:
            raise ValueError("absolute symbol value must be an unsigned 32-bit integer")
        archive_member_identity(self.unit)
        require_text(self.evidence, "absolute symbol evidence")


@dataclass(frozen=True)
class DataSymbolAnchor:
    """Section-relative name/offset only; deliberately has no size or type."""
    name: str
    offset: int
    storage: int

    def __post_init__(self):
        require_text(self.name, "data symbol anchor")
        if type(self.offset) is not int or self.offset < 0:
            raise ValueError("data symbol offset must be a nonnegative integer")
        if type(self.storage) is not int or self.storage not in (2, 3):
            raise ValueError("toolchain data anchor must be a static or external COFF definition")


@dataclass(frozen=True)
class ToolchainDataSectionBinding:
    """One complete section placement, not an asserted per-symbol object extent."""
    unit: str
    section: int
    section_name: str
    origin: Origin
    span: Span
    symbols: tuple[DataSymbolAnchor, ...]
    evidence: str

    def __post_init__(self):
        archive_member_identity(self.unit)
        if type(self.section) is not int or self.section < 1:
            raise ValueError("data section ordinal must be positive")
        require_text(self.section_name, "COFF data section name")
        require_text(self.evidence, "data-section evidence")
        if self.origin.address_space != "pe:va" or self.span.start != self.origin.address or self.span.end <= self.span.start:
            raise ValueError("data-section binding requires a nonempty original PE span")
        if not self.symbols or len({item.name for item in self.symbols}) != len(self.symbols):
            raise ValueError("data-section binding needs unique symbol anchors")
        if any(item.offset >= self.span.end - self.span.start for item in self.symbols):
            raise ValueError("data-section symbol anchor is outside the section span")


def _data_start(unit, symbol, origin, evidence):
    archive_member_identity(unit)
    require_text(symbol, "data-start symbol")
    require_text(evidence, "independent data-start evidence")
    if origin.address_space != "pe:va":
        raise ValueError("toolchain data starts require PE virtual addresses")


@dataclass(frozen=True)
class ToolchainBssDataStart:
    """One external start. Section size describes current COFF, never original extent."""
    unit: str
    symbol: str
    origin: Origin
    section: int
    section_name: str
    offset: int
    section_size: int
    evidence: str

    def __post_init__(self):
        _data_start(self.unit, self.symbol, self.origin, self.evidence)
        if type(self.section) is not int or self.section < 1:
            raise ValueError("BSS data-start section ordinal must be positive")
        require_text(self.section_name, "BSS section name")
        if (type(self.section_size) is not int or not 0 < self.section_size < 2**32
                or type(self.offset) is not int or not 0 <= self.offset < self.section_size):
            raise ValueError("BSS start requires an offset within its physical COFF section size")


@dataclass(frozen=True)
class ToolchainCommonDataStart:
    """One external COMMON start; common_size is a COFF request, not a selected extent."""
    unit: str
    symbol: str
    origin: Origin
    common_size: int
    evidence: str

    def __post_init__(self):
        _data_start(self.unit, self.symbol, self.origin, self.evidence)
        if type(self.common_size) is not int or not 0 < self.common_size < 2**32:
            raise ValueError("COMMON data-start request size must be a positive 32-bit integer")


@dataclass(frozen=True)
class CodeEntryAnchor:
    """Named entry location inside a verified contribution; deliberately no extent."""
    name: str
    offset: int
    evidence: str

    def __post_init__(self):
        require_text(self.name, "code-entry symbol")
        if type(self.offset) is not int or self.offset < 0:
            raise ValueError("code-entry offset must be a nonnegative integer")
        require_text(self.evidence, "code-entry evidence")


@dataclass(frozen=True)
class ToolchainCodeSectionBinding:
    """Whole executable contribution; optional root NODUP mode has no entries."""
    unit: str
    section: int
    section_name: str
    origin: Origin
    span: Span
    evidence: str
    entries: tuple[CodeEntryAnchor, ...] = ()
    comdat_selection: int | None = None

    def __post_init__(self):
        archive_member_identity(self.unit)
        if self.comdat_selection is not None:
            if type(self.comdat_selection) is not int or self.comdat_selection != 1:
                raise ValueError("code-section COMDAT selection must be exact integer 1 or None")
            if self.entries:
                raise ValueError("root NODUP code contributions cannot declare entries")
        if type(self.section) is not int or self.section < 1:
            raise ValueError("code section ordinal must be positive")
        require_text(self.section_name, "COFF code section name")
        require_text(self.evidence, "code-section evidence")
        if (self.origin.address_space != "pe:va" or self.span.start != self.origin.address
                or self.span.end <= self.span.start):
            raise ValueError("code-section binding requires a nonempty original PE span")
        if not isinstance(self.entries, tuple) or any(not isinstance(item, CodeEntryAnchor)
                                                       for item in self.entries):
            raise ValueError("code-section entries must be an immutable tuple of typed anchors")
        if len({item.name for item in self.entries}) != len(self.entries):
            raise ValueError("code-entry names must be unique within a contribution")
        # Distinct public names may alias one physical entry. Qualification
        # still requires the complete actual COFF function inventory, exact
        # offsets and verified parent bytes/references; an anchor alone does
        # not establish an alias or a callable target.
        if any(item.offset >= self.span.end - self.span.start for item in self.entries):
            raise ValueError("code-entry offset is outside the contribution span")


def source_integrity(root: Path, manifest: VendorManifest, archive: Path | None = None) -> dict:
    """Recompute source identity from the pinned archive; no stored hash ledger."""
    source = local_path(root, manifest.source_root)
    rows = []
    for item in manifest.files:
        path = local_path(source, item.path)
        try:
            with path.open("rb") as stream:
                actual = hashlib.file_digest(stream, "sha256").hexdigest()
        except FileNotFoundError:
            actual = None
        rows.append({"path": item.path, "expected": None, "actual": actual, "result": Result.UNKNOWN})
    archive_result = {"result": Result.UNKNOWN, "reason": "pinned archive required"}
    if archive is not None:
        with archive.open("rb") as stream:
            archive_digest = hashlib.file_digest(stream, "sha256").hexdigest()
        if archive_digest != manifest.archive_sha256:
            archive_result = {"result": Result.FAIL, "reason": "archive digest mismatch"}
        else:
            failures = []
            with tarfile.open(archive, "r:*") as bundle:
                members = bundle.getmembers()
                names = [member.name for member in members]
                if len(names) != len(set(names)):
                    raise ValueError("ambiguous duplicate archive members")
                for item, row in zip(manifest.files, rows, strict=True):
                    try:
                        member = bundle.getmember(item.archive_member)
                    except KeyError:
                        failures.append(item.path)
                        continue
                    if not member.isfile():
                        failures.append(item.path)
                        continue
                    with bundle.extractfile(member) as stream:
                        expected = hashlib.file_digest(stream, "sha256").hexdigest()
                    row["expected"] = expected
                    if row["actual"] is not None:
                        row["result"] = Result.PASS if row["actual"] == expected else Result.FAIL
            archive_result = {"result": Result.FAIL if failures else Result.PASS,
                              "sha256": archive_digest, "mismatched_members": failures}
    results = [row["result"] for row in rows]
    if archive_result:
        results.append(archive_result["result"])
    overall = Result.FAIL if Result.FAIL in results else Result.UNKNOWN if Result.UNKNOWN in results else Result.PASS
    return {"component_id": manifest.component.component_id, "check": "source_integrity",
            "result": overall, "files": rows, "archive": archive_result,
            "binary_verification": Result.UNKNOWN, "binding_count": len(manifest.bindings),
            "application_recoveries": 0}
