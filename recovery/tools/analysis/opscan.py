#!/usr/bin/env python3
"""opscan.py FEALL.json [--max N] [--unit U ...] [--addr A] [--json OUT] : commutative operand order census
(MATCHING_GUIDE 3.4 "Commutative operand order: one key").

For every non-exact function (fe rows <= --max), pairs the differing rows of each block between the image and
ours and reports every site whose only difference is the order of a commutative operation:
  mem    two-register memory operand `[a+b+K]` against `[b+a+K]` (lea, loads and stores)
  pair   `mov d,X; OP d,Y` against `mov d,Y; OP d,X` (OP = add/imul/and/or/xor)
  mulm   `imul d,[G]` (y already in d) against `mov d,[G]; imul d,y` or `mov d,y; imul d,[G]`
  fpair  `fld X; fOP Y` against `fld Y; fOP X` (fadd/fmul), and `fOP st(i)` operand swaps
  rr     `OP r1,r2` against `OP r2,r1` with the rest of the block equal up to that register name
Each operand is classified: G global (relocated absolute), L frame local `[ebp-N]`, P parameter `[ebp+N]`,
S `[esp+N]`, K constant, R register (`R:IV` when the register is stepped by a constant in the function, a
strength-reduced or source induction variable), M other memory.  The 'first' column names which operand the
IMAGE prints first (the address base, the operand loaded into the destination, or the fld operand).
The last column is the key's hint (MATCHING_GUIDE 3.4 "Commutative operand order: one key"): which operand's
number must move.  A global printed first in the image but second in ours means the local beside it must be
numbered below the threshold (31 parameters + defined locals before its first definition) in the original, and
the reverse means above it or a compiler temporary; two registers mean the image's first register holds the
later-defined (higher-numbered) local or a temporary.  Machine-level only: read the source to name the variable.
Screen only: one compile per unit (lane FE_PFX_BASE)."""
import sys, os, re, json, collections, argparse
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import fe
COMM = {'add', 'imul', 'and', 'or', 'xor', 'fadd', 'fmul', 'faddp', 'fmulp'}
MEM2 = re.compile(r'\[(e\w\w) \+ (e\w\w)((?: [+-] [^]]*)?)\]')
REG = re.compile(r'^e[a-d]x$|^e[sd]i$|^ebp$|^esp$')


def kind(op, ivs):
    op = op.strip()
    if REG.match(op): return 'R:IV' if op in ivs else 'R'
    if re.match(r'^-?(0x[0-9a-f]+|\d+)$', op): return 'K'
    if '<r>' in op and '+' not in op.split('[', 1)[-1]: return 'G'
    if '<r>' in op: return 'G[]'
    if '[ebp - ' in op: return 'L'
    if '[ebp + ' in op: return 'P'
    if '[esp' in op: return 'S'
    if op.startswith('st'): return 'ST'
    return 'M'


def split(t):
    m = re.match(r'^(\w+)\s*(.*)$', t)
    if not m: return t, []
    ops = [x.strip() for x in re.split(r',(?![^\[]*\])', m.group(2))] if m.group(2) else []
    return m.group(1), ops


def canon_mem(t):
    return MEM2.sub(lambda m: '[' + '+'.join(sorted([m.group(1), m.group(2)])) + m.group(3) + ']', t)


def ivregs(lines):
    """registers stepped by a constant (add/sub r,K; inc/dec r; lea r,[r+K]) anywhere in the function"""
    s = set()
    for t in lines:
        mn, ops = split(t)
        if mn in ('inc', 'dec') and ops and REG.match(ops[0]): s.add(ops[0])
        elif mn in ('add', 'sub') and len(ops) == 2 and REG.match(ops[0]) and re.match(r'^(0x[0-9a-f]+|\d+)$', ops[1]): s.add(ops[0])
        elif mn == 'lea' and len(ops) == 2:
            m = re.match(r'^(?:dword ptr )?\[(e\w\w) \+ (0x[0-9a-f]+|\d+)\]$', ops[1])
            if m and m.group(1) == ops[0]: s.add(ops[0])
    return s


