"""placement.py [--exe build/OpenSMACX.exe] [--map build/OpenSMACX.map] [--image .opensmacx/game/terranx.exe] [--json F] [--moved N]

Structure report of the linked application against the original image.
  functions / data   source markers (ORIGINAL, RECOVERY_OBJECT) looked up in the link map: at the original address, and in
                     the original order (longest increasing run, so that one wrong-sized body counts once, not for all
                     that follow it)
  shifts             where the ours-minus-original offset changes: each step is one real size or order defect
  sections           section headers and differing bytes per section, plus the PE headers
Ambiguous names (file statics sharing a name) take the candidate nearest to the previous item and are counted apart.
"""
import argparse, bisect, glob, json, os, re, struct, sys
from collections import defaultdict
def parse_map(path):
    pub = defaultdict(list)
    for l in open(path, encoding='latin1'):
        m = re.match(r' [0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8}) (.*)', l)
        if m and int(m[2], 16): pub[m[1]].append((int(m[2], 16), m[3].split()[-1]))
    return pub
def markers(roots=('game','libs')):
    F, D = {}, {}
    for p in [q for root in roots for q in glob.glob(root + '/**/*', recursive=True)]:
        if not p.endswith(('.cpp', '.h', '.c')): continue
        L = open(p, encoding='latin1').read().split('\n')
        for i, l in enumerate(L):
            m = re.search(r'// ORIGINAL: (0x\w+) (\S+)', l)
            if m:
                name = m[2]
                for k in L[i + 1:i + 40]:
                    s = re.match(r'\s*//\s*symbol\s+(\S+)', k)
                    if s: name = s[1]
                    if s or 'ORIGINAL:' in k or not k.lstrip().startswith(('//', '*', '/*')): break
                F[int(m[1], 16)] = ((name, m[2]), p)
            m = re.search(r'// RECOVERY_OBJECT: v\d+ (0x\w+) (0x\w+) (\S+)', l)
            if m: D[int(m[1], 16)] = ((m[3],), p)
    return F, D
def lis(seq):
    tails, idx, prev = [], [], [-1] * len(seq)
    for i, v in enumerate(seq):
        k = bisect.bisect_left(tails, v)
        if k == len(tails): tails.append(v); idx.append(i)
        else: tails[k] = v; idx[k] = i
        prev[i] = idx[k - 1] if k else -1
    out, i = set(), idx[-1] if idx else -1
    while i >= 0: out.add(i); i = prev[i]
    return out
def place(marks, pub):
    rows, missing, amb, shift = [], [], 0, 0
    for a in sorted(marks):
        names, src = marks[a]; c = next((pub[n] for n in names if n in pub), None)
        if not c: missing.append((a, names[0], src)); continue
        amb += len(c) > 1
        o, obj = min(c, key=lambda k: abs(k[0] - a - shift)); shift = o - a
        rows.append((a, o, names[0], src, obj))
    good = lis([r[1] for r in rows]); steps, last = [], 0
    for i, r in enumerate(rows):
        if i in good and r[1] - r[0] != last: steps.append((r[0], r[1] - r[0] - last, r[2], r[3])); last = r[1] - r[0]
    return {'known': len(marks), 'found': len(rows), 'exact': sum(r[0] == r[1] for r in rows), 'ordered': len(good), 'ambiguous': amb,
            'missing': missing, 'steps': steps, 'moved': [(r[0], r[1], r[2], r[3]) for i, r in enumerate(rows) if i not in good]}
def pe(b):
    e = struct.unpack_from('<I', b, 0x3c)[0]; n, = struct.unpack_from('<H', b, e + 6); o, = struct.unpack_from('<H', b, e + 20); S = []
    for i in range(n):
        h = b[e + 24 + o + 40 * i:][:40]; vs, va, rs, rp = struct.unpack_from('<IIII', h, 8); S.append((h[:8].rstrip(b'\0').decode('latin1'), va, vs, rp, rs))
    return S, min(s[3] for s in S if s[3])
def diff(a, b): return sum(x != y for x, y in zip(a, b)) + abs(len(a) - len(b))
def main():
    q = argparse.ArgumentParser(); q.add_argument('--exe', default='build/OpenSMACX.exe'); q.add_argument('--map', default='build/OpenSMACX.map')
    q.add_argument('--image', default='.opensmacx/game/terranx.exe'); q.add_argument('--json'); q.add_argument('--moved', type=int, default=0); z = q.parse_args()
    pub = parse_map(z.map); F, D = markers(); R = {'functions': place(F, pub), 'data': place(D, pub)}
    for k, r in R.items():
        n = r['known']; print(f"{k:10} known {n}  at the original address {r['exact']} ({100*r['exact']/n:.1f}%)  in order {r['ordered']}  shifts {len(r['steps'])}  moved {len(r['moved'])}  not in map {len(r['missing'])}  ambiguous {r['ambiguous']}")
    A, B = open(z.image, 'rb').read(), open(z.exe, 'rb').read(); (sa, ha), (sb, hb) = pe(A), pe(B)
    print(f'file       original {len(A)}  ours {len(B)}  headers differ {diff(A[:ha], B[:hb])} bytes'); R['sections'] = []
    mb = {s[0]: s for s in sb}
    for s in sa:
        t = mb.get(s[0])
        if not t: print('  ', s[0], 'missing in ours'); continue
        d = diff(A[s[3]:s[3] + s[4]], B[t[3]:t[3] + t[4]])
        R['sections'].append((s[0], s[1], t[1], s[2], t[2], d, s[4]))
        print(f'   {s[0]:9} address {s[1]:#x}/{t[1]:#x}{"" if s[1]==t[1] else " *"}  size {s[2]:#x}/{t[2]:#x}{"" if s[2]==t[2] else " *"}  differing bytes {d} of {s[4]}' + (f' ({100*d/s[4]:.1f}%)' if s[4] else ''))
    for s in sb:
        if s[0] not in {k[0] for k in sa}: print('  ', s[0], 'only in ours')
    for k in ('functions', 'data'):
        for a, d, n, p in R[k]['steps'][:z.moved]: print(f'   {k[:4]} shift {d:+#x} at {a:#x} {n[:50]} {p}')
        for a, o, n, p in R[k]['moved'][:z.moved]: print(f'   {k[:4]} moved {a:#x} -> {o:#x} {n[:50]} {p}')
    if z.json: json.dump(R, open(z.json, 'w'))
if __name__ == '__main__': main()
