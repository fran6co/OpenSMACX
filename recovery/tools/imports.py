"""Compare the import slot order of the linked game with the pinned image.

LINK orders the slots of a DLL by when each import was first asked for, so a
wrong order names the object, and often the function, that asks differently.

    uv run python recovery/tools/imports.py [--exe <path>]
"""

import argparse
import struct


def imports(data):
    pe = struct.unpack_from("<I", data, 60)[0]
    count = struct.unpack_from("<H", data, pe + 6)[0]
    table = pe + 24 + struct.unpack_from("<H", data, pe + 20)[0]
    sections = [struct.unpack_from("<IIII", data, table + 40 * i + 8) for i in range(count)]

    def offset(rva):
        for size, address, raw_size, raw in sections:
            if address <= rva < address + max(size, raw_size):
                return rva - address + raw
        raise ValueError(f"address {rva:#x} is in no section")

    def text(at):
        return data[at : data.index(b"\0", at)].decode("latin1")

    found = {}
    at = offset(struct.unpack_from("<I", data, pe + 24 + 104)[0])
    while True:
        names, _, _, dll, slots = struct.unpack_from("<IIIII", data, at)
        at += 20
        if not dll:
            return found
        entry, listed = offset(names or slots), []
        while value := struct.unpack_from("<I", data, entry)[0]:
            listed.append(f"#{value & 0xFFFF}" if value >> 31 else text(offset(value) + 2))
            entry += 4
        found[text(offset(dll)).lower()] = (slots, listed)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--image", default=".opensmacx/game/terranx_original.exe")
    parser.add_argument("--exe", default="build/OpenSMACX.patched.exe")
    args = parser.parse_args()
    with open(args.image, "rb") as image, open(args.exe, "rb") as ours:
        want, have = imports(image.read()), imports(ours.read())
    print("DLL order", "same" if list(want) == list(have) else "differs")
    for dll, (slots, names) in want.items():
        own_slots, own = have.get(dll, (0, []))
        wrong = [(i, a, b) for i, (a, b) in enumerate(zip(names, own)) if a != b]
        if wrong or len(names) != len(own) or slots != own_slots:
            print(f"{dll}: {len(wrong)} of {len(names)} slots differ, ours has {len(own)}")
            for i, a, b in wrong:
                print(f"  {i:3} image {a:28} ours {b}")


if __name__ == "__main__":
    main()
