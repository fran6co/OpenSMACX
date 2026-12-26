#!/usr/bin/env python3
"""Write one icon group of a Windows executable as an .ico file.

    extract_icon.py <executable> <group id> <output.ico>
"""

import struct
import sys
from pathlib import Path

RT_ICON, RT_GROUP_ICON = 3, 14


def resources(data):
    """{(type, id): bytes} for numbered resources, in their first language."""
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise ValueError("not a Windows executable")
    section_count, optional_size = struct.unpack_from("<H12xH", data, pe + 6)
    directory = struct.unpack_from("<I", data, pe + 24 + 96 + 2 * 8)[0]
    sections = [struct.unpack_from("<8xIIII", data, pe + 24 + optional_size + 40 * index)
                for index in range(section_count)]

    def offset(address):
        for size, start, raw_size, raw in sections:
            if start <= address < start + max(size, raw_size):
                return raw + address - start
        raise ValueError("no resources")

    base = offset(directory)

    def entries(at):
        named, numbered = struct.unpack_from("<HH", data, base + at + 12)
        return [struct.unpack_from("<II", data, base + at + 16 + 8 * index) for index in range(named + numbered)]

    found = {}
    for kind, names in entries(0):
        for name, languages in entries(names & 0x7FFFFFFF):
            leaf = entries(languages & 0x7FFFFFFF)[0][1]
            address, size = struct.unpack_from("<II", data, base + leaf)
            found[kind, name] = data[offset(address):offset(address) + size]
    return found


def icon(data, group):
    found = resources(data)
    header = found[RT_GROUP_ICON, group]
    count = struct.unpack_from("<H", header, 4)[0]
    directory, images = header[:6], b""
    for index in range(count):
        entry = header[6 + 14 * index:20 + 14 * index]
        image = found[RT_ICON, struct.unpack_from("<H", entry, 12)[0]]
        directory += entry[:12] + struct.pack("<I", 6 + 16 * count + len(images))
        images += image
    return directory + images


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    try:
        Path(sys.argv[3]).write_bytes(icon(Path(sys.argv[1]).read_bytes(), int(sys.argv[2])))
    except (KeyError, ValueError, struct.error) as error:
        sys.exit(f"{sys.argv[1]}: no icon {sys.argv[2]} found ({error})")
