"""Bounded original initialization versus compiled object data and references.

Only source-declared extents are checked. Compiler type metadata supplies the
candidate extent; no inferred next-symbol boundary or four-byte scalar guess,
except the decoration-checked VC6 local-static extent in `codeview_data`.
Passing initial storage says nothing about later constructors or lifetime.
"""

import hashlib

from .binary import Relocation, RelocationKind, compare_bound_code
from .codeview_data import data_layout
from .model import Result
from .pe_coff import static_name_matches


MAX_OBJECT_BYTES = 16 * 1024 * 1024


def referenced_initial_object_units(selected, bindings, objects):
    """Schedule only targets of requested initializers, not their TU's functions.

    A target needs its compiled definition, not proof of its own initializer
    unless independently selected. Missing bounds/types remain checker gaps.
    """
    from .object_source import object_targets, validate_object_symbol_ownership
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
    required = set()
    validated_targets, _ = object_targets(bindings, objects)
    for binding in selected:
        if binding.span is None or binding.unit not in objects:
            continue
        obj = objects[binding.unit]
        if ((binding.parent_symbol is not None or binding.target_symbol is not None)
                and binding.emitted_symbol not in validated_targets):
            continue
        try:
            if binding.parent_symbol is not None:
                from .codeview_data import member_data_layout
                observed = member_data_layout(obj, binding.parent_symbol, binding.member_path)
            else:
                observed = data_layout(obj, binding.emitted_symbol)
        except ValueError:
            continue
        if observed["size"] != binding.span.end - binding.span.start:
            continue
        if not observed["section"]:
            continue  # A common allocation has no relocations.
        start, end = observed["offset"], observed["offset"] + observed["size"]
        for offset, index, kind in obj.sections[observed["section"] - 1].relocations:
            symbol = obj.symbols[index]
            if kind == 6 and start <= offset <= end - 4 and symbol.storage == 2 and symbol.name in owners:
                required.add(owners[symbol.name])
    return frozenset(required)


def _suffixed_static(obj, unit, index, local_data_targets):
    """The declared TU-local key whose unique definition is this VC5 `$S<n>` static."""
    from .object_source import _local_data_symbol
    name = obj.symbols[index].name
    keys = [key for key in local_data_targets
            if key[0] == unit and static_name_matches(name, 3, key[1])]
    if len(keys) != 1:
        return None
    definition = _local_data_symbol(obj, keys[0][1])
    return keys[0] if definition is not None and definition.index == index else None


