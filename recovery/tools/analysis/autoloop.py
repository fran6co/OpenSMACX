#!/usr/bin/env python3
"""autoloop.py: unattended census -> model generators -> screen -> checks loop (coordinator, 2026-12-07; lg r1).

    uv run python recovery/tools/analysis/autoloop.py --census DIR --out DIR [--lanes 34-38] [--only A,..]
        [--skip A,..] [--top 3] [--rung-probe 2] [--gens ds,wide,slot,rrinv,prinv,step2]
        [--wide merge,unpad,inline,hoist,dename] [--recipes recipes] [--pad-max-lines 300]

For every census function (DIR/census.json, DIR/feall.json), each GENERATOR (a pluggable list, --gens) turns one model
source into a lever directory in dslevers' format (levers.json + screen.json: variants with fe rows and the SSA
equivalence verdict):
  ds     the census deltasearch delta set (fn/<addr>/ds.json) -> dslevers `levers --wide` + screen + greedy
  wide   no model: every recipes.py construct function-wide (dslevers no-trace mode, `--wide recipes`)
  slot   slotpack facts (census `slot`: keyfix counts, per-offset count differences, walk facts; slot-rung class a)
         -> dslevers facts (count- / count+ on the named locals' lines)
  focus  the census row's own requirement (phase / value / lines / need: prio, drop, apart, block, a layout copy, a
         scheduler or edge-reload window) -> one dslevers fact on its lines (+-2 lines)
  rrinv  round-robin pick events (census ri.rr, gap G4) -> rrinv.py levers + screen (+ the guard)
  prinv  the first priority inversion (census ri.first: the piece and the pieces it must beat) -> prinv.py one-block
         levers -> dslevers facts on those blocks' lines (+cand / -cand / +ref / -ref / kind / depth)
  step2  passmodel step-2 solve (G1 rows: pass ends / re-splits) -> a deltasearch-format delta set -> dslevers
  standin  marked stand-ins, not faithful spellings (standin.py: D/L declaration counts, volatile locals, noinline /
         __forceinline twins, named temporaries; each tagged WORKAROUND(<kind>)); its fe-exact hits come pre-checked
         (whole unit, relchk) and are listed with equiv STANDIN
A generator that does not apply to a function (no delta set, no slot facts, no rr event ..) yields nothing.

Every generator's best --top variants that lower rows, and up to --rung-probe that do not, go through the checks a
coordinator applies by hand:
  relchk     no wrong reference the base lacks (0 hits, or only sites the base already has; fe masks relocated
             fields)
  unit       a whole-unit fe pass moves no other marker (an AGENTS.md count-sensitive canary that moves is listed as
             c:ADDR, not a failure)
  jt         the jump-target count (layout proxy) does not rise
  rung       the first differing rung (rungs.py: EH, calls, frame, layout, slots, regs, bytes) is not lower; frame
             |img - ours| does not grow; differing frame slots do not grow
  equiv      the SSA guard's verdict: NONEQUIV never passes; UNPROVED (cf / tailcopy) passes as NEEDS-REVIEW(UNPROVED)
A variant that does not lower rows is queued only when it raises the rung (structure first).
Image-target agreement (registers on the image's register, from a traced compile of the census trace's unit) is
measured for the checked candidates when the function has a census trace (--no-agree to skip).
Queue order (structural): checks pass, rung not lower, rung gained, agreement gained, rows saved, smaller diff.
Writes OUT/queue.md and OUT/<addr>/<gen>/..; state per function and generator (OUT/<addr>/done.<gen>.json), so a
rerun resumes (OUT/<addr>/done.json of the older single-generator loop is read as the `ds` generator).  Nothing edits
src/ or banks claims: landing stays with the coordinator (apply the diff, build, rebind-literals, check-claims,
check-matches, commit).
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
V = A + '/vc6alloc'
FE = R + '/recovery/tools/fe.py'
DSL = V + '/dslevers.py'


def run(cmd, lane=None, timeout=3600, env=None):
    e = dict(os.environ, FE_SLIM='0', **(env or {}))
    if lane is not None:
        e['FE_PFX_BASE'] = str(lane)
        e['VC6TRACE_LANE'] = str(lane)
    try:
        p = subprocess.run(cmd, capture_output=True, text=True, cwd=R, env=e, timeout=timeout)
    except subprocess.TimeoutExpired as x:
        return 124, (x.stdout or '') if isinstance(x.stdout, str) else 'timeout'
    return p.returncode, p.stdout + p.stderr


def canaries():
    """AGENTS.md's count-sensitive canaries (they flip with the unit's symbol counter and are re-tuned after a batch,
    so one moving is reported, not a failure)"""
    try:
        t = open(R + '/AGENTS.md', encoding='utf-8').read()
        t = t[t.index('Count-sensitive canaries'):]
        t = t[:t.index('Fast tools')]
    except (OSError, ValueError):
        return set()
    return {x.upper()[2:] for x in re.findall(r'0x00[0-9A-Fa-f]{6}', t)}


CANARY = canaries()


def unit_markers(unit):
    src = open(R + '/' + unit, encoding='latin-1').read()
    return sorted({m.group(1) for m in re.finditer(r'// ORIGINAL: 0x([0-9A-Fa-f]{8})', src)})


def fe_rows(unit, addrs, src, lane):
    rc, out = run(['uv', 'run', 'python', FE, '--quiet'] + (['--src', src] if src else []) + [unit, ','.join(addrs)], lane)
    res = {}
    for m in re.finditer(r'FE (\w{8}) \S+ exact=(\w+) diff=(-?\d+)[^\n]*?jt=(\d+)', out):
        res[m.group(1).upper()] = (m.group(2) == 'True', int(m.group(3)), int(m.group(4)))
    return res


def relchk_hits(unit, addr, src, lane, sites=False):
    """relchk's hit count (src None: the unit); sites=True: (count, {image address of each hit})"""
    rc, out = run(['uv', 'run', 'python', A + '/relchk.py', unit, addr] + (['--src', src] if src else []), lane)
    m = re.search(r'hits=(\d+)', out)
    n = int(m.group(1)) if m else None
    if not sites:
        return n
    return n, set(re.findall(r'^\s+[A-Z][\w-]*\s+([0-9a-f]{6,8}) ', out, re.M))


