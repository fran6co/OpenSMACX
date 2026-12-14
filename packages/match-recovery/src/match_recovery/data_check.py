"""Native, read-only initial-data checks through configured compiler interaction."""

from collections import Counter
from pathlib import Path

from .application_binary import select_bindings, validated_context_units
from .function_contexts import qualify_context_targets, referenced_context_units
from .compiler import Compiler
from .generated_binary import check_generated
from .generated_source import read_generated
from .import_source import import_targets, read_imports
from .measurement import Measurement
from .model import Result, digest
from .object_data import check_initial_data, referenced_initial_object_units
from .object_source import (object_targets, read_objects, referenced_object_units,
                            require_disjoint_object_symbols, local_object_targets)
from .literal_source import object_reserved_literal_symbols, read_literals
from .literal_data import check_literals
from .ownership_source import project_view
from .pe_coff import Coff, PeImage
from .shared_source import (read_shared_bindings, referenced_shared_units,
                            resolve_shared_contexts, validate_shared_bindings)
from .shared_binary import check_shared


def check_data(root: Path, image_path: Path, *, symbols=None, compiler=None):
    root = root.resolve()
    settings = Measurement.read(root)
    if symbols is not None and (not isinstance(symbols, (list, tuple)) or not symbols
            or any(not isinstance(s, str) or not s for s in symbols) or len(symbols) != len(set(symbols))):
        raise ValueError("data selection requires nonempty unique source-bound symbols")
    metadata = {"symbols": symbols}
    before = settings.snapshot(root, metadata)
    view, snapshot = project_view(root, allow_empty=True)
    pin = snapshot["image_sha256"]
    image_bytes = image_path.read_bytes()
    image = PeImage(image_bytes, pin)
    bindings = read_objects(root, pin)
    literals = read_literals(root, pin)
    selected = [b for b in bindings if symbols is None or b.symbol in symbols]
    selected_literals = [b for b in literals if symbols is None or b.symbol in symbols]
    selection = [*selected, *selected_literals]
    if symbols is not None and len({b.symbol for b in selection}) != len(selection):
        raise ValueError("bare-symbol data selection is ambiguous across literal owners; check all data")
    if not selection or symbols is not None and {b.symbol for b in selection} != set(symbols):
        raise ValueError("data selection needs source-owned historical object IDs or literal symbols; missing or empty coverage")
    generated, imports = read_generated(root, pin), read_imports(root)
    shared = resolve_shared_contexts(root, read_shared_bindings(root, pin), settings=settings)
    validate_shared_bindings(shared, view)
    _, _, functions = select_bindings(
        view, frozenset(), context_units=validated_context_units(root, snapshot, settings))
    object_symbols = require_disjoint_object_symbols(
        bindings, set(functions), {b.symbol for b in generated}, {b.symbol for b in imports},
        {b.symbol for b in shared}, {b.symbol for b in literals})
    groups = [set(functions), set(object_symbols), {b.symbol for b in generated},
              {b.symbol for b in imports}, {b.symbol for b in shared}]
    if any(group & other for i, group in enumerate(groups) for other in groups[:i]):
        raise ValueError("conflicting function/object/generated/import bindings")
    # A configured build-directory link may select among differing shared
    # COMDAT copies (see shared_binary); an unusable one selects nothing.
    link_observation, link_observation_report = None, None
    if settings.link_observation is not None:
        from .weak_selection import read_link_observation
        try:
            link_observation = read_link_observation(root, dict(settings.link_observation))
            link_observation_report = {"result": Result.PASS, **link_observation.evidence}
        except (OSError, ValueError) as error:
            link_observation_report = {"result": Result.UNKNOWN, "reason": str(error)}
    flags_list = tuple(flags + settings.layout_flags for flags in settings.flag_sets)
    compiler = compiler if compiler is not None else Compiler(root, profile=settings.compiler_profile)
    rows, literal_rows, dependencies, shared_checks, attempts = [], [], [], [], 0
    object_cache = {}
    observed_grid = {}

    def effective(unit, requested):
        suffix = settings.layout_flags if settings.layout_flags and requested[-len(settings.layout_flags):] == settings.layout_flags else ()
        base = requested[:-len(suffix)] if suffix else requested
        return settings.effective_flags(unit, base) + suffix

    for flags in flags_list:
        objects, errors = {}, {}
        effective_by_unit = {}
        pending = {b.unit for b in selection}
        while pending:
            for unit in sorted(pending):
                try:
                    if Path(unit).suffix not in settings.unit_extensions:
                        raise ValueError("object owner is not a configured translation unit")
                    unit_flags = effective(unit, flags)
                    effective_by_unit[unit] = list(unit_flags)
                    observed_grid.setdefault(unit, [])
                    if list(unit_flags) not in observed_grid[unit]:
                        observed_grid[unit].append(list(unit_flags))
                    cache_key = (unit, unit_flags)
                    if cache_key not in object_cache:
                        attempts += 1
                        try:
                            object_cache[cache_key] = (Coff(compiler(root / unit, (), unit_flags)), None)
                        except (OSError, ValueError) as error:
                            object_cache[cache_key] = (None, str(error))
                    obj, error = object_cache[cache_key]
                    if error is not None:
                        errors[unit] = error
                    else:
                        objects[unit] = obj
                except (OSError, ValueError) as error:
                    errors[unit] = str(error)
            pending = (referenced_initial_object_units(selected, bindings, objects)
                       | referenced_shared_units(shared, objects)
                       | referenced_context_units(functions, objects)
                       | referenced_object_units(bindings, {item.object_unit: objects[item.object_unit]
                           for item in shared if item.object_unit in objects})) - objects.keys() - errors.keys()
        resolved_functions, _context_checks = qualify_context_targets(functions, objects)
        targets, _ = object_targets(bindings, objects)
        all_local_data_targets, _ = local_object_targets(bindings, objects)
        # Bounded v4 aliases can also name file statics. The local resolver
        # has already checked their same-owner CodeView storage extent.
        local_data_targets = {
            (item.unit, item.emitted_symbol): all_local_data_targets[(item.unit, item.emitted_symbol)]
            for item in bindings
            if (item.target_local or (item.target_symbol is not None and item.span is not None))
            and (item.unit, item.emitted_symbol) in all_local_data_targets}
        active_literals = [b for b in literals if b.unit in objects or b.unit in errors]
        local_targets, checked_literals = check_literals(active_literals, objects, image, errors=errors)
        wanted_literals = {b.interpretation_id for b in selected_literals}
        literal_rows.extend({**row, "flags": list(effective(row["unit"], flags)), "graph_flags": list(flags)}
                            for row in checked_literals if row["interpretation_id"] in wanted_literals)
        imported, _ = import_targets(imports, objects, image)
        tables, _ = check_generated(generated, objects, image, {**resolved_functions, **targets})
        active_shared = [item for item in shared if item.object_unit in objects
                         or item.object_unit in errors or item.context_error is not None]
        shared_targets, checked_shared = check_shared(active_shared, objects, image,
            {**resolved_functions, **targets, **tables}, import_targets=imported, literal_targets=local_targets, errors=errors,
            merged_literal_names=frozenset({b.symbol for b in literals})
            - object_reserved_literal_symbols(literals, bindings),
            **({"link_observation": link_observation} if link_observation is not None else {}))
        shared_checks.extend({**row, "flags": list(effective(row["unit"], flags)), "graph_flags": list(flags)}
                             for row in checked_shared)
        measured = check_initial_data(selected, objects, image,
            {**resolved_functions, **targets, **imported, **tables, **shared_targets},
            literal_targets=local_targets, local_data_targets=local_data_targets,
            errors=errors)
        rows.extend({**row, "flags": list(effective(row["unit"], flags)), "graph_flags": list(flags)}
                    for row in measured)
        dependencies.append({"flags": list(flags), "compiled_units": sorted(objects), "errors": errors,
                             "unit_flag_sets": {unit: effective_by_unit[unit] for unit in sorted(effective_by_unit)}})
    if settings.snapshot(root, metadata) != before or image_path.read_bytes() != image_bytes:
        raise ValueError("source, compiler inputs or image changed during initial-data measurement")
    counts = Counter(row["content"] for row in (*rows, *literal_rows))
    results = {row["result"] for row in shared_checks} | set(counts)
    result = Result.FAIL if Result.FAIL in results else Result.UNKNOWN if Result.UNKNOWN in results else Result.PASS
    return {"check": "original_initial_data", "schema_version": 1, "result": result,
            **({"link_observation": link_observation_report} if link_observation_report else {}),
            "objects": rows, "selected_objects": len(selected), "counts": dict(counts),
            "literals": literal_rows, "selected_literals": len(selected_literals),
            "shared_functions": shared_checks,
            "compile_attempts": attempts, "trials": dependencies,
            "flag_sets": [list(flags) for flags in flags_list],
            "unit_flag_sets": {unit: trials for unit, trials in sorted(observed_grid.items())},
            "input_fingerprint": digest(before),
            "persisted": False, "ready_for_collection": False,
            "structure_verification": Result.UNKNOWN, "runtime_verification": Result.UNKNOWN,
            "limitations": ["only source-bound objects; legacy trailing-address comments are not coverage",
                            "initial image storage only, not CRT constructors, final link selection or runtime state",
                            "CodeView 5 standalone data extents; unsupported records and missing bounds remain unknown",
                            "all requested compiler trials checked independently; no borrowing data from another trial"]}
