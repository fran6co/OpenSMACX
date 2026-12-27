"""Physical synthetic COFF/PE/link evidence, not a compiler or runtime pilot."""

import json
import struct


from test_binary import coff_fixture
from test_link_file_evidence import stamp
from test_link_map import executable


def initializer_object(code, *, reference=None, table_addend=0, table_kind=6, name="_$E1"):
    """One local code COMDAT and one real initializer pointer contribution."""
    code = code + b"\xcc" * (-len(code) % 16)
    code_relocations = ((1, 2, 20),) if reference else ()
    specs = [(b".text", code, code_relocations, 0x60501020),
             (b".CRT$XCU", struct.pack("<I", table_addend), ((0, 0, table_kind),), 0xC0300040)]
    headers, payload = [], bytearray()
    for label, data, relocations, flags in specs:
        at = 100 + len(payload)
        payload.extend(data)
        relocation_at = 100 + len(payload) if relocations else 0
        for relocation in relocations:
            payload.extend(struct.pack("<IIH", *relocation))
        headers.append(label.ljust(8, b"\0") + struct.pack("<IIIIIIHHI", 0, 0, len(data), at,
                                                        relocation_at, 0, len(relocations), 0, flags))
    symbols = [(name.encode(), 0, 1, 0x20, 3), (b"_$S1", 0, 2, 0, 3)]
    if reference:
        symbols.append((reference.encode(), 0, 0, 0x20, 2))
    records = b"".join(label.ljust(8, b"\0") + struct.pack("<IhHBB", value, section, kind, storage, 0)
                       for label, value, section, kind, storage in symbols)
    return (struct.pack("<HHIIIHH", 0x14C, 2, 0, 100 + len(payload), len(symbols), 0, 0)
            + b"".join(headers) + payload + records + struct.pack("<I", 4))


class Context:
    """Test-owned live artifact epoch; object freshness remains native."""

    def __init__(self, root, directory, report):
        self.root, self.directory, self.report = root, directory, report
        self.alive, self.checks, self.on_check = True, 0, None
        self.pin_outputs()

    def pin_outputs(self):
        self.expected = {self.directory / row["path"]: stamp((self.directory / row["path"]).read_bytes())
                         for row in self.report["outputs"]}

    def check_current(self):
        self.checks += 1
        if self.on_check:
            self.on_check(self.checks)
        if not self.alive:
            raise ValueError("synthetic context expired")
        if any(not path.is_file() or stamp(path.read_bytes()) != wanted for path, wanted in self.expected.items()):
            raise ValueError("synthetic context artifact changed")


def build(root, codes=(b"\xc3",), *, owners=None, references=None, displacement=0,
          table_addend=0, table_kind=6):
    root.mkdir()
    directory = root / "build/product"
    directory.mkdir(parents=True)
    owners = owners or tuple(f"unit{index}.obj" for index in range(len(codes)))
    references = references or (None,) * len(codes)
    objects = []
    raw = bytearray(executable())
    raw.extend(bytes(512))
    struct.pack_into("<H", raw, 0x84 + 2, 2)
    struct.pack_into("<I", raw, 0x98 + 16, 0x11E0)
    raw[0x1A0:0x1C8] = struct.pack("<8sIIIIIIHHI", b".data\0\0\0", 512, 0x2000, 512, 1024,
                                         0, 0, 0, 0, 0xC0000040)
    raw[512:1024] = b"\xcc" * 512
    raw[512 + 0x1E0] = 0xC3
    addresses, statics = [], []
    for index, (code, owner, reference) in enumerate(zip(codes, owners, references, strict=True)):
        path = directory / owner
        path.write_bytes(initializer_object(code, reference=reference, table_addend=table_addend,
                                            table_kind=table_kind))
        objects.append(path)
        offset = displacement + index * 0x20
        address = 0x401000 + offset
        addresses.append(address)
        linked = bytearray(code + b"\xcc" * (-len(code) % 16))
        if reference:
            struct.pack_into("<i", linked, 1, 0x4011E0 - (address + 5))
        raw[512 + offset:512 + offset + len(linked)] = linked
        struct.pack_into("<I", raw, 1024 + 4 + index * 4, address)
        statics += [f" 0001:{offset:08x} _$E1 {address:08x} f {owner}\n",
                    f" 0002:{4 + index * 4:08x} _$S1 {0x402004 + index * 4:08x} {owner}\n"]
    # Public dependency placement is independent of operands under comparison.
    dependency = directory / "dependency.obj"
    dependency.write_bytes(coff_fixture().replace(b"_f\0\0\0\0\0\0", b"_dep\0\0\0\0"))
    objects.append(dependency)
    table_size = 4 * len(codes)
    entries = [0x3004 + 4 * index for index in range(len(codes))]
    if len(entries) % 2:
        entries.append(0)
    relocations = struct.pack("<II", 0x2000, 8 + 2 * len(entries)) + struct.pack("<" + "H" * len(entries), *entries)
    raw[512 + 0x180:512 + 0x180 + len(relocations)] = relocations
    struct.pack_into("<II", raw, 0x98 + 96 + 5 * 8, 0x1180, len(relocations))
    mapping = ("synthetic\n Preferred load address is 00400000\n"
               " Start         Length     Name                   Class\n"
               " 0001:00000000 00000200H .text CODE\n"
               " 0002:00000000 00000004H .CRT$XCA DATA\n"
               f" 0002:00000004 {table_size:08x}H .CRT$XCU DATA\n"
               f" 0002:{4 + table_size:08x} 00000004H .CRT$XCZ DATA\n"
               " Address         Publics by Value              Rva+Base     Lib:Object\n"
               " 0001:000001e0 _dep 004011e0 f dependency.obj\n"
               " 0001:000001e0 _other 004011e0 f dependency.obj\n"
               " entry point at 0001:000001e0\n Static symbols\n" + "".join(statics))
    log = "Start Pass1\nEnd Pass1\nStart Pass2\n" + "".join(path.name + "\n" for path in objects) + "End Pass2\n"
    tool = root / "linker"
    tool.write_bytes(b"synthetic identity only; never invoked")
    receipt = {"schema_version": 2, "link_log_sha256": stamp(log.encode())["sha256"],
               "cwd": str(directory), "tool": str(tool), "arguments": [str(path) for path in objects],
               "explicit_inputs": [str(path) for path in objects],
               "files": [{"path": str(path), "before": stamp(path.read_bytes()), "after": stamp(path.read_bytes())}
                         for path in [tool, *objects]], "library_searches": [], "generated_exports": [], "capture_gaps": []}
    products = [("app.exe", "pe32-i386", bytes(raw)), ("app.map", "msvc-map", mapping.encode()),
                ("link.log", "msvc-link-log", log.encode()), ("link.json", "link-input-files", json.dumps(receipt).encode())]
    rows = []
    for name, kind, data in products:
        (directory / name).write_bytes(data)
        rows.append({"path": name, "format": kind, "result": "pass", **stamp(data)})
    result = Context(root, directory, {"result": "pass", "compile_link": {"result": "pass"}, "outputs": rows})
    result.objects, result.addresses = objects, addresses
    return result


def update_artifact(context, name, raw):
    """Establish different coherent synthetic build evidence, not freshness damage."""
    (context.directory / name).write_bytes(raw)
    next(row for row in context.report["outputs"] if row["path"] == name).update(stamp(raw))
    context.pin_outputs()
