"""Private literal bindings must prove storage before resolving code operands."""

import struct




NAME = "??_C@_0"


def literal_object(contents=b"rb\0", *, addend=0, flags=0xC0301040, storage=2,
                   selection=2, extra_symbol=False, relocated=False, defined=True,
                   symbol_name=NAME, symbol_offset=0, symbol_type=0,
                   section_name=None, wrong_key=False):
    """Physical independent data COMDAT with its exact definition/key records."""
    code = b"\xa1" + struct.pack("<I", addend) + b"\x90" * 11
    zero_fill = bool(flags & 0x80)
    raw = b"" if zero_fill else contents
    associative = selection == 5
    reloc = struct.pack("<IIH", 1, 3 + 2 * int(associative) + int(wrong_key), 6)
    data_reloc = struct.pack("<IIH", 0, 0, 6) if relocated else b""
    name = section_name.encode() if section_name else b".bss" if zero_fill else b".data"
    encoded = symbol_name.encode()
    strings = struct.pack("<I", 4)
    if len(encoded) > 8:
        token = struct.pack("<II", 0, 4)
        strings = struct.pack("<I", 5 + len(encoded)) + encoded + b"\0"
    else:
        token = encoded.ljust(8, b"\0")
    text_definition = (b".text\0\0\0" + struct.pack("<IhHBB", 0, 1, 0, 3, 1)
                       + struct.pack("<IHHIHB3s", 16, 1, 0, 0, 0, 2, bytes(3))) if associative else b""
    symbols = (text_definition
               + b"_f".ljust(8, b"\0") + struct.pack("<IhHBB", 0, 1, 0x20, 2, 0)
               + name.ljust(8, b"\0") + struct.pack("<IhHBB", 0, 2, 0, 3, 1)
               + struct.pack("<IHHIHB3s", len(contents), int(relocated), 0, 0,
                             1 if selection == 5 else 0, selection, bytes(3)))
    if wrong_key:
        symbols += b"_other\0\0" + struct.pack("<IhHBB", 0, 2, 0, 2, 0)
    symbols += token + struct.pack("<IhHBB", symbol_offset, 2 if defined else 0,
                                   symbol_type, storage, 0)
    if extra_symbol:
        symbols += b"_alias\0\0" + struct.pack("<IhHBB", 0, 2, 0, 2, 0)
    base = 100
    payload = code + raw + reloc + data_reloc
    header = struct.pack("<HHIIIHH", 0x14C, 2, 0, base + len(payload),
                         4 + 2 * int(associative) + int(extra_symbol) + int(wrong_key), 0, 0)
    text = b".text\0\0\0" + struct.pack("<IIIIIIHHI", 0, 0, 16, base,
        base + 16 + len(raw), 0, 1, 0, 0x60501020)
    data = name.ljust(8, b"\0") + struct.pack("<IIIIIIHHI", 0, 0, len(contents),
        0 if zero_fill else base + 16, base + 16 + len(raw) + 10 if relocated else 0,
        0, int(relocated), 0, flags)
    return header + text + data + payload + symbols + strings
