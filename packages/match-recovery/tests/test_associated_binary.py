"""Synthetic controls for explicit code-associated switch data."""

import struct




BASE = 0x401000
BODY = bytes.fromhex("83 f9 00 77 10 31 d2 8a 91 1c 10 40 00 ff 24 95 18 10 40 00 90 c3")
GAP = b"\x8b\xff"
TABLE_TARGET = BASE + 21


def _table_start() -> int:
    return len(BODY) + len(GAP)


def _original_body():
    body = bytearray(BODY)
    table = BASE + _table_start()
    struct.pack_into("<I", body, 9, table + 4)
    struct.pack_into("<I", body, 16, table)
    return bytes(body)


def _original_envelope(*, gap_relocation=False):
    body = _original_body()
    return body + GAP + struct.pack("<I", TABLE_TARGET) + b"\0"


def _pe_fixture(*, gap_relocation=False):
    original_envelope = _original_envelope(gap_relocation=gap_relocation)
    raw = bytearray(1024)
    raw[:2] = b"MZ"
    struct.pack_into("<I", raw, 0x3C, 0x80)
    raw[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", raw, 0x84, 0x14C, 1, 0, 0, 0, 224, 0)
    struct.pack_into("<H", raw, 0x98, 0x10B)
    struct.pack_into("<I", raw, 0x98 + 28, 0x400000)
    struct.pack_into("<I", raw, 0x98 + 92, 16)
    raw[0x178:0x180] = b".text\0\0\0"
    struct.pack_into("<IIII", raw, 0x180, 512, 0x1000, 512, 512)
    struct.pack_into("<I", raw, 0x178 + 36, 0x60000020)  # executable code/read
    raw[512:512 + len(original_envelope)] = original_envelope
    sites = (9, 16, _table_start())
    if gap_relocation:
        sites = (*sites, len(BODY))
    entries = [0x3000 + site for site in sites]
    block_size = 8 + 2 * len(entries)
    struct.pack_into("<II", raw, 0x98 + 96 + 5 * 8, 0x1100, block_size)
    struct.pack_into("<II", raw, 768, 0x1000, block_size)
    for index, entry in enumerate(entries):
        struct.pack_into("<H", raw, 776 + index * 2, entry)
    return bytes(raw)


def _coff_fixture(*, cell_addend=0, selector_byte=0, extra_relocation=False,
                  candidate_gap=None, gap_relocation=False,
                  truncate_candidate_at=None, append_candidate=b""):
    # The exact body and data bytes are represented by compiler output with
    # zeroed absolute fields plus physical same-section COFF relocations.
    if candidate_gap is None:
        candidate_gap = GAP
    table_start = len(BODY) + len(candidate_gap)
    data = bytearray(BODY + candidate_gap + bytes(4) + bytes((selector_byte,)))
    data += b"\x90" * (-len(data) % 16)
    data[9:13] = bytes(4)
    data[16:20] = bytes(4)
    struct.pack_into("<i", data, table_start, cell_addend)
    relocations = [(9, 4, 6), (16, 3, 6), (table_start, 5, 6)]
    if gap_relocation:
        relocations.append((len(BODY), 5, 6))
    if extra_relocation:
        relocations.append((table_start + 4, 4, 6))
    if truncate_candidate_at is not None:
        data = data[:truncate_candidate_at]
    data += append_candidate
    relocation_blob = b"".join(struct.pack("<IIH", *row) for row in relocations)

    symbols = bytearray()
    symbols += b"_f\0\0\0\0\0\0" + struct.pack("<IhHBB", 0, 1, 0x20, 2, 0)
    symbols += b".text\0\0\0" + struct.pack("<IhHBB", 0, 1, 0, 3, 1)
    # IMAGE_AUX_SYMBOL_SECTION_DEF, selection=ANY; length/count checked by Coff.
    symbols += struct.pack("<IHHIHB", len(data), len(relocations), 0, 0, 0, 2) + bytes(3)
    symbols += b".Lswitch" + struct.pack("<IhHBB", table_start, 1, 0, 6, 0)
    symbols += b".Lselect" + struct.pack("<IhHBB", table_start + 4, 1, 0, 6, 0)
    symbols += b".Lcase\0\0" + struct.pack("<IhHBB", TABLE_TARGET - BASE, 1, 0, 6, 0)

    data_at = 60
    relocation_at = data_at + len(data)
    symbol_at = relocation_at + len(relocation_blob)
    header = struct.pack("<HHIIIHH", 0x14C, 1, 0, symbol_at, 6, 0, 0)
    flags = 0x60501020  # code, execute/read, 16-byte alignment, COMDAT
    section = (b".text\0\0\0" + struct.pack("<IIIIIIHHI", 0, 0, len(data), data_at,
                                                relocation_at, 0, len(relocations), 0, flags))
    return header + section + data + relocation_blob + symbols + struct.pack("<I", 4)


# Path-bounded dispatches: VC6 shapes without one `cmp reg,imm` corridor.
