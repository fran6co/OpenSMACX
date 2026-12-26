#!/usr/bin/env python3
"""regflip.py <unit> <0xADDR> --var V[,V2..] [--lines A-B] [--copies 1,2] [--src ALT.cpp] [--top N] [--show KEY]
Empirical register-priority margins (MATCHING_GUIDE 2.7 "Measuring a margin"): the compiler is the model.

For every statement line of the function (or A-B) and every variable V, a copy of the unit gets K extra
references of V after that line (`__rp_sink0 = (int)(V);`, one global per copy, a store to an extern int: one reference in that block,
MATCHING_GUIDE 2.7 "Tail-merged references count" table, `sink_a = d`), and fe diffs it against the image with
the sink stores taken out of our side (the load feeding a sink stays: about one row per site).  A site whose
rows drop below the base means one more reference of V in that block moves our allocation toward the image's:
look for the source form that gives V that reference there (a value reread instead of reused, a use moved into
the block, a split or merged statement).  A site where nothing moves says V's margin there is above K.

Output per variable: the base rows (with the sink declaration only), then the sites sorted by rows, with the
callee-saved register changes (`csdiff`: rows that differ in esi/edi/ebx/ebp use) against the base.
Screen only; the sink is not a source change."""
import sys, os, re, argparse, collections, tempfile
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
T = os.path.dirname(H)
sys.path.insert(0, T)
sys.path.insert(0, H)
import fe
from regprio import func_source, strip_code

CSR = re.compile(r'\b(esi|edi|ebx|ebp|si|di|bx|bl|bh)\b')


def evaluate(c, text, addr):
    """fe.evaluate with every instruction that references __rp_sink removed from our side"""
    sym, lo, hi = fe.ident(text, addr)
    O = fe.imgdis(lo, hi)
    s = c.function(sym)
    sec = c.sections[s.section - 1]
    C = fe.dis(sec.data, 0, sec.relocations, selfsec=s.section, syms=c.symbols)
    sink = set()
    for r in sec.relocations:
        sy = c.symbols.get(r[1])
        if sy is not None and '__rp_sink' in sy.name:
            sink.add(r[0])
    C = [x for x in C if not any(x[0] <= o < x[0] + x[2] for o in sink)]
    A = [x[1] for x in O]
    B = [x[1] for x in C]
    ops = fe.align(A, B)
    nd = cs = 0
    for t, i1, i2, j1, j2 in ops:
        if t != 'equal':
            nd += max(i2 - i1, j2 - j1)
            cs += sum(1 for x in A[i1:i2] + B[j1:j2] if CSR.search(x.replace('ebp +', '').replace('ebp -', '')))
    return nd, cs


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('addr')
    ap.add_argument('--var', required=True)
    ap.add_argument('--lines', default='')
    ap.add_argument('--copies', default='1')
    ap.add_argument('--src')
    ap.add_argument('--top', type=int, default=12)
    a = ap.parse_args()
    unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    addr = int(a.addr, 16)
    src = os.path.abspath(a.src) if a.src else fe.R + '/' + unit
    text = open(src, encoding='latin-1').read()
    first, flines = func_source(text, addr)
    lines = text.split('\n')
    lo_, hi_ = (int(x) for x in a.lines.split('-')) if a.lines else (first + 1, first + len(flines) - 2)
    # statement lines: end in ';' at code level, not a declaration-only line inside a for header
    sites = []
    for ln in range(lo_, hi_ + 1):
        c = strip_code(lines[ln - 1]).rstrip()
        if c.endswith(';') and not c.lstrip().startswith(('return', 'break', 'continue', 'goto', 'case ', 'default')):
            sites.append(ln)
    # each site is `{ extern int __rp_sink0; __rp_sink0 = (int)(V); }` appended to the line (line numbers kept);
    # K copies store to K different globals (repeated stores to one global are dead and count nothing)
    def variant(ins):
        L = list(lines)
        for ln, v, k in ins:
            ind = re.match(r'\s*', L[ln - 1]).group(0)
            L[ln - 1] = L[ln - 1] + ' ' + '{ %s }' % ' '.join('extern int __rp_sink%d; __rp_sink%d = (int)(%s);' % (j, j, v) for j in range(k))
        return '\n'.join(L)
    jobs = [('BASE', [])]
    for v in a.var.split(','):
        for k in (int(x) for x in a.copies.split(',')):
            for ln in sites:
                jobs.append(('%s+%d@%d' % (v, k, ln), [(ln, v, k)]))
    n = int(os.environ.get('FE_JOBS', '5'))
    base = int(os.environ.get('FE_PFX_BASE', '2'))
    tmpd = tempfile.mkdtemp(prefix='regflip_', dir=fe.SCR)
    def work(i):
        out = []
        for key, ins in jobs[i::n]:
            path = '%s/v%d%s' % (tmpd, i, os.path.splitext(unit)[1])
            t = variant(ins)
            open(path, 'w', encoding='latin-1').write(t)
            c, err = fe.compile_unit(unit, path, base + i)
            if c is None:
                out.append((key, None, None))
                continue
            try:
                nd, cs = evaluate(c, t, addr)
            except Exception as e:
                out.append((key, None, None))
                continue
            out.append((key, nd, cs))
        return out
    res = {}
    with ThreadPoolExecutor(n) as ex:
        for r in ex.map(work, range(n)):
            for key, nd, cs in r:
                res[key] = (nd, cs)
    b = res['BASE']
    print('BASE rows=%s csrows=%s (%d sites x %s, %d compile failures)' % (
        b[0], b[1], len(sites), a.var, sum(1 for v in res.values() if v[0] is None)))
    for v in a.var.split(','):
        rows = sorted((r[0], r[1], k) for k, r in res.items() if k.startswith(v + '+') and r[0] is not None)
        print('--- %s' % v)
        for nd, cs, k in rows[:a.top]:
            ln = int(k.split('@')[1])
            print('  %-22s rows %4d (%+d) cs %4d (%+d)  L%d: %s' % (k, nd, nd - b[0], cs, cs - b[1], ln, lines[ln - 1].strip()[:70]))
    for f in os.listdir(tmpd):
        os.remove(os.path.join(tmpd, f))
    os.rmdir(tmpd)


if __name__ == '__main__':
    main()
