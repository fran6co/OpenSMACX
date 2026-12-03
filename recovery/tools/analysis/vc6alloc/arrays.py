#!/usr/bin/env python3
"""arrays.py: screen for locals the original declared as one array (w1 r80, 2026-12-03).

battle_report 0x00421B50 was left with 26 slot rows that the slot model could only explain with a count pair
(`inner_second` -1 and a buffer +1). Its two copy-initialised RECTs sit adjacent in the image (-0x70, -0x60),
and declared as `RECT inner_rects[2]` they form one 32-byte slot: the function became byte-exact. This tool
looks for that shape in the slot model's inverse (slotmodel.py):

  ARRAY  two locals of one size (or a local and a compiler temporary) whose image homes are adjacent, with
         the higher one exactly one element above the lower. The pair is merged into one symbol (size 2s,
         count summed, interference sets joined) and the frame is replayed; the lead prints the rows off
         before and after. A merge that lowers the rows is a source hypothesis (`T name[2]`); one that does
         not is printed only with --all.
  PAIR   the best count change is a -k/+k pair on two symbols and beats every single change (the slot model's
         "one count down, another up"). That pair is often not a count fact at all (battle_report's was the
         array above).

    uv run python arrays.py S UNIT 0xADDR [--src ALT.cpp] [--fe FE_ALL]     # one function (FE_ALL from fe.py --all)
    uv run python arrays.py --census TSV --lanes 0:DIR0,1:DIR1,... [--out TXT]   # every open function

S / DIRn are vc6trace scratch directories (build.sh); --lanes pairs each FE_PFX_BASE / VC6TRACE_LANE lane with
its directory, one function per lane at a time. Leads, not facts: an array must also fit the source (same type,
used as a pair) and the instructions (indexing by constant keeps them the same).
"""
import sys, os, re, collections, itertools, argparse, subprocess, threading, shutil

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import slotmodel as SM  # noqa: E402

ROOT = SM.ROOT
MAIN = os.environ.get('OPENSMACX_MAIN', ROOT)   # the checkout whose sources the census measures
FE = os.path.join(ROOT, 'recovery/tools/fe.py')


def setup(S, unit, addr, src, fe_path):
    out, asm, log = SM.run_trace(S, unit, addr, src)
    P = SM.parse_log(log); syms = P['syms']; kw = SM.opts(P)
    txt = open(fe_path).read()
    fsym = re.search(r'^FE \S+ (\S+)', txt, re.M).group(1)
    procs = [m.group(1) for m in re.finditer(r'^(\S+)\s+PROC', open(asm, errors='replace').read(), re.M)]
    full = [p for p in procs if p.startswith(fsym)]
    if fsym not in procs and len(full) == 1:
        fsym = full[0]
    img, lines = SM.image_offsets(fe_path, asm, fsym, SM.listing_offsets(asm, fsym))
    homes = SM.param_homes(asm, fsym)

    def rp(ss, **k):
        return SM.resolve_params(SM.replay(ss, **k), syms, homes)
    d = rp(syms, **kw)
    target, _ = SM.bind(img, lines, SM.listing_offsets(asm, fsym), syms, d, SM.symlines(log, asm, fsym))
    return syms, kw, rp, d, target


def merged(syms, a, b):
    """syms with b folded into a: one symbol of twice the size, counts summed, interference joined"""
    out = []
    for s in syms:
        if s['idx'] == b:
            continue
        t = dict(s)
        if s['idx'] == a:
            t['size'] = s['size'] * 2
            t['count'] = s['count'] + next(x for x in syms if x['idx'] == b)['count']
            other = next(x for x in syms if x['idx'] == b)
            t['intf'] = (set(s['intf']) | set(other['intf'])) - {a, b}
        else:
            t['intf'] = {a if i == b else i for i in s['intf']}
        out.append(t)
    return out