def structure(unit, addr, src, lane):
    """one compile of src: {frame: (img, ours), slots: differing slot offsets, rung: first differing rung (7 = bytes,
    8 = exact)} via framescan and rungs.one"""
    sys.path.insert(0, R + '/recovery/tools')
    sys.path.insert(0, A)
    import fe as FE_
    import framescan as FS
    path = src or (R + '/' + unit)
    text = open(path, encoding='latin-1').read()
    c, err = FE_.compile_unit(unit, path, str(lane))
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
    rung = None
    try:
        cwd = os.getcwd()
        import rungs as RG
        os.chdir(cwd)
        r = RG.one(c, text, unit, int(addr, 16))
        rung = 8 if r and r.get('exact') else (r or {}).get('rung')
    except Exception:
        rung = None
    return dict(frame=(fi[0], fo[0]), slots=bad, rung=rung)


# ------------------------------------------------------------------------------------------------ generators
# A generator: fn(ctx) -> [lever dirs] (each with levers.json + screen.json in dslevers' format: variant, rows, gid,
# construct, equiv). ctx: addr, unit, row (census.json), census, ds, tr, corpus, W (OUT/<addr>), lanes, lo, a (args).

def dsl_pipeline(ctx, d, levers_args, greedy=True):
    a, lo = ctx['a'], ctx['lo']
    rc, out = run(['uv', 'run', 'python', DSL, 'levers', ctx['unit'], '0x' + ctx['addr'], '--out', d, '--lane', str(lo)] + levers_args, lo,
                  env=dict(DSL_PAD_MAX_LINES=str(a.pad_max_lines)))
    os.makedirs(d, exist_ok=True)
    open(d + '/levers.log', 'w').write(out)
    if rc or not os.path.exists(d + '/levers.json'):
        return []
    rc, out = run(['uv', 'run', 'python', DSL, 'screen', ctx['unit'], '0x' + ctx['addr'], '--out', d, '--lanes', a.lanes, '--trace-top', '0'], lo)
    open(d + '/screen.log', 'w').write(out)
    if greedy and not a.no_greedy:   # combine the best construct per delta while rows drop (combos land in screen.json)
        rc, out = run(['uv', 'run', 'python', DSL, 'greedy', ctx['unit'], '0x' + ctx['addr'], '--out', d, '--lanes', a.lanes], lo)
        open(d + '/greedy.log', 'w').write(out)
    return [d] if os.path.exists(d + '/screen.json') else []


