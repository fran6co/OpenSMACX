"""Fresh toolchain-component verification publishing scoped relocation targets.

A component annotation alone is never evidence that the linked build uses the
declared library code. When the pinned archive freshly verifies against the
live image — hash pin, member reads and relocation-aware checks — its bound
symbols may resolve task-scoped relocations against their verified original
origins. Everything unverified stays unresolved; this publishes targets, not
product claims or acceptance.
"""

import base64
from hashlib import sha256
from pathlib import Path

from .binary import AbsoluteConstant
from .component_binary import verify_toolchain
from .components import SystemImportManifest, ToolchainManifest
from .model import Result
from .records import read_json
from .import_source import parse_imports
from .source_config import SourceConfiguration


def _function_aliases(root, archive, functions, reserved):
    """Resolve direct COFF SEARCH_ALIAS edges for scoped comparison only.

    A pure alias archive supplies names, never addresses or linked selection.
    No fallback searches, definitions, transitive edges or ambiguous members.
    """
    from .coff_archive import CoffArchive
    from .pe_coff import CoffRecords, weak_external

    if not isinstance(archive, dict) or set(archive) != {"path", "sha256"}:
        raise ValueError("expected a pinned function alias archive")
    raw = (root / archive["path"]).read_bytes()
    if sha256(raw).hexdigest() != archive["sha256"]:
        raise ValueError("function alias archive pin mismatch")
    library = CoffArchive(raw)
    edges = {}
    for member in library.members:
        obj = CoffRecords(library.member(member))
        symbols = list(obj.symbols.values())
        if (obj.optional_header_size or any(s.data or s.relocations for s in obj.sections)
                or len(symbols) != 3 or symbols[0].name != "@comp.id"
                or symbols[0].storage != 3 or symbols[0].section != -1):
            raise ValueError("expected a metadata-only COFF alias member")
        alias = symbols[2]
        target, mode = weak_external(obj, alias)
        if (mode != 3 or target != symbols[1] or target.storage != 2 or target.section
                or target.value or target.type or alias.type or not alias.name or not target.name
                or alias.name == target.name or alias.name in edges):
            raise ValueError("invalid or duplicate function alias")
        edges[alias.name] = target.name
    return {name: functions[target] for name, target in edges.items()
            if target in functions and target not in edges and name not in reserved}


def publishable_functions(report: dict):
    """Yield (symbol, address) for toolchain function rows that may be targets.

    A failed row contradicts the recorded extent or bytes and must not
    publish. A passing or unresolved-relocation row verified its extent and
    body; deeper CRT-internal obligations stay with the component and never
    transfer to the scoped caller.
    """
    for row in report["functions"]:
        if (row.get("result") == Result.FAIL or row.get("boundary") != Result.PASS
                or row.get("bytes") not in (Result.PASS, Result.UNKNOWN)
                or (row.get("bytes") == Result.UNKNOWN and row.get("differing_offsets") != [])
                or row.get("references") not in (Result.PASS, Result.UNKNOWN)):
            continue
        value = (row["address"] if type(row["address"]) is int
                 else int(str(row["address"]), 16))
        yield row["symbol"], value


def system_import_targets(manifests, archives: dict, image_data: bytes, imports=()) -> dict:
    """Thunk entries of freshly verified system-import components, by physical symbol.

    Only rows whose bytes, boundary and references all pass publish; a symbol
    published at two addresses is dropped. These are verification targets,
    not claims.
    """
    interpretations = {}
    for manifest in manifests:
        if not isinstance(manifest, SystemImportManifest):
            continue
        path = archives.get(manifest.component.component_id)
        if not isinstance(path, str) or not path:
            continue
        report = manifest.verify(image_data, Path(path).read_bytes(), imports)
        if report["archive"]["result"] != Result.PASS:
            continue
        for row in report["functions"]:
            if all(row.get(key) == Result.PASS for key in ("boundary", "bytes", "references")):
                interpretations.setdefault(row["physical_record"]["symbol"], set()).add(int(row["address"], 16))
    return {symbol: values.pop() for symbol, values in interpretations.items() if len(values) == 1}


def toolchain_function_targets(manifests, archives: dict, image_data: bytes, imports=(),
                               dependency_targets=None) -> dict:
    """Function entries of freshly verified toolchain components, for a vendor check.

    Uses the same per-row publication rule as ``component_targets``. A symbol
    published at two addresses, or declared as an import, is dropped. Only
    function entries publish: data, absolute and code-section targets stay
    with application measurement.
    """
    imported = {item.symbol for item in imports}
    interpretations = {}
    for manifest in manifests:
        if not isinstance(manifest, ToolchainManifest):
            continue
        path = archives.get(manifest.component.component_id)
        if not isinstance(path, str) or not path:
            continue
        report = verify_toolchain(manifest, image_data, Path(path).read_bytes(), import_bindings=imports,
                                  dependency_targets=dependency_targets)
        if report["archive"]["result"] != Result.PASS:
            continue
        for symbol, value in publishable_functions(report):
            interpretations.setdefault(symbol, set()).add(value)
    return {symbol: values.pop() for symbol, values in interpretations.items()
            if len(values) == 1 and symbol not in imported}