def analyse(syms, kw, rp, d, target):
    S_ = {s['idx']: s for s in syms}
    nm = lambda i: S_[i]['name'] + ('#%d' % i if sum(1 for s in syms if s['name'] == S_[i]['name']) > 1 else '')
    base = SM.score(d, syms, target)
    imgoff = {k: v.most_common(1)[0][0] for k, v in target.items() if isinstance(v.most_common(1)[0][0], int)}
    leads = []
    locs = [s for s in syms if s['kind'] != 5 and s['idx'] in imgoff and imgoff[s['idx']] < 0]
    for s1, s2 in itertools.combinations(locs, 2):
        if s1['size'] != s2['size']:
            continue
        lo, hi = (s1, s2) if imgoff[s1['idx']] < imgoff[s2['idx']] else (s2, s1)
        if imgoff[hi['idx']] - imgoff[lo['idx']] != lo['size']:
            continue
        ss = merged(syms, lo['idx'], hi['idx'])
        dd = rp(ss, counts={lo['idx']: lo['count'] + hi['count']}, **kw)
        off = dd['offs'].get(lo['idx'])
        if isinstance(off, int):
            dd['offs'][hi['idx']] = off + lo['size']
        sc = SM.score(dd, syms, target)
        leads.append(dict(kind='ARRAY', rows=sc, base=base, text='%s[0] %s + %s[1] %s (size %d, image %d/%d)' % (
            nm(lo['idx']), lo['count'], nm(hi['idx']), hi['count'], lo['size'], imgoff[lo['idx']], imgoff[hi['idx']])))
    # opposite-sign count pairs against the best single change
    cand = [s for s in syms if s['kind'] != 5]
    mis = [s for s in cand if target.get(s['idx']) and d['offs'].get(s['idx']) not in target[s['idx']]]
    singles = []
    for s in cand:
        for r in (-2, -1, 1, 2):
            if s['count'] + r >= 1:
                singles.append((SM.score(rp(syms, counts={s['idx']: s['count'] + r}, **kw), syms, target), nm(s['idx']), r))
    singles.sort()
    best1 = singles[0][0] if singles else base
    pool = {s['idx'] for s in mis}
    for _, n_, _ in singles[:6]:
        pool |= {s['idx'] for s in cand if nm(s['idx']) == n_}
    pool = [s for s in cand if s['idx'] in pool][:20]
    pairs = []
    for s1, s2 in itertools.permutations(pool, 2):
        for r in (1, 2):
            if s1['count'] - r < 1:
                continue
            dd = rp(syms, counts={s1['idx']: s1['count'] - r, s2['idx']: s2['count'] + r}, **kw)
            pairs.append((SM.score(dd, syms, target), '%s-%d %s+%d' % (nm(s1['idx']), r, nm(s2['idx']), r)))
    pairs.sort()
    if pairs and pairs[0][0] < min(best1, base):
        leads.append(dict(kind='PAIR', rows=pairs[0][0], base=base, text='%s (best single %d)' % (pairs[0][1], best1)))
    return base, leads


def report(tag, base, leads, show_all=False, out=print):
    good = [l for l in leads if l['kind'] == 'PAIR' or l['rows'] < l['base']]
    rest = [l for l in leads if l not in good]
    if not good and not show_all:
        return 0
    out('%s  slot rows %d' % (tag, base))
    good = sorted(good, key=lambda l: l['rows'])
    for l in (good + rest) if show_all else good[:4]:
        out('    %-5s %4d -> %-4d %s' % (l['kind'], l['base'], l['rows'], l['text']))
    return len(good)


