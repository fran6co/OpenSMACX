#!/usr/bin/env python3
"""fp.py <unit> <addr> [--src ALT] [--reg R]: post-allocation merge fingerprints, image vs ours (gt2 r150).
hoist: a flag-preserving instruction (push/mov/lea) between the flag-setting cmp/test and its jcc (0x1073cdb9 keeps
identical arm heads once above the jump); xj: a jmp into fall-through code (cross-jump 9.3a/b); deadtest: a
cmp/test not followed by a jcc before the next flag writer (left by a whole-arm merge).  --reg keeps sites whose
instructions mention that register.  Run from the repository root."""
import sys, os, re, argparse
sys.path.insert(0, os.getcwd() + '/recovery/tools'); import fe
FLAGW = ('cmp', 'test', 'add', 'sub', 'and', 'or', 'xor', 'inc', 'dec', 'neg', 'shl', 'shr', 'sar', 'imul', 'sbb', 'adc', 'call')
def sites(I):
    at = {i.address: k for k, i in enumerate(I)}; out = []
    for k, i in enumerate(I):
        m = i.mnemonic
        if m in ('cmp', 'test'):
            j = k + 1; mid = []
            while j < len(I) and I[j].mnemonic in ('push', 'mov', 'lea', 'movsx', 'movzx'): mid.append(I[j]); j += 1
            if j < len(I) and I[j].mnemonic.startswith('j') and I[j].mnemonic != 'jmp' and mid:
                out.append(('hoist', i.address, '; '.join('%s %s' % (x.mnemonic, x.op_str) for x in [i] + mid + [I[j]])))
            if j < len(I) and not I[j].mnemonic.startswith('j') and (I[j].mnemonic in FLAGW or I[j].mnemonic == 'ret'):
                out.append(('deadtest', i.address, '%s %s' % (i.mnemonic, i.op_str)))
        if m == 'jmp' and i.op_str.startswith('0x'):
            t = int(i.op_str, 16)
            if t in at and at[t] > 0 and I[at[t] - 1].mnemonic not in ('jmp', 'ret'):
                out.append(('xj', i.address, '-> %x: %s %s' % (t, I[at[t]].mnemonic, I[at[t]].op_str)))
    return out
ap = argparse.ArgumentParser(); ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('--src'); ap.add_argument('--reg')
a = ap.parse_args(); addr = int(a.addr, 16)
src = a.src or a.unit
t = open(src, encoding='latin-1').read(); sym, lo, hi = fe.ident(t, addr)
img = list(fe.md.disasm(fe.imgbytes(lo, hi), lo))
c, err = fe.compile_unit(a.unit, os.path.abspath(src), fe.PFX)
ours = None
for s in (c or {}).get('comdats', []) if isinstance(c, dict) else []:
    pass
import subprocess
o = subprocess.run([sys.executable, 'recovery/tools/objdis.py', a.unit, src, a.addr], capture_output=True, text=True).stdout
rows = []
for l in o.split('\n'):
    m = re.match(r'\s*([0-9a-f]+) (\S+)\s*(.*)$', l)
    if m: rows.append((int(m.group(1), 16), m.group(2), m.group(3)))
class X:
    def __init__(s, r): s.address, s.mnemonic, s.op_str = r
ours = [X(r) for r in rows]
for name, I in (('image', img), ('ours', ours)):
    S = [s for s in sites(I) if not a.reg or a.reg in s[2]]
    cnt = {}
    for s in S: cnt[s[0]] = cnt.get(s[0], 0) + 1
    print('== %s %s' % (name, ' '.join('%s=%d' % kv for kv in sorted(cnt.items()))))
    for s in S: print('  %-8s %6x  %s' % s)
