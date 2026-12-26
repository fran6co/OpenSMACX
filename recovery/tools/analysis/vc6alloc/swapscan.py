"""swapscan.py CORPUS_DIR [--unit U ..] [--addr A,..] [--all-kinds]: compares written in the other operand order.

em r105 (2026-12-09). For every non-exact function of a corpus.py directory, it walks the aligned rows (image |
ours) and reports a two-operand `cmp` (and `test`/`sub`) whose operands are the same two values in the other
order:
  kind   one operand a register, the other memory or an immediate, and the two sides have them the other way
         round (`cmp [ebp-0x18], edx` against our `cmp edx, [ebp-0x18]`);
  value  both registers: a light data-flow pass per side gives each register the operand it was last loaded from
         (registers in it masked, `xor r,r` = 0, setcc, call results, arithmetic chains appended), and the pair of
         values is the image's pair reversed.
Each row names our source line (corpus listing) so the compare can be written the other way round in source:
`a == b` -> `b == a`, `a < b` -> `b > a`. A swapped pair of calls (`f() > g()` evaluated in the other order) shows
as a value swap of two call results. `test` swaps (commutative `&`) are listed apart: VC6 orders their operands
itself, writing `b & a` compiled identically on enemy_move (faction_bit / human mask), so treat them as
uncontrolled unless a probe shows otherwise.

    uv run python swapscan.py $S/corpus [--unit game/enemy.cpp] [--addr 0x56B5B0]

enemy_move: five cmp swaps, all fixed by writing the compare the other way round (3215 -> 3209 rows).
"""
import argparse
import glob
import os
import pickle
import re
import sys

R32 = {'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'cl': 'ecx', 'ch': 'ecx',
       'cx': 'ecx', 'dl': 'edx', 'dh': 'edx', 'dx': 'edx', 'si': 'esi', 'di': 'edi'}
GP = ('eax', 'ebx', 'ecx', 'edx', 'esi', 'edi')
OPS = ('cmp', 'test', 'sub')


def reg(o):
    o = o.strip()
    return R32.get(o, o) if R32.get(o, o) in GP else None


def norm(o):
    o = re.sub(r'\b(e?[a-d][xlh]|e[sd]i|[sd]i)\b', 'R', o)
    o = re.sub(r'(?i)\b(DWORD|WORD|BYTE) PTR\b', lambda m: m.group(1).lower() + ' ptr', o)
    return re.sub(r'\s+', ' ', o)


def kind(o):
    if reg(o):
        return 'r'
    return 'm' if '[' in o else 'i'


class Flow:
    def __init__(self):
        self.v = {}

    def val(self, o):
        r = reg(o)
        return self.v.get(r, '?') if r else norm(o)

    def step(self, mn, ops):
        if mn == 'call':
            for r in ('eax', 'ecx', 'edx'):
                self.v[r] = 'call'
            return
        if not ops:
            return
        d = reg(ops[0])
        if not d or mn in ('cmp', 'test', 'push'):
            return
        if mn in ('mov', 'movsx', 'movzx', 'lea') and len(ops) == 2:
            self.v[d] = self.val(ops[1])
        elif mn == 'xor' and len(ops) == 2 and ops[0] == ops[1]:
            self.v[d] = '0'
        elif mn.startswith('set'):
            self.v[d] = mn
        else:
            self.v[d] = self.v.get(d, '?') + '|' + mn + (' ' + self.val(ops[1]) if len(ops) > 1 else '')


def split(t):
    m = re.match(r'(\w+)\s*(.*)$', t.strip())
    if not m:
        return None, []
    return m.group(1), [o.strip() for o in m.group(2).split(',')] if m.group(2) else []


def scan(f):
    """-> [(kind, image offset, image text, our offset, our text, our line)]"""
    lines = {o: l for o, l, _ in f['cod'][0]} if f.get('cod') else {}
    fi, fo, out = Flow(), Flow(), []
    for row in f['rows']:
        _, a, b = row
        ia = split(a[1]) if a else (None, [])
        ib = split(b[1]) if b else (None, [])
        if a and b and ia[0] == ib[0] and ia[0] in OPS and len(ia[1]) == 2 and len(ib[1]) == 2:
            ka, kb = [kind(o) for o in ia[1]], [kind(o) for o in ib[1]]
            hit = None
            if ka != kb and ka == kb[::-1]:
                hit = 'kind'
            elif ka == kb == ['r', 'r']:
                va, vb = [fi.val(o) for o in ia[1]], [fo.val(o) for o in ib[1]]
                if va[0] != va[1] and va == vb[::-1] and '?' not in ''.join(va):
                    hit = 'value'
            if hit:
                out.append((hit if ia[0] != 'test' else 'test', a[0], a[1], b[0], b[1], lines.get(b[0])))
        if a:
            fi.step(*ia)
        if b:
            fo.step(*ib)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('corpus')
    ap.add_argument('--unit', action='append', default=[])
    ap.add_argument('--addr', default='')
    a = ap.parse_args()
    want = {int(x, 16) for x in a.addr.split(',') if x}
    tot = {}
    for p in sorted(glob.glob(os.path.join(a.corpus, '*.pkl'))):
        unit = os.path.basename(p)[:-4].replace('__', '/')
        if a.unit and unit not in a.unit:
            continue
        d = pickle.load(open(p, 'rb'))
        for addr, f in sorted(d.items()):
            if not isinstance(addr, int) or f.get('exact') or (want and addr not in want) or not f.get('rows'):
                continue
            hits = scan(f)
            if not hits:
                continue
            for k, io, it, oo, ot, ln in hits:
                lo = f.get('lo', 0)
                print('%s %08X %-40s %-5s img %x %-34s | ours %4x %-34s L%s' % (
                    unit, addr, f['sym'][:40], k, lo + io, it, oo, ot, ln))
                tot[k] = tot.get(k, 0) + 1
    print('swaps: %s' % ', '.join('%s %d' % kv for kv in sorted(tot.items())) if tot else 'swaps: none',
          file=sys.stderr)


if __name__ == '__main__':
    main()
