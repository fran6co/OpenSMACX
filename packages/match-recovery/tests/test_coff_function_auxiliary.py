"""Physical standard COFF function auxiliaries, not link-time selection proof."""

import struct


from match_recovery.pe_coff import CoffRecords


def fixture(*, functions=1, lines=True):
    count = functions
    raw_start = 20 + count * 40
    line_start = raw_start + count * 16
    symbol_start = line_start + count * (12 if lines else 0)
    raw = bytearray(symbol_start)
    struct.pack_into("<HHIIIHH", raw, 0, 0x14C, count, 0, symbol_start, count * 9, 0, 0)
    records = []

    def symbol(name, value, section, kind, storage, aux=0):
        return name.ljust(8, b"\0") + struct.pack("<IhHBB", value, section, kind, storage, aux)

    for i in range(count):
        section, base = i + 1, i * 9
        ptr = line_start + i * 12 if lines else 0
        header = 20 + i * 40
        raw[header:header + 8] = b".text\0\0\0"
        struct.pack_into("<IIIIIIHHI", raw, header + 8, 0, 0, 16,
                         raw_start + i * 16, 0, ptr, 0, 2 if lines else 0, 0x60501020)
        raw[raw_start + i * 16:raw_start + (i + 1) * 16] = b"\x31\xc0\xc3" + b"\xcc" * 13
        if lines:
            struct.pack_into("<IHIH", raw, ptr, base + 2, 0, 1, 1)
        records.extend([
            symbol(b".text", 0, section, 0, 3, 1),
            struct.pack("<IHHIHB3x", 16, 0, 2 if lines else 0, 0, 0, 1),
            symbol(f"_f{i}".encode(), 0, section, 32, 2, 1),
            struct.pack("<IIIIH", base + 4, 3, ptr, base + 11 if i + 1 < count else 0, 0),
            symbol(b".bf", 0, section, 0, 101, 1),
            struct.pack("<IH6xIH", 0, 7, base + 13 if i + 1 < count else 0, 0),
            symbol(b".lf", 2 if lines else 0, section, 0, 101),
            symbol(b".ef", 3, section, 0, 101, 1),
            struct.pack("<IH6xIH", 0, 8, 0, 0),
        ])
    return bytes(raw) + b"".join(records) + struct.pack("<I", 4)


def test_record_parser_snapshots_mutable_byte_input():
    raw = bytearray(fixture())
    obj = CoffRecords(raw)
    before = obj.raw_data
    raw[0] = 0
    assert type(before) is bytes and obj.raw_data == fixture()
