"""Load-bearing vendor mappings in companion C/C++ source annotations.

Upstream files stay byte-for-byte unmodified. A *.recovery.h beside the vendor
directory owns its image bindings and build inputs; no external JSON ledger is
needed. This representation stores no current measurement or derived file hash.
"""

from __future__ import annotations

import re

from .components import ComponentManifest, SystemImportManifest, ToolchainManifest, VendorManifest
from .records import parse_json


BEGIN = "// RECOVERY_COMPONENT_BEGIN v1"
END = "// RECOVERY_COMPONENT_END"


def _hex(value: object) -> int:
    if not isinstance(value, str) or not re.fullmatch(r"0x[0-9a-fA-F]+", value):
        raise ValueError("source addresses must be hexadecimal strings")
    return int(value, 16)


def parse_component(text: str) -> ComponentManifest:
    lines = text.splitlines()
    starts = [index for index, line in enumerate(lines) if line.startswith("// RECOVERY_COMPONENT_BEGIN")]
    ends = [index for index, line in enumerate(lines) if line.startswith("// RECOVERY_COMPONENT_END")]
    if len(starts) != 1 or len(ends) != 1 or starts[0] >= ends[0]:
        raise ValueError("expected exactly one complete component annotation")
    if lines[starts[0]] != BEGIN or lines[ends[0]] != END:
        raise ValueError("unsupported component annotation syntax")
    body = lines[starts[0] + 1:ends[0]]
    if any(not line.startswith("// ") for line in body):
        raise ValueError("component metadata must remain C/C++ comments")
    data = parse_json("\n".join(line[3:] for line in body))
    if not isinstance(data, dict):
        raise ValueError("component annotation must be an object")
    image = data.pop("image", None)
    if not isinstance(image, dict) or set(image) != {"sha256", "address_space"}:
        raise ValueError("component annotation needs one pinned image/address space")
    if not isinstance(data.get("bindings"), list):
        raise ValueError("component annotation bindings must be an array")
    if not data["bindings"] and not (data.get("code_sections") or data.get("data_sections")
                                     or data.get("data_starts")):
        raise ValueError("component annotation needs an original function or section binding")
    for binding in data["bindings"]:
        if not isinstance(binding, dict) or "origin" not in binding or not isinstance(binding.get("spans"), list):
            raise ValueError("invalid source binding")
        binding["origin"] = {"image_sha256": image["sha256"], "address_space": image["address_space"],
                             "address": _hex(binding["origin"])}
        spans = []
        for span in binding["spans"]:
            if not isinstance(span, str) or len(span.split("-")) != 2:
                raise ValueError("invalid source span")
            start, end = span.split("-")
            spans.append({"start": _hex(start), "end": _hex(end)})
        binding["spans"] = spans
    if data.get("kind") == "toolchain_component":
        return ToolchainManifest.from_dict(data)
    if data.get("kind") == "system_import_component":
        return SystemImportManifest.from_dict(data)
    return VendorManifest.from_dict(data)


def parse_component_entries(sources: dict[str, str]) -> list[tuple[str, ComponentManifest]]:
    """Validate one coherent source snapshot, including ownership across roots."""
    entries = [(name, parse_component(text)) for name, text in sorted(sources.items()) if name.endswith(".recovery.h")]
    manifests = [manifest for _, manifest in entries]
    ids = [manifest.component.component_id for manifest in manifests]
    if len(ids) != len(set(ids)):
        raise ValueError("duplicate component ids")
    entities = [binding.origin.entity_id for manifest in manifests for binding in manifest.bindings]
    entities.extend(item.origin.entity_id for manifest in manifests if isinstance(manifest, ToolchainManifest)
                    for item in manifest.data_starts)
    if len(entities) != len(set(entities)):
        raise ValueError("original binding owned by multiple components")
    entry_rows = [(manifest.component.component_id, manifest, section, anchor,
                   section.span.start + anchor.offset)
                  for manifest in manifests if isinstance(manifest, ToolchainManifest)
                  for section in manifest.code_sections for anchor in section.entries]
    entry_origins = {}
    for component_id, _manifest, section, _anchor, address in entry_rows:
        origin = (section.origin.image_sha256, section.origin.address_space, address)
        owner = (component_id, section.unit, section.section)
        if entry_origins.setdefault(origin, owner) != owner:
            raise ValueError("duplicate original code-entry identity")
    target_owners = {}
    for manifest in manifests:
        names = [binding.symbol for binding in manifest.bindings]
        if isinstance(manifest, ToolchainManifest):
            names.extend(item.symbol for item in manifest.absolute_symbols)
            names.extend(item.symbol for item in manifest.data_starts)
            names.extend(anchor.name for section in manifest.code_sections for anchor in section.entries)
            names.extend(anchor.name for section in manifest.data_sections for anchor in section.symbols
                         if anchor.storage == 2)
        for name in names:
            previous = target_owners.setdefault(name, manifest.component.component_id)
            if previous != manifest.component.component_id:
                raise ValueError("component target symbol is declared by multiple components")
    for manifest in manifests:
        if not isinstance(manifest, ToolchainManifest):
            continue
        for start in manifest.data_starts:
            for other in manifests:
                spans = [span for binding in other.bindings for span in binding.spans]
                if isinstance(other, ToolchainManifest):
                    spans.extend(item.span for item in other.data_sections + other.code_sections)
                if any(span.start <= start.origin.address < span.end for span in spans):
                    raise ValueError("component data start overlaps a function or section")
    entry_names = {}
    for component_id, manifest, section, anchor, address in entry_rows:
        owner = (component_id, manifest, section, anchor, address)
        if anchor.name in entry_names and entry_names[anchor.name][0] != component_id:
            raise ValueError("code-entry symbol is declared by multiple components")
        entry_names[anchor.name] = owner
        origin = (section.origin.image_sha256, section.origin.address_space, address)
        for other_manifest in manifests:
            for binding in other_manifest.bindings:
                binding_origin = (binding.origin.image_sha256, binding.origin.address_space,
                                  binding.origin.address)
                if binding.symbol == anchor.name and not (
                        other_manifest.component.component_id == component_id
                        and binding.unit == section.unit and binding_origin == origin
                        and all(section.span.start <= span.start < span.end <= section.span.end
                                for span in binding.spans)):
                    raise ValueError("code-entry symbol conflicts with a component function binding")
                if binding_origin == origin and not (
                        other_manifest.component.component_id == component_id
                        and binding.unit == section.unit and binding.symbol == anchor.name
                        and all(section.span.start <= span.start < span.end <= section.span.end
                                for span in binding.spans)):
                    raise ValueError("code-entry identity conflicts with a component function binding")
            if isinstance(other_manifest, ToolchainManifest) and any(
                    item.symbol == anchor.name for item in other_manifest.absolute_symbols):
                raise ValueError("code-entry symbol conflicts with a component absolute binding")
    return entries
