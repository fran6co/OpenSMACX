#!/usr/bin/env python3
"""roles.py: variable-role census against the image's frame homes (r-w4, 2026-12-02).

    uv run python roles.py S [--census RUNGS.json | --only UNIT:0xADDR,...] [--jobs N] [--min-rows K]
                           [--out TXT] [--json OUT]

For every non-exact function (default: the census rungs.json, exact == false) of an RTM VC6 unit, compile the
unit with a /FAsc listing (vc6trace.py, one trace per unit) and align our code with the image (fe.py --all).
Every aligned row whose two instructions have the same mnemonic and one [ebp+K] operand each gives
(source line, our listing name, the image's home of that symbol): image home = image offset minus the
row's field displacement (our offset minus the symbol's listing offset), so a struct field access names the
struct's base.  From the rows:

  split  one of our variables (a listing name `_x$NNNNN`) whose rows map to two or more image homes, each
         with at least K rows: the image keeps those roles in different variables.  Printed with the line
         range of each home; `interleaved` when the ranges overlap (then it is more likely a register or
         row-alignment artifact than a role);
  merge  one image home that two or more of our variables map to (each with at least K rows) while ours
         keeps them in different homes: the image reuses one variable (or packs them together).  Packing
         alone also does this for variables with disjoint lives; the lead says "compare the walk order"
         (slotmodel.py inverse) before merging in source.

Names: `_x$` is a function-scope variable, `_x$NNNNN` a block-scope one, `@-K` an unnamed compiler
temporary at [ebp-K] in our listing (its roles are allocator decisions, not source variables).  `__$EHRec$`
rows are dropped.  EH funclets (fe failures) are listed as such.

Rows where the two sides use different registers or shapes are skipped, but a value the image keeps in a
register while ours loads it (or the reverse) can still align with a different symbol's load: treat a lead
with one or two rows as weak.  Units compiled by the SP3 or VC5 back ends are listed as skipped."""
import sys, os, re, json, argparse, subprocess, collections, concurrent.futures

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../../..'))
TRACE = os.path.join(HERE, '../vc6trace/vc6trace.py')
FE = os.path.join(ROOT, 'recovery/tools/fe.py')
sys.path.insert(0, HERE)
import slotmodel  # noqa: E402

OFF = r'ebp ([-+]) (0x[0-9a-f]+|[0-9]+)\]'


def listing(S, unit, addr, lane, tag):
    env = dict(os.environ, VC6TRACE_LANE=str(lane))
    out = subprocess.run(['uv', 'run', 'python', TRACE, S, unit, addr, '--tag', tag],
                         capture_output=True, text=True, cwd=os.path.dirname(TRACE), env=env).stdout
    m = re.search(r'listing: (\S+)', out)
    return m.group(1) if m and os.path.exists(m.group(1)) else None


def fe_all(unit, addr, lane):
    env = dict(os.environ, FE_PFX_BASE=str(lane))
    return subprocess.run(['uv', 'run', 'python', FE, unit, addr, '--all'], capture_output=True, text=True,
                          cwd=ROOT, env=env).stdout


def rows_of(fe_text, asm, sym):
    ins = slotmodel.listing_rows(asm, sym)
    loffs = slotmodel.listing_offsets(asm, sym)
    out = []
    for l in fe_text.split('\n'):
        if '|' not in l:
            continue
        a, b = l[2:].split('|', 1)
        ra = re.findall(OFF, a); rb = re.findall(OFF, b)
        mo = re.match(r'\s*([0-9a-f]+)\s', b)
        if len(ra) != 1 or len(rb) != 1 or not mo:
            continue
        oa = re.sub(r'ebp [-+] (?:0x[0-9a-f]+|[0-9]+)', 'S', a).split()[1:]
        ob = re.sub(r'ebp [-+] (?:0x[0-9a-f]+|[0-9]+)', 'S', b).split()[1:]
        if oa != ob:
            continue
        t, ln = ins.get(int(mo.group(1), 16), ('', None))
        nm = re.findall(r'(\$?\w+\$\d*)\[ebp|(-\d+)\+\[ebp\]', t)
        if len(nm) != 1:
            continue
        name = nm[0][0] or '@' + nm[0][1]
        if name.startswith('$'):        # __$EHRec$ and other compiler records: field rows, not roles
            continue
        ia = int(ra[0][1], 0) * (-1 if ra[0][0] == '-' else 1)
        ib = int(rb[0][1], 0) * (-1 if rb[0][0] == '-' else 1)
        home = loffs.get(name, int(nm[0][1]) if nm[0][1] else ib)
        out.append((ln, name, home, ia - (ib - home)))
    return out


