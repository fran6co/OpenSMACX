#!/usr/bin/env python3
"""autoloop.py: unattended census -> dslevers -> screen -> checks loop (coordinator, 2026-12-07).

    uv run python recovery/tools/analysis/autoloop.py --census DIR --out DIR [--lanes 34-38] [--only A,..]
        [--skip A,..] [--top 3] [--wide merge,unpad,inline,hoist,dename]

For every census function with a deltasearch delta set (DIR/fn/<addr>/ds.json), run
vc6alloc/dslevers.py `levers --wide` and `screen` (fe rows, FE_SLIM=0), then put the best --top variants that
lower rows through the checks a coordinator applies by hand:
  relchk     0 hits (fe masks relocated fields)
  unit       a whole-unit fe pass moves no other marker
  jt         the jump-target count (layout proxy) does not rise
  equiv      if dslevers offers an equivalence guard (`screen` marks NONEQUIV), the variant must pass it;
             otherwise the variant is queued as NEEDS-REVIEW, never landed automatically
Writes OUT/queue.md (ranked by rows saved) and OUT/<addr>/<variant>.diff. Nothing edits src/ or banks claims:
landing stays with the coordinator (apply the diff, build, rebind-literals, check-claims, check-matches, commit).
State is kept per function (OUT/<addr>/done.json), so a rerun resumes.
"""
import argparse
import difflib
import json
import os
import re
import subprocess
import sys

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
A = R + '/recovery/tools/analysis'
FE = R + '/recovery/tools/fe.py'


def run(cmd, lane=None, timeout=3600):
    env = dict(os.environ, FE_SLIM='0')
    if lane is not None:
        env['FE_PFX_BASE'] = str(lane)
        env['VC6TRACE_LANE'] = str(lane)
    p = subprocess.run(cmd, capture_output=True, text=True, cwd=R, env=env, timeout=timeout)
    return p.returncode, p.stdout + p.stderr


def unit_markers(unit):
    src = open(R + '/' + unit, encoding='latin-1').read()
    return sorted({m.group(1) for m in re.finditer(r'// ORIGINAL: 0x([0-9A-Fa-f]{8})', src)})


def fe_rows(unit, addrs, src, lane):
    rc, out = run(['uv', 'run', 'python', FE, '--quiet'] + (['--src', src] if src else []) + [unit, ','.join(addrs)], lane)
    res = {}
    for m in re.finditer(r'FE (\w{8}) \S+ exact=(\w+) diff=(-?\d+)[^\n]*?jt=(\d+)', out):
        res[m.group(1).upper()] = (m.group(2) == 'True', int(m.group(3)), int(m.group(4)))
    return res


def relchk_hits(unit, addr, src, lane):
    rc, out = run(['uv', 'run', 'python', A + '/relchk.py', unit, addr, '--src', src], lane)
    m = re.search(r'hits=(\d+)', out)
    return int(m.group(1)) if m else None


