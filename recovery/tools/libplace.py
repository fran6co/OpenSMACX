"""libplace.py [--map build/OpenSMACX.map] [--exe build/OpenSMACX.exe]

Where the image keeps each library function against our link. placement.py only covers source markers; this one finds
libcmt functions by their bytes, with every relocated word ignored, and prints the runs that share one displacement.
"""
import argparse, bisect, re, struct
IMAGE = '.opensmacx/game/terranx_original.exe'
def load(path):
    d = open(path, 'rb').read(); pe = struct.unpack_from('<I', d, 60)[0]
    n, = struct.unpack_from('<H', d, pe + 6); o, = struct.unpack_from('<H', d, pe + 20)
    s = [struct.unpack_from('<4I', d, pe + 24 + o + 40 * i + 8) for i in range(n)]
    vs, va, rs, rp = s[0]; text = d[rp:rp + rs]; rv, rz = struct.unpack_from('<II', d, pe + 24 + 96 + 40)
    f = next(rp + rv - va for vs, va, rs, rp in s if va <= rv < va + max(vs, rs)); e = f + rz; rel = []
    while f < e:
        pg, sz = struct.unpack_from('<II', d, f)
        if sz < 8: break
        rel += [pg + (x & 0xfff) for x in struct.unpack_from(f'<{(sz - 8) // 2}H', d, f + 8) if x >> 12]; f += sz
    return text, sorted(rel)
def main():
    p = argparse.ArgumentParser(); p.add_argument('--map', default='build/OpenSMACX.map'); p.add_argument('--exe', default='build/OpenSMACX.exe'); a = p.parse_args()
    A, _ = load(IMAGE); B, rel = load(a.exe); m = {}
    for l in open(a.map, encoding='latin1'):
        g = re.match(r'\s*0001:([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(?:[fi]\s+)*(\S+)$', l)
        if g: m.setdefault(int(g[3], 16) - 0x401000, (g[2], g[4]))
    ad = sorted(m); rows = []
    for i, x in enumerate(ad):
        if x + 0x401000 < 0x644D00 or m[x][1].endswith('.cpp.obj'): continue
        e = ad[i + 1] if i + 1 < len(ad) else x + 64; e = min(e, x + 400); w = bytearray(B[x:e]); pat = [re.escape(bytes([c])) for c in w]
        for r in rel[bisect.bisect(rel, x + 0x1000 - 1):bisect.bisect(rel, e + 0x1000)]:
            for k in range(4):
                if 0 <= r - 0x1000 - x + k < len(w): pat[r - 0x1000 - x + k] = b'.'
        for k in range(len(w) - 4):          # relative calls and jumps move with their target
            if w[k] in (0xe8, 0xe9): pat[k + 1:k + 5] = [b'.'] * 4
        if len(w) < 12: rows.append((x, None)); continue
        hit = [h.start() for h in re.finditer(b'(?=' + b''.join(pat) + b')', A, re.S)]
        rows.append((x, min(hit, key=lambda h: abs(h - x)) if hit else None))
    last = None
    for x, h in rows:
        if h is None: continue
        d = h - x
        if d != last: print(f'ours {x + 0x401000:06x} image {h + 0x401000:06x} {d:+#x}  {m[x][0][:40]}  {m[x][1]}'); last = d
    print('library functions', len(rows), 'located', sum(h is not None for _, h in rows), 'in place', sum(h == x for x, h in rows))
if __name__ == '__main__': main()