def check_initial_data(bindings, objects, image, targets, *, literal_targets=None,
                       local_data_targets=None, errors=None):
    pin = hashlib.sha256(image.data).hexdigest()
    if any(b.origin.image_sha256 != pin or b.origin.address_space != "pe:va" for b in bindings):
        raise ValueError("object data binding belongs to another image")
    rows = []
    local_data_targets = dict(local_data_targets or {})
    local_target_names = {binding.emitted_symbol for binding in bindings if binding.target_local}
    if local_target_names & set(targets):
        raise ValueError("TU-local object target conflicts with a global initial-data target")
    literal_names = {key[1] for key in (literal_targets or {})}
    if local_target_names & literal_names:
        raise ValueError("TU-local object target conflicts with a literal target")
    for binding in bindings:
        row = {"symbol": binding.symbol, "unit": binding.unit, "address": f"0x{binding.origin.address:08X}",
               "source": {"path": binding.unit, "line": binding.line}, "definition": Result.UNKNOWN,
               "content": Result.UNKNOWN, "lifetime": Result.UNKNOWN}
        row["target_symbol"] = binding.emitted_symbol
        if binding.parent_symbol is not None:
            row["parent_symbol"] = binding.parent_symbol
            row["member_path"] = ".".join(binding.member_path)
        if binding.span is not None:
            row["interpretation_id"] = binding.interpretation_id
        try:
            if binding.unit not in objects:
                raise ValueError((errors or {}).get(binding.unit, "object owner was not compiled"))
            obj = objects[binding.unit]
            if binding.parent_symbol is not None:
                from .codeview_data import member_data_layout
                observed = member_data_layout(obj, binding.parent_symbol, binding.member_path)
                resolved_base = binding.origin.address - observed["member_offset"]
                if targets.get(binding.parent_symbol) != resolved_base:
                    raise ValueError("member path lacks a consistent original parent-base binding")
                if binding.span is not None and observed["size"] != binding.span.end - binding.span.start:
                    row.update(definition=Result.PASS, compiler_storage=observed, content=Result.FAIL,
                               proof={"result": Result.FAIL, "boundary": Result.FAIL,
                                      "bytes": Result.UNKNOWN, "references": Result.UNKNOWN,
                                      "original_size": binding.span.end - binding.span.start,
                                      "candidate_size": observed["size"]})
                    rows.append(row)
                    continue
            else:
                if binding.target_local:
                    if local_data_targets.get((binding.unit, binding.emitted_symbol)) != binding.origin.address:
                        raise ValueError("TU-local target lacks a validated ordinary same-owner data definition")
                elif (binding.target_symbol is not None
                      and targets.get(binding.emitted_symbol) != binding.origin.address
                      # A bounded v4 alias may name a same-owner file static:
                      # local_object_targets validated its unique definition
                      # and CodeView extent against the declared span.
                      and local_data_targets.get((binding.unit, binding.emitted_symbol))
                      != binding.origin.address):
                    raise ValueError("direct target alias lacks a validated external object definition")
                observed = data_layout(obj, binding.emitted_symbol)
            row.update(definition=Result.PASS, compiler_storage=observed)
            if binding.span is None:
                raise ValueError("original object extent is not declared; initial data remains unverified")
            size = binding.span.end - binding.span.start
            if observed["size"] != size:
                row.update(content=Result.FAIL, proof={"result": Result.FAIL, "boundary": Result.FAIL,
                           "bytes": Result.UNKNOWN, "references": Result.UNKNOWN,
                           "original_size": size, "candidate_size": observed["size"]})
                rows.append(row)
                continue
            if size > MAX_OBJECT_BYTES:
                raise ValueError("object exceeds the bounded initial-data comparison limit")
            start, end = observed["offset"], observed["offset"] + size
            section = obj.sections[observed["section"] - 1] if observed["section"] else None
            if section is None:
                candidate = bytes(size)  # common allocation, zero-filled by the linker
            elif section.flags & 0x80:
                if section.flags & 0x40 or section.data or section.relocations:
                    raise ValueError("unsupported initialized or relocated COFF zero-fill section")
                candidate = bytes(size)
            else:
                if end > len(section.data):
                    raise ValueError("truncated compiled object initialization")
                candidate = section.data[start:end]
            relocations, resolved = [], {}
            for offset, index, kind in section.relocations if section is not None else ():
                if kind == 0:
                    continue
                if kind not in (6, 20):
                    raise ValueError("unsupported relocation in object data section")
                if offset >= end or offset + 4 <= start:
                    continue
                if not start <= offset <= end - 4 or kind != 6:
                    raise ValueError("object extent cuts or contains an unsupported data relocation")
                symbol = obj.symbols[index]
                relocations.append(Relocation(offset - start, RelocationKind.ABSOLUTE32, str(index)))
                local_key = (binding.unit, symbol.name)
                if local_key in (literal_targets or {}):
                    if symbol.section > 0 and literal_targets[local_key] is not None:
                        resolved[str(index)] = literal_targets[local_key]
                elif symbol.storage == 3 and local_key in local_data_targets:
                    resolved[str(index)] = local_data_targets[local_key]
                elif symbol.storage == 3 and (declared := _suffixed_static(obj, binding.unit, index,
                                                                         local_data_targets)):
                    resolved[str(index)] = local_data_targets[declared]
                elif symbol.storage == 2 and symbol.name in targets and symbol.section >= 0:
                    if symbol.section == 0 and symbol.value:
                        continue  # COFF common allocation is not a selected definition.
                    resolved[str(index)] = targets[symbol.name]
            proof = compare_bound_code(binding.span, image.read_initial(binding.span), candidate,
                                       tuple(relocations), resolved,
                                       original_absolute_sites=image.absolute_sites(binding.span))
            for relocation in proof.get("relocations", []):
                relocation["symbol"] = obj.symbols[int(relocation["target"])].name
            row.update(content=proof["result"], proof=proof)
        except ValueError as error:
            row["reason"] = str(error)
        rows.append(row)
    return rows
