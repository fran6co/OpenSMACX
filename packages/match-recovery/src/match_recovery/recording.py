"""Configured production recording; historical byte obligations, not acceptance.

The installed command owns selection, input capture, measurement and publication.
Compiler commands/recipes stay behind the project's compiler protocol. No report
or object from an earlier invocation can be submitted as recording evidence.
"""

import hashlib
from pathlib import Path
import subprocess

from .claim_integrity import check_claims
from .compiler import Compiler
from .components import relative_path
from .measurement import Measurement
from .model import digest, require_text
from .records import parse_json_value, read_json
from .source import read_file
from .source.model import Mode
from .source.asm import AsmComparison, resolve_fragment_pairs, shared_spans
from .source.model import Tier
from .body_attribution import compare_unit_with_attribution
from .source.recording import record_claims, with_attached_fragments
from .source_history import git
from .source_inventory import image_pin
from .source_selection import measurement_reference_targets, select_records, compilation_context


def _unit(job):
    root, profile, path, records, image, arguments, flags, shared, targets, fragment_pairs = job
    compiler = Compiler(root, profile=profile)
    return compare_unit_with_attribution(records, image, path, arguments, flags, shared,
                                         root=root, compiler=compiler, targets=targets,
                                         fragment_pairs=fragment_pairs)


