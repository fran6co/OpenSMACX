"""Unbound literal content is not original identity or bounded storage proof."""

import struct



def image_with_literal(code, literal, *, twice=False):
    """Two raw-backed sections: .text code and read-only .rdata with the literal."""
    rdata = literal + b"\0" + (literal + b"\0" if twice else b"X\0")
    data = bytearray(2048)
    data[:2] = b"MZ"
    struct.pack_into("<I", data, 0x3C, 0x80)
    data[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", data, 0x84, 0x14C, 2, 0, 0, 0, 224, 0)
    struct.pack_into("<H", data, 0x98, 0x10B)
    struct.pack_into("<I", data, 0x98 + 28, 0x400000)
    struct.pack_into("<I", data, 0x98 + 92, 16)
    data[0x178:0x180] = b".text\0\0\0"
    struct.pack_into("<IIII", data, 0x180, 512, 0x1000, 512, 512)
    data[0x1A0:0x1A8] = b".rdata\0\0"
    struct.pack_into("<IIII", data, 0x1A8, len(rdata), 0x2000, len(rdata), 1024)
    struct.pack_into("<I", data, 0x1A0 + 36, 0x40000040)
    data[512:512 + len(code)] = code
    data[1024:1024 + len(rdata)] = rdata
    # A base-relocation block marks the code's DIR32 operand site, exactly as
    # a real image records it for a loader HIGHLOW fixup.
    struct.pack_into("<II", data, 0x98 + 96 + 5 * 8, 0x1100, 12)
    struct.pack_into("<IIHH", data, 768, 0x1000, 12, 0x3000 + 1, 0)
    return bytes(data)
