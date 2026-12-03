"""Native dependency inventory and checks using source/configuration inputs."""

from dataclasses import asdict
import hashlib
from pathlib import Path

from .component_source import parse_components
from .components import SystemImportManifest, ToolchainManifest, source_integrity
from .fingerprint import input_snapshot
from .model import Result
from .source_config import SourceConfiguration
from .source_inventory import image_pin, source_snapshot, assert_snapshot_current


def component_snapshot(root: Path):
    root = root.resolve()
    configuration = SourceConfiguration.read(root)

    def paths():
        return [path for path in configuration.files(root)
                if path.name.endswith(".recovery.h") and not configuration.is_seed(path.relative_to(root).as_posix())]

    selected = paths()
    names = [path.relative_to(root).as_posix() for path in selected]
    inputs = ["recovery/project.json", configuration.image_pin, *names]
    before = input_snapshot(root, inputs, asdict(configuration))
    pin = image_pin(root, configuration)
    manifests = parse_components({name: configuration.path(root, name).read_text(encoding="utf-8") for name in names})
    if any(binding.origin.image_sha256 != pin or binding.origin.address_space != configuration.address_space
           for manifest in manifests for binding in manifest.bindings):
        raise ValueError("component bindings refer to a different original image/address space")
    if (configuration != SourceConfiguration.read(root) or selected != paths()
            or before != input_snapshot(root, inputs, asdict(configuration))):
        raise ValueError("component source changed during inventory")
    return manifests, before


