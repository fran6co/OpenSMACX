#!/usr/bin/env python3
"""opord.py <scratch> <unit> <0xADDR> [--src ALT.cpp] [--all]: the two-register address operands of one function
with the symbol numbers that order them (BACKEND.md sections 32 and 36).

For every address operand built with a base and an index (0x10701676) it prints the displacement, and for both
operands the symbol kind, name, per-function symbol number n and the ordering key. The operand with the larger
key is the base (first register in the listing); the key is n*32 for a variable or parameter and (n mod 1024)*64
for a compiler temporary. For a pair that involves a temporary it prints the range of d for which the order would
be the other one, where d = change in the number of symbols created in the function before both operands
(negative = fewer). A pair of two variables flips only by renumbering: parameters are numbered from the last to
the first, locals in order of first mention, globals and statics from 0x20 in order of first mention.
Run from the tracer's directory or set VC6TRACE_HOME to it; lane VC6TRACE_LANE."""
import sys, os, re, subprocess, argparse, collections
HERE = os.path.dirname(os.path.abspath(__file__))
HOOK = 'adr 1676 - [esp+8] [[esp+c]+8] [[[esp+c]+14]+1c] [[[esp+c]+14]+4] [[esp+c]+c] [[[[esp+c]+14]]+18]:s [[esp+10]+8] [[[esp+10]+14]+1c] [[[esp+10]+14]+4] [[esp+10]+c] [[[[esp+10]+14]]+18]:s [esp+4]'
def key_of(n, skind):
    if skind == 3: return (n << 6) & 0xffff
    h = (n >> 16) ^ (n & 0xffff)
    return (((h & 0x7ff) << 5) ^ ((h << 5) >> 16)) & 0xffff
def flip_range(a, b):
    """a = (n, skind) of the base, b of the index (key(a) > key(b) now). Shifts d in -1023..1023 that reverse it,
    when the shift applies to both (a temporary's number moves, a variable's does not)."""
    out = []
    for d in range(-1023, 1024):
        ka = key_of(a[0] + (d if a[1] == 3 else 0), a[1]); kb = key_of(b[0] + (d if b[1] == 3 else 0), b[1])
        if kb > ka: out.append(d)
    rs = []; i = 0
    while i < len(out):
        j = i
        while j + 1 < len(out) and out[j + 1] == out[j] + 1: j += 1
        rs.append('%+d..%+d' % (out[i], out[j])); i = j + 1
    return rs
def main():
    ap = argparse.ArgumentParser(); ap.add_argument('scratch'); ap.add_argument('unit'); ap.add_argument('func'); ap.add_argument('--src'); ap.add_argument('--tag'); ap.add_argument('--all', action='store_true')
    a = ap.parse_args(); tag = a.tag or ('op_' + re.sub(r'\W', '', a.func)[-10:])
    cmd = ['uv', 'run', 'python', os.environ.get('VC6TRACE_HOME', HERE) + '/vc6trace.py', a.scratch, a.unit, a.func, '--tag', tag, '--hook', HOOK]
    if a.src: cmd += ['--src', a.src]
    subprocess.run(cmd, capture_output=True, text=True)
    log = os.path.join(os.path.abspath(a.scratch), 'trace', tag + '.log'); rows = collections.OrderedDict()
    for l in open(log, errors='replace'):
        if not l.startswith('B adr '): continue
        v = []
        for m in re.finditer(r' \S+?=([0-9a-f?]+)(?:"([^"]*)")?', ' ' + l.split(' esp=', 1)[1].split(' ', 1)[1]):
            v.append(m.group(2) if m.group(2) is not None else (None if m.group(1) == '?' else int(m.group(1), 16)))
        if len(v) < 12 or v[1] is None or v[6] is None or v[2] is None or v[7] is None: continue
        disp = v[0] - (1 << 32) if v[0] & 0x80000000 else v[0]
        A = (v[2], (v[3] or 0) & 0xff, v[4], v[5] or ''); B = (v[7], (v[8] or 0) & 0xff, v[9], v[10] or '')
        rows.setdefault((disp, bool(v[11]), A[:2], B[:2]), [0, A, B])[0] += 1
    kn = {3: 'tmp', 4: 'local', 5: 'param', 7: 'global', 8: 'static', 0xd: 'const'}
    def lab(x): return '%s %s n=%x key=%x' % (kn.get(x[1], 'k%x' % x[1]), x[3] or '', x[0], key_of(x[0], x[1]))
    print('%d two-register address forms (base listed first; "+sym" = a global in the displacement)' % len(rows))
    for (disp, sym, _, _), (cnt, A, B) in rows.items():
        hi, lo = (A, B) if key_of(A[0], A[1]) >= key_of(B[0], B[1]) else (B, A)
        anytmp = A[1] == 3 or B[1] == 3
        if not a.all and not anytmp and False: continue
        fr = flip_range((hi[0], hi[1]), (lo[0], lo[1])) if anytmp else None
        print('  disp %d%s x%d: base [%s]  index [%s]%s' % (disp, '+sym' if sym else '', cnt, lab(hi), lab(lo),
              '   flips for d in %s' % (', '.join(fr[:4]) if fr else 'no shift') if anytmp else '   flips only by renumbering the two variables'))
if __name__ == '__main__': main()