def record(root: Path, targets, *, image: Path, in_file: str | None = None,
           arguments_file: Path | None = None, jobs: int = 1, slots=None) -> tuple[int, dict]:
    """Measure selected existing annotations and publish only byte-exact tokens.

    The PE/COFF backend currently uses the historical relocation-masked comparer.
    Current strict reference, structure, preservation and full acceptance checks
    are separate. Existing obligations survive regressions; no automatic demotion.
    """
    root = root.resolve()
    if not isinstance(targets, (tuple, list)) or not targets:
        raise ValueError("recording requires an explicit nonempty target selection")
    if type(jobs) is not int or jobs < 1:
        raise ValueError("recording jobs must be a positive integer")
    settings = Measurement.read(root)
    image = image if image.is_absolute() else root / image
    image = image.resolve()
    arguments_path = None
    if arguments_file is not None:
        relative_path(arguments_file.as_posix())
        arguments_path = settings.source.path(root, arguments_file.as_posix())
    staging = root / "build/recovery/publications"

    def inputs():
        # Image may live outside the project, but it must always be the pinned
        # original. Neither caller selection nor a changed file can repin it.
        with image.open("rb") as stream:
            actual = hashlib.file_digest(stream, "sha256").hexdigest()
        if actual != image_pin(root, settings.source):
            raise ValueError("recording requires the configured pinned original image")
        project = read_json(root / "recovery/project.json")
        mapping = project.get("mappings", {})
        database = (settings.source.path(root, mapping["compile_commands"])
                    if isinstance(mapping, dict) and isinstance(mapping.get("compile_commands"), str)
                    else None)
        snapshot = settings.snapshot(root, {
            "head": git(root, "rev-parse", "HEAD").decode().strip(),
            "image": {"path": str(image), "sha256": actual},
            "arguments_file": (hashlib.sha256(arguments_path.read_bytes()).hexdigest()
                               if arguments_path is not None else None),
            "compilation_database": (hashlib.sha256(database.read_bytes()).hexdigest()
                                     if database is not None else None)})
        snapshot["configuration"]["resolved_inputs"] = {
            name: str((root / name).resolve()) for name in snapshot["inputs"]}
        return snapshot

    initial = inputs()
    if any(value is None for value in initial["inputs"].values()):
        raise ValueError("declared recording input is missing")
    for name in (*settings.source.roots, *settings.input_roots):
        directory = settings.source.path(root, name)
        if not directory.is_dir():
            raise ValueError(f"recording input root is missing: {name}")
        if staging.is_relative_to(directory) or directory.is_relative_to(staging):
            raise ValueError("publication staging overlaps a measured input root")
    if any((root / name).is_relative_to(staging) for name in initial["inputs"]):
        raise ValueError("publication staging overlaps a measured input")

    def staging_policy():
        ignored = subprocess.run(["git", "check-ignore", "-q", "build/recovery/publications/"],
                                 cwd=root, capture_output=True)
        if (ignored.returncode != 0 or git(root, "ls-files", "--", "build/recovery/publications/").strip()
                or staging.resolve() != staging):
            raise ValueError("publication staging must be ignored, untracked and unaliased")

    staging_policy()
    records = [row for path in settings.source.files(root) for row in read_file(path)]
    coverage = check_claims(root)
    if coverage["result"] != "pass":
        missing = ", ".join(row["address"] + "/" + row["dimension"] for row in coverage["missing"])
        raise ValueError("historical source obligations are missing: " + missing)
    host = None
    if in_file is not None:
        relative_path(in_file)
        host = settings.source.path(root, in_file)
    selected = select_records(records, targets, host, settings.source.symbol_format)
    # A parent records together with every attached fragment from one combined
    # measurement; the fragments are never independently callable subjects.
    selected = with_attached_fragments(selected, records)
    if any(row.mode is Mode.UNBOUND for row in selected):
        raise ValueError("cannot record an UNBOUND mapping; it has no emitted body to measure")
    # A verified component companion (vendor library binding) is measured by
    # its existing component binary verifier, exactly as `recover measure`
    # does; only an exact pinned-origin binding qualifies. System-import
    # thunks never measure exact through that route.
    component_selected = {}
    if any(row.path.suffix not in settings.unit_extensions for row in selected):
        from .component_original_routing import exact_component_record_bindings
        from .model import Origin
        from .source_inventory import source_snapshot
        owners = exact_component_record_bindings(source_snapshot(root, allow_empty=True))
        pin = image_pin(root, settings.source)
        for row in selected:
            if row.path.suffix in settings.unit_extensions:
                continue
            relative = row.path.relative_to(root).as_posix()
            owner = owners.get((relative, Origin(pin, settings.source.address_space, row.address).entity_id))
            if owner is None or row.function_fragment is not None:
                raise ValueError("selected mapping host is not a configured translation unit")
            component_selected[(row.path, row.line)] = (row, owner)
    arguments = ()
    if arguments_path is not None:
        values = parse_json_value(arguments_path.read_bytes())
        if not isinstance(values, list):
            raise ValueError("compiler arguments file must contain a JSON string array")
        for value in values:
            require_text(value, "compiler argument")
            if "\0" in value:
                raise ValueError("compiler arguments cannot contain NUL")
        arguments = tuple(values)
    shared = shared_spans(records)
    references = measurement_reference_targets(root, settings)
    fragment_pairs = ()
    if any(row.function_fragment is not None for row in selected):
        from .component_original_routing import component_record_identity_candidates
        from .model import Origin
        from .source_inventory import source_snapshot
        candidates = component_record_identity_candidates(source_snapshot(root, allow_empty=True))
        pin = image_pin(root, settings.source)
        component_keys = frozenset(
            (row.path.resolve(), row.address, row.line) for row in records
            if (row.path.relative_to(root).as_posix(),
                Origin(pin, settings.source.address_space, row.address).entity_id) in candidates)
        fragment_pairs, refused = resolve_fragment_pairs(
            records, selected, component_keys=component_keys,
            is_seed=lambda row: settings.source.is_seed(row.path.relative_to(root).as_posix()))
        if any((row.path.resolve(), row.address, row.line) in refused for row in selected):
            raise ValueError("fragment parent/child ownership is ambiguous or conflicts with a component")
    groups = {}
    for row in selected:
        if (row.path, row.line) in component_selected:
            continue
        unit_path = compilation_context(root, row, settings)
        if unit_path.suffix not in settings.unit_extensions:
            raise ValueError("selected mapping context is not a configured translation unit")
        groups.setdefault((unit_path, row.path), []).append(row)
    work = [(root, settings.compiler_profile, unit_path, group, image, arguments,
             settings.flags_for(unit_path.relative_to(root).as_posix()), shared, references,
             tuple(pair for pair in fragment_pairs
                   if any(member.path == marker_path for member in pair.members)))
            for (unit_path, marker_path), group in groups.items()]
    measurements = []

    def validate():
        if inputs() != initial:
            raise ValueError("source, image, history or compiler inputs changed; no claims written")
        staging_policy()
        if arguments_path is not None and arguments_path.resolve() != arguments_path:
            raise ValueError("compiler arguments input is aliased")

    def measure():
        from .source_permute import run_units
        measurements.extend(run_units(_unit, work, root=root, profile=settings.compiler_profile,
                                      jobs=jobs, slots=slots))
        rows = [row for unit in measurements for row in unit.results]
        if component_selected:
            from .component_original_routing import component_claim_result, component_function_observations
            observed, checks = component_function_observations(
                root, image, {key: owner for key, (_row, owner) in component_selected.items()})
            for row, (component_id, _manifest, binding) in component_selected.values():
                observation = observed.get(binding.origin.entity_id)
                _result, verdict = component_claim_result(observation)
                if verdict == "BYTE_EXACT":
                    rows.append((row, AsmComparison(verdict=Tier.BYTE_EXACT)))
                elif verdict == "MISMATCH":
                    rows.append((row, AsmComparison(verdict=Tier.MISMATCH)))
                else:
                    rows.append((row, (observation or {}).get("reason") or next(
                        (item.get("reason") for item in checks if item.get("component") == component_id),
                        None) or "component verifier did not establish an exact binding"))
        return rows

    publication = record_claims(selected, measure=measure, validate=validate, staging_directory=staging)
    def location(row):
        return {"address": row.address_hex, "path": row.path.relative_to(root).as_posix(),
                "line": row.line, "symbol": row.symbol or row.name}
    measured = [{**location(row), "verdict": result.verdict.value, "flags": result.flags,
                 "matching_instructions": result.matching_instructions,
                 "original_instructions": result.original_instructions,
                 # A claim that holds only outside declared post-link image
                 # patch spans says so; the source keeps the declaration.
                 **({"image_patches": list(result.image_patches)} if result.image_patches else {})}
                for row, result in publication.measured]
    return publication.exit_code, {
        "schema_version": 1, "operation": "record", "exit_code": publication.exit_code,
        "result": "pass" if publication.exit_code == 0 else "fail" if publication.exit_code == 1 else "unknown",
        "verification": ("source_masked_bytes_and_component_binary" if component_selected
                         else "historical_masked_bytes_only"), "ready_for_collection": False,
        "selected": len(selected), "measured": measured,
        "image_patched": [row["address"] for row in measured if row.get("image_patches")],
        "unresolved": [{**location(row), "diagnostic": why} for row, why in publication.unresolved],
        "regressed": [location(row) for row, _ in publication.regressed],
        "updated": [location(row) for row in publication.updated],
        "changed_files": [path.relative_to(root).as_posix() for path in publication.changed_files],
        "translation_units": len({unit_path for unit_path, _marker_path in groups}),
        "measurement_groups": len(measurements),
        "unit_flag_sets": settings.witness_grid(unit_path.relative_to(root).as_posix()
                                                for unit_path, _marker_path in groups),
        "compile_attempts": sum(unit.compile_attempts for unit in measurements),
        "reused_attempts": sum(unit.reused_attempts for unit in measurements),
        "input_fingerprint": digest(initial)}
