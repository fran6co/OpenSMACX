"""Physical synthetic linkage controls; not a live compiler or effect proof."""

from collections import defaultdict
import json
import struct



from test_linked_initializers import build, stamp, update_artifact


def function(name, offset, code=b"\xc3", *, owner="main.obj", public=False, edges=()):
    return dict(name=name, offset=offset, code=code, owner=owner, public=public, edges=edges)


def object_bytes(functions, roots, data):
    """Separate, strictly bounded code COMDATs with ordinary COFF relocations."""
    symbols = [(row["name"], 0, index + 1, 32, 2 if row["public"] else 3)
               for index, row in enumerate(functions)]
    indices = {row[0]: index for index, row in enumerate(symbols)}
    for row in functions:
        for _, name, _ in row["edges"]:
            if name not in indices:
                indices[name] = len(symbols)
                symbols.append((name, 0, 0, 0 if name in data else 32, 2))
    specs = []
    for row in functions:
        code = row["code"] + b"\xcc" * (-len(row["code"]) % 16)
        specs.append((b".text", code,
                      [(offset, indices[name], kind) for offset, name, kind in row["edges"]], 0x60501020))
    local_roots = [name for name in roots if name in indices and name in {row["name"] for row in functions}]
    if local_roots:
        specs.append((b".CRT$XCU", bytes(4 * len(local_roots)),
                      [(4 * index, indices[name], 6) for index, name in enumerate(local_roots)], 0xC0300040))
    start = 20 + 40 * len(specs)
    headers, payload = [], bytearray()
    for label, raw, relocations, flags in specs:
        at = start + len(payload)
        payload.extend(raw)
        relocation_at = start + len(payload) if relocations else 0
        for relocation in relocations:
            payload.extend(struct.pack("<IIH", *relocation))
        headers.append(label.ljust(8, b"\0") + struct.pack("<IIIIIIHHI", 0, 0, len(raw), at,
                                                        relocation_at, 0, len(relocations), 0, flags))
    records = b"".join(name.encode().ljust(8, b"\0") + struct.pack("<IhHBB", value, section, kind, storage, 0)
                       for name, value, section, kind, storage in symbols)
    assert all(len(row[0]) <= 8 for row in symbols)
    return (struct.pack("<HHIIIHH", 0x14C, len(specs), 0, start + len(payload), len(symbols), 0, 0)
            + b"".join(headers) + payload + records + struct.pack("<I", 4))


def graph_build(root, functions, *, roots=("_$E1",), data=None):
    """Fresh physical inputs, link receipt/log, independent map, and actual PE."""
    context = build(root)
    data = data or {}
    # Native map grammar requires a public table; this unrelated entry-point
    # COMDAT is physically present but is not a fabricated dependency root.
    functions = [*functions, function("_entry", 0x160, public=True, owner="entry.obj")]
    definitions = {row["name"]: row for row in functions}
    assert len(definitions) == len(functions)
    grouped = defaultdict(list)
    for row in functions:
        grouped[row["owner"]].append(row)
    context.objects = []
    for owner, members in grouped.items():
        path = context.directory / owner
        path.write_bytes(object_bytes(members, roots, data))
        context.objects.append(path)
    raw = bytearray((context.directory / "app.exe").read_bytes())
    raw[512:1024] = b"\xcc" * 512
    raw[1024:1536] = bytes(512)
    pages = defaultdict(list)
    for row in functions:
        linked = bytearray(row["code"] + b"\xcc" * (-len(row["code"]) % 16))
        for offset, target, kind in row["edges"]:
            address = data[target] if target in data else 0x401000 + definitions[target]["offset"]
            if kind == 20:
                address += struct.unpack_from("<i", linked, offset)[0]
                struct.pack_into("<i", linked, offset, address - (0x401000 + row["offset"] + offset + 4))
            else:
                assert kind == 6
                address += struct.unpack_from("<I", linked, offset)[0]
                struct.pack_into("<I", linked, offset, address & 0xFFFFFFFF)
                pages[0x1000].append(0x3000 + row["offset"] + offset)
        raw[512 + row["offset"]:512 + row["offset"] + len(linked)] = linked
    for index, name in enumerate(roots):
        struct.pack_into("<I", raw, 1028 + 4 * index, 0x401000 + definitions[name]["offset"])
        pages[0x2000].append(0x3004 + 4 * index)
    relocations = bytearray()
    for page, entries in sorted(pages.items()):
        if len(entries) % 2:
            entries.append(0)
        relocations.extend(struct.pack("<II", page, 8 + 2 * len(entries)))
        relocations.extend(struct.pack("<" + "H" * len(entries), *entries))
    assert len(relocations) <= 0x80
    raw[512 + 0x180:512 + 0x180 + len(relocations)] = relocations
    struct.pack_into("<II", raw, 0x98 + 96 + 5 * 8, 0x1180, len(relocations))
    struct.pack_into("<I", raw, 0x98 + 16, 0x1160)
    mapping = ("synthetic\n Preferred load address is 00400000\n"
               " Start         Length     Name                   Class\n"
               " 0001:00000000 00000200H .text CODE\n"
               " 0002:00000000 00000004H .CRT$XCA DATA\n"
               f" 0002:00000004 {4 * len(roots):08x}H .CRT$XCU DATA\n"
               f" 0002:{4 + 4 * len(roots):08x} 00000004H .CRT$XCZ DATA\n"
               " Address         Publics by Value              Rva+Base     Lib:Object\n")
    rows = lambda public: "".join(
        f" 0001:{row['offset']:08x} {row['name']} {0x401000 + row['offset']:08x} f {row['owner']}\n"
        for row in functions if row["public"] is public)
    mapping += rows(True)
    mapping += "".join(f" 0002:{address - 0x402000:08x} {name} {address:08x} storage.obj\n"
                       for name, address in data.items())
    mapping += " entry point at 0001:00000160\n Static symbols\n" + rows(False)
    log = "Start Pass1\nEnd Pass1\nStart Pass2\n" + "".join(path.name + "\n" for path in context.objects) + "End Pass2\n"
    receipt = json.loads((context.directory / "link.json").read_bytes())
    receipt.update(arguments=[str(path) for path in context.objects], explicit_inputs=[str(path) for path in context.objects],
                   link_log_sha256=stamp(log.encode())["sha256"],
                   files=[{"path": str(path), "before": stamp(path.read_bytes()), "after": stamp(path.read_bytes())}
                          for path in [context.root / "linker", *context.objects]])
    for name, content in [("app.exe", bytes(raw)), ("app.map", mapping.encode()),
                          ("link.log", log.encode()), ("link.json", json.dumps(receipt).encode())]:
        update_artifact(context, name, content)
    context.graph_roots = [{"owner": definitions[name]["owner"], "symbol": name} for name in roots]
    return context