def has_trace(ctx):
    return os.path.isdir(ctx['tr']) and os.path.isdir(ctx['corpus'])


def gen_ds(ctx):
    if not os.path.exists(ctx['ds']) or not has_trace(ctx):
        return []
    try:
        if not json.load(open(ctx['ds'])).get('deltas'):
            return []
    except ValueError:
        return []
    return dsl_pipeline(ctx, ctx['W'] + '/lv', ['--trace', ctx['tr'], '--corpus', ctx['corpus'], '--ds', ctx['ds'], '--wide', ctx['a'].wide])


def gen_wide(ctx):
    return dsl_pipeline(ctx, ctx['W'] + '/wide', ['--wide', ctx['a'].recipes])


def slot_facts(row):
    """census `slot` (slotpack) -> dslevers facts"""
    sl = row.get('slot') or {}
    facts = []
    for k in sl.get('keyfix') or ():
        nm, cnt, lo_, hi_ = k[0], k[1], k[6], k[7]
        if lo_ is None or hi_ is None or lo_ <= cnt <= hi_:
            continue
        facts.append(dict(kind='count-' if hi_ < cnt else 'count+', names=[nm.lstrip('_').split('~')[0]], label='keyfix ' + nm,
                          text='slot key: %s count %d -> %s..%s' % (nm, cnt, lo_, hi_)))
    for c in sl.get('counts') or ():
        names = [n.lstrip('_').split('~')[0] for n in c.get('names', ())]
        if not names or c.get('img') is None or c.get('ours') is None or c['img'] == c['ours']:
            continue
        lines = list(c.get('lines') or ())
        if not lines:
            m = re.search(r'at L([\d,]+)', c.get('need', ''))
            lines = [int(x) for x in m.group(1).split(',')] if m else []
        facts.append(dict(kind='count+' if c['img'] > c['ours'] else 'count-', names=names, lines=lines, own=lines,
                          label='slot %s' % c.get('off'), text=c.get('need', '')[:200]))
    for m in re.finditer(r'(\w+) (?:later|earlier): count (\d+) -> (?:<= )?(\d+)', row.get('need', '') or ''):
        nm, c0, c1 = m.group(1), int(m.group(2)), int(m.group(3))
        if c0 != c1 and not nm.startswith('sym'):
            facts.append(dict(kind='count-' if c1 < c0 else 'count+', names=[nm.lstrip('_')], label='walk ' + nm, text=m.group(0)))
    return facts


def gen_slot(ctx):
    facts = slot_facts(ctx['row'])
    if not facts:
        return []
    d = ctx['W'] + '/slot'
    os.makedirs(d, exist_ok=True)
    json.dump(facts, open(d + '/facts.json', 'w'), indent=1)
    return dsl_pipeline(ctx, d, ['--facts', d + '/facts.json', '--radius', '0'])


def gen_rrinv(ctx):
    ri = ctx['row'].get('ri') or {}
    if not ri.get('rr') or not has_trace(ctx):
        return []
    a, lo = ctx['a'], ctx['lo']
    d = ctx['W'] + '/rr'
    os.makedirs(d, exist_ok=True)
    rc, out = run(['uv', 'run', 'python', V + '/rrinv.py', 'levers', ctx['unit'], '0x' + ctx['addr'], '--trace', ctx['tr'], '--corpus',
                   ctx['corpus'], '--out', d, '--cap', '80'], lo)
    open(d + '/levers.log', 'w').write(out)
    if rc or not os.path.exists(d + '/levers.json'):
        return []
    rc, out = run(['uv', 'run', 'python', V + '/rrinv.py', 'screen', ctx['unit'], '0x' + ctx['addr'], '--out', d, '--lanes', a.lanes], lo)
    open(d + '/screen.log', 'w').write(out)
    # the equivalence guard on the variants that lower rows (rrinv has none of its own)
    try:
        S = json.load(open(d + '/screen.json'))
        base = json.load(open(d + '/levers.json'))['rows']
    except (OSError, ValueError, KeyError):
        return []
    names = [os.path.basename(s['variant'])[:-4] for s in sorted((s for s in S if s.get('rows') is not None and s['rows'] != base),
                                                                 key=lambda s: s['rows'])]
    if names:
        rc, out = run(['uv', 'run', 'python', DSL, 'equiv', d] + names[:40] + ['--max-blocks', '0'], lo)
        ver = {m.group(1): m.group(2) for m in re.finditer(r'^(v\d+) (\w+)', out, re.M)}
        for s in S:
            nm = os.path.basename(s['variant'])[:-4]
            if nm in ver:
                s['equiv'] = [ver[nm], '']
        json.dump(S, open(d + '/screen.json', 'w'), indent=1, default=str)
    return [d]


