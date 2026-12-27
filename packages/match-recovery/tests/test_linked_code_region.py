"""Physical ordinary code-section controls, never guessed function bounds."""

import json
import struct

import pytest

from match_recovery.pe_coff import Coff
from test_linked_code_graph import function, graph_build
from test_linked_initializers import stamp, update_artifact


def ordinary_object(*, aliases=(), anchor=0, external=(), local_offset=32, raw_missing=False,
                    cross_section=False, relocations=None, addend=0):
    """One ordinary section with interior code labels and pointer-vector data."""
    code = bytearray(b"\xcc" * 48)
    code[:6] = b"\x68\0\0\0\0\xc3"
    struct.pack_into("<i", code, 1, addend)
    code[16:20] = bytes(4)
    code[32] = code[36] = 0xC3
    relocations = [(1, 1, 6), (16, 2, 6)] if relocations is None else relocations
    symbols = [("_helper", anchor, 1, 32, 2, b""),
               ("inside", local_offset, 1, 32, 3, b""),
               ("$L1", 36, 1, 0, 6, b""),
               ("vector", 16, 1, 0, 3, b""),
               (".text", 0, 1, 0, 3, struct.pack("<IHHIHB3x", 48, len(relocations), 0, 0, 0, 0)),
               *[(name, value, 1, kind, storage, b"") for name, value, kind, storage in (*aliases, *external)]]
    specs = [(".text", bytes(code), relocations, 0x60500020)]
    if cross_section:
        symbols[1] = ("inside", 0, 2, 0, 3, b"")
        specs.append((".data", bytes(4), (), 0xC0300040))
    records = bytearray()
    for name, value, section, kind, storage, auxiliary in symbols:
        assert len(name) <= 8
        records.extend(name.encode().ljust(8, b"\0") + struct.pack("<IhHBB", value, section, kind,
                                                                    storage, len(auxiliary) // 18) + auxiliary)
    start = 20 + len(specs) * 40
    headers, payload = [], bytearray()
    for name, data, edges, flags in specs:
        at = start + len(payload)
        payload.extend(data)
        relocation_at = start + len(payload) if edges else 0
        for edge in edges:
            payload.extend(struct.pack("<IIH", *edge))
        headers.append(name.encode().ljust(8, b"\0") + struct.pack("<IIIIIIHHI", 0, 0, len(data),
                         0 if raw_missing and name == ".text" else at, relocation_at, 0, len(edges), 0, flags))
    return (struct.pack("<HHIIIHH", 0x14C, len(specs), 0, start + len(payload), len(records) // 18, 0, 0)
            + b"".join(headers) + payload + records + struct.pack("<I", 4))


def physical(root, **options):
    code = bytearray(b"\xcc" * 48)
    code[:6] = b"\x68" + struct.pack("<I", 32) + b"\xc3"
    code[16:20] = struct.pack("<I", 36)
    code[32] = code[36] = 0xC3
    context = graph_build(root, [
        function("_$E1", 0, b"\xe8\0\0\0\0\xc3", edges=((1, "_helper", 20),)),
        function("_helper", 0x100, bytes(code), owner="helper.obj", public=True,
                 edges=((1, "_helper", 6), (16, "_helper", 6)))])
    path = context.directory / "helper.obj"
    path.write_bytes(ordinary_object(**options))
    receipt = json.loads((context.directory / "link.json").read_text())
    row = next(row for row in receipt["files"] if row["path"] == str(path))
    row["before"] = row["after"] = stamp(path.read_bytes())
    update_artifact(context, "link.json", json.dumps(receipt).encode())
    return context


def helper(report):
    return next(node for node in report["nodes"] if node["symbol"] == "_helper")


def test_strict_function_measurement_api_still_refuses_ordinary_code():
    obj = Coff(ordinary_object())
    with pytest.raises(ValueError, match="code COMDAT"):
        obj.function("_helper")