def frame_slots(unit, addr, src, lane):
    """(frame size img, ours, slot offsets that differ) via framescan's frame/slots on one compile of src."""
    sys.path.insert(0, R + '/recovery/tools')
    sys.path.insert(0, A)
    import fe as FE_
    import framescan as FS
    text = open(src or (R + '/' + unit), encoding='latin-1').read()
    c, err = FE_.compile_unit(unit, src or (R + '/' + unit), str(lane))
    if c is None:
        return None
    idn = FE_.ident(text, int(addr, 16))
    if not idn:
        return None
    sym, lo, hi = idn
    try:
        s = c.function(sym)
    except Exception:
        return None
    I = FS.insns(FE_.imgbytes(lo, hi), lo)
    O = FS.insns(c.sections[s.section - 1].data, 0)
    fi, fo = FS.frame(I), FS.frame(O)
    si = FS.slots(I, fi[0], fi[2], fi[3])
    so = FS.slots(O, fo[0], fo[2], fo[3])
    bad = sum(1 for k in set(si) | set(so) if k not in si or k not in so or si[k][0] != so[k][0] or si[k][2] != so[k][2])
    return fi[0], fo[0], bad


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--fresh', action='store_true', help='re-run rungs.py + census.py on HEAD into OUT/census first')
    ap.add_argument('--no-greedy', action='store_true')
    ap.add_argument('--census', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--lanes', default='34-38')
    ap.add_argument('--only', default='')
    ap.add_argument('--skip', default='0056B5B0,004F81A0,005947C0,00506AF0')
    ap.add_argument('--top', type=int, default=3)
    ap.add_argument('--wide', default='merge,unpad,inline,hoist,dename')
    a = ap.parse_args()
    lo, hi = map(int, a.lanes.split('-'))
    os.makedirs(a.out, exist_ok=True)
    if a.fresh:
        lanes = ','.join(str(x) for x in range(lo, hi + 1))
        run(['uv', 'run', 'python', A + '/rungs.py', '--out', a.out + '/rungs', '--jobs', str(hi - lo + 1), '--pfx-base', str(lo)], lo, 7200)
        run(['uv', 'run', 'python', A + '/census.py', 'run', '--rungs', a.out + '/rungs/rungs.json', '--lanes', lanes,
             '--out', a.out + '/census'], lo, 14400)
        a.census = a.out + '/census'
    C = json.load(open(a.census + '/census.json'))          # {addr: census row}
    FA = {x['addr'].upper(): x for x in json.load(open(a.census + '/feall.json'))}   # unit, rows (diff), sym
    rows = [dict(addr=ad.upper(), unit=FA[ad.upper()]['unit'], rows=FA[ad.upper()]['diff'], sym=FA[ad.upper()]['sym'])
            for ad in C if ad.upper() in FA and FA[ad.upper()]['diff'] > 0]
    only = {x.upper().replace('0X', '').zfill(8) for x in a.only.split(',') if x}
    skip = {x.upper().replace('0X', '').zfill(8) for x in a.skip.split(',') if x}
    queue = []
    for r in sorted(rows, key=lambda r: r['rows']):
        addr = r['addr']
        if (only and addr not in only) or addr in skip:
            continue
        ds = '%s/fn/0x%s/ds.json' % (a.census, addr)
        if not os.path.exists(ds):
            continue
        unit = r['unit']
        key = unit.replace('/', '__')
        tr = '%s/units/%s/tr' % (a.census, key)
        co = '%s/units/%s/corpus' % (a.census, key)
        W = '%s/%s' % (a.out, addr)
        done = W + '/done.json'
        if os.path.exists(done):
            queue += json.load(open(done))
            continue
        os.makedirs(W, exist_ok=True)
        print('== %s %s (%s rows)' % (addr, unit, r.get('rows')), flush=True)
        rc, out = run(['uv', 'run', 'python', A + '/vc6alloc/dslevers.py', 'levers', unit, '0x' + addr, '--trace', tr,
                       '--corpus', co, '--ds', ds, '--out', W + '/lv', '--wide', a.wide], lo)
        open(W + '/levers.log', 'w').write(out)
        if rc or not os.path.exists(W + '/lv/levers.json'):
            json.dump([], open(done, 'w'))
            continue
        rc, out = run(['uv', 'run', 'python', A + '/vc6alloc/dslevers.py', 'screen', unit, '0x' + addr, '--out', W + '/lv',
                       '--lanes', a.lanes, '--trace-top', '0'], lo)
        open(W + '/screen.log', 'w').write(out)
        if not a.no_greedy:   # combine the best construct per delta while rows drop (combos land in screen.json)
            rc, out = run(['uv', 'run', 'python', A + '/vc6alloc/dslevers.py', 'greedy', unit, '0x' + addr, '--out', W + '/lv',
                           '--lanes', a.lanes], lo)
            open(W + '/greedy.log', 'w').write(out)
        try:
            S = json.load(open(W + '/lv/screen.json'))
            base = json.load(open(W + '/lv/levers.json'))['rows']
        except (OSError, ValueError, KeyError):
            json.dump([], open(done, 'w'))
            continue
        cands = sorted((s for s in S if s.get('rows') is not None and s['rows'] < base), key=lambda s: s['rows'])[:a.top]
        marks = unit_markers(unit)
        base_fe = fe_rows(unit, marks, None, lo)
        base_fs = frame_slots(unit, addr, None, lo)
        found = []
        for s in cands:
            v = os.path.abspath(os.path.join(R, s['variant']))
            noneq = 'NONEQUIV' in json.dumps(s)
            hits = relchk_hits(unit, addr, v, lo)
            vf = fe_rows(unit, marks, v, lo)
            moved = [m for m in marks if m.upper() != addr and base_fe.get(m.upper(), (None, None, 0))[:2] != vf.get(m.upper(), (None, None, 0))[:2]]
            jt0 = base_fe.get(addr, (0, 0, 0))[2]
            jt1 = vf.get(addr, (0, 0, 0))[2]
            vfs = frame_slots(unit, addr, v, lo)
            # frame rung: |img - ours| must not grow; slot rung: differing slot offsets must not grow
            slot_ok = bool(base_fs and vfs) and abs(vfs[0] - vfs[1]) <= abs(base_fs[0] - base_fs[1]) and vfs[2] <= base_fs[2]
            ok = hits == 0 and not moved and jt1 <= jt0 and not noneq and slot_ok
            d = ''.join(difflib.unified_diff(open(R + '/' + unit, encoding='latin-1').read().splitlines(True),
                                             open(v, encoding='latin-1').read().splitlines(True), 'a/' + unit, 'b/' + unit))
            dp = '%s/%s.diff' % (W, os.path.basename(v)[:-4])
            open(dp, 'w').write(d)
            found.append(dict(addr=addr, unit=unit, sym=r.get('sym', r.get('function', '')), base=base, rows=s['rows'],
                              construct=s.get('construct'), relchk=hits, moved=moved, jt=(jt0, jt1), noneq=noneq,
                              slots=(base_fs[2] if base_fs else None, vfs[2] if vfs else None),
                              status=('NONEQUIV' if noneq else 'PASS-CHECKS(NEEDS-REVIEW)' if ok else 'FAIL'), diff=dp))
        json.dump(found, open(done, 'w'), indent=1)
        queue += found
        write_queue(a.out, queue)
    write_queue(a.out, queue)


def write_queue(out, queue):
    q = sorted(queue, key=lambda x: (x['status'] != 'PASS-CHECKS(NEEDS-REVIEW)', -(x['base'] - x['rows'])))
    L = ['# autoloop queue', '', '| addr | function | rows | status | relchk | moved | jt | slots | construct | diff |', '|---|---|---|---|---|---|---|---|---|---|']
    for x in q:
        sl = x.get('slots') or (None, None)
        L.append('| %s | %s | %s -> %s | %s | %s | %s | %s->%s | %s->%s | %s | %s |' % (
            x['addr'], str(x['sym'])[:40], x['base'], x['rows'], x['status'], x['relchk'], ','.join(x['moved']) or '-',
            x['jt'][0], x['jt'][1], sl[0], sl[1], str(x['construct'])[:60], x['diff']))
    open(out + '/queue.md.tmp', 'w').write('\n'.join(L) + '\n')
    os.replace(out + '/queue.md.tmp', out + '/queue.md')


if __name__ == '__main__':
    main()