PRINV_KIND = {'+cand': 'prio+', '-cand': 'count-', '+ref': 'count+', '-ref': 'count-', 'kind+': 'prio+', 'kind-': 'prio-',
              'depth': 'layout'}


def gen_prinv(ctx):
    ri = ctx['row'].get('ri') or {}
    first = ri.get('first') or {}
    inv = [x['name'] for x in first.get('inversions') or () if x.get('name')]
    if not first.get('piece') or not inv or not has_trace(ctx):
        return []
    pk = '%s/%s.pkl' % (ctx['tr'], ctx['unit'].replace('/', '__'))
    if not os.path.exists(pk):
        return []
    lo = ctx['lo']
    d = ctx['W'] + '/prinv'
    os.makedirs(d, exist_ok=True)
    sym = ctx.get('sym') or ''
    # prinv matches a substring of the traced name: `name@Class@@` / `name@@` is unique where `name` alone is not
    func = (re.sub(r'^\?', '', sym).split('@@')[0] + '@@') if '@@' in sym else sym
    facts = []
    for after in (False, True):
        rc, out = run(['uv', 'run', 'python', V + '/prinv.py', pk, func, first['piece']] + inv[:3] + (['--after'] if after else []) +
                      ['--line-offset', str(ctx['row'].get('lineoff') or 0), '--show', '20'], lo, 900)
        open(d + '/prinv%s.log' % ('_after' if after else ''), 'w').write(out)
        if not re.search(r'now: A loses', out):
            continue   # the fact holds already in this direction: every lever "wins", none is a lead
        wins = re.findall(r'^\s+WIN\s+gap\s+[-+]?\d+\s+(.+?)\s{2,}.*?lines (\[.*)$', out, re.M)
        # no single lever wins: the best singles (and they are the parts of prinv's two-lever combos) as weaker leads
        best = re.findall(r'^\s+gap\s+[-+]?\d+\s+(.+?)\s{2,}.*?lines (\[.*)$', out.split('best single levers:')[-1], re.M)[:4] \
            if 'best single levers:' in out else []
        for lv, lines in (wins or best):
            for part, ls in zip(lv.split(' + '), lines.split(';')):
                pm = re.match(r'(\S+) b(\d+)(?::(\S+))?', part.strip())
                if not pm:
                    continue
                k = pm.group(1).split(':')[0]
                who = pm.group(3) or (part.split(':')[1] if ':' in part else None)
                ln = [int(x) for x in re.findall(r'\d+', ls)]
                names = [who.split('#')[0].lstrip('_')] if who and who.startswith('_') else []
                facts.append(dict(kind=PRINV_KIND.get(k, 'prio+'), names=names, lines=ln, own=ln, label='prinv %s' % part.strip(),
                                  text='prinv %s (%s %s)' % (part.strip(), first['piece'], 'after' if after else 'before')))
        if facts:
            break
    seen, uniq = set(), []
    for f in facts:
        key = (f['kind'], tuple(f['names']), tuple(f['lines']))
        if key not in seen:
            seen.add(key)
            uniq.append(f)
    if not uniq:
        return []
    json.dump(uniq[:12], open(d + '/facts.json', 'w'), indent=1)
    return dsl_pipeline(ctx, d, ['--facts', d + '/facts.json'])


