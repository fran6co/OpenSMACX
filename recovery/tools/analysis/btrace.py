#!/usr/bin/env python3
"""btrace.py <unit> <0xADDR> [--src ALT.cpp] [--scratch S] [--lane N] [--base OTHER.cpp] [--json F]

Dumps our compile's /Ob2 inline tests for one function in C2 order (vc6trace `inl`/`inlno` hooks, the same
reader as budgetmap.py): index, callee, size (cost), budget left at the test, running total, depth, and the
decision (E expanded / c called). With --base it traces a second source too and prints only the tests whose
callee or decision differ, side by side, plus the depth-1 sites with their nested share
(left - size) / (1 + later depth-1 sites) (MATCHING_GUIDE 2.8 rule 8). Use it when budgetmap.py reports
"no inline candidate differs" (its site matcher cannot see callees without calls, such as veh_top) or to read
a site's window: a nested site expands when the share minus its earlier siblings' costs covers its size.

S is a vc6trace scratch directory (default .opensmacx/work/vc6trace/l<LANE>, LANE from --lane or VC6TRACE_LANE).
"""
import sys, os, json, argparse
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
import fe  # noqa: E402
import budgetmap as BM  # noqa: E402


def trace(unit, addr, src, scratch, tag):
    return BM.trace_tests(unit, addr, src, scratch, tag)


def shares(T):
    out = []
    for i, t in enumerate(T):
        if t['depth'] == 1 and t['exp'] and i + 1 < len(T) and T[i + 1]['depth'] == 2:
            later = sum(1 for u in T[i + 1:] if u['depth'] == 1)
            out.append((i, t['callee'], t['left'], t['size'], later, (t['left'] - t['size']) / (1 + later), T[i + 1]['left']))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('--src'); ap.add_argument('--base')
    ap.add_argument('--scratch'); ap.add_argument('--lane', default=os.environ.get('VC6TRACE_LANE')); ap.add_argument('--json')
    a = ap.parse_args()
    if not a.scratch:
        if not a.lane:
            sys.exit('--scratch or --lane (VC6TRACE_LANE) is required')
        a.scratch = os.path.join(fe.R, '.opensmacx/work/vc6trace/l%s' % a.lane)
    addr = int(a.addr, 16)
    src = a.src or os.path.join(fe.R, a.unit)
    T = trace(a.unit, addr, src, a.scratch, 'btrace_a')
    if a.json:
        json.dump(T, open(a.json, 'w'))
    if not a.base:
        for i, t in enumerate(T):
            print(i, t['callee'], t['size'], t['left'], t['total'], t['depth'], 'E' if t['exp'] else 'c')
        for s in shares(T):
            print('share #%d %s left %d size %d later %d -> %.1f (traced %d)' % s)
        return
    B = trace(a.unit, addr, a.base, a.scratch, 'btrace_b')
    import difflib
    ka = [(t['callee'], t['exp']) for t in B]; kb = [(t['callee'], t['exp']) for t in T]
    for op, i1, i2, j1, j2 in difflib.SequenceMatcher(None, ka, kb, autojunk=False).get_opcodes():
        if op == 'equal':
            continue
        for k in range(max(i2 - i1, j2 - j1)):
            x = B[i1 + k] if i1 + k < i2 else None; y = T[j1 + k] if j1 + k < j2 else None
            f = lambda n, t: '-' if t is None else '#%d %s size %d left %d depth %s %s' % (n, t['callee'], t['size'], t['left'], t['depth'], 'E' if t['exp'] else 'c')
            print('%-70s | %s' % (f(i1 + k, x), f(j1 + k, y)))


if __name__ == '__main__':
    main()
