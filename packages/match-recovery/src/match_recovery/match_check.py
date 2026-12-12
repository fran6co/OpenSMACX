"""Whole-source historical match obligations through configured compilation.

This is the current-measurement half of claim verification. Source-history
identity checks, strict references, structural checks and linking are separate.
Seeds remain evidence candidates, but their historical claims are never omitted.
Nothing here banks, demotes, edits, or reuses a previous invocation's verdicts.
"""

from collections import Counter, defaultdict
from dataclasses import replace
from functools import lru_cache, partial
import hashlib
from pathlib import Path
from uuid import uuid4

from .compiler import Compiler
from .mapping_check import build_units
from .measurement import Measurement
from .model import digest
from .records import read_json
from .source_selection import (measurement_reference_targets, snapshot_mappings, selected_source_records,
                               compilation_context)
from .source.asm import (AsmComparison, compare_unit, resolve_fragment_pairs,
                         shared_spans)
from .source.model import Tier
from .source_history import git
from .source_inventory import image_pin
from .source_inventory import source_snapshot
from .source.model import Mode
from .component_original_routing import (component_claim_result, component_function_observations,
                                         component_record_identity_candidates,
                                         exact_component_record_bindings)
from .components import SystemImportManifest
from .model import Origin


@lru_cache(maxsize=1)
def _worker_objects(invocation):
    """Private to one process and one check. Never share across compiler slots."""
    return {}


def _unit(job, *, invocation=None):
    root, profile, path, records, image, flags, shared, fragment_pairs, targets = job
    compiler = Compiler(root, profile=profile)
    objects = _worker_objects(invocation) if invocation is not None else None
    identity = digest(compiler.initial) if objects is not None else None
    hits = 0

    def compile_once(source, arguments, trial):
        nonlocal hits
        # Strict reference checks request the same support objects from many
        # different groups. The outer check guards the complete header tree.
        key = identity, source, arguments, trial, hashlib.sha256(source.read_bytes()).digest()
        if key not in objects:
            objects[key] = compiler(source, arguments, trial)
        else:
            hits += 1
        return objects[key]

    result = compare_unit(records, image, path, (), flags, shared,
                          compiler=compile_once if objects is not None else compiler,
                          fragment_pairs=fragment_pairs, root=root,
                          strict_command_for=lambda _path: (), targets=targets)
    # Cached bytes depend only on the captured identity and source above.
    # Bracket their use with the constructor snapshot and one exit check.
    # Compiler still checks both sides of each real compiler invocation.
    if hits and compiler.snapshot() != compiler.initial:
        raise ValueError("compiler inputs changed during object reuse")
    return replace(result, compile_attempts=result.compile_attempts - hits,
                   reused_attempts=result.reused_attempts + hits)


def _key(record):
    # Different source/seed attempts and repeated markers must not overwrite
    # each other. Source identity/host consistency is also checked separately.
    return record.path, record.address, record.line


def _observation(root, record, observed, *, built, source):
    row = {"address": record.address_hex, "path": record.path.relative_to(root).as_posix(),
           "line": record.line, "name": record.name,
           "symbol": record.symbol if record.mode is Mode.UNBOUND else record.symbol or record.name,
           "source_mode": record.mode.value, "source_state": record.state.value,
           "byte_obligation": record.byte_exact, "shape_obligation": record.semantic}
    row["seed"] = source.is_seed(row["path"])
    unit_path = record.context or row["path"]
    row["compile_context"] = record.context or None
    row["built"] = unit_path in built
    if record.mode is Mode.UNBOUND:
        row.update(verdict="UNBOUND", result="unknown",
                   diagnostic="UNBOUND mapping has no emitted body or compiler recipe",
                   matching_instructions=0, original_instructions=0,
                   compiled_instructions=0, mnemonic_similarity=0.0,
                   allocation_only=False)
        row["built"] = False
        row["compile_context"] = None
        return row
    if record.function_fragment is not None and isinstance(observed, str):
        detail = observed
        row.update(verdict="UNMEASURED_FRAGMENT",
                   diagnostic="non-callable fragment is not independently measurable by historical matching; "
                              + detail,
                   matching_instructions=0, original_instructions=0,
                   compiled_instructions=0, mnemonic_similarity=0.0,
                   allocation_only=False,
                   result="unknown" if record.byte_exact or record.semantic else None)
        return row
    if isinstance(observed, str):
        row.update(verdict="UNRESOLVED", diagnostic=observed)
        held, unmeasured = False, True
    else:
        if not isinstance(observed, AsmComparison):
            raise ValueError("invalid unit comparison observation")
        row.update(verdict=str(observed.verdict), flags=observed.flags,
                   diagnostic=observed.diagnostic,
                   matching_instructions=observed.matching_instructions,
                   original_instructions=observed.original_instructions,
                   compiled_instructions=observed.compiled_instructions,
                   mnemonic_similarity=observed.mnemonic_similarity,
                   allocation_only=observed.allocation_only == "")
        if observed.image_patches:
            # Exact only outside declared post-link image patch spans.
            row["image_patches"] = list(observed.image_patches)
        # A weaker shape claim cannot satisfy a simultaneous byte obligation.
        held = observed.verdict == Tier.BYTE_EXACT or (
            not record.byte_exact and record.semantic and observed.allocation_only == "")
        unmeasured = observed.verdict in (Tier.NO_COMPILE, Tier.SHARED_TAIL, Tier.REFUSED)
    claimed = record.byte_exact or record.semantic
    unresolved_fragment = (record.function_fragment is not None and unmeasured)
    row["result"] = ("pass" if held else "unknown" if unresolved_fragment
                      else "fail" if not unmeasured or row["built"] else "unknown") if claimed else None
    return row


