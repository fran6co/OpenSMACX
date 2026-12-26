#!/usr/bin/env python3
"""budgetmap.py: /Ob2 budget census of the inline decisions that break a function's call multiset.

  uv run python budgetmap.py <unit> <0xADDR> [--src ALT.cpp] [--pins] [--edge N] [--json F]
  uv run python budgetmap.py --from RUNGS.json [--rung 2|0] [--pins] [--json F]   (rungs.py --out DIR/rungs.json;
                                                     --rung 0 = every non-exact function; Caviar (VC5) is skipped)

Joins two views of one function (MATCHING_GUIDE 2.8, BACKEND.md 6):
  * inlinemap.analyse: per inline callee F, the image's and our E(xpanded)/c(alled) decision at every site
    (call streams; recognises an expansion by F's out-of-line copy's call signature);
  * vc6trace's `inl` hook (the real C2 /Ob2 test, our compile): callee, its cost (size word), the budget
    left at the test, the running total and the nesting depth, and whether the test refused it.
For every site where the decisions differ the tool names the trace test(s) of F that decide it and the
budget window the image needs there:
  image E / ours c:  need = size - left      (the site needs `need` more budget left, or F `need` cheaper)
  image c / ours E:  need = left - size + 1  (the site needs `need` less budget left, or F `need` dearer)
(a callee of size <= 40 is free: always expanded, never charged; such a site cannot be moved by budget.)

Knife edges: every other test whose slack is smaller than the need, in the direction the fix moves the
budget (a refused test with size - left <= need flips to expanded when the left grows by need; an expanded
test with left - size < need flips when it shrinks). Those are the decisions a size change of the caller
would also move.

Class (a screen, not a proof; confirm with fe / `recover measure`):
  (a) own-size window: no other test in the function sits inside the need window, so a natural change of
      the caller's own front-end size (or of a spend before the site that only this function uses) can move
      this site alone.
  (c) pinned: the window is blocked, and the callee or a named spender before the site (an expanded top-level test
      of size > 40 earlier in order) is a shared body whose cost exact functions pin: with --pins every
      fe-exact marker of the unit whose source names it is traced, and a pin is a test of that body whose
      slack is below the need (it flips if the body's cost moves by the need). Compiler-generated and
      special members (`??` names) are not searched. The fix is then a caller-local twin (as for (b)).
  (b) twin/probe: the window is blocked inside the function itself (another test of this function sits in
      it) and no shared body can absorb the change: a WORKAROUND(inline) twin or a budget probe that
      re-weights only this caller is the remaining spelling.
  n/a: the call multiset differs for another reason (no inline candidate differs: a cross-jumped call,
      an import called through a register, patched bytes).

Lanes: FE_PFX_BASE (fe compile, default 21) and VC6TRACE_LANE (traced compile, default 18); OPENSMACX_MAIN
must name the main checkout when run from a worktree. Scratch: --scratch (a vc6trace toolchain copy made by
vc6trace/build.sh; default $BUDGETMAP_SCRATCH)."""
import sys, os, re, json, argparse, types, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.dirname(HERE)); sys.path.insert(0, os.path.join(HERE, 'vc6trace'))
import fe  # noqa: E402
import inlinemap as IM  # noqa: E402
import vc6trace as T  # noqa: E402

FREE = 40


def key(n):
    return IM.key(n) if isinstance(n, str) else '?'


def trace_tests(unit, addr, src, scratch, tag):
    """our compile's /Ob2 tests in C2 order: dicts callee/key/size/left/total/depth/exp"""
    a = types.SimpleNamespace(file=None, unit=unit, func='0x%X' % addr, refs=False, sp3=False, flags='', src=src)
    work = scratch + '/trace'
    os.makedirs(work, exist_ok=True)
    T.run_trace(a, scratch, work, src, tag, [])
    tests = []
    for name, v in T.parse('%s/%s.log' % (work, tag)):
        if name == 'inl':
            size = (v[1] or 0) & 0xffff
            size = size - 0x10000 if size & 0x8000 else size
            tests.append(dict(callee=v[0] if isinstance(v[0], str) else '?', size=size, left=T.s32(v[2]),
                              total=v[3], depth=v[4] if len(v) > 4 else None, refused=False))
        elif name == 'inlno' and tests:
            tests[-1]['refused'] = True
    for t in tests:
        t['key'] = key(t['callee'])
        t['exp'] = not t['refused']
    return tests


