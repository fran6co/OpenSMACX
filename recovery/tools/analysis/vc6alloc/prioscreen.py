#!/usr/bin/env python3
"""prioscreen.py: priority screen for a deck of source variants (sk r62, BACKEND "priority family").

For each variant of one unit it reports how the allocator weighs a pair of candidates, so a deck is judged by the
priority gap the image needs instead of fe rows:

  uv run python prioscreen.py UNIT ADDR BASE.cpp DECKDIR --pair NAME_A,NAME_B [--lines L1-L2] [--lanes 12-15]
                              [--fe] [--out DIR] [--only V1,V2]

  NAME_A / NAME_B   candidate names as the trace spells them (regex on the served record's name: `_faction`,
                    `sym24`, `tmp15b`); every piece of each is listed
  --lines L1-L2     source lines of the region: per-block pass-1 n_b there, and the pass-1 model priority (prio.py
                    rules: sum of weight x n_b x 2^depth over referencing blocks, minus n_b x 2^depth for each
                    live-through block of the span)
  --fe              also run fe (FE_SLIM=0) and print the row count
  --out DIR         keep the pickles (default DECKDIR/_screen)

Per variant, in order:
  1. pre-screen: when the variant differs from BASE only in integer literals (passmodel.source_edit), print the
     passmodel.edit_deltas priority deltas of the pair's pieces from the base trace, without compiling;
  2. tracecorpus of the unit with the variant (one compile, raw logs deleted), lanes from --lanes (one per job,
     scratch .opensmacx/work/vc6trace/l<lane>);
  3. the pair's served pieces (pass, priority, benefit, tie key, register) and the region's pass-1 n_b and model
     priorities, with the change against BASE.

Trace lines are function-relative; the offset comes from passmodel.line_offset. The model is pass 1 only; later
passes are read from the served records, which are the ground truth."""
import sys, os, re, json, glob, pickle, argparse, subprocess, collections
from concurrent.futures import ThreadPoolExecutor

H = os.path.dirname(os.path.abspath(__file__))
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(H))))
sys.path.insert(0, H)
sys.path.insert(0, os.path.join(R, 'recovery', 'tools'))
import passmodel


def lanes(spec):
    a, _, b = spec.partition('-')
    return list(range(int(a), int(b or a) + 1))


def trace(unit, src, out, lane):
    env = dict(os.environ, VC6TRACE_LANE=str(lane), FE_PFX_BASE=str(lane), FE_JOBS='1', FE_SLIM='0')
    scratch = os.path.join(R, '.opensmacx', 'work', 'vc6trace', 'l%d' % lane)
    os.makedirs(out, exist_ok=True)
    p = subprocess.run(['uv', 'run', 'python', os.path.join(H, 'tracecorpus.py'), scratch, unit,
                        '--src', '%s=%s' % (unit, os.path.abspath(src)), '--out', out],
                       cwd=R, env=env, capture_output=True, text=True)
    for f in glob.glob(os.path.join(scratch, 'trace', '*.log')):
        try: os.remove(f)
        except OSError: pass
    pk = glob.glob(os.path.join(out, '*.pkl'))
    if not pk:
        return None, (p.stdout + p.stderr)[-600:]
    return pk[0], None


def fe_rows(unit, addr, src, lane):
    env = dict(os.environ, FE_SLIM='0', FE_PFX_BASE=str(lane))
    p = subprocess.run(['uv', 'run', 'python', 'recovery/tools/fe.py', unit, addr, '--src', os.path.abspath(src)],
                       cwd=R, env=env, capture_output=True, text=True)
    m = re.findall(r'diff=(\d+)', p.stdout)
    return int(m[-1]) if m else None


def fn_of(D, sym):
    if sym in D: return D[sym]
    hits = [k for k in D if k.startswith(sym)]
    return D[hits[0]] if len(hits) == 1 else None


def region(F, src, L1, L2):
    """pass-1 blocks of the region (+-1 block), n_b per block, model priority per candidate"""
    off = passmodel.line_offset(F, src)
    B = [b for b in F['blocks'] if int(b['npass']) == 1]
    def sl(l): return None if l is None else l + off + 1
    reg = [b for b in B if any(L1 <= (sl(x[3]) or 0) <= L2 for v in b['refs'].values() for x in v if len(x) > 3)]
    if not reg: return off, [], {}
    lo, hi = min(b['num'] for b in reg), max(b['num'] for b in reg)
    blk = [b for b in B if lo - 1 <= b['num'] <= hi + 1]
    info = {b['num']: b for b in blk}
    refs = collections.defaultdict(dict)
    for b in blk:
        for k, v in b['refs'].items():
            w = [x[0] for x in v if x[0] >= 0]
            if w: refs[k][b['num']] = sum(w)
    prio = {}
    for c, per in refs.items():
        p = 0
        for n in range(min(per), max(per) + 1):
            b = info.get(n)
            if not b: continue
            A = b['nb'] * (1 << b['depth'])
            p += per[n] * A if n in per else (-A if b['nb'] > 0 else 0)
        prio[c] = (p, dict(per))
    return off, [(b['num'], b['nb'], b['depth']) for b in blk], prio