def gen_step2(ctx):
    row = ctx['row']
    ph = row.get('phase') or ''
    if not ('step 2' in ph or 'worklist' in ph or 'pass ends' in ph) or not has_trace(ctx):
        return []
    a, lo = ctx['a'], ctx['lo']
    d = ctx['W'] + '/step2'
    os.makedirs(d, exist_ok=True)
    tag = 'al_%s' % ctx['addr']
    rc, out = run(['uv', 'run', 'python', V + '/step2.py', 'trace', str(lo), ctx['unit'], '0x' + ctx['addr'], tag], lo, 3600)
    open(d + '/trace.log', 'w').write(out)
    m = re.search(r'^(\S+\.s2\.pkl):', out, re.M)
    if not m:
        return []
    rc, out = run(['uv', 'run', 'python', V + '/step2.py', 'solve', ctx['tr'], ctx['corpus'], '0x' + ctx['addr'], m.group(1), '--json',
                   d + '/ds.json', '--budget', str(a.step2_budget)], lo, a.step2_budget + 900)
    open(d + '/solve.log', 'w').write(out)
    try:
        if not json.load(open(d + '/ds.json')).get('deltas'):
            return []
    except (OSError, ValueError):
        return []
    return dsl_pipeline(ctx, d + '/lv', ['--trace', ctx['tr'], '--corpus', ctx['corpus'], '--ds', d + '/ds.json', '--wide', a.wide])


def focus_fact(row):
    """the census row's own requirement (phase, value, lines, need) as one dslevers fact: the decision it names
    (prio / drop / apart / block / split / pass, a layout copy, a scheduler or edge-reload window) on its lines"""
    ph, need, val = row.get('phase') or '', row.get('need') or '', row.get('value') or ''
    lines = []
    m = re.match(r'^(\d+)(?:-(\d+))?$', str(row.get('lines') or ''))
    if m:
        a_, b_ = int(m.group(1)), int(m.group(2) or m.group(1))
        lines = list(range(a_, b_ + 1)) if b_ - a_ <= 40 else [a_, b_]
    lines += [int(x) for x in re.findall(r'\bL(\d{2,5})\b', need) if int(x) not in lines]
    lines += [int(x) for x in re.findall(r'\(line (\d+)', need) if int(x) not in lines]
    if not lines:
        return None
    w = need.split()[0] if need.split() else ''
    if ph.startswith('layout'):
        kind = 'layout'
    elif ph.startswith('bytes') or 'edge-reload' in ph:
        kind = 'order'
    elif w == 'prio':
        mm = re.match(r'prio \S+ ([-+]?\d+)', need)
        kind = 'prio-' if mm and int(mm.group(1)) < 0 else 'prio+'
    elif w in ('drop', 'apart', 'block'):
        kind = w
    elif w in ('split', 'pass'):
        kind = 'apart'
    else:
        return None   # slots (the slot generator), known / declared rows
    nm = val.split('#')[0]
    names = [nm.lstrip('_')] if nm.startswith('_') else []
    return dict(kind=kind, names=names, lines=lines[:40], own=lines[:40], label='census %s' % (val or kind)[:30], text=need[:200])


def gen_focus(ctx):
    f = focus_fact(ctx['row'])
    if not f:
        return []
    d = ctx['W'] + '/focus'
    os.makedirs(d, exist_ok=True)
    json.dump([f], open(d + '/facts.json', 'w'), indent=1)
    return dsl_pipeline(ctx, d, ['--facts', d + '/facts.json', '--radius', '2'])


def gen_standin(ctx):
    """marked stand-ins (standin.py: D/L declaration counts, volatile locals, noinline / __forceinline twins, named
    temporaries): an fe exact hit already passed standin's own whole-unit and relchk checks; the best variants that
    lower rows go through the checks below like any lever"""
    a, lo = ctx['a'], ctx['lo']
    lo_, hi_ = map(int, a.lanes.split('-'))
    d = ctx['W'] + '/standin'
    os.makedirs(d, exist_ok=True)
    rc, out = run(['uv', 'run', 'python', A + '/standin.py', 'run', ctx['unit'], '0x' + ctx['addr'], '--out', d, '--axes', a.standin_axes,
                   '--jobs', str(hi_ - lo_ + 1)], lo, 7200)
    open(d + '/standin.log', 'w').write(out)
    try:
        res = json.load(open('%s/%s/result.json' % (d, ctx['addr'])))
    except (OSError, ValueError):
        return []
    S = [dict(variant=os.path.relpath(h['diff'][:-5] + '.cpp', R), rows=0, construct='%s %s' % (h['kind'], h['key']),
              equiv=['STANDIN', h['evidence']]) for h in res.get('hits', ())]
    S += [dict(variant=os.path.relpath(b['path'], R), rows=b['rows'], construct='%s %s' % (b['kind'], b['key']),
               equiv=['STANDIN', b['evidence']]) for b in res.get('best', ())]
    if not S or res.get('base') is None:
        return []
    json.dump(dict(rows=res['base'], source='standin.py'), open(d + '/levers.json', 'w'), indent=1)
    json.dump(S, open(d + '/screen.json', 'w'), indent=1)
    return [d]


