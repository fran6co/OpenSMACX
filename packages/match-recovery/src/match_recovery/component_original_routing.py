"""Exact joins between ORIGINAL markers and component-owned function rows.

An annotation file is not a build unit by virtue of its name. This adapter
requires one full identity/span match to a manifest in that same companion.
Component verification remains a distinct backend from product-TU measurement.
"""

from __future__ import annotations

import base64

from .component_source import parse_component_entries
from .source_config import SourceConfiguration


def exact_component_record_bindings(snapshot: dict) -> dict[tuple[str, str], tuple[str, object, object]]:
    """Return `(companion path, entity id) -> (component id, manifest, binding)`.

    A row is returned only when exactly one ORIGINAL record in the same
    companion agrees on pinned origin and every full span. Mismatches are not
    repaired from the manifest; they simply do not join.
    """
    configuration = SourceConfiguration.from_dict(snapshot["source_configuration"])
    records: dict[tuple[str, str], list[dict]] = {}
    for row in snapshot["records"]:
        records.setdefault((row["path"], row["entity_id"]), []).append(row)
    output = {}
    entries = parse_component_entries({
        name: base64.b64decode(file["content_base64"]).decode("utf-8")
        for name, file in snapshot["files"].items()
        if name.endswith(".recovery.h") and not configuration.is_seed(name)
    })
    for companion, manifest in entries:
        if not isinstance(companion, str) or not companion.endswith(".recovery.h"):
            continue
        for binding in manifest.bindings:
            if (binding.origin.image_sha256 != snapshot["image_sha256"]
                    or binding.origin.address_space != configuration.address_space):
                continue
            key = companion, binding.origin.entity_id
            candidates = records.get(key, [])
            expected = [[span.start, span.end] for span in binding.spans]
            matches = [row for row in candidates
                       if not row["invalid_spans"] and row["spans"] == expected
                       and row.get("legacy_mode") != "unbound"
                       and row.get("function_fragment") is None]
            if len(candidates) == len(matches) == 1 and key not in output:
                output[key] = (manifest.component.component_id, manifest, binding)
    return output
