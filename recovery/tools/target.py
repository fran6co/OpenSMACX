"""target.py [--exe build/OpenSMACX.patched.exe] [--image .opensmacx/game/terranx_original.exe]

Equal bytes of our build plus its patch step against the pinned image, which is itself a patched copy: its protection
was patched out after linking and no unmodified original is at hand (recovery/COMPILER_EVIDENCE.md, "The pinned image
is a patched copy"). Two figures: the whole file, which is the target, and the part the linker made, which leaves out
the import data listed in TOOL and the appended section.
"""
import argparse
TOOL = [
    (0x150, 0x154, 'SizeOfImage'), (0x180, 0x188, 'import directory entry'),
    (0x318, 0x31c, '.reloc virtual size'), (0x320, 0x324, '.reloc raw size'), (0x328, 0x334, '.reloc header fields'),
    (0x350, 0x358, 'section header mark'), (0xfd4, 0x1000, 'SafeDisc marker'),
    (0x269000, 0x2693a0, 'import address table, pointed at the rebuilt names'),
    (0x280528, 0x280618, 'import descriptors'),
    (0x2806f8, 0x280870, 'KERNEL32 lookup table, zeroed'), (0x280888, 0x28097c, 'USER32 lookup table, zeroed'),
]
END = 0x2ef000  # the rebuilt import section follows
NAMES = (0x2809c0, 0x2818b1)  # hint/name table: the names that were moved are zeroed
def excluded(image):
    skip = bytearray(END)
    for a, e, _ in TOOL: skip[a:e] = b'\1' * (e - a)
    i = NAMES[0]
    while i < NAMES[1]:
        j = i
        while j < NAMES[1] and image[j] == 0: j += 1
        if j - i >= 8: skip[i:j] = b'\1' * (j - i)
        i = max(j, i + 1)
    return skip
def compare(image, ours):
    skip = excluded(image); n = END - sum(skip)
    return sum(1 for i in range(min(END, len(ours))) if not skip[i] and image[i] == ours[i]), n, sum(skip)
if __name__ == '__main__':
    p = argparse.ArgumentParser(); p.add_argument('--exe', default='build/OpenSMACX.patched.exe'); p.add_argument('--image', default='.opensmacx/game/terranx_original.exe')
    a = p.parse_args(); o, b = open(a.image, 'rb').read(), open(a.exe, 'rb').read(); e, n, x = compare(o, b)
    w = sum(x == y for x, y in zip(o, b)); print(f'whole file: {w} of {len(o)} = {100 * w / len(o):.2f}%')
    print(f'as linked: {e} of {n} = {100 * e / n:.2f}%  size {len(b)} of {END}  left out: {x} rewritten bytes and the {len(o) - END} appended')
