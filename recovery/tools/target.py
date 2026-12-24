"""target.py [--exe build/OpenSMACX.patched.exe] [--image .opensmacx/game/terranx_original.exe]

Equal bytes of our build plus its post-link steps against the pinned image, by part of the file. The image is itself a
patched copy: its import table was rewritten and its protection patched out after linking, and no unmodified original is
at hand (recovery/COMPILER_EVIDENCE.md, "The pinned image is a patched copy"). The build repeats those steps.
"""
import argparse, struct
def parts(b):
    pe, = struct.unpack_from('<I', b, 0x3C); n, = struct.unpack_from('<H', b, pe + 6); t = pe + 24 + struct.unpack_from('<H', b, pe + 20)[0]; end = 0x1000
    yield 'headers', 0, end
    for k in range(n):
        name = b[t + 40 * k:t + 40 * k + 8].rstrip(b'\0').decode('latin1'); size, at = struct.unpack_from('<II', b, t + 40 * k + 16)
        if size: yield name, at, at + size
if __name__ == '__main__':
    p = argparse.ArgumentParser(); p.add_argument('--exe', default='build/OpenSMACX.patched.exe'); p.add_argument('--image', default='.opensmacx/game/terranx_original.exe')
    a = p.parse_args(); o, b = open(a.image, 'rb').read(), open(a.exe, 'rb').read()
    d = [i for i in range(max(len(o), len(b))) if o[i:i + 1] != b[i:i + 1]]
    print(f'whole file: {len(o) - len(d)} of {len(o)} = {100 - 100 * len(d) / len(o):.4f}%  size {len(b)}, {len(d)} bytes differ')
    print('  '.join(f'{n} {sum(s <= i < e for i in d)}' for n, s, e in parts(o)))