# where each generator leaves its lever dir under OUT/<addr> (--recheck)
GEN_DIRS = [('ds', 'lv'), ('wide', 'wide'), ('slot', 'slot'), ('focus', 'focus'), ('rrinv', 'rr'), ('prinv', 'prinv'), ('step2', 'step2/lv'), ('standin', 'standin')]

GENERATORS = [('ds', gen_ds), ('wide', gen_wide), ('slot', gen_slot), ('focus', gen_focus), ('rrinv', gen_rrinv), ('prinv', gen_prinv),
              ('step2', gen_step2), ('standin', gen_standin)]


# ------------------------------------------------------------------------------------------------ checks + ranking
def agreement(ctx, d, names):
    """{variant name: (agree before, after, targets)} from traced compiles (dslevers agree)"""
    if not names or not has_trace(ctx):
        return {}
    rc, out = run(['uv', 'run', 'python', DSL, 'agree', d, '--trace', ctx['tr'], '--corpus', ctx['corpus'], '--lanes', ctx['a'].lanes]
                  + names, ctx['lo'])
    m = re.search(r'^AGREE (\{.*\})$', out, re.M)
    return json.loads(m.group(1)) if m else {}


def check(ctx, gen, d, base_fe, base_st, marks, base_rel):
    a, lo, addr, unit = ctx['a'], ctx['lo'], ctx['addr'], ctx['unit']
    try:
        S = json.load(open(d + '/screen.json'))
        base = json.load(open(d + '/levers.json'))['rows']
    except (OSError, ValueError, KeyError):
        return []
    ok_rows = [s for s in S if s.get('rows') is not None and (not s.get('equiv') or s['equiv'][0] != 'NONEQUIV')]
    lower = sorted((s for s in ok_rows if s['rows'] < base), key=lambda s: s['rows'])[:a.top]
    probe = sorted((s for s in ok_rows if s['rows'] > base), key=lambda s: s['rows'])[:a.rung_probe]
    cands = lower + probe
    ag = {} if a.no_agree else agreement(ctx, d, [os.path.basename(s['variant'])[:-4] for s in cands])
    found = []
    for s in cands:
        v = os.path.abspath(os.path.join(R, s['variant']))
        ev = (s.get('equiv') or ['NOCHECK'])[0]
        hits, hsites = relchk_hits(unit, addr, v, lo, True)
        vf = fe_rows(unit, marks, v, lo)
        moved = [m for m in marks if m.upper() != addr and base_fe.get(m.upper(), (None, None, 0))[:2] != vf.get(m.upper(), (None, None, 0))[:2]]
        canary = [m for m in moved if m.upper() in CANARY]
        moved = [m for m in moved if m.upper() not in CANARY]
        jt0 = base_fe.get(addr, (0, 0, 0))[2]
        jt1 = vf.get(addr, (0, 0, 0))[2]
        st = structure(unit, addr, v, lo)
        # frame rung: |img - ours| must not grow; slot rung: differing slot offsets must not grow; first rung not lower
        slot_ok = bool(base_st and st) and abs(st['frame'][0] - st['frame'][1]) <= abs(base_st['frame'][0] - base_st['frame'][1]) \
            and st['slots'] <= base_st['slots']
        r0, r1 = (base_st or {}).get('rung'), (st or {}).get('rung')
        rung_ok = r0 is not None and r1 is not None and r1 >= r0
        gained = (r1 - r0) if rung_ok else 0
        if s['rows'] >= base and not gained:
            continue   # a rung probe that does not raise the rung
        # relchk: no wrong reference the base does not already have (a base that has some, e.g. consider_designs'
        # PlayersData field-pair permutation, would otherwise fail every variant)
        rel_ok = hits is not None and base_rel[0] is not None and (hits == 0 or hsites <= base_rel[1])
        ok = rel_ok and not moved and jt1 <= jt0 and ev != 'NONEQUIV' and slot_ok and rung_ok
        nm = os.path.basename(v)[:-4]
        agr = ag.get(nm)
        status = 'NONEQUIV' if ev == 'NONEQUIV' else \
            ('PASS-CHECKS(NEEDS-REVIEW%s)' % (', %s' % ev if ev in ('UNPROVED', 'NOCHECK') else '')) if ok else 'FAIL'
        dpath = '%s/%s.%s.diff' % (ctx['W'], gen, nm)
        dtext = ''.join(difflib.unified_diff(open(R + '/' + unit, encoding='latin-1').read().splitlines(True),
                                             open(v, encoding='latin-1').read().splitlines(True), 'a/' + unit, 'b/' + unit))
        open(dpath, 'w').write(dtext)
        dlines = sum(1 for l in dtext.splitlines() if l[:1] in '+-' and l[:3] not in ('+++', '---'))
        found.append(dict(addr=addr, unit=unit, sym=ctx.get('sym', ''), gen=gen, base=base, rows=s['rows'], construct=s.get('construct'),
                          gid=s.get('gid'), equiv=ev, relchk=hits if not base_rel[0] else '%s/%s' % (hits, base_rel[0]),
                          moved=moved + ['c:' + m for m in canary], jt=(jt0, jt1),
                          slots=(base_st['slots'] if base_st else None, st['slots'] if st else None), rung=(r0, r1),
                          agree=agr, status=status, diff=dpath, dlines=dlines))
    return found


