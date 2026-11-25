#!/usr/bin/env python3
"""kat.py <unit> <addr> <anchor> [--src ALT.cpp] [--kmin A] [--kmax B] [--tpl T] [--rows]
K dead defs inserted on a new line after the first line containing <anchor> after the function's ORIGINAL marker ('{' after the signature: give the
signature text and --brace), K = A..B; prints per K the fe rows and (with --rows) the image addresses of the
differing rows.  Template T (default `{ int kat%d = 0; }`) takes the def index.  Run from the repo root;
lanes FE_PFX_BASE..+FE_JOBS-1.  MATCHING_GUIDE 3.4 "Commutative operand order: one key"."""
import sys, os, re, queue, argparse
from concurrent.futures import ThreadPoolExecutor
R = os.getcwd(); sys.path.insert(0, R + '/recovery/tools')
import fe
ap = argparse.ArgumentParser(); ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('anchor')
ap.add_argument('--src'); ap.add_argument('--kmin', type=int, default=0); ap.add_argument('--kmax', type=int, default=40)
ap.add_argument('--tpl', default='{ int kat%d = 0; }'); ap.add_argument('--rows', action='store_true')
ap.add_argument('--brace', action='store_true')
a = ap.parse_args()
addr = int(a.addr, 16)
base = int(os.environ.get('FE_PFX_BASE', '21')); jobs = int(os.environ.get('FE_JOBS', '5'))
lanes = queue.Queue()
for p in range(base, base + jobs): lanes.put(p)
fe.compile_cmd(a.unit)
T = open(a.src or (R + '/' + a.unit), encoding='latin-1').read()
i = T.index(a.anchor, T.index('// ORIGINAL: 0x%08X' % addr))  # the anchor is searched after the marker
ob = (T.index('{\n', i) + 2) if a.brace else (T.index('\n', i) + 1)


def run(K):
    text = T[:ob] + ''.join((a.tpl % j) + '\n' for j in range(K)) + T[ob:]
    p = lanes.get()
    try:
        path = '%s/kat_%d.cpp' % (fe.SCR, p); open(path, 'w', encoding='latin-1').write(text)
        c, err = fe.compile_unit(a.unit, path, p)
        if c is None: return K, None, err[:200]
        r = fe.evaluate(c, text, addr)
        bad = sorted({'%x' % (o[0]) for k, o, c_ in r['rows'] if k != '  ' and o is not None})
        return K, r['diff'], ' '.join(bad[:12]) if a.rows else ''
    finally:
        lanes.put(p)


with ThreadPoolExecutor(jobs) as ex:
    for res in ex.map(run, range(a.kmin, a.kmax + 1)):
        print(*res)