def check_matches(root: Path, image: Path, *, jobs: int = 1, units=None, scope=None, slots=None) -> dict:
    """Ask every current claim and discover unclaimed matches in product TUs.

    Compiler recipe selection stays behind the configured compiler boundary.
    Missing seed recipes are unknown, not an implicit borrowed environment.
    A built claim that loses its compiled subject fails the obligation check;
    unsupported non-TU hosts remain visible and unmeasurable.

    ``units`` (project-relative translation units) restricts measurement to
    those units. A scoped report is never ``pass``: omitted claims are not
    measured, so a clean scope reports ``unknown`` with ``scope.scoped_result``.
    """
    if units is not None:
        units = {Path(name).as_posix() for name in units}
    root = root.resolve()
    if type(jobs) is not int or jobs < 1:
        raise ValueError("match-check jobs must be a positive integer")
    settings = Measurement.read(root)
    image = (image if image.is_absolute() else root / image).resolve()
    project = read_json(root / "recovery/project.json")
    mappings = project.get("mappings")
    if not isinstance(mappings, dict) or "compile_commands" not in mappings:
        raise ValueError("match checking requires a configured compilation database")
    database = settings.source.path(root, mappings["compile_commands"])

    def inputs():
        with image.open("rb") as stream:
            actual = hashlib.file_digest(stream, "sha256").hexdigest()
        if actual != image_pin(root, settings.source):
            raise ValueError("match checking requires the configured pinned original image")
        snapshot = settings.snapshot(root, {
            "head": git(root, "rev-parse", "HEAD").decode().strip(),
            "image": {"path": str(image), "sha256": actual},
            "database": hashlib.sha256(database.read_bytes()).hexdigest()})
        if any(value is None for value in snapshot["inputs"].values()):
            raise ValueError("declared match-check input is missing")
        for name in (*settings.source.roots, *settings.input_roots):
            directory = settings.source.path(root, name)
            if not directory.is_dir():
                raise ValueError(f"match-check input root is missing: {name}")
            if any(path.is_symlink() for path in (directory, *directory.rglob("*"))):
                raise ValueError("match checking cannot enumerate source/input-root symlinks")
        return snapshot

    before = inputs()
    database_bytes = database.read_bytes()
    built, external = build_units(root, database_bytes)
    source_index = source_snapshot(root, image)
    component_owners = exact_component_record_bindings(source_index)
    source_mappings = snapshot_mappings(root, source_index)
    records = selected_source_records(root, source_index, source_mappings)
    shared = shared_spans(records)
    eligible = []
    for record in records:
        if record.mode is Mode.UNBOUND:
            # This is a visible pending source identity even without a legacy
            # claim; never let omission make the remaining claims look complete.
            eligible.append(record)
            continue
        claimed = record.byte_exact or record.semantic
        name = record.path.relative_to(root).as_posix()
        context = compilation_context(root, record, settings)
        unit_name = context.relative_to(root).as_posix()
        if not claimed and not (unit_name in built and record.name and record.image_spans):
            continue
        eligible.append(record)
    component_candidates = component_record_identity_candidates(source_index)
    pin = image_pin(root, settings.source)
    component_keys = set()
    for record in records:
        name = record.path.relative_to(root).as_posix()
        entity = Origin(pin, settings.source.address_space, record.address).entity_id
        if (name, entity) in component_candidates:
            component_keys.add((record.path.resolve(), record.address, record.line))
    fragment_pairs, fragment_refused = resolve_fragment_pairs(
        records, eligible, component_keys=frozenset(component_keys),
        is_seed=lambda row: settings.source.is_seed(row.path.relative_to(root).as_posix()))
    pair_by_record = {}
    for pair in fragment_pairs:
        # A terminal pair or a whole EH cleanup group: every member needs it.
        for member in pair.members:
            pair_by_record[(member.path.resolve(), member.address, member.line)] = pair
    groups, unsupported, component_selected, pairs_by_path = defaultdict(list), [], {}, defaultdict(list)
    for record in eligible:
        name = record.path.relative_to(root).as_posix()
        if record.mode is Mode.UNBOUND:
            unsupported.append(_observation(root, record, "UNBOUND mapping has no emitted body or compiler recipe",
                                            built=built, source=settings.source))
            continue
        entity = Origin(pin, settings.source.address_space, record.address).entity_id
        owner = component_owners.get((name, entity))
        record_key = (record.path.resolve(), record.address, record.line)
        if record_key in fragment_refused:
            row = _observation(root, record, "fragment parent/child ownership is ambiguous or conflicts with a component",
                               built=built, source=settings.source)
            row["result"] = "unknown" if (record.byte_exact or record.semantic) else None
            unsupported.append(row)
        elif record.function_fragment is not None and record_key not in pair_by_record:
            row = _observation(root, record, "fragment has no unambiguous same-TU parent support",
                               built=built, source=settings.source)
            row["result"] = "unknown" if (record.byte_exact or record.semantic) else None
            unsupported.append(row)
        elif owner is not None:
            component_selected[(name, record.line)] = (record, owner)
        elif compilation_context(root, record, settings).suffix not in settings.unit_extensions:
            row = _observation(root, record, "mapping host is not a configured translation unit",
                               built=built, source=settings.source)
            row["result"] = "unknown" if (record.byte_exact or record.semantic) else None
            unsupported.append(row)
        else:
            unit_path = compilation_context(root, record, settings)
            group_key = (unit_path, record.path)
            groups[group_key].append(record)
            pair = pair_by_record.get(record_key)
            if pair is not None and pair not in pairs_by_path[group_key]:
                pairs_by_path[group_key].append(pair)
    omitted = None
    if units is not None:
        kept = {key: value for key, value in groups.items() if key[0].relative_to(root).as_posix() in units}
        omitted = {"measurement_groups": len(groups) - len(kept), "unsupported_hosts": len(unsupported),
                   "component_claims": len(component_selected)}
        groups = defaultdict(list, kept)
        unsupported, component_selected = [], {}
    references = measurement_reference_targets(root, settings, source_index)
    work = [(root, settings.compiler_profile, unit_path, group, image,
             settings.flags_for(unit_path.relative_to(root).as_posix()), shared,
             tuple(pairs_by_path[group_key]), references)
            for group_key, group in sorted(groups.items())
            for unit_path, _marker_path in (group_key,)]
    if inputs() != before:
        raise ValueError("match inputs changed before compilation")
    from .source_permute import run_units
    worker = partial(_unit, invocation=uuid4().hex) if slots and len(work) > 1 else _unit
    measurements = run_units(worker, work, root=root, profile=settings.compiler_profile, jobs=jobs, slots=slots)
    if inputs() != before or database.read_bytes() != database_bytes:
        raise ValueError("source, image, history or compiler inputs changed during match checking")
    component_functions, component_checks = component_function_observations(
        root, image, {key: value[1] for key, value in component_selected.items()}) if component_selected else ({}, [])
    if inputs() != before or database.read_bytes() != database_bytes:
        raise ValueError("source, image, history or component inputs changed during match checking")
    rows = list(unsupported)
    for job, unit in zip(work, measurements, strict=True):
        # The selection, not a worker's report length, defines coverage.
        expected = job[3]
        if (len(unit.results) != len(expected)
                or [_key(row) for row, _ in unit.results] != [_key(row) for row in expected]
                or any(row != selected for (row, _), selected in zip(unit.results, expected))):
            raise ValueError("unit comparison did not cover the selected source mappings")
        rows.extend(_observation(root, row, result, built=built, source=settings.source)
                    for row, result in unit.results)
    for (name, _), (record, owner) in component_selected.items():
        component_id, _, binding = owner
        observed = component_functions.get(binding.origin.entity_id)
        outcome, verdict = component_claim_result(observed)
        backend = observed.get("measurement_backend", "component_binary") if observed else (
            "system_import_original_thunk" if isinstance(owner[1], SystemImportManifest)
            else "component_binary")
        byte_claim = record.byte_exact
        shape_claim = record.semantic or record.byte_exact
        row = {"address": record.address_hex, "path": name, "line": record.line,
               "name": record.name, "symbol": record.symbol or record.name,
               "byte_obligation": byte_claim, "shape_obligation": shape_claim,
               "seed": settings.source.is_seed(name), "built": False,
               "result": outcome if (byte_claim or shape_claim) else None,
               "verdict": verdict, "measurement_backend": backend,
               "component": component_id, "component_unit": binding.unit,
               "provenance": ("verified_system_import_original_thunk" if backend == "system_import_original_thunk"
                              else "verified_component_mapping")}
        if observed is None:
            row["diagnostic"] = next((item["reason"] for item in component_checks
                                      if item["component"] == component_id),
                                     "component verifier returned no row for the exact original identity")
        else:
            row["component_dimensions"] = {dimension: observed.get(dimension)
                                            for dimension in ("bytes", "boundary", "references")}
            if observed.get("dependency_verification"):
                row["dependency_verification"] = observed["dependency_verification"]
            if observed.get("reason"):
                row["diagnostic"] = observed["reason"]
        rows.append(row)
    rows.sort(key=lambda row: (row["path"], row["line"], row["address"]))
    claims = [row for row in rows if row["byte_obligation"] or row["shape_obligation"]]
    counts = Counter(row["result"] for row in claims)
    unbound = [row for row in rows if row.get("source_mode") == Mode.UNBOUND.value]
    unclaimed_unbound_unknowns = sum(row["result"] == "unknown"
                                     and not (row["byte_obligation"] or row["shape_obligation"])
                                     for row in unbound)
    if unclaimed_unbound_unknowns:
        counts["unknown"] += unclaimed_unbound_unknowns
    result = "fail" if counts["fail"] else "unknown" if counts["unknown"] or not claims else "pass"
    scope_report = None
    if units is not None:
        # Omitted units are unmeasured, so a clean scope is never a pass.
        scope_report = {**(scope or {}), "complete": False, "units": sorted(units),
                        "omitted": omitted, "scoped_result": result}
        if result == "pass":
            result = "unknown"
    unclaimed = [row for row in rows if not row["byte_obligation"] and not row["shape_obligation"]]
    return {
        "schema_version": 1, "check": "historical_source_matches", "result": result,
        "verification": ("source_and_system_import_original_thunks"
                         if any(row.get("measurement_backend") == "system_import_original_thunk" for row in rows)
                         else "source_masked_bytes_and_component_binary" if component_selected
                         else "historical_masked_bytes_only"),
        "claims": len(claims), "counts": dict(counts),
        "verified": sum(row["result"] == "pass" and row["verdict"] == "BYTE_EXACT" for row in claims),
        "semantic": sum(row["result"] == "pass" and row["verdict"] != "BYTE_EXACT" for row in claims),
        # Included in "verified" or "free": exact only outside declared
        # post-link image patch spans (RECOVERY_IMAGE_PATCH).
        "image_patched": [row["address"] for row in rows
                          if row.get("image_patches") and row.get("verdict") == "BYTE_EXACT"],
        "regressed": [row for row in claims if row["result"] == "fail"],
        "unverifiable": [row for row in claims if row["result"] == "unknown"] + [
            row for row in unbound
            if not (row["byte_obligation"] or row["shape_obligation"])],
        "free": [row for row in unclaimed if row["verdict"] == "BYTE_EXACT"],
        "near_miss": [row for row in unclaimed if row["verdict"] != "BYTE_EXACT"
                      and 0 < row.get("original_instructions", 0) - row.get("matching_instructions", 0) <= 3],
        "allocation_only": [row for row in unclaimed if row["verdict"] != "BYTE_EXACT" and row.get("allocation_only")],
        "measurements": rows,
        "translation_units": len({unit_path for unit_path, _marker_path in groups}),
        "measurement_groups": len(groups),
        "unit_flag_sets": settings.witness_grid(unit_path.relative_to(root).as_posix()
                                                for unit_path, _marker_path in groups),
        "unsupported_hosts": unsupported,
        "component_checks": component_checks,
        "compile_attempts": sum(unit.compile_attempts for unit in measurements),
        "reused_attempts": sum(unit.reused_attempts for unit in measurements),
        "external_build_inputs": external, "input_fingerprint": digest(before),
        **({"scope": scope_report} if scope_report is not None else {}),
        "persisted": False, "ready_for_collection": False,
        "limitations": ["historical masked-byte obligations, not strict reference or structural correctness",
                        "source-history identity coverage, source integrity and intended build ownership are separate checks",
                        "no implicit donor recipe for seed evidence; unresolved historical claims remain unknown",
                        "no claims is unverified, not an empty successful recovery",
                        "no final-link selection or runtime behavior proof"],
    }
