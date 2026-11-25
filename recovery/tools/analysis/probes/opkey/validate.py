#!/usr/bin/env python3
"""validate.py <unit> [<unit> ...] [--k K] : real-code check of the commutative-order key (MATCHING_GUIDE 3.4,
"Commutative operand order: one key").  Compiles each unit as is and with K (default 40) dead defs
`{ int opk<n> = 0; }` after the opening brace of every marked function, and classifies every two-operand site of a
scalar global and a register: `G` = `mov r,[G]; OP r,reg` (the global first), `l` = `mov r,reg; OP r,[G]` or
`OP r,[G]` with the register's value already in r (the register value first), for OP in add/imul/and/or/xor.
The key predicts that pads (which push every local defined after them past the threshold) turn G sites into l
sites and never the reverse; sites whose register holds a parameter or a temporary stay.  Prints per unit
G->l, G->G, l->l, l->G counts over functions whose site count is unchanged, and the l->G functions.
Run from the repo root (lane FE_PFX_BASE)."""
import sys, os, re, argparse
R = os.getcwd(); sys.path.insert(0, R + '/recovery/tools')
import fe
ap = argparse.ArgumentParser(); ap.add_argument('units', nargs='+'); ap.add_argument('--k', type=int, default=40)
a = ap.parse_args()
PFX = os.environ.get('FE_PFX_BASE', '21')
OPS = ('add', 'imul', 'and', 'or', 'xor')


def forms(seq):
    out = []
    for i in range(len(seq) - 1):
        m = re.match(r'mov (e\w\w), dword ptr \[<r>\]$', seq[i])
        if m:
            n = re.match(r'(\w+) %s, (e\w\w)$' % m.group(1), seq[i + 1])
            if n and n.group(1) in OPS and n.group(2) != m.group(1): out.append('G')
            continue
        n = re.match(r'(\w+) (e\w\w), dword ptr \[<r>\]$', seq[i + 1])
        if n and n.group(1) in OPS: out.append('l')
    return ''.join(out)


def pad(text):
    out, pos = [], 0
    for m in re.finditer(r'// ORIGINAL: 0x([0-9A-F]{8}) ', text):
        b = re.compile(r'(?m)^[A-Za-z_][^\n;]*\)\s*(?:const\s*)?\{[ \t]*$').search(text, m.end())
        if not b or b.start() < pos: continue
        out.append(text[pos:b.end()] + '\n' + ''.join('{ int opk%d = 0; }\n' % j for j in range(a.k))); pos = b.end()
    out.append(text[pos:]); return ''.join(out)


def collect(unit, text):
    path = '%s/opk_val_%s.cpp' % (fe.SCR, PFX); open(path, 'w', encoding='latin-1').write(text)
    c, err = fe.compile_unit(unit, path, PFX)
    if c is None: raise SystemExit(err)
    res = {}
    for m in re.finditer(r'// ORIGINAL: 0x([0-9A-F]{8}) ', text):
        addr = int(m.group(1), 16); idn = fe.ident(text, addr)
        if not idn: continue
        try: s = c.function(idn[0])
        except Exception: continue
        sec = c.sections[s.section - 1]
        res[addr] = forms([x[1] for x in fe.dis(sec.data, 0, sec.relocations)])
    return res


tot = {'G->l': 0, 'G->G': 0, 'l->l': 0, 'l->G': 0}
for unit in a.units:
    fe.compile_cmd(unit)
    T = open(R + '/' + unit, encoding='latin-1').read()
    b0, b1 = collect(unit, T), collect(unit, pad(T))
    cnt = dict.fromkeys(tot, 0); bad = []
    for addr, f0 in b0.items():
        f1 = b1.get(addr)
        if f1 is None or len(f1) != len(f0): continue
        for x, y in zip(f0, f1): cnt['%s->%s' % (x, y)] += 1
        if any(x == 'l' and y == 'G' for x, y in zip(f0, f1)): bad.append('%08X' % addr)
    for k in tot: tot[k] += cnt[k]
    print(unit, cnt, 'l->G in', ' '.join(bad[:10]))
print('total', tot)
