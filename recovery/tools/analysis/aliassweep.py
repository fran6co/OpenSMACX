#!/usr/bin/env python3
"""aliassweep.py FEALL.json OUTDIR [--root R] [--path] [--only A,..] [--run] [--jobs J]
Alias-local removal screen (BACKEND 107.22, w7s r1). For every non-exact function in FEALL.json (feall.py output) it
writes one variant per local `T x = y;` (scalar T; with --path also `T x = a.b[c]->d;`, an access path over plain
identifiers) whose definition can be dropped by writing y at each later use of x. A site qualifies only when x is
defined once in the body and, after the definition, neither x nor any identifier of y is written (=, op=, ++/--),
address-taken or redeclared. Variants go to OUTDIR/<addr>/al<line>_<name>.cpp; the jobs (unit addr diff img path)
are printed tab-separated. --run measures them with fe.py (FE_SLIM=0 by default: removing a declaration moves the
front-end symbol counter; lanes FE_PFX_BASE.., --jobs J) and prints `delta base new path`, best first.

WARNING: the syntactic check sees only writes spelled in the function. A member, global or field can still be
written by a call between the copy and a use (the copy then froze the value). Before landing a hit, read every call
between the definition and each use and confirm none writes the value."""
import sys, os, re, json, argparse, subprocess
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
os.environ.setdefault('FE_SLIM', '0')
ap = argparse.ArgumentParser(); ap.add_argument('feall'); ap.add_argument('out'); ap.add_argument('--root', default=ROOT)
ap.add_argument('--path', action='store_true'); ap.add_argument('--only', default=''); ap.add_argument('--run', action='store_true')
ap.add_argument('--jobs', type=int, default=4)
a = ap.parse_args()
TYPE = (r'(?:const\s+)?(?:unsigned\s+|signed\s+)?(?:int|BOOL|uint32_t|int32_t|uint16_t|int16_t|uint8_t|int8_t|char|'
        r'short|long|DWORD|UINT|bool)')
RHS = r'([A-Za-z_]\w*(?:(?:\.|->)\w+|\[\s*\w+\s*\])*)' if a.path else r'([A-Za-z_]\w*)'
D = [d for d in json.load(open(a.feall)) if not d['exact'] and d['diff'] > 0]
if a.only: D = [d for d in D if d['addr'].lstrip('0').upper() in {x.upper().replace('0X', '').lstrip('0') for x in a.only.split(',')}]
def code(l): return l.split('//')[0]
def written(v, c):
    return (re.search(r'(?<![=!<>.>])\b%s\s*(=[^=]|\+=|-=|\*=|/=|%%=|\|=|&=|\^=|<<=|>>=|\+\+|--)' % v, c)
            or re.search(r'(\+\+|--|&)\s*%s\b' % v, c))
jobs = []
for d in D:
    m = re.match(r'\?(\w+)@', d['sym']) or re.match(r'[_@]?(\w+?)(@\d+)?$', d['sym']); name = m.group(1)
    L = open(os.path.join(a.root, d['unit']), encoding='latin-1').read().split('\n')
    mk = [i for i, l in enumerate(L) if re.search(r'ORIGINAL:\s*0x0*%s\b' % d['addr'].lstrip('0'), l, re.I)]
    if not mk: continue
    j = mk[0]
    while j < len(L) and not (re.match(r'^[A-Za-z_]', L[j]) and re.search(r'\b%s\s*\(' % name, L[j]) and not L[j].rstrip().endswith(';')): j += 1
    if j >= len(L): continue
    k = j
    while '{' not in L[k]: k += 1
    dep = 0; e = k
    while e < len(L):
        dep += L[e].count('{') - L[e].count('}')
        if dep == 0: break
        e += 1
    body = range(k + 1, e)
    for x in body:
        mm = re.match(r'^(\s*)' + TYPE + r'\s+(\w+)\s*=\s*' + RHS + r'\s*;', L[x])
        if not mm: continue
        v, rhs = mm.group(2), mm.group(3)
        if rhs in ('true', 'false', 'TRUE', 'FALSE', 'NULL', 'this') or (a.path and re.fullmatch(r'\w+', rhs)): continue
        ids = set(re.findall(r'(?<![.>])\b([A-Za-z_]\w*)', rhs))
        if len([y for y in body if re.search(r'\b' + TYPE + r'\s+%s\b' % v, code(L[y]))]) != 1: continue
        if any(written(w, code(L[y])) or (w != v and re.search(r'\b' + TYPE + r'\s+%s\b' % w, code(L[y])))
               for y in body if y > x for w in [v] + sorted(ids)): continue
        uses = [y for y in body if y > x and re.search(r'\b%s\b' % v, code(L[y]))]
        if not uses: continue
        NL = list(L); NL[x] = None
        for y in uses:
            c = L[y]; i = c.find('//'); h, t = (c, '') if i < 0 else (c[:i], c[i:])
            NL[y] = re.sub(r'(?<![.>])\b%s\b' % v, lambda _: rhs, h) + t
        od = os.path.join(a.out, d['addr']); os.makedirs(od, exist_ok=True); p = os.path.abspath(os.path.join(od, 'al%d_%s.cpp' % (x + 1, v)))
        open(p, 'w', encoding='latin-1').write('\n'.join(l for l in NL if l is not None))
        jobs.append((d['unit'], d['addr'], d['diff'], d['img'], p))
if not a.run:
    for jb in jobs: print('\t'.join(map(str, jb)))
    sys.exit(0)
base = int(os.environ.get('FE_PFX_BASE', '21'))
def one(ij):
    i, (u, ad, diff, img, p) = ij
    r = subprocess.run(['uv', 'run', 'python', os.path.join(os.path.dirname(HERE), 'fe.py'), u, '0x' + ad, '--src', p, '--quiet',
                        '--pfx', str(base + i % a.jobs)], cwd=a.root, capture_output=True, text=True)
    m = re.search(r'diff=(\d+)', r.stdout + r.stderr)
    return (int(m.group(1)) - diff if m else None, diff, m and int(m.group(1)), p)
with ThreadPoolExecutor(a.jobs) as ex: res = list(ex.map(one, enumerate(jobs)))
for dl, b, n, p in sorted(res, key=lambda r: (r[0] is None, r[0] if r[0] is not None else 0)): print(dl, b, n, p, sep='\t')
