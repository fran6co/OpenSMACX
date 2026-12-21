"""Diagnostic source-to-MAP census. No matching or acceptance authority."""

from collections import Counter, defaultdict
from hashlib import sha256
from pathlib import Path

from .component_original_routing import exact_component_record_bindings
from .literal_source import read_literals
from .msvc_link_map import parse_link_map
from .object_source import read_objects
from .source_inventory import source_snapshot


def _owner_matches(owner, unit):
    name = owner.replace("\\", "/").split(":")[-1].split("/")[-1].casefold()
    path = Path(unit)
    return name in {path.name.casefold() + ".obj", path.stem.casefold() + ".obj"}


def _observe(mapping, targets):
    public, local = defaultdict(list), defaultdict(list)
    for symbol in mapping.publics:
        public[symbol.function, symbol.symbol].append(symbol)
    for symbol in mapping.statics or ():
        local[symbol.function, symbol.symbol].append(symbol)
    rows = []
    for kind, unit, symbol, original, private in targets:
        key = (kind == "functions", symbol)
        hits = [] if private else public.get(key, [])
        if not hits:
            hits = [item for item in local.get(key, ()) if _owner_matches(item.owner, unit)]
        addresses = {hit.address for hit in hits}
        address = next(iter(addresses)) if len(addresses) == 1 else None
        status = ("missing" if not hits else "ambiguous" if address is None else
                  "placed" if address == original else "shifted")
        rows.append(dict(kind=kind, unit=unit, symbol=symbol, original=original,
                         linked=address, status=status, owners=sorted({h.owner for h in hits}),
                         owner_name_matches=bool(hits) and all(_owner_matches(h.owner, unit) for h in hits)))
    return rows


def _groups(rows):
    groups = defaultdict(list)
    for row in rows:
        if row["kind"] == "functions":
            groups[row["unit"]].append(row)
    for unit, members in sorted(groups.items()):
        members.sort(key=lambda r: r["original"])
        offsets = [None if r["linked"] is None else r["linked"] - r["original"] for r in members]
        complete = None not in offsets
        uniform = complete and len(set(offsets)) == 1
        yield dict(unit=unit, functions=len(members), placed=offsets.count(0),
                   all_owner_names_match=all(r["owner_name_matches"] for r in members),
                   uniform_shift=offsets[0] if uniform else None,
                   adjacent_pairs=len(members) - 1,
                   same_spacing=sum(a is not None and a == b for a, b in zip(offsets, offsets[1:])),
                   state=("unresolved" if not complete else "placed" if uniform and offsets[0] == 0
                          else "shifted_together" if uniform else "internal_differences"))


def placement_report(root: Path, path: Path, summary: bool):
    snapshot = source_snapshot(root, None)
    components = exact_component_record_bindings(snapshot)
    pin = snapshot["image_sha256"]
    targets = []
    excluded = Counter()
    for r in snapshot["records"]:
        if (r["path"], r["entity_id"]) in components:
            excluded["components"] += 1
        elif r["function_fragment"]:
            excluded["fragments"] += 1
        else:
            targets.append(("functions", r["path"], r["emitted_symbol_hint"], r["origin"]["address"], False))
    for obj in read_objects(root, pin):
        if obj.parent_symbol:
            excluded["member_views"] += 1
        else:
            targets.append(("objects", obj.unit, obj.emitted_symbol, obj.origin.address, obj.target_local))
    for literal in read_literals(root, pin):
        targets.append(("literals", literal.unit, literal.symbol, literal.origin.address,
                        literal.symbol.startswith("$SG")))
    raw = path.read_bytes()
    rows = _observe(parse_link_map(raw), targets)
    units = list(_groups(rows))
    counts = {}
    for kind in ("functions", "objects", "literals"):
        subset = [r for r in rows if r["kind"] == kind]
        counts[kind] = dict(total=len(subset), owner_name_matches=sum(r["owner_name_matches"] for r in subset),
                            **Counter(r["status"] for r in subset))
    counts["source_units"] = dict(total=len(units), **Counter(u["state"] for u in units),
                                  adjacent_pairs=sum(u["adjacent_pairs"] for u in units),
                                  same_spacing=sum(u["same_spacing"] for u in units))
    result = dict(counts=counts, excluded=dict(excluded), map_sha256=sha256(raw).hexdigest(),
                  limitations=["Supplied MAP freshness is unchecked. Placement does not verify bytes.",
                               "Source groups and object basenames do not prove historical TU boundaries.",
                               "Only declared targets are counted. Folded aliases may name a different owner."])
    if not summary:
        result.update(units=units, observations=rows)
    return result
