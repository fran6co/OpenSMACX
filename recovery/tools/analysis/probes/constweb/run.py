#!/usr/bin/env python3
"""run.py SPEC.py [FILTER ..] [--show] [--oy]: constant-register probe family (MATCHING_GUIDE 2.7 "Constant webs").

SPEC.py defines HDR (declarations, optional) and V = {key: body} where body is the text of
`int f(int a, int b, int c)` (default signature SIG). Each variant is compiled as its own translation
unit with the game flags (one lane per FE_PFX_BASE..+FE_JOBS-1) and summarised:

  CONST  per callee-saved register: the `xor r,r` / `mov r,K` definitions and the zero uses through it
         (st stores, pu pushes, cm compares `cmp x,r`, ot other reads)
  IMM    immediate uses of K=0: `mov [m],0` stores, `push 0`, `cmp x,0`, `test r,r` tests
  SAVED  callee-saved registers the prologue pushes

--show prints the compact listing.  Screen for the decisions, not for byte equality."""
import sys, os, re, argparse
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)) + '/inline')
import ib
BASEHDR = '''#include "probe.h"
extern int gx[], gy[], *gp; extern int G1, G2, G3; struct S { int a, b, c, d, e; int t[8]; }; extern S *sp; extern S sv[];
int r1(int); int r2(int, int); int r3(int, int, int *); void f2(int, int); void f3(int, int, int); void fp(void *);
'''
SIG = 'int f(int a, int b, int c)'
REGS = ('esi', 'edi', 'ebx', 'ebp')


def body_lines(asm):
    for name, sym, lines in ib.functions(asm):
        if name.startswith('f') or sym.startswith('?f@'):
            return lines
    return ib.functions(asm)[-1][2]


def summary(lines, k=0):
    saved = []
    for l in lines[:8]:
        if l.startswith('push') and l.split()[1] in REGS and l.split()[1] not in saved:
            saved.append(l.split()[1])
        elif not l.startswith(('push', 'mov\tebp, esp', 'sub\tesp', 'mov\te')):
            break
    cur = {}
    regs = {r: dict(defs=0, st=0, pu=0, cm=0, ot=0) for r in REGS}
    imm = dict(st=0, pu=0, cm=0, test=0)
    for l in lines:
        if l.endswith(':'):
            continue
        mn, _, rest = l.partition('\t') if '\t' in l else l.partition(' ')
        mn = mn.strip(); ops = [o.strip() for o in rest.split(',')] if rest.strip() else []
        if mn == 'mov' and len(ops) == 2 and 'PTR' in ops[0] and ops[1] == str(k):
            imm['st'] += 1
        if mn == 'push' and ops and ops[0] == str(k):
            imm['pu'] += 1
        if mn == 'cmp' and len(ops) == 2 and ops[1] == str(k):
            imm['cm'] += 1
        if mn == 'test' and len(ops) == 2 and ops[0] == ops[1]:
            imm['test'] += 1
        for r in REGS:
            if r in cur:
                if mn == 'push' and ops == [r]:
                    regs[r]['pu'] += 1
                elif mn == 'mov' and len(ops) == 2 and 'PTR' in ops[0] and ops[1] == r:
                    regs[r]['st'] += 1
                elif mn == 'cmp' and r in ops:
                    regs[r]['cm'] += 1
                elif ops and ops[0] == r and mn not in ('cmp', 'test', 'push'):
                    del cur[r]
                elif any(re.search(r'\b%s\b' % r, o) for o in ops):
                    regs[r]['ot'] += 1
            if ops and ops[0] == r and ((mn == 'xor' and len(ops) == 2 and ops[1] == r and k == 0) or (mn == 'mov' and len(ops) == 2 and ops[1] == str(k))):
                cur[r] = 1; regs[r]['defs'] += 1
    const = {r: v for r, v in regs.items() if v['defs']}
    return saved, const, imm


def fmt(saved, const, imm):
    c = ' '.join('%s:x%d st%d pu%d cm%d ot%d' % (r, v['defs'], v['st'], v['pu'], v['cm'], v['ot']) for r, v in const.items()) or '-'
    return 'SAVED %-16s CONST %-40s IMM st%d pu%d cm%d test%d' % (','.join(saved), c, imm['st'], imm['pu'], imm['cm'], imm['test'])


def compile_variant(i, key, text, pfx, oy):
    asm, _ = ib.compile_asm(None, str(pfx), oy=oy, text=text)
    return key, body_lines(asm)


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('spec'); ap.add_argument('filter', nargs='*'); ap.add_argument('--show', action='store_true'); ap.add_argument('--oy', action='store_true'); ap.add_argument('--k', type=int, default=0)
    a = ap.parse_args()
    g = {}; exec(open(a.spec).read(), g)
    hdr = BASEHDR + g.get('HDR', ''); sig = g.get('SIG', SIG)
    V = [(k, v) for k, v in g['V'].items() if not a.filter or any(f in k for f in a.filter)]
    base = int(os.environ.get('FE_PFX_BASE', '21')); jobs = int(os.environ.get('FE_JOBS', '5'))
    def lane(j):
        out = []
        for i in range(j, len(V), jobs):
            key, body = V[i]
            text = hdr + '\n' + sig + ' {\n' + body + '\n}\n'
            os.environ['FE_SCRATCH'] = os.environ.get('FE_SCRATCH', ib.R + '/build/recovery/fe')
            try:
                out.append(compile_variant(i, key, text.replace('\r', ''), base + j, a.oy))
            except SystemExit as e:
                out.append((key, ['FAIL ' + str(e)[:300]]))
        return out
    res = {}
    with ThreadPoolExecutor(jobs) as ex:
        for o in ex.map(lane, range(jobs)):
            for key, lines in o:
                res[key] = lines
    for key, _ in V:
        lines = res[key]
        if lines and lines[0].startswith('FAIL'):
            print('%-28s %s' % (key, lines[0])); continue
        print('%-28s %s' % (key, fmt(*summary(lines, a.k))))
        if a.show:
            print('\n'.join('      ' + l for l in lines))


if __name__ == '__main__':
    main()