def _vendor_exports(root, manifest, archive, image_data, imports, dependencies):
    """Only unique external definitions from a fresh, fully verified vendor build."""
    from .compiler import Compiler
    from .component_binary import verify_component
    from .components import source_integrity
    from .pe_coff import Coff

    integrity = source_integrity(root, manifest, archive)
    if integrity["result"] != Result.PASS:
        return {}, integrity
    compiler = Compiler(root)
    definitions = {}

    def compile_unit(path, flags):
        data = compiler(path, (), flags)
        unit = path.relative_to(root / manifest.source_root).as_posix()
        for symbol in Coff(data).symbols.values():
            if symbol.storage == 2 and symbol.section > 0:
                definitions.setdefault(symbol.name, []).append(unit)
        return data

    report = verify_component(root, manifest, image_data, compile_unit,
                              import_bindings=imports, dependency_targets=dependencies)
    if compiler.snapshot() != compiler.initial or source_integrity(root, manifest, archive) != integrity:
        raise ValueError("vendor inputs changed during component verification")
    report["source_integrity"] = integrity
    exports = {}
    if report["result"] == Result.PASS:
        for row in report["functions"]:
            if (definitions.get(row["symbol"]) == [row["unit"]]
                    and all(row[key] == Result.PASS for key in ("result", "boundary", "bytes", "references"))):
                exports[row["symbol"]] = int(row["address"], 16)
    return exports, report