def sites(oi, ci, ivo, ivc):
    """yield (kind, image text, ours text, operand kinds, first) for commutative-order pairs in one block"""
    used_o, used_c = set(), set()
    out = []
    # mem: row-by-row equal after canonicalising [a+b]
    for i, t in enumerate(oi):
        if not MEM2.search(t): continue
        for j, u in enumerate(ci):
            if j in used_c or u == t: continue
            if canon_mem(u) == canon_mem(t):
                m1, m2 = MEM2.search(t), MEM2.search(u)
                out.append(('mem', t, u, '%s+%s' % (kind(m1.group(1), ivo), kind(m1.group(2), ivo)), m1.group(1)))
                used_o.add(i); used_c.add(j); break
    # pair: mov d,X ; OP d,Y
    def pairs(L, used):
        r = []
        for i in range(len(L) - 1):
            if i in used or i + 1 in used: continue
            a, b = split(L[i]), split(L[i + 1])
            if a[0] == 'mov' and b[0] in COMM and len(a[1]) == 2 and len(b[1]) == 2 and a[1][0] == b[1][0] and REG.match(a[1][0]):
                r.append((i, b[0], a[1][0], a[1][1], b[1][1]))
            if a[0] == 'fld' and b[0] in ('fadd', 'fmul') and len(a[1]) == 1 and len(b[1]) == 1:
                r.append((i, b[0], 'st0', a[1][0], b[1][0]))
        return r
    po, pc = pairs(oi, used_o), pairs(ci, used_c)
    for (i, op, d, x, y) in po:
        for (j, op2, d2, x2, y2) in pc:
            if op2 == op and (x2, y2) == (y, x) and x != y and j not in used_c:
                out.append(('fpair' if op.startswith('f') else 'pair', oi[i] + '; ' + oi[i + 1], ci[j] + '; ' + ci[j + 1],
                            '%s,%s' % (kind(x, ivo), kind(y, ivo)), x))
                used_o.update((i, i + 1)); used_c.update((j, j + 1)); break
    # mulm: `imul d,[G]` against `mov d,[G]; imul d,y`
    for i, t in enumerate(oi):
        if i in used_o: continue
        mn, ops = split(t)
        for j in range(len(ci) - 1):
            if j in used_c: continue
            a, b = split(ci[j]), split(ci[j + 1])
            if mn == 'imul' and len(ops) == 2 and a[0] == 'mov' and b[0] == 'imul' and len(a[1]) == 2 and len(b[1]) == 2 \
                    and a[1][0] == b[1][0] and (a[1][1] == ops[1] or b[1][1] == ops[1]):
                out.append(('mulm', t, ci[j] + '; ' + ci[j + 1], 'm/' + ('L' if a[1][1] == ops[1] else 'M'), ops[1]))
                used_o.add(i); used_c.update((j, j + 1)); break
    # reverse mulm (ours imul d,[G], image mov; imul)
    for j, u in enumerate(ci):
        if j in used_c: continue
        mn, ops = split(u)
        for i in range(len(oi) - 1):
            if i in used_o: continue
            a, b = split(oi[i]), split(oi[i + 1])
            if mn == 'imul' and len(ops) == 2 and a[0] == 'mov' and b[0] == 'imul' and len(a[1]) == 2 and len(b[1]) == 2 \
                    and a[1][0] == b[1][0] and (a[1][1] == ops[1] or b[1][1] == ops[1]):
                out.append(('mulm', oi[i] + '; ' + oi[i + 1], u, ('L' if a[1][1] == ops[1] else 'M') + '/m', a[1][1]))
                used_c.add(j); used_o.update((i, i + 1)); break
    # rr / fst swap: OP r1,r2 vs OP r2,r1 (same mnemonic, operands swapped), fOP st(i) forms
    for i, t in enumerate(oi):
        if i in used_o: continue
        mn, ops = split(t)
        if mn not in COMM and mn not in ('cmp', 'test') or len(ops) != 2: continue
        for j, u in enumerate(ci):
            if j in used_c: continue
            mn2, ops2 = split(u)
            if mn2 == mn and ops2 == [ops[1], ops[0]]:
                out.append(('rr', t, u, '%s,%s' % (kind(ops[0], ivo), kind(ops[1], ivo)), ops[0]))
                used_o.add(i); used_c.add(j); break
    return out


