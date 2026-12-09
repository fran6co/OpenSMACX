#!/usr/bin/env python3
"""permcensus.py FEALL.json OUT.json [--lanes ..] [--maxrun 4]: statement-order census (dx r95, 2026-12-08). In each function, runs
of 2..maxrun consecutive simple assignments `lhs = rhs;` (same indentation, no calls, no lhs root used by another
statement of the run) are permuted (every order but the current). fe rows per variant (FE_SLIM=0). Screen only."""
import sys, os, re, json, subprocess, argparse, itertools, tempfile
from concurrent.futures import ThreadPoolExecutor
WT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', '..'))
TMP = os.environ.get('TMPDIR') or WT + '/build/tmp'
ap = argparse.ArgumentParser(); ap.add_argument('feall'); ap.add_argument('out'); ap.add_argument('--lanes', default='0-5,15-20')
ap.add_argument('--maxrun', type=int, default=4)
a = ap.parse_args()
LN = [x for p in a.lanes.split(',') for x in range(int(p.partition('-')[0]), int(p.partition('-')[2] or p.partition('-')[0]) + 1)]
ASG = re.compile(r'^(\s+)([A-Za-z_][\w\[\]\.>\-]*?)\s*=\s*([^=;(][^;(]*);\s*$')


def root(lhs):
    return re.match(r'[A-Za-z_]\w*', lhs).group(0)


def variants(unit, addr):
    L = open(WT + '/' + unit, encoding='latin-1').read().split('\n')
    i = next(k for k, l in enumerate(L) if l.startswith('// ORIGINAL: 0x%s' % addr))
    j = i
    while j < len(L) and not (L[j].rstrip().endswith('{') and not L[j].startswith(('/', '#'))
                              and (not L[j].startswith(' ') or L[j - 1].rstrip().endswith(','))):
        j += 1
    e = next(m for m in range(j, len(L)) if L[m] == '}')
    out = []
    n = j + 1
    while n < e:
        m = ASG.match(L[n])
        if not m:
            n += 1; continue
        run = [n]; k = n + 1
        while k < e and ASG.match(L[k]) and ASG.match(L[k]).group(1) == m.group(1):
            run.append(k); k += 1
        n = k
        for s in range(len(run)):
            for t in range(s + 2, min(s + a.maxrun, len(run)) + 1):
                sub = run[s:t]
                ms = [ASG.match(L[x]) for x in sub]
                roots = [root(x.group(2)) for x in ms]
                if len(set(roots)) != len(roots): continue
                if any(re.search(r'\b%s\b' % r, ms[q].group(3)) for r in roots for q in range(len(ms))): continue
                for p in itertools.permutations(range(len(sub))):
                    if p == tuple(range(len(sub))): continue
                    o = list(L); o[sub[0]:sub[-1] + 1] = [L[sub[x]] for x in p]
                    out.append(('L%d:%s' % (sub[0] + 1, ','.join(roots[x] for x in p)), o))
    return out


def job(arg):
    lane, items = arg
    res = []
    for unit, addr, base in items:
        try:
            vs = variants(unit, addr)
        except StopIteration:
            continue
        if not vs: continue
        d = tempfile.mkdtemp(dir=TMP); files = []
        for idx, (v, o) in enumerate(vs):
            f = '%s/v%03d.cpp' % (d, idx); open(f, 'w', encoding='latin-1').write('\n'.join(o)); files.append(f)
        env = dict(os.environ, FE_SLIM='0', FE_PFX_BASE=str(lane), TMPDIR=TMP)
        p = subprocess.run(['uv', 'run', 'python', WT + '/recovery/tools/fe.py', unit, '0x' + addr, '--batch'],
                           input='\n'.join(files) + '\n', capture_output=True, text=True, env=env, cwd=WT)
        outl = [l for l in p.stdout.splitlines() if l.startswith('B ')]
        if len(outl) != len(files): outl = [None] * len(files)
        for (v, _), o in zip(vs, outl):
            rows = o.split()[-2] if o else None
            res.append(dict(unit=unit, addr=addr, base=base, var=v, rows=int(rows) if rows and rows.isdigit() else None))
        sys.stderr.write('%s %s %d variants, best %s\n' % (unit, addr, len(vs), min([r['rows'] for r in res if r['addr'] == addr and r['rows'] is not None], default=None)))
    return res


fa = [x for x in json.load(open(a.feall)) if not x['exact']]
items = [(x['unit'], x['addr'], x['diff']) for x in sorted(fa, key=lambda x: -x['diff'])]
chunks = [(LN[i], items[i::len(LN)]) for i in range(len(LN))]
with ThreadPoolExecutor(len(LN)) as ex:
    res = [r for rs in ex.map(job, chunks) for r in rs]
json.dump(res, open(a.out, 'w'), indent=0)
for r in sorted(res, key=lambda r: (r['rows'] - r['base']) if r['rows'] is not None else 99999):
    if r['rows'] is not None and r['rows'] < r['base']:
        print('%-36s %s %-40s %d -> %d' % (r['unit'], r['addr'], r['var'], r['base'], r['rows']))