def analyse(rows, k):
    by = collections.defaultdict(lambda: collections.defaultdict(list))   # name -> image home -> lines
    ours = {}
    for ln, name, home, img in rows:
        by[name][img].append(ln or 0)
        ours[name] = home
    splits, merges = [], []
    for name, homes in by.items():
        strong = {h: ls for h, ls in homes.items() if len(ls) >= k}
        if len(strong) >= 2:
            rng = sorted((min(ls), max(ls), h, len(ls)) for h, ls in strong.items())
            inter = any(rng[i + 1][0] <= rng[i][1] for i in range(len(rng) - 1))
            splits.append(dict(var=name, ours=ours[name], homes=[dict(img=h, rows=n, lines=[a, b]) for a, b, h, n in rng],
                               interleaved=inter))
    inv = collections.defaultdict(list)
    for name, homes in by.items():
        for h, ls in homes.items():
            if len(ls) >= k:
                inv[h].append((name, ours[name], len(ls), min(ls), max(ls)))
    for h, vs in inv.items():
        if len({v[1] for v in vs}) >= 2:
            merges.append(dict(img=h, vars=[dict(var=n, ours=o, rows=c, lines=[a, b]) for n, o, c, a, b in sorted(vs, key=lambda v: v[3])]))
    return splits, merges


def unit_job(S, unit, funcs, lane, k):
    tag = 'roles_' + re.sub(r'\W', '_', unit)
    asm = listing(S, unit, funcs[0]['addr'], lane, tag)
    if not asm:
        return unit, None
    res = []
    for f in funcs:
        fe = fe_all(unit, '0x' + f['addr'].lower().replace('0x', ''), lane)
        m = re.search(r'^FE \S+ (\S+) exact=(\S+) diff=(\d+)', fe, re.M)
        if not m:
            res.append(dict(f, error='fe failed')); continue
        sym = m.group(1)
        rows = rows_of(fe, asm, sym)
        s, mg = analyse(rows, k)
        res.append(dict(f, sym=sym, diff=int(m.group(3)), rows=len(rows), splits=s, merges=mg))
    return unit, res


def fmt(r):
    out = ['%s 0x%s (diff %s, %s frame rows)' % (r.get('sym', r.get('sym')), r['addr'], r.get('diff'), r.get('rows'))]
    for s in r.get('splits', []):
        out.append('  split %-24s ours %-6s %s%s' % (s['var'], s['ours'], '  '.join(
            'img %d x%d L%d-%d' % (h['img'], h['rows'], h['lines'][0], h['lines'][1]) for h in s['homes']),
            '  (interleaved)' if s['interleaved'] else ''))
    for m in r.get('merges', []):
        out.append('  merge img %-5d %s' % (m['img'], '  '.join(
            '%s(ours %s x%d L%d-%d)' % (v['var'], v['ours'], v['rows'], v['lines'][0], v['lines'][1]) for v in m['vars'])))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('S')
    ap.add_argument('--census', default=os.path.join(ROOT, '.opensmacx/salvage/2026-12-02/census/rungs/rungs.json'))
    ap.add_argument('--only'); ap.add_argument('--jobs', type=int, default=int(os.environ.get('FE_JOBS', 4)))
    ap.add_argument('--lane', type=int, default=int(os.environ.get('FE_PFX_BASE', 34)))
    ap.add_argument('--min-rows', type=int, default=2); ap.add_argument('--out'); ap.add_argument('--json')
    a = ap.parse_args()
    funcs = collections.defaultdict(list)
    if a.only:
        for x in a.only.split(','):
            u, ad = x.split(':'); funcs[u].append(dict(unit=u, addr=ad.lower().replace('0x', '').upper().zfill(8)))
    else:
        for r in json.load(open(a.census)):
            if not r.get('exact') and r.get('addr'):
                funcs[r['unit']].append(dict(unit=r['unit'], addr=r['addr'], sym=r.get('sym')))
    skipped = [u for u in funcs if re.search(r'/(jackal|caviar)/', u)]
    todo = [u for u in funcs if u not in skipped]
    results = {}
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        futs = {ex.submit(unit_job, a.S, u, funcs[u], a.lane + i % a.jobs, a.min_rows): u for i, u in enumerate(todo)}
        for f in concurrent.futures.as_completed(futs):
            u, res = f.result()
            results[u] = res
            if res is None:
                skipped.append(u)
    lines = []
    ns = nm = 0
    for u in sorted(results):
        for r in results[u] or []:
            if r.get('splits') or r.get('merges'):
                lines += fmt(r)
                ns += len(r.get('splits', [])); nm += len(r.get('merges', []))
    lines.append('split leads %d, merge leads %d; skipped units (SP3/VC5 or no listing): %s' % (ns, nm, ' '.join(sorted(set(skipped)))))
    text = '\n'.join(lines)
    print(text)
    if a.out:
        open(a.out, 'w').write(text + '\n')
    if a.json:
        json.dump(results, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