def execute(root: Path, arguments: dict):
    root = root.resolve()
    manifests, before = component_snapshot(root)
    action = arguments["action"]
    if action == "list":
        return 0, [{"component": asdict(manifest.component), "workflow": manifest.component.workflow,
                    "bindings": len(manifest.bindings)} for manifest in manifests]
    selected = [manifest for manifest in manifests if manifest.component.component_id == arguments["component"]]
    if len(selected) != 1:
        raise ValueError(f"expected one component named {arguments['component']}")
    manifest, = selected
    toolchain = isinstance(manifest, ToolchainManifest)
    system_import = isinstance(manifest, SystemImportManifest)
    if action == "check-link":
        if not toolchain:
            raise ValueError("linked component verification currently requires a precompiled toolchain dependency")
        from .component_link import check_toolchain_link
        result = check_toolchain_link(root, manifest, arguments["archive"], library=arguments["library"])
        if component_snapshot(root) != (manifests, before):
            raise ValueError("component inputs changed during linked verification")
        if arguments.get("summary"):
            result.pop("functions", None)
        return {Result.PASS: 0, Result.FAIL: 1, Result.UNKNOWN: 3}[result["result"]], result
    if action == "propose-entries":
        if not toolchain:
            raise ValueError("entry proposals require a precompiled toolchain component")
        from .component_proposals import propose_toolchain_entries
        from .component_source import parse_component_entries, render_component
        from .import_source import read_imports

        image_path = Path(arguments["image"])
        image_path = image_path if image_path.is_absolute() else root / image_path
        archive_path = Path(arguments["archive"])
        archive_path = archive_path if archive_path.is_absolute() else root / archive_path
        image_data, archive_data = image_path.read_bytes(), archive_path.read_bytes()
        imports_epoch = source_snapshot(root, allow_empty=True)
        imports = read_imports(root)
        assert_snapshot_current(root, imports_epoch)
        sources = input_snapshot(root, [], manifest.to_dict())
        report = propose_toolchain_entries(manifest, image_data, archive_data, import_bindings=imports)
        candidate = ToolchainManifest.from_dict(report["candidate_manifest"])
        if candidate.component.component_id != manifest.component.component_id:
            raise ValueError("entry proposal changed the selected component identity")
        candidate_manifests = [
            candidate if item.component.component_id == manifest.component.component_id else item
            for item in manifests]
        candidate_sources = {
            f"candidate-{index}.recovery.h": render_component(item)
            for index, item in enumerate(candidate_manifests)
        }
        try:
            parse_component_entries(candidate_sources)
        except ValueError as error:
            raise ValueError(f"candidate conflicts with current component ownership: {error}") from error
        assert_snapshot_current(root, imports_epoch)
        if (component_snapshot(root) != (manifests, before)
                or input_snapshot(root, [], manifest.to_dict()) != sources
                or image_path.read_bytes() != image_data
                or archive_path.read_bytes() != archive_data):
            raise ValueError("component, import, image or archive inputs changed during entry proposal")
        return 0, report
    if (toolchain or system_import) and action != "check-binary":
        raise ValueError("precompiled dependencies have no upstream source; use check-binary --archive")
    inputs = [] if toolchain or system_import else [manifest.source_root + "/" + item.path for item in manifest.files]
    sources = input_snapshot(root, inputs, manifest.to_dict())
    external = arguments.get("image" if action == "check-binary" else "archive")
    if external is not None:
        external = Path(external)
        external = external if external.is_absolute() else root / external
    elif action == "check-binary":
        raise ValueError("component binary verification requires an original image")

    def external_digest():
        if external is None:
            return None
        with external.open("rb") as stream:
            return hashlib.file_digest(stream, "sha256").hexdigest()

    original_digest = external_digest()
    archive_path, archive_data = None, None
    if toolchain or system_import:
        if arguments.get("archive") is None:
            raise ValueError("precompiled dependency binary verification requires --archive")
        archive_path = Path(arguments["archive"])
        archive_path = archive_path if archive_path.is_absolute() else root / archive_path
        archive_data = archive_path.read_bytes()
    elif action == "check-binary" and arguments.get("archive") is not None:
        raise ValueError("--archive in check-binary is for precompiled toolchain dependencies")
    if action == "check-source":
        result = source_integrity(root, manifest, external)
    elif action == "check-binary":
        from .import_source import read_imports
        # Imports may live outside the component companion. Cover their full
        # configured source epoch, including added/removed files and seed policy.
        import_source = source_snapshot(root, allow_empty=True)
        imports = read_imports(root)
        assert_snapshot_current(root, import_source)
        if system_import:
            result = manifest.verify(external.read_bytes(), archive_data, imports)
        elif toolchain:
            from .component_binary import verify_toolchain
            from .component_targets import system_import_targets
            from .records import read_json
            configured = read_json(root / "recovery/project.json").get("components", {})
            system_archives = (configured.get("system_import_archives", {})
                               if isinstance(configured, dict) else {})
            image_data = external.read_bytes()
            thunks = system_import_targets(manifests, system_archives if isinstance(system_archives, dict) else {},
                                           image_data, imports)
            result = verify_toolchain(manifest, image_data, archive_data, import_bindings=imports,
                                      dependency_targets=thunks)
        else:
            from .compiler import Compiler
            from .component_binary import verify_component
            from .component_targets import toolchain_function_targets
            from .records import read_json
            image_data = external.read_bytes()
            configured = read_json(root / "recovery/project.json").get("components", {})
            archives = configured.get("toolchain_archives", {}) if isinstance(configured, dict) else {}
            from .component_targets import system_import_targets
            system_archives = configured.get("system_import_archives", {}) if isinstance(configured, dict) else {}
            thunks = system_import_targets(manifests, system_archives if isinstance(system_archives, dict) else {},
                                           image_data, imports)
            dependencies = {**thunks, **toolchain_function_targets(
                manifests, archives if isinstance(archives, dict) else {}, image_data, imports,
                dependency_targets=thunks)}
            compiler = Compiler(root)
            result = verify_component(root, manifest, image_data,
                                      lambda path, flags: compiler(path, (), flags), import_bindings=imports,
                                      dependency_targets=dependencies)
            if compiler.snapshot() != compiler.initial:
                raise ValueError("compiler inputs changed during component verification")
        assert_snapshot_current(root, import_source)
        if arguments.get("summary"):
            result.pop("functions")
    else:
        raise ValueError("unsupported component operation")
    if (component_snapshot(root) != (manifests, before)
            or input_snapshot(root, inputs, manifest.to_dict()) != sources
            or external_digest() != original_digest
            or archive_path is not None and archive_path.read_bytes() != archive_data):
        raise ValueError("component inputs changed during verification")
    return {Result.PASS: 0, Result.FAIL: 1, Result.UNKNOWN: 3}[result["result"]], result
