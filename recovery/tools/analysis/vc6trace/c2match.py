#!/usr/bin/env python3
"""c2match.py <C2 from> <C2 to> <rva-or-va>... | --hooks : find the same instruction in another build of the
VC back end by its neighbourhood (normalised instruction n-grams: addresses and branch targets masked).
--hooks maps every address the tracer and idsim use. Output: from, to (or '?'/ambiguous count), the n-gram length used.
--json FILE (with --hooks) writes {"hooks": {rva: rva}, "functions": {rva: rva}, "unmatched": [...]} (hex strings):
every hook address and every function entry of the first image that has a unique counterpart; an address with
no unique neighbourhood is interpolated when the nearest matched instructions before and after it, at most 0x80
away, are shifted by the same amount.
Run: uv run python c2match.py ~/.cache/opensmacx/toolchain/vc6/BIN/C2.DLL ~/.cache/opensmacx/toolchain/vc6sp3/BIN/C2.DLL --hooks"""
import sys, os, re, bisect
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
if os.environ.get('VC6TRACE_HOME'): sys.path.append(os.environ['VC6TRACE_HOME'])
import c2db
def norm(m, o):
    if m == 'call' or m.startswith('j'):
        return m + (' @' if re.fullmatch(r'0x[0-9a-f]+', o) else ' ' + re.sub(r'0x[0-9a-f]{5,}', '#', o))
    return m + ' ' + re.sub(r'0x[0-9a-f]{5,}', '#', o)
class Img:
    def __init__(s, path):
        s.db = c2db.DB(path); s.ia = s.db.ia; s.n = [norm(*s.db.ins[a][1:]) for a in s.ia]; s.base = s.db.pe.base
    def gram(s, i, k, back=0):
        i -= back
        if i < 0 or i + k > len(s.ia): return None
        for j in range(i, i + k - 1):
            if s.ia[j] + s.db.ins[s.ia[j]][0] != s.ia[j + 1]: return None      # must be contiguous code
        return tuple(s.n[i:i + k])
def locate(A, B, idx, va):
    i = bisect.bisect_left(A.ia, va)
    if i >= len(A.ia) or A.ia[i] != va: return None
    for k in (6, 8, 12, 16):
        for back in (0, k // 2):
            g = A.gram(i, k, back)
            if g is None: continue
            hits = sorted(set(idx[k].get((back, g), ())))
            if len(hits) == 1: return hits[0]
    return None
def interp(A, B, idx, va):
    i = bisect.bisect_left(A.ia, va); lo = hi = None
    for j in range(i - 1, max(i - 40, -1), -1):
        if va - A.ia[j] > 0x80: break
        t = locate(A, B, idx, A.ia[j])
        if t: lo = t - A.ia[j]; break
    for j in range(i + 1, min(i + 40, len(A.ia))):
        if A.ia[j] - va > 0x80: break
        t = locate(A, B, idx, A.ia[j])
        if t: hi = t - A.ia[j]; break
    return va + lo if lo is not None and lo == hi else None
def main():
    A = Img(sys.argv[1]); B = Img(sys.argv[2]); args = sys.argv[3:]; jout = None
    if '--json' in args: k_ = args.index('--json'); jout = args[k_ + 1]; del args[k_:k_ + 2]
    if args == ['--hooks']:
        import vc6trace, idsim
        want = [(n, r) for n, r, _, _ in vc6trace.HOOKS] + [(h.split()[0], int(h.split()[1], 16)) for h in idsim.HOOKS]
        want += [('split_marker', 0x24e7c), ('payoff', 0x3492e), ('temp_assign', 0x35143), ('temp_pick', 0x34e4b), ('inline_site', 0x2d7cb), ('inline_top', 0x2e821),
                 ('xjump_pair', 0x40166), ('xjump_fall', 0x3d551), ('edge_reload_ret', 0x11d57), ('drop_ret', 0x1533f), ('rebuild_ret', 0x249e1)]
    else: want = [('', int(x, 16) & 0xfffff if int(x, 16) > 0x10000000 else int(x, 16)) for x in args]
    idx = {}
    for k in (6, 8, 12, 16):
        d = idx[k] = {}
        for i in range(len(B.ia)):
            for back in (0, k // 2):
                g = B.gram(i + back, k, back)
                if g is not None: d.setdefault((back, g), []).append(B.ia[i + back])
    if jout:
        import json
        out = {'from': os.path.basename(sys.argv[1]), 'to': os.path.basename(sys.argv[2]), 'hooks': {}, 'functions': {}, 'interpolated': [], 'unmatched': []}
        for name, rva in want:
            t = locate(A, B, idx, A.base + rva)
            if t is None:
                t = interp(A, B, idx, A.base + rva)
                if t is not None: out['interpolated'].append('%x' % rva)
            if t is None: out['unmatched'].append('%x' % rva)
            else: out['hooks']['%x' % rva] = '%x' % (t - B.base)
        for f in A.db.starts:
            t = locate(A, B, idx, f)
            if t is not None: out['functions']['%x' % (f - A.base)] = '%x' % (t - B.base)
        json.dump(out, open(jout, 'w'), indent=0, sort_keys=True)
        print('%s: %d hooks (%d interpolated), %d of %d function entries, unmatched hooks: %s' % (jout, len(out['hooks']), len(out['interpolated']), len(out['functions']), len(A.db.starts), ' '.join(out['unmatched']) or '-'))
        return
    for name, rva in want:
        va = A.base + rva; i = bisect.bisect_left(A.ia, va); res = None
        if i >= len(A.ia) or A.ia[i] != va: print('%-12s %05x  not an instruction start' % (name, rva)); continue
        for k in (6, 8, 12, 16):
            for back in (0, k // 2):
                g = A.gram(i, k, back)
                if g is None: continue
                hits = sorted(set(idx[k].get((back, g), ())))
                if len(hits) == 1: res = (hits[0], k, back); break
                if hits and res is None: res = (len(hits), k, back, 'amb')
            if res and len(res) == 3: break
        if res is None: print('%-12s %05x  ?' % (name, rva))
        elif len(res) == 4: print('%-12s %05x  ambiguous (%d places, n=%d)' % (name, rva, res[0], res[1]))
        else: print('%-12s %05x  %05x   n=%d%s' % (name, rva, res[0] - B.base, res[1], ' (centred)' if res[2] else ''))
if __name__ == '__main__': main()