def rank_key(x):
    r0, r1 = x.get('rung') or (None, None)
    worse = r0 is None or r1 is None or r1 < r0
    gain = (r1 - r0) if not worse else 0
    ag = x.get('agree')
    dag = (ag[1] - ag[0]) if ag else 0
    return (not x['status'].startswith('PASS'), worse, -gain, -dag, x['rows'] - x['base'], x.get('dlines', 0), x['rows'])


def write_queue(out, queue):
    q = sorted(queue, key=rank_key)
    L = ['# autoloop queue (structural order: checks, rung not lower, rung gained, image-target agreement gained, rows saved)', '',
         '| addr | function | gen | rows | rung | agree | status | equiv | relchk | moved | jt | slots | construct | diff |',
         '|---|---|---|---|---|---|---|---|---|---|---|---|---|---|']
    for x in q:
        sl = x.get('slots') or (None, None)
        rg = x.get('rung') or (None, None)
        ag = x.get('agree')
        L.append('| %s | %s | %s | %s -> %s | %s->%s | %s | %s | %s | %s | %s | %s->%s | %s->%s | %s | %s |' % (
            x['addr'], str(x['sym'])[:40], x.get('gen', 'ds'), x['base'], x['rows'], rg[0], rg[1],
            ('%d->%d/%d' % tuple(ag)) if ag else '-', x['status'], x.get('equiv') or '-', x['relchk'], ','.join(x['moved']) or '-',
            x['jt'][0], x['jt'][1], sl[0], sl[1], str(x['construct'])[:60], x['diff']))
    open(out + '/queue.md.tmp', 'w').write('\n'.join(L) + '\n')
    os.replace(out + '/queue.md.tmp', out + '/queue.md')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--fresh', action='store_true', help='re-run rungs.py + census.py on HEAD into OUT/census first')
    ap.add_argument('--no-greedy', action='store_true')
    ap.add_argument('--census', required=False)
    ap.add_argument('--out', required=True)
    ap.add_argument('--lanes', default='34-38')
    ap.add_argument('--only', default='')
    ap.add_argument('--skip', default='0056B5B0,004F81A0,005947C0,00506AF0')
    ap.add_argument('--top', type=int, default=3)
    ap.add_argument('--rung-probe', type=int, default=2, help='variants that do not lower rows checked for a rung gain')
    ap.add_argument('--gens', default=','.join(g for g, _ in GENERATORS))
    ap.add_argument('--wide', default='merge,unpad,inline,hoist,dename', help='function-wide constructs of the ds / step2 generators')
    ap.add_argument('--recipes', default='recipes', help='constructs of the wide generator (dslevers --wide)')
    ap.add_argument('--pad-max-lines', type=int, default=300, help='padsweep only in functions up to this many lines')
    ap.add_argument('--step2-budget', type=int, default=300)
    ap.add_argument('--standin-axes', default='D,L,V,A,N,F,T', help='standin generator axes (standin.py --axes)')
    ap.add_argument('--no-agree', action='store_true', help='skip the traced image-target agreement of checked candidates')
    ap.add_argument('--recheck', action='store_true', help='rerun only the checks on the lever dirs already in OUT (after a '
                    'check or ranking change; the generators are not rerun)')
    a = ap.parse_args()
    lo, hi = map(int, a.lanes.split('-'))
    if lo <= 21 <= hi:
        sys.exit('autoloop: lane 21 is the recover pool (choose lanes without it)')
    os.makedirs(a.out, exist_ok=True)
    if a.fresh:
        lanes = ','.join(str(x) for x in range(lo, hi + 1))
        run(['uv', 'run', 'python', A + '/rungs.py', '--out', a.out + '/rungs', '--jobs', str(hi - lo + 1), '--pfx-base', str(lo)], lo, 7200)
        run(['uv', 'run', 'python', A + '/census.py', 'run', '--rungs', a.out + '/rungs/rungs.json', '--lanes', lanes,
             '--out', a.out + '/census'], lo, 14400)
        a.census = a.out + '/census'
    if not a.census:
        sys.exit('autoloop: --census or --fresh')
    gens = [(g, f) for g, f in GENERATORS if g in a.gens.split(',')]
    C = {k.upper().replace('0X', '').zfill(8): v for k, v in json.load(open(a.census + '/census.json')).items()}
    FA = {x['addr'].upper(): x for x in json.load(open(a.census + '/feall.json'))}   # unit, rows (diff), sym
    rows = [dict(addr=ad, unit=FA[ad]['unit'], rows=FA[ad]['diff'], sym=FA[ad]['sym']) for ad in C if ad in FA and FA[ad]['diff'] > 0]
    only = {x.upper().replace('0X', '').zfill(8) for x in a.only.split(',') if x}
    skip = {x.upper().replace('0X', '').zfill(8) for x in a.skip.split(',') if x}
    queue = []
    for r in sorted(rows, key=lambda r: r['rows']):
        addr = r['addr']
        if (only and addr not in only) or addr in skip:
            continue
        unit = r['unit']
        key = unit.replace('/', '__')
        W = '%s/%s' % (a.out, addr)
        os.makedirs(W, exist_ok=True)
        ctx = dict(a=a, lo=lo, addr=addr, unit=unit, sym=r.get('sym', ''), row=C.get(addr, {}), W=W,
                   ds='%s/fn/0x%s/ds.json' % (a.census, addr), tr='%s/units/%s/tr' % (a.census, key),
                   corpus='%s/units/%s/corpus' % (a.census, key))
        marks = base_fe = base_st = base_rel = None
        if a.recheck:
            found_all = []
            for gen, sub in GEN_DIRS:
                d = W + '/' + sub
                if gen not in a.gens.split(',') or not os.path.exists(d + '/screen.json'):
                    continue
                if marks is None:
                    marks = unit_markers(unit)
                    base_fe = fe_rows(unit, marks, None, lo)
                    base_st = structure(unit, addr, None, lo)
                    base_rel = relchk_hits(unit, addr, None, lo, True)
                print('== %s %s recheck %s' % (addr, unit, gen), flush=True)
                found = check(ctx, gen, d, base_fe, base_st, marks, base_rel)
                json.dump(found, open('%s/done.%s.json' % (W, gen), 'w'), indent=1)
                found_all += found
            queue += found_all
            write_queue(a.out, queue)
            continue
        for gen, fn in gens:
            done = '%s/done.%s.json' % (W, gen)
            if gen == 'ds' and not os.path.exists(done) and os.path.exists(W + '/done.json'):
                done = W + '/done.json'   # the single-generator loop's state
            if os.path.exists(done):
                queue += [dict(x, gen=x.get('gen', gen)) for x in json.load(open(done))]
                continue
            print('== %s %s (%s rows) %s' % (addr, unit, r.get('rows'), gen), flush=True)
            try:
                dirs = fn(ctx)
            except Exception as e:   # one generator's failure never stops the loop
                open(W + '/%s.error' % gen, 'w').write(repr(e))
                dirs = []
            found = []
            for d in dirs:
                if marks is None:
                    marks = unit_markers(unit)
                    base_fe = fe_rows(unit, marks, None, lo)
                    base_st = structure(unit, addr, None, lo)
                    base_rel = relchk_hits(unit, addr, None, lo, True)
                found += check(ctx, gen, d, base_fe, base_st, marks, base_rel)
            json.dump(found, open(done, 'w'), indent=1)
            queue += found
            write_queue(a.out, queue)
    write_queue(a.out, queue)


if __name__ == '__main__':
    main()