def pieces(F, rx):
    out = []
    for s in F['served']:
        if re.search(rx, s['name'] or s['label']):
            out.append((s['npass'], s['label'], s['prio'], s['benefit'], s['key'], s['reg'] or '-'))
    return out


def prescreen(base_src, var_src, base_tr, rxs):
    try:
        edit = passmodel.source_edit(base_src, var_src)
    except ValueError:
        return None
    if not edit:
        return None
    # source_edit lists literal-only changed lines; any other change makes it partial: compare line sets
    A = open(base_src).read().split('\n'); B = open(var_src).read().split('\n')
    if sum(1 for a, b in zip(A, B) if a != b) != len({e[0] for e in edit}):
        return None
    try:
        off, moves = passmodel.const_moves(base_tr, edit, base_src)
        d = passmodel.edit_deltas(base_tr, moves)
    except Exception as e:  # the pre-screen is advisory
        return 'pre-screen failed: %s' % e
    F = passmodel.PFn(base_tr)
    lines = []
    for i, dp in d['dprio'].items():
        lab = F.S[i]['label']
        if any(re.search(rx, F.S[i]['name'] or lab) for rx in rxs) and dp:
            lines.append('%s %+d' % (lab, dp))
    return 'literal edit %s: pair deltas %s' % (edit, ', '.join(lines) or 'none')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('base'); ap.add_argument('deck')
    ap.add_argument('--pair', required=True); ap.add_argument('--lines'); ap.add_argument('--lanes', default='12-15')
    ap.add_argument('--fe', action='store_true'); ap.add_argument('--out'); ap.add_argument('--only')
    a = ap.parse_args()
    import fe
    sym = fe.ident(open(a.base, encoding='latin-1').read(), int(a.addr, 16))[0]
    rxs = a.pair.split(',')
    L1, L2 = (map(int, a.lines.split('-'))) if a.lines else (None, None)
    out = a.out or os.path.join(a.deck, '_screen')
    vs = sorted(glob.glob(os.path.join(a.deck, '*.cpp')))
    if a.only: vs = [v for v in vs if os.path.basename(v)[:-4] in a.only.split(',')]
    jobs = [('BASE', a.base)] + [(os.path.basename(v)[:-4], v) for v in vs]
    L = lanes(a.lanes)

    def run(i_job):
        i, (name, src) = i_job
        lane = L[i % len(L)]
        pk, err = trace(a.unit, src, os.path.join(out, name), lane)
        rows = fe_rows(a.unit, a.addr, src, lane) if a.fe else None
        return name, src, pk, err, rows

    res = {}
    with ThreadPoolExecutor(len(L)) as ex:
        for name, src, pk, err, rows in ex.map(run, enumerate(jobs)):
            res[name] = (src, pk, err, rows)
    base_tr = None
    if res['BASE'][1]:
        base_tr = fn_of(pickle.load(open(res['BASE'][1], 'rb')), sym)
    base_model = {}
    for name, _ in jobs:
        src, pk, err, rows = res[name]
        print('== %s%s' % (name, '' if rows is None else '  fe %s' % rows))
        if name != 'BASE' and base_tr is not None:
            ps = prescreen(a.base, src, base_tr, rxs)
            if ps: print('   ' + ps)
        if not pk:
            print('   trace failed: %s' % (err or '').strip().replace('\n', ' | ')); continue
        F = fn_of(pickle.load(open(pk, 'rb')), sym)
        if F is None:
            print('   function %s not in the trace' % sym); continue
        for rx in rxs:
            for q, lab, pr, ben, key, reg in sorted(pieces(F, rx)):
                print('   p%-3s %-22s prio %5s ben %4s key %5s %s' % (q, lab, pr, ben, key, reg))
        if L1 is not None:
            off, blk, model = region(F, src, L1, L2)
            if name == 'BASE': base_model = {re.sub(r'#\w+$', '', k): v[0] for k, v in model.items()}
            print('   region blocks (num, n_b, depth): %s' % blk)
            for k, (p, per) in sorted(model.items(), key=lambda kv: -kv[1][0]):
                if any(re.search(rx, re.sub(r'#\w+$', '', k)) for rx in rxs):
                    b = base_model.get(re.sub(r'#\w+$', '', k))
                    print('   model %-22s %5d%s %s' % (k, p, '' if b is None or name == 'BASE' else ' (%+d)' % (p - b), per))


if __name__ == '__main__':
    main()