def component_targets(root: Path, snapshot: dict, image_data: bytes, *, selected=None) -> tuple[dict, list]:
    """Return ({symbol: address or AbsoluteConstant}, reports) from fresh components.

    Configured archives whose verification does not pass contribute no
    targets and keep their symbols unresolved. A missing or invalid
    configuration refuses rather than inferring any dependency identity.
    """
    from .ownership_source import component_entries
    configuration = read_json(root / "recovery/project.json")
    declared = configuration.get("components") if isinstance(configuration, dict) else None
    configured = {}
    for kind in ("toolchain_archives", "system_import_archives"):
        value = declared.get(kind) if isinstance(declared, dict) else None
        if value is None:
            configured[kind] = {}
            continue
        if (not isinstance(value, dict) or not value
                or not all(isinstance(key, str) and isinstance(path, str) and path
                           for key, path in value.items())):
            raise ValueError(f"component {kind} must map component ids to archive paths")
        configured[kind] = value
    archives = configured["toolchain_archives"]
    system_archives = configured["system_import_archives"]
    vendors = declared.get("vendor_targets", {}) if isinstance(declared, dict) else {}
    if not isinstance(vendors, dict):
        raise ValueError("vendor_targets must map component ids to archive and consumers")
    if not archives and not system_archives and not vendors:
        return {}, []
    targets, reports = {}, []
    toolchain_functions = set()
    interpretations = {}
    configuration_source = SourceConfiguration.from_dict(snapshot["source_configuration"])
    imports = tuple(binding for name, file in snapshot["files"].items()
                    if (Path(name).suffix in configuration_source.extensions
                        and any(name == source_root or name.startswith(source_root + "/")
                                for source_root in configuration_source.roots))
                    if not configuration_source.is_seed(name)
                    for binding in parse_imports(
                        base64.b64decode(file["content_base64"]).decode("utf-8"), name))
    if len({item.symbol for item in imports}) != len(imports):
        raise ValueError("duplicate source import symbol binding in component target snapshot")
    imported_names = {item.symbol for item in imports}
    from .component_original_routing import exact_component_record_bindings
    component_records = exact_component_record_bindings(snapshot)
    product_names = set()
    for record in snapshot.get("records", ()):
        if (record.get("path"), record.get("entity_id")) in component_records:
            continue
        if record.get("candidate_kind") == "source":
            product_names.update(symbol for symbol in
                                 (record.get("emitted_symbol_hint"), record.get("catalogued_symbol"))
                                 if isinstance(symbol, str))
    thunk_targets = system_import_targets([manifest for _, manifest in component_entries(snapshot)],
                                          system_archives, image_data, imports)
    for _, manifest in component_entries(snapshot):
        if isinstance(manifest, SystemImportManifest):
            path = system_archives.get(manifest.component.component_id)
            if path is None:
                continue
            report = manifest.verify(image_data, Path(path).read_bytes(), imports)
            reports.append(report)
            if report["archive"]["result"] != Result.PASS:
                continue
            for row in report["functions"]:
                if any(row[dimension] != Result.PASS
                       for dimension in ("boundary", "bytes", "references")):
                    continue
                # The short record supplies the decorated function symbol.
                # Its distinct __imp_ pointer still resolves only through the
                # source import declaration and original loader table. Neither
                # target establishes current-link selection or a DLL body.
                symbol = row["physical_record"]["symbol"]
                interpretations.setdefault(symbol, []).append(int(row["address"], 16))
            continue
        if not isinstance(manifest, ToolchainManifest):
            continue
        external_data_names = {anchor.name for section in manifest.data_sections
                               for anchor in section.symbols if anchor.storage == 2}
        if external_data_names & imported_names:
            raise ValueError("component symbol is bound as both external data and import")
        if {item.symbol for item in manifest.data_starts} & imported_names:
            raise ValueError("component symbol is bound as both data start and import")
        path = archives.get(manifest.component.component_id)
        if path is None:
            continue
        report = verify_toolchain(manifest, image_data, Path(path).read_bytes(),
                                  dependency_targets=thunk_targets)
        reports.append(report)
        if report["archive"]["result"] != Result.PASS:
            continue
        for symbol, value in publishable_functions(report):
            interpretations.setdefault(symbol, []).append(value)
            toolchain_functions.add(symbol)
        for section in report.get("code_sections", ()):
            for row in section.get("entries", ()):
                if (section.get("result") == Result.PASS
                        and section.get("boundary") == Result.PASS
                        and section.get("bytes") == Result.PASS
                        and section.get("references") == Result.PASS
                        and section.get("entry_inventory") == Result.PASS
                        and row.get("result") == Result.PASS and row.get("callable") is True
                        and row.get("scoped_reference_target") is True
                        and row.get("link_target") is False
                        and row.get("function_extent") == Result.UNKNOWN):
                    value = (int(str(row["address"]), 16) if isinstance(row.get("address"), str)
                             else row.get("address"))
                    if type(value) is int:
                        interpretations.setdefault(row["symbol"], []).append(value)
                        toolchain_functions.add(row["symbol"])
        for row in report.get("absolute_symbols", ()):
            # A member-verified absolute constant resolves every link's fields
            # to the same value; an unverified one stays unresolved.
            if row["result"] == Result.PASS:
                interpretations.setdefault(row["symbol"], []).append(
                    AbsoluteConstant(int(str(row["value"]), 16)))
        for item, row in zip(manifest.data_sections, report.get("data_sections", ()), strict=True):
            # A full section match independently proves the archived external
            # name and its offset within the original contribution. Static
            # anchors remain local and never enter the application target map.
            if row.get("result") == Result.PASS:
                for anchor in item.symbols:
                    if anchor.storage == 2:
                        interpretations.setdefault(anchor.name, []).append(
                            item.span.start + anchor.offset)
    if vendors:
        from .components import VendorManifest, local_path
        units = {row["path"] for row in snapshot["records"]
                 if selected is None or row["entity_id"] in selected}
        manifests = [manifest for _, manifest in component_entries(snapshot)]
        dependencies = None
        for name, options in vendors.items():
            if (not isinstance(options, dict) or set(options) != {"archive", "consumers"}
                    or not isinstance(options["consumers"], list)
                    or not all(isinstance(unit, str) for unit in options["consumers"])):
                raise ValueError("vendor target needs an archive and a list of consumers")
            if not units.intersection(options["consumers"]):
                continue
            manifest, = (m for m in manifests if isinstance(m, VendorManifest)
                         and m.component.component_id == name)
            if dependencies is None:
                dependencies = {**thunk_targets, **toolchain_function_targets(
                    manifests, archives, image_data, imports, dependency_targets=thunk_targets)}
            exports, report = _vendor_exports(root, manifest, local_path(root, options["archive"]),
                                              image_data, imports, dependencies)
            reports.append(report)
            for symbol, value in exports.items():
                interpretations.setdefault(symbol, []).append(value)
    for symbol, values in interpretations.items():
        unique = set(values)
        if len(unique) != 1 or symbol in imported_names:
            continue
        value = next(iter(unique))
        if symbol in product_names:
            product_values = {record["origin"]["address"] for record in snapshot.get("records", ())
                              if record.get("candidate_kind") == "source"
                              and (record.get("path"), record.get("entity_id")) not in component_records
                              and symbol in (record.get("emitted_symbol_hint"),
                                             record.get("catalogued_symbol"))}
            if product_values != {value}:
                continue
        targets[symbol] = value
    if "function_alias_archive" in declared:
        functions = {name: targets[name] for name in toolchain_functions
                     if name in targets and name not in product_names}
        targets.update(_function_aliases(root, declared["function_alias_archive"], functions,
                                         imported_names | product_names | set(interpretations)))
    return targets, reports