def run_fe(unit, addr, lane, out_path, src=None, scratch=None):
    env = dict(os.environ, FE_PFX_BASE=str(lane))
    if scratch:
        os.makedirs(scratch, exist_ok=True)
        env['FE_SCRATCH'] = scratch
    r = subprocess.run(['uv', 'run', 'python', FE, unit, addr, '--all', '--pfx', str(lane)]
                       + (['--src', src] if src else []), capture_output=True, text=True, cwd=ROOT, env=env)
    open(out_path, 'w').write(r.stdout)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('S', nargs='?'); ap.add_argument('unit', nargs='?'); ap.add_argument('addr', nargs='?')
    ap.add_argument('--src'); ap.add_argument('--fe')
    ap.add_argument('--census'); ap.add_argument('--lanes'); ap.add_argument('--out')
    ap.add_argument('--work', default=os.path.join(ROOT, '.opensmacx/work/arrays'))
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    if not a.census:
        fe_path = a.fe
        if not fe_path:
            os.makedirs(a.work, exist_ok=True)
            fe_path = os.path.join(a.work, '%s.fe' % a.addr)
            run_fe(a.unit, a.addr, int(os.environ.get('FE_PFX_BASE', '21')), fe_path)
        base, leads = analyse(*setup(a.S, a.unit, a.addr, a.src, fe_path))
        if not report('%s %s' % (a.unit, a.addr), base, leads, True):
            print('%s %s  slot rows %d  no lead' % (a.unit, a.addr, base))
        return
    lanes = [(int(x.split(':')[0]), x.split(':', 1)[1]) for x in a.lanes.split(',')]
    rows = []
    for l in open(a.census):
        f = l.rstrip('\n').split('\t')
        if f[0].startswith('0x'):
            rows.append(f)
    os.makedirs(a.work, exist_ok=True)
    results = {}
    lock = threading.Lock()
    todo = list(rows)

    def worker(lane, S):
        while True:
            with lock:
                if not todo:
                    return
                f = todo.pop(0)
            addr, sym, unit = f[0], f[1], f[2]
            fe_path = os.path.join(a.work, '%s.fe' % addr)
            try:
                # a copy outside both checkouts: a --src inside MAIN's src/ includes MAIN's headers next to
                # the compiling checkout's (vc6_compat.h twice)
                src = os.path.join(a.work, 'src%d' % lane, os.path.basename(unit))
                os.makedirs(os.path.dirname(src), exist_ok=True)
                shutil.copyfile(os.path.join(MAIN, unit), src)
                run_fe(unit, addr, lane, fe_path, src, os.path.join(a.work, 'fescr%d' % lane))
                res = analyse_lane(S, unit, addr, fe_path, lane, src)
            except BaseException as e:   # one function's failure must not lose the run
                res = ('error', str(e)[-200:])
            with lock:
                results[addr] = (unit, sym, res)
                print('arrays: %s %s %s' % (addr, unit, res[0] if res[0] == 'error' else 'rows %d' % res[0]),
                      file=sys.stderr)

    ts = [threading.Thread(target=worker, args=ln) for ln in lanes]
    for t in ts:
        t.start()
    for t in ts:
        t.join()
    lines = []
    by_unit = collections.defaultdict(list)
    for addr, (unit, sym, res) in results.items():
        by_unit[unit].append((addr, sym, res))
    for unit in sorted(by_unit):
        for addr, sym, res in sorted(by_unit[unit]):
            if res[0] == 'error':
                lines.append('%s %s %s  error: %s' % (unit, addr, sym[:40], res[1].splitlines()[-1] if res[1] else ''))
                continue
            report('%s %s %s' % (unit, addr, sym[:40]), res[0], res[1], a.all, lines.append)
    txt = '\n'.join(lines) + '\n'
    if a.out:
        open(a.out, 'w').write(txt)
    print(txt, end='')


def analyse_lane(S, unit, addr, fe_path, lane, src):
    """slotmodel.run_trace inherits VC6TRACE_LANE / FE_PFX_BASE from the environment: run it in a child"""
    code = ('import sys,json; sys.path.insert(0,%r); import arrays as A; b,l=A.analyse(*A.setup(%r,%r,%r,%r,%r)); '
            'print(json.dumps([b,l]))' % (HERE, S, unit, addr, src, fe_path))
    env = dict(os.environ, VC6TRACE_LANE=str(lane), FE_PFX_BASE=str(lane))
    r = subprocess.run([sys.executable, '-c', code], capture_output=True, text=True, env=env, cwd=HERE)
    import json
    try:
        b, l = json.loads(r.stdout.strip().splitlines()[-1])
    except Exception:
        raise RuntimeError((r.stdout + r.stderr)[-400:])
    return b, l


if __name__ == '__main__':
    main()
