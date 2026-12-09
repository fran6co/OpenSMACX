#!/usr/bin/env python3
"""adcensus.py FEALL.json OUT.json [--lanes 0-5,15-20] [--max N] [--pairs N]: addrdead census (dx r95, 2026-12-08). For every fe-inexact function, one
variant per parameter / function-body local: `if (0) memset(&v, 0, sizeof v);` after the body's `{` (parameters) or
after the declaration (locals). fe rows per variant (FE_SLIM=0). Screens only: a row drop can be another
symbol's slot moving, so read the variable's own rows and the rungs (rungs.py) before keeping one.
--pairs N: every pair of variables instead, for functions with at most N (tut_win needed x and y together).
FEALL.json is a feall.py --out file; OUT.json gets one row per variant, stdout lists those below base."""
import sys, os, re, json, subprocess, argparse, tempfile, shutil
from concurrent.futures import ThreadPoolExecutor
WT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', '..'))
TMP = os.environ.get('TMPDIR') or WT + '/build/tmp'

def lanes(s):
    out = []
    for p in s.split(','):
        lo, _, hi = p.partition('-')
        out += list(range(int(lo), int(hi or lo) + 1))
    return out
ap = argparse.ArgumentParser(); ap.add_argument('feall'); ap.add_argument('out'); ap.add_argument('--lanes', default='0-5,15-20'); ap.add_argument('--max', type=int, default=10**9); ap.add_argument('--pairs', type=int, default=0, help='pairs of variables when a function has at most N')
a = ap.parse_args(); LN = lanes(a.lanes)
DECL = re.compile(r'^(    )(?:const\s+)?(?:unsigned\s+|signed\s+)?(int|short|char|long|BOOL|DWORD|WORD|BYTE|uint\d+_t|int\d+_t|[A-Z]\w*\s*\*|\w+\s*\*)\s+([a-z_]\w*)\s*(=[^;]*)?;')
KEYW = {'return', 'delete', 'case', 'goto', 'else'}

def code(l):
    return re.sub(r'//.*', '', l)

def variants(unit, addr):
    L = open(WT + '/' + unit, encoding='latin-1').read().split('\n')
    i = next(k for k, l in enumerate(L) if l.startswith('// ORIGINAL: 0x%s' % addr))
    j = i
    while j < len(L) and not (L[j].rstrip().endswith('{') and not L[j].startswith(('/', '#'))
                              and (not L[j].startswith(' ') or L[j - 1].rstrip().endswith(','))):
        j += 1
    if j >= len(L): return L, []
    k = j
    while L[k - 1].strip() and not L[k - 1].startswith('//') and k - 1 > i: k -= 1
    head = ' '.join(code(x) for x in L[k:j + 1])
    e = next(m for m in range(j, len(L)) if L[m] == '}')
    out = []
    m = re.search(r'\((.*)\)', head)
    for p in (m.group(1).split(',') if m else []):
        w = re.findall(r'([A-Za-z_]\w*)\s*$', p.split('=')[0].strip())
        if w and w[0] not in ('void',) and '&' not in p and '(' not in p and '...' not in p:
            out.append((w[0], j))
    for n in range(j + 1, e):
        d = DECL.match(L[n])
        if d and d.group(2) not in KEYW and d.group(3) not in KEYW and 'static' not in L[n] and '&' not in L[n].split('=')[0]:
            out.append((d.group(3), n))
    seen = set(); vs = []
    for v, n in out:
        if v in seen: continue
        seen.add(v); vs.append((v, n))
    return L, vs

def job(arg):
    lane, items = arg
    res = []
    for unit, addr, base in items:
        try:
            L, vs = variants(unit, addr)
        except StopIteration:
            continue
        if not vs: continue
        d = tempfile.mkdtemp(dir=TMP)
        files = []
        if a.pairs and len(vs) <= a.pairs:
            vs = [((v1, v2), (n1, n2)) for i1, (v1, n1) in enumerate(vs) for (v2, n2) in vs[i1 + 1:]]
        else:
            vs = [((v,), (n,)) for v, n in vs] if not a.pairs else []
        for idx, (v, n) in enumerate(vs):
            o = list(L)
            for vv, nn in sorted(zip(v, n), key=lambda t: -t[1]):
                o.insert(nn + 1, '    if (0) memset(&%s, 0, sizeof %s);  // WORKAROUND(volatile): adcensus' % (vv, vv))
            f = '%s/v%03d.cpp' % (d, idx); open(f, 'w', encoding='latin-1').write('\n'.join(o)); files.append(f)
        env = dict(os.environ, FE_SLIM='0', FE_PFX_BASE=str(lane), TMPDIR=TMP)
        p = subprocess.run(['uv', 'run', 'python', WT + '/recovery/tools/fe.py', unit, '0x' + addr, '--batch'], input='\n'.join(files) + '\n',
                           capture_output=True, text=True, env=env, cwd=WT)
        outl = [l for l in p.stdout.splitlines() if l.startswith('B ')]
        if len(outl) != len(files):
            sys.stderr.write('%s %s: %d results for %d files\n%s\n' % (unit, addr, len(outl), len(files), p.stderr[-400:]))
            outl = [None] * len(files)
        for (v, n), o in zip(vs, outl):
            rows = o.split()[-2] if o else None
            res.append(dict(unit=unit, addr=addr, base=base, var='+'.join(v), line=n[0] + 2, rows=int(rows) if rows and rows.isdigit() else None))
        shutil.rmtree(d)
        sys.stderr.write('%s %s %d vars, best %s\n' % (unit, addr, len(vs), min([r['rows'] for r in res if r['addr'] == addr and r['rows'] is not None], default=None)))
    return res

fa = [x for x in json.load(open(a.feall)) if not x['exact']][:a.max]
items = [(x['unit'], x['addr'], x['diff']) for x in sorted(fa, key=lambda x: -x['diff'])]
chunks = [(LN[i], items[i::len(LN)]) for i in range(len(LN))]
with ThreadPoolExecutor(len(LN)) as ex:
    res = [r for rs in ex.map(job, chunks) for r in rs]
json.dump(res, open(a.out, 'w'), indent=0)
for r in sorted(res, key=lambda r: (r['rows'] - r['base']) if r['rows'] is not None else 99999):
    if r['rows'] is not None and r['rows'] < r['base']:
        print('%-36s %s %-28s L%-5d %d -> %d' % (r['unit'], r['addr'], r['var'], r['line'], r['base'], r['rows']))