def slack(t, direction):
    """how far the left can move in `direction` (+1 grows, -1 shrinks) before t flips; None = cannot flip"""
    if t['size'] <= FREE:
        return None
    if direction > 0:
        return None if t['exp'] else t['size'] - t['left'] - 1
    return t['left'] - t['size'] if t['exp'] else None


def analyse_fn(unit, addr, src, scratch, pfx, edge, pins, tag):
    text = open(src, encoding='latin-1').read()
    sym, lo, hi = fe.ident(text, addr)
    c, err = fe.compile_unit(unit, src, pfx)
    if c is None:
        return dict(unit=unit, addr='%08X' % addr, error=err)
    img, ours, rows, per, cands = IM.analyse(c, sym, lo, hi)
    ci = collections.Counter(n for _, n in img)
    co = collections.Counter(n for _, n in ours)
    calls = {n: [ci[n], co[n]] for n in set(ci) | set(co) if ci[n] != co[n]}
    res = dict(unit=unit, addr='%08X' % addr, sym=sym, calls=calls, sites=[], verdict='n/a')
    # equal multisets can still hide swapped sites (one E->c and one c->E of the same callee): per-site view
    diffs = []
    for n, sites in per.items():
        for q, (x, y) in enumerate(sites):
            dx, dy = x and x[2], y and y[2]
            if dx and dy and dx != dy:
                diffs.append((n, q, dx, dy, x[0], y[0]))
    if not diffs:
        res['why'] = 'no inline candidate differs: the multiset moves for another reason'
        return res
    tests = trace_tests(unit, addr, src, scratch, tag)
    res['tests'] = len(tests)
    by = collections.defaultdict(list)
    for i, t in enumerate(tests):
        by[t['key']].append(i)
    verdicts = []
    for n, q, dx, dy, ia, oa in diffs:
        k = key(n)
        want = 'c' if dy == 'c' else 'E'   # our decision at the site
        idx = [i for i in by.get(k, []) if (not tests[i]['exp']) == (want == 'c')]
        site = dict(callee=n, site=q + 1, image=dx, ours=dy, img_addr='%x' % ia, our_off='%x' % oa, tests=[])
        direction = +1 if dx == 'E' else -1
        for i in idx:
            t = tests[i]
            need = t['size'] - t['left'] if direction > 0 else t['left'] - t['size'] + 1
            if t['size'] <= FREE:
                need = None
            # knife edges: other tests the same budget move would flip (earlier ones first)
            ke = []
            for j, u in enumerate(tests):
                if j == i:
                    continue
                s = slack(u, direction)
                if s is not None and need is not None and s < need:
                    ke.append(dict(n=j, callee=u['callee'], size=u['size'], left=u['left'], depth=u['depth'],
                                   exp=u['exp'], slack=s, before=j < i))
            ke.sort(key=lambda e: (e['depth'] or 0, e['slack']))
            top = min(u['depth'] or 0 for u in tests)
            spenders = [dict(n=j, callee=u['callee'], size=u['size'], left=u['left'])
                        for j, u in enumerate(tests[:i]) if u['exp'] and u['size'] > FREE and u['depth'] == top]
            site['tests'].append(dict(n=i, size=t['size'], left=t['left'], depth=t['depth'], need=need,
                                      edges=ke[:edge], n_edges=len(ke), spenders=list({x['callee']: x for x in spenders}.values())[-6:]))
        if pins and site['tests']:
            site['pins'] = pin_bodies(unit, addr, src, scratch, pfx, site, tests, tag)
        site['class'] = classify(site)
        verdicts.append(site['class'])
        res['sites'].append(site)
    res['verdict'] = ''.join(sorted(set(verdicts)))
    return res


def classify(site):
    if not site['tests']:
        return '?'
    best = min(site['tests'], key=lambda t: (t['need'] is None, t['n_edges'], t['need'] or 0))
    if best['need'] is None:
        return 'b'   # a free callee: only a twin / probe changes it
    if best['n_edges'] == 0:
        return 'a'
    if site.get('pins') and any(p['pinned'] for p in site['pins'].values()):
        return 'c'
    return 'b'