def hint(k, t, u, kinds, first):
    gimg = ('<r>' in first) or first.startswith('dword ptr [<r>')
    if k == 'mulm':
        return 'image G first: local below threshold' if kinds.startswith('L') or kinds.endswith('m') and 'mov' in t else 'image local first: local above threshold / temp'
    if k in ('pair', 'fpair'):
        if 'G' in kinds.split(',')[0]: return 'image G first: the other operand is numbered below 31 in the original'
        if 'G' in kinds: return 'image G second: the other operand is above 31 or a temporary'
        return 'image first = higher key (later-defined local, temp); kinds ' + kinds
    if k == 'mem':
        return 'image base %s = later-defined local / temporary (or ours has a source loop variable as base)' % first
    return 'register pair: allocation or the key; image first %s' % first


def run(feall, maxrows, units, addr):
    d = [x for x in json.load(open(feall)) if not x['exact'] and x['diff'] <= maxrows]
    if units: d = [x for x in d if any(u in x['unit'] for u in units)]
    if addr: d = [x for x in d if int(x['addr'], 16) in addr]
    byunit = collections.defaultdict(list)
    for x in d: byunit[x['unit']].append(int(x['addr'], 16))
    res = []
    for unit, addrs in sorted(byunit.items()):
        c, err = fe.compile_unit(unit, fe.R + '/' + unit, os.environ.get('FE_PFX_BASE', '21'))
        if c is None: continue
        text = open(fe.R + '/' + unit, encoding='latin-1').read()
        for a in addrs:
            r = fe.evaluate(c, text, a)
            if 'error' in r or r['exact']: continue
            rows = r['rows']
            ivo = ivregs([o[1] for k, o, c_ in rows if o]); ivc = ivregs([c_[1] for k, o, c_ in rows if c_])
            blocks, cur = [], None
            for k, o, c_ in rows:
                if k == '!!':
                    if cur is None: cur = ([], [], o[0] + r['lo'] if o else None); blocks.append(cur)
                    if o: cur[0].append(o[1])
                    if c_: cur[1].append(c_[1])
                else: cur = None
            ss = []
            for oi, ci, at in blocks:
                for s in sites(oi, ci, ivo, ivc): ss.append((at,) + s)
            res.append(dict(unit=unit, addr='%08X' % a, sym=r['sym'], diff=r['diff'], sites=ss))
    return res


if __name__ == '__main__':
    ap = argparse.ArgumentParser(); ap.add_argument('feall'); ap.add_argument('--max', type=int, default=10 ** 6)
    ap.add_argument('--unit', nargs='*'); ap.add_argument('--addr', default=''); ap.add_argument('--json')
    a = ap.parse_args()
    addrs = {int(x, 16) for x in a.addr.split(',') if x}
    res = run(a.feall, a.max, a.unit, addrs)
    tot = collections.Counter()
    for f in res:
        if not f['sites']: continue
        print('%s %4d %s  %s' % (f['addr'], f['diff'], f['sym'][:48], f['unit']))
        for at, k, t, u, kinds, first in f['sites']:
            tot[(k, kinds)] += 1
            print('    %-6s %-8s %-9s img: %-44s ours: %-44s %s' % (k, kinds, ('%06x' % at) if at else '-', t[:44], u[:44], hint(k, t, u, kinds, first)))
    print('--- totals (kind, operand kinds image-first order):')
    for (k, kinds), n in tot.most_common(): print('  %-6s %-10s %d' % (k, kinds, n))
    if a.json: json.dump(res, open(a.json, 'w'), indent=0)
