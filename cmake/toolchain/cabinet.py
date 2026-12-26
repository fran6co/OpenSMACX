#!/usr/bin/env python3
"""Extract named files from one volume of a multi-volume LZX cabinet.

    cabinet.py <cabinet> <output folder> <member>...

The Visual Studio service packs ship their compilers this way. CMake cannot
read multi-volume cabinets and Wine's extrac32 does not finish without the
other volumes. The members must lie in a compression folder that starts in
the given volume.
"""

import struct
import sys
from pathlib import Path

FRAME = 32768
SLOTS = {15: 30, 16: 32, 17: 34, 18: 36, 19: 38, 20: 42, 21: 50}
EXTRA = [0, 0, 0, 0] + [n for n in range(1, 17) for _ in range(2)] + [17] * 14
BASE = [sum(1 << n for n in EXTRA[:slot]) for slot in range(50)]


class Bits:
    """LZX bit order: 16-bit little-endian words, high bit first."""

    def __init__(self, data):
        self.data = data
        self.position = self.buffer = self.count = 0

    def fill(self):
        word = self.data[self.position:self.position + 2]
        self.position += 2
        self.buffer = (self.buffer & ((1 << self.count) - 1)) << 16 | int.from_bytes(word, "little")
        self.count += 16

    def read(self, n):
        while self.count < n:
            self.fill()
        self.count -= n
        return self.buffer >> self.count & ((1 << n) - 1)

    def symbol(self, table):
        if self.count < 16:
            self.fill()
        length, value = table[self.buffer >> (self.count - 16) & 0xFFFF]
        self.count -= length
        return value


def decoding_table(lengths):
    """(length, symbol) for every possible next 16 bits."""
    table = []
    for length in range(1, 17):
        for value, own in enumerate(lengths):
            if own == length:
                table += [(length, value)] * (1 << 16 - length)
    return table + [(16, 0)] * (65536 - len(table))


def read_lengths(bits, lengths, first, last):
    """Code lengths, stored as differences from the previous block's."""
    table = decoding_table([bits.read(4) for _ in range(20)])
    while first < last:
        code = bits.symbol(table)
        if code == 17:
            run, value = bits.read(4) + 4, 0
        elif code == 18:
            run, value = bits.read(5) + 20, 0
        elif code == 19:
            run = bits.read(1) + 4
            value = (lengths[first] - bits.symbol(table)) % 17
        else:
            run, value = 1, (lengths[first] - code) % 17
        lengths[first:first + run] = [value] * run
        first += run


def undo_call_translation(output, size):
    """The encoder made the targets of x86 CALL instructions absolute."""
    for start in range(0, len(output), FRAME):
        end = min(start + FRAME, len(output)) - 10
        at = output.find(0xE8, start, end)
        while at >= 0:
            target = struct.unpack_from("<i", output, at + 1)[0]
            if -at <= target < size:
                struct.pack_into("<i", output, at + 1, target - at if target >= 0 else target + size)
            at = output.find(0xE8, at + 5, end)


def lzx(frames, window_bits, wanted):
    """Decompress whole frames until `wanted` bytes exist."""
    output = bytearray()
    main_lengths = [0] * (256 + 8 * SLOTS[window_bits])
    length_lengths = [0] * 249
    recent = [1, 1, 1]
    kind = left = call_size = 0
    first = True
    for data, frame_size in frames:
        bits = Bits(data)
        if first:
            first = False
            if bits.read(1):
                call_size = bits.read(16) << 16 | bits.read(16)
        end = len(output) + frame_size
        while len(output) < end:
            if not left:
                kind, left = bits.read(3), bits.read(24)
                if kind == 2:
                    aligned = decoding_table([bits.read(3) for _ in range(8)])
                if kind in (1, 2):
                    read_lengths(bits, main_lengths, 0, 256)
                    read_lengths(bits, main_lengths, 256, len(main_lengths))
                    main = decoding_table(main_lengths)
                    read_lengths(bits, length_lengths, 0, 249)
                    lengths = decoding_table(length_lengths)
                else:
                    raise ValueError("stored LZX blocks are not supported")
            stop = min(end, len(output) + left)
            left -= stop - len(output)
            while len(output) < stop:
                value = bits.symbol(main)
                if value < 256:
                    output.append(value)
                    continue
                size, slot = value & 7, value - 256 >> 3
                if size == 7:
                    size += bits.symbol(lengths)
                size += 2
                if slot < 3:
                    offset = recent[slot]
                    recent[slot] = recent[0]
                    recent[0] = offset
                else:
                    extra = EXTRA[slot]
                    if kind == 2 and extra >= 3:
                        offset = (bits.read(extra - 3) << 3) + bits.symbol(aligned)
                    else:
                        offset = bits.read(extra)
                    offset += BASE[slot] - 2
                    recent = [offset, recent[0], recent[1]]
                begin = len(output) - offset
                if offset >= size:
                    output += output[begin:begin + size]
                else:
                    output += (output[begin:] * (size // offset + 1))[:size]
        if len(output) >= wanted:
            break
    if len(output) < wanted:
        raise ValueError("the members continue in another volume")
    if call_size:
        undo_call_translation(output, call_size)
    return output


def extract(cabinet, folder, members):
    data = Path(cabinet).read_bytes()
    if data[:4] != b"MSCF":
        raise ValueError(f"{cabinet} is not a cabinet")
    files_at, folder_count, file_count, flags = struct.unpack_from("<I6xHHH", data, 16)
    at, folder_reserve, block_reserve = 36, 0, 0
    if flags & 4:
        header_reserve, folder_reserve, block_reserve = struct.unpack_from("<HBB", data, at)
        at += 4 + header_reserve
    for _ in range(2 * bool(flags & 1) + 2 * bool(flags & 2)):
        at = data.index(0, at) + 1  # names of the neighbouring volumes
    folders = []
    for _ in range(folder_count):
        folders.append(struct.unpack_from("<IHH", data, at))
        at += 8 + folder_reserve
    found, at = {}, files_at
    for _ in range(file_count):
        size, offset, index = struct.unpack_from("<IIH", data, at)
        end = data.index(0, at + 16)
        found[data[at + 16:end].decode("latin1").replace("\\", "/").lower()] = (index, offset, size)
        at = end + 1

    wanted = {member: found[member.lower()] for member in members}
    for index in {entry[0] for entry in wanted.values()}:
        start, block_count, compression = folders[index]
        if compression & 15 != 3:
            raise ValueError("only LZX cabinets are supported")

        def frames(at=start):
            for _ in range(block_count):
                packed, unpacked = struct.unpack_from("<4xHH", data, at)
                at += 8 + block_reserve
                yield data[at:at + packed], unpacked
                at += packed

        mine = {member: entry for member, entry in wanted.items() if entry[0] == index}
        output = lzx(frames(), compression >> 8 & 31, max(o + s for _, o, s in mine.values()))
        for member, (_, offset, size) in mine.items():
            path = Path(folder) / Path(member).name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(output[offset:offset + size])


if __name__ == "__main__":
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    extract(sys.argv[1], sys.argv[2], sys.argv[3:])