def pin_bodies(unit, addr, src, scratch, pfx, site, tests, tag):
    direction = +1 if site['image'] == 'E' else -1
    """for the callee and the spenders before the deciding test: fe-exact same-unit markers that name the body,
    traced; pinned = some test of the body there has slack below the need (its cost cannot move by need)"""
    best = min(site['tests'], key=lambda t: (t['need'] is None, t['need'] or 0))
    need = best['need'] or 0
    bodies = [site['callee']] + [s['callee'] for s in best['spenders']]
    text = open(src, encoding='latin-1').read()
    marks = [(int(m.group(1), 16)) for m in re.finditer(r'// ORIGINAL: 0x([0-9A-F]{8}) [^\n]*\bBYTE_EXACT', text)]
    out = {}
    for b in dict.fromkeys(bodies):
        if not isinstance(b, str) or not b.startswith('?'):
            continue
        short = re.match(r'\?+([^@]+)@', b)
        short = short.group(1) if short else b
        word = re.compile(r'\b%s\b' % re.escape(short.lstrip('_0123')) if not b.startswith('??') else r'.')
        users = []
        for a in marks:
            if a == addr:
                continue
            m = re.search(r'// ORIGINAL: 0x%08X[^\n]*\n(.*?)(?=// ORIGINAL: |\Z)' % a, text, re.S)
            if m and not b.startswith('??') and word.search(m.group(1)):
                users.append(a)
        pinned, why = False, []
        for a in users[:12]:
            try:
                ts = trace_tests(unit, a, src, scratch, tag + '_p%X' % a)
            except SystemExit:
                continue
            first = next((j for j, u in enumerate(ts) if u['callee'] == b and u['exp'] and u['size'] > FREE), None)
            if first is None:
                continue
            # the body's cost moving by `need` moves every later left in that user: a later test whose slack
            # is below the need flips (direction: a dearer callee / cheaper spender = more left at the site)
            for j, u in enumerate(ts[first + 1:], first + 1):
                s = slack(u, direction)
                if s is not None and s < need:
                    pinned = True
                    why.append('%08X #%d %s left %d slack %d' % (a, j, key(u['callee']), u['left'], s))
                    break
        out[b] = dict(users=['%08X' % a for a in users], pinned=pinned, why=why[:6])
    return out


def show(r):
    print('\n%s %s %s' % (r['addr'], r['unit'], r.get('sym', '')))
    if r.get('error'):
        print('  compile failed: %s' % r['error'][:200]); return
    print('  calls image/ours: ' + ', '.join('%s %d/%d' % (k, v[0], v[1]) for k, v in sorted(r['calls'].items())))
    if not r['sites']:
        print('  class n/a: %s' % r.get('why', '')); return
    for s in r['sites']:
        print('  %s site %d: image %s ours %s (img %s / ours +%s)  class %s' % (s['callee'], s['site'], s['image'], s['ours'], s['img_addr'], s['our_off'], s['class']))
        for t in s['tests']:
            print('    test #%d depth %s: size %d, left %d -> need %s; %d knife edge(s) in the window' % (
                t['n'], t['depth'], t['size'], t['left'], t['need'], t['n_edges']))
            for e in t['edges']:
                print('      #%d %s%s size %d left %d depth %s slack %d' % (e['n'], 'before ' if e['before'] else 'after  ', e['callee'], e['size'], e['left'], e['depth'], e['slack']))
            if t['spenders']:
                print('      top-level spenders before: ' + ', '.join('%s(%d)' % (key(x['callee']), x['size']) for x in t['spenders']))
        for b, p in (s.get('pins') or {}).items():
            print('    pin %s: %s users %s %s' % (key(b), 'PINNED' if p['pinned'] else 'free', ' '.join(p['users'][:8]), '; '.join(p['why'])))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit', nargs='?'); ap.add_argument('addr', nargs='?')
    ap.add_argument('--src'); ap.add_argument('--from', dest='frm'); ap.add_argument('--rung', type=int, default=2)
    ap.add_argument('--pins', action='store_true'); ap.add_argument('--edge', type=int, default=8)
    ap.add_argument('--json'); ap.add_argument('--scratch', default=os.environ.get('BUDGETMAP_SCRATCH'))
    ap.add_argument('--pfx', default=fe.PFX)
    a = ap.parse_args()
    if not a.scratch:
        sys.exit('--scratch: a vc6trace toolchain copy (vc6trace/build.sh)')
    S = os.path.abspath(a.scratch)
    jobs = []
    if a.frm:
        for r in json.load(open(a.frm)):
            if r.get('exact') is False and (a.rung == 0 or r.get('rung') == a.rung) and not r['unit'].startswith('libs/jackal/caviar'):
                jobs.append((r['unit'], int(r['addr'], 16), None))
    else:
        jobs.append((a.unit, int(a.addr, 16), a.src))
    out = []
    for unit, addr, src in jobs:
        src = os.path.abspath(src) if src else fe.R + '/' + unit
        r = analyse_fn(unit, addr, src, S, a.pfx, a.edge, a.pins, 'bm_%X' % addr)
        show(r); out.append(r)
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
