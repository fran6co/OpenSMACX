#!/usr/bin/env python3
"""census.py: the model stack run over every non-exact function (w4c r93, 2026-12-03).

    uv run python census.py run [--rungs RUNGS.json] [--lanes 34,35,36,37,38] [--out DIR] [--only A,..]
                                [--redo STEP,..] [--no-avail] [--timeout S] [--interim N]
      summary.md is rewritten after every function (atomically); --only reruns a subset and keeps the other functions'
      kept results in the table; --redo discards a step's kept outputs first (after a tool change), else they are reused
    uv run python census.py report [--out DIR]          rebuild the tables from the kept per-function results

Input is a rungs.py report (rungs.json; run rungs.py first). For each function that is not fe-exact, the model
stack of recovery/tools/analysis is run in the order the rung asks for, one lane per job (FE_PFX_BASE and
VC6TRACE_LANE = the lane, traced toolchain <main>/.opensmacx/work/vc6trace/l<lane>, built by vc6trace/build.sh):

  per unit, once     vc6alloc/tracecorpus.py (passmodel traces), vc6alloc/corpus.py (fe rows + listing),
                     vc6sched/schedtrace.py (only units with a rung-7 function)
  rung 2 calls       the call multiset from rungs.json (no model: the callee and the counts)
  rung 4 layout      vc6trace/xjmodel.py --inverse (cross-jumping 9.3, placement 9.4), then the register stack
  rung 5 slots       vc6alloc/slotpack.py need (membership moves, key facts, walk facts), then the register stack
  rung 6 regs        vc6alloc/reginverse.py --json (first colouring decision), vc6alloc/deltasearch.py solve (the
                     smallest delta set over passmodel's replay, read back as source), vc6alloc/availtrace.py on the
                     first decision's piece (why the image's register was excluded; --gates from the kept log)
  rung 7 bytes       vc6sched/apply.py (scheduler windows: position / height / edge / load hypotheses), then the
                     register stack's refold and shape rows
  shape rows         when every served piece agrees (or no scheduler window differs): vc6alloc/reloadmodel.py trace,
                     vc6alloc/shapeinv.py --reload (each hunk read as order / operands / regs / slots / const / copy /
                     presence, our loads' creators and the R1 / R2 / R4 reload decision), then slotpack need or
                     vc6sched apply when the first hunk reads as slots or order (BACKEND 103)

Each function gets the FIRST structural requirement in source terms (phase, value or symbol, source lines, what
must change) and a class:
  a  a concrete source fact the models name (prio deltas with a block reading, a slot count / interference, a
     statement order, a cross-jump decision at a line, a call count)
  b  blocked on the predictor: the deltas that reproduce the image are pass / apart / unfix / serve / order (priority or
     split sizing, passmodel step 2 / BACKEND 92), or a byte-pressure cut that only a serving order avoids
  c  model gap: the phase, and what the model fails to explain (targets the replay cannot reach, no disagreeing
     piece while rows differ, a value the trace lacks, slot rows the binder does not see)
  d  tool failure: the step and its error
(a) items are ranked by an estimate of the rows they move: fe rows x the share of the disagreeing targets the
delta set fixes (register facts), or the function's rows (other phases).

Known items (KNOWN below) are listed with their owner and class and not re-run unless --rerun-known.
Output (default <main>/.opensmacx/work/census/models/, ignored): summary.md (the table, ranked (a) list, gaps,
failures), census.json, detail/<addr>.md per function, and the raw tool outputs under fn/<addr>/ and units/.
Screen only: nothing here changes source or banks claims."""
import sys, os, re, json, time, argparse, threading, queue, subprocess, collections, traceback
H = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(H, '../../..'))
MAIN = os.environ.get('OPENSMACX_MAIN', '/home/fran6co/code/OpenSMACX')
VA, VT, VS = H + '/vc6alloc', H + '/vc6trace', H + '/vc6sched'
PY = sys.executable
OUT0 = MAIN + '/.opensmacx/work/census/models'
PROV = None   # provenance() of the running census (w2h r113)

# coordinator-assigned items (round 93 brief): not re-investigated
KNOWN = {
    0x005C38B0: ('b', 'parked (W4 r87-r92)', 'MapTiles/MapArea: the image keeps MapArea in edx (a short piece at the '
                 '0x800000 loop, L3057-3059) and MapTiles in edi from the x-loop preheader; ours cuts MapArea at the '
                 'climate byte compare (L2863, byte-pressure count 3). Needs the predictor for restructurings.'),
    0x005275B0: ('b', 'parked (W4 r91-r92, BACKEND 95.1)', 'the search-loop bounds (sym164/sym167, L4462/L4470) must be '
                 'served before the eax walkers (pass 7) so the byte-pressure count stays 2 and they keep ecx; the '
                 'Bases offset tmp765 is a CSE temporary the image spills to [ebp-0x24] across set_center.'),
    0x00532E00: ('-', 'W2b', 'synch: in progress (BACKEND 90.x)'),
    0x0054FFD0: ('-', 'W3', 'communicate: in progress'),
    0x005CC940: ('-', 'W6b', 'sub_5cc940: in progress'),
    0x005678C0: ('-', 'W6b', 'air_power: in progress'),
    0x005B4790: ('-', 'W6b', 'social_ai: in progress'),
}
SPLIT_KINDS = {'pass', 'apart', 'unfix', 'serve', 'order'}
# --redo STEP: the kept outputs a step is skipped on (a rerun after that tool changed)
REDO = {'xjmodel': ('xj.txt',), 'slotpack': ('sp.json', 'sp.txt'), 'sched': ('sched.txt',), 'reginverse': ('ri.json', 'ri.txt'),
        'deltasearch': ('ds.json', 'ds.txt', 'dsb.json', 'dsb.txt', 'dss.json', 'dss.txt'), 'deltasearch_spilled': ('dsb.json', 'dsb.txt'),
        'deltasearch_slots': ('dss.json', 'dss.txt'),
        'availtrace': ('av.json', 'av.txt', 'gates.txt', 'dsg.json', 'dsg.txt'), 'deltasearch_gate': ('dsg.json', 'dsg.txt'),
        'shapeinv': ('si.json', 'si.txt', 'rm.txt'), 'rrinv': ('rr.json', 'rr.txt')}


def utag(unit):
    return unit.replace('/', '__')


def run(cmd, lane, out, cwd, timeout, env_extra=None):
    """run one tool; stdout+stderr to OUT; -> (rc, seconds, tail)"""
    env = dict(os.environ, FE_PFX_BASE=str(lane), VC6TRACE_LANE=str(lane), FE_JOBS='1', OPENSMACX_MAIN=MAIN)
    env.update(env_extra or {})
    t0 = time.time()
    with open(out, 'w') as o:
        try:
            p = subprocess.run(cmd, cwd=cwd, env=env, stdout=o, stderr=subprocess.STDOUT, timeout=timeout)
            rc = p.returncode
        except subprocess.TimeoutExpired:
            o.write('\ncensus: timeout after %d s\n' % timeout)
            rc = 124
    txt = open(out, errors='replace').read()
    return rc, round(time.time() - t0, 1), txt[-600:]


def scratch(lane):
    return '%s/.opensmacx/work/vc6trace/l%s' % (MAIN, lane)


# ------------------------------------------------------------------------------------------------ per unit
def unit_prep(u, lane, out, need_sched, timeout, log):
    d = '%s/units/%s' % (out, utag(u))
    os.makedirs(d, exist_ok=True)
    st = {}
    pk = '%s/tr/%s.pkl' % (d, utag(u))
    if not os.path.exists(pk):
        st['tracecorpus'] = run([PY, 'tracecorpus.py', scratch(lane), u, '--out', d + '/tr'], lane, d + '/tracecorpus.log', VA, timeout)
    cp = '%s/corpus/%s.pkl' % (d, utag(u))
    if not os.path.exists(cp):
        st['corpus'] = run([PY, 'corpus.py', u, '--out', d + '/corpus'], lane, d + '/corpus.log', VA, timeout)
    if need_sched and not os.path.exists('%s/sched/%s.json.gz' % (d, re.sub(r'\W', '_', u))):
        st['schedtrace'] = run([PY, 'schedtrace.py', scratch(lane), u, '--jobs', '1', '--out', d + '/sched'], lane, d + '/schedtrace.log', VS, timeout)
    log('unit %s lane %s %s' % (u, lane, ' '.join('%s=%s/%ss' % (k, v[0], v[1]) for k, v in st.items()) or 'cached'))
    return dict(tr=os.path.exists(pk) and d + '/tr', corpus=os.path.exists(cp) and d + '/corpus', sched=d + '/sched')


# ------------------------------------------------------------------------------------------------ parsers
def p_reginverse(txt, js):
    r = dict(ok=js is not None)
    if js:
        r.update(first=js.get('first'), disagree=js.get('disagree'), voted=js.get('pieces_voted'), rr=(js.get('rr') or {}).get('first'),
                 cross=len(js.get('cross') or []), refold=len(js.get('refold') or []), diff=js.get('diff'))
    m = re.search(r'^first register row: (.*)$', txt, re.M); r['reg_row'] = m and m.group(1)
    m = re.search(r'^first shape row \(ours\): (.*)$', txt, re.M); r['shape_row'] = m and m.group(1)
    m = re.search(r'^FIRST differing decision.*$', txt, re.M); r['first_line'] = m and m.group(0)
    # (B) cross-shape rows: a symbol in memory in ours that the image keeps in a register
    r['spilled'] = sorted(([m.group(1), m.group(2), int(m.group(3)), int(m.group(4))] for m in re.finditer(
        r'^\s+\(B\) (\S+)\s+ours memory, image (\w+)\s+at (\d+) rows, e\.g\. \w+ L(\d+)', txt, re.M)), key=lambda x: -x[2])
    blk = re.search(r'^FIRST differing decision.*?(?=^round robin:|\Z)', txt, re.M | re.S)
    r['block'] = blk.group(0).rstrip() if blk else ''
    m = re.search(r'^\s*-> (.*)$', r['block'], re.M); r['hint'] = m and m.group(1)
    return r


def p_deltas(txt, js):
    r = dict(ok=js is not None)
    m = re.search(r'targets (\d+); replay agrees on (\d+) unchanged; best set (\d+) deltas -> (\d+)/(\d+)', txt)
    if m:
        r.update(targets=int(m.group(1)), agree0=int(m.group(2)), ndeltas=int(m.group(3)), agree=int(m.group(4)))
    m = re.search(r'(\d+) targets left out', txt); r['left'] = int(m.group(1)) if m else 0
    m = re.search(r'disagree unchanged \(serving order\): (.*)$', txt, re.M); r['disagree'] = m and m.group(1).strip()
    ds, cur = [], None
    for ln in txt.splitlines():
        if ln.strip().startswith('DELTA '):
            cur = dict(text=re.sub(r'\s+', ' ', ln.strip()[6:]), more=[]); ds.append(cur)
        elif cur is not None and ln.startswith('     ') and ln.strip():
            cur['more'].append(ln.strip())
        elif ln.strip() and not ln.startswith(' '):
            cur = None
    for d, j in zip(ds, (js or {}).get('deltas', [])):
        d.update(kind=j.get('kind'), piece=j.get('piece'), value=j.get('value'))
    for d in ds:
        d.setdefault('kind', d['text'].split()[0])
        d.setdefault('piece', d['text'].split()[1] if len(d['text'].split()) > 1 else None)
    r['deltas'] = ds
    if 'no traced function' in txt or 'not in the corpus' in txt or 'no image targets' in txt or 'no piece' in txt:
        r['msg'] = txt.strip().splitlines()[-1]
    return r


def fmt_cause(c):
    if not c:
        return 'available'
    k = c.get('kind')
    if k == 'holder':
        s = 'held by %s (pass %s, %s) %s' % (c.get('piece'), c.get('npass'), c.get('reg'), c.get('via'))
        if c.get('line') is not None:
            s += ' at line %s op %x' % (c['line'], c.get('opcode') or 0)
        return s
    if k == 'fixed':
        s = 'fixed %s' % c.get('via')
        if c.get('opcode') is not None:
            s += ': opcode %x block %s line %s' % (c['opcode'], c.get('block'), c.get('line'))
        if c.get('reg'):
            s += ' (%s)' % c['reg']
        if c.get('count') is not None:
            s += ' count %s' % c['count']
        return s
    return '%s %s' % (k, ' '.join('%s=%s' % (a, b) for a, b in c.items() if a != 'kind'))


def p_avail(rows, label, reg, gates_txt):
    r = dict(ok=rows is not None)
    if not rows:
        return r
    hit = [x for x in rows if x.get('label') == label] or [x for x in rows if label and x.get('label', '').split('#')[0] == label.split('#')[0]]
    if hit:
        x = hit[0]
        r.update(label=x['label'], npass=x.get('npass'), reg=x.get('reg'),
                 avail=x.get('avail'), cause=fmt_cause((x.get('excluded') or {}).get(reg)) if reg else None,
                 excluded={k: fmt_cause(v) for k, v in (x.get('excluded') or {}).items()})
    if gates_txt and label:
        g = [ln for ln in gates_txt.splitlines() if ln.split()[2:3] == [label]]
        r['gates'] = g[:12]
        r['cut'] = [ln for ln in g if 'cut' in ln.split(':')[-1]][:6]
    return r


def p_xj(txt):
    r = dict(ok='Traceback' not in txt and 'census: timeout' not in txt, lines=[])
    for ln in txt.splitlines():
        if ln.startswith('image '):
            r['lines'].append(ln.strip())
    m = re.search(r'93b calls exact\s+(\d+)', txt); n = re.search(r'93b calls\s+(\d+)', txt)
    r['cal'] = '%s/%s 9.3b calls exact' % (m.group(1), n.group(1)) if m and n else None
    if not r['ok']:
        r['err'] = txt.strip().splitlines()[-1] if txt.strip() else 'no output'
    return r


def p_slot(js, txt):
    r = dict(ok=js is not None)
    if js:
        r.update(nsyms=js['nsyms'], bound=js['bound'], moves=js['moves'], order=js['order'], keyfix=js['keyfix'],
                 after_keys=js.get('after_keys'), walk_left=js.get('walk_left'), frame=js.get('frame'), counts=js.get('counts') or [])
    r['walk'] = [ln.strip() for ln in txt.splitlines() if re.match(r'^  \S+ (earlier|later): count', ln)]
    return r


def p_sched(txt):
    r = dict(ok='Traceback' not in txt, windows=[])
    cur = None
    for ln in txt.splitlines():
        m = re.match(r'^(\w+) (\S+) \(fe (\d+)\) window (\d+)(.*?): (.*)$', ln)
        if m:
            cur = dict(win=int(m.group(4)), textdiff='text differs' in m.group(5), cls=m.group(6), hyp=[]); r['windows'].append(cur)
        elif cur is not None and ln.strip().startswith('flips with'):
            cur['hyp'].append(ln.strip())
    if not r['ok']:
        r['err'] = txt.strip().splitlines()[-1]
    return r


# ------------------------------------------------------------------------------------------------ per function
def fn_job(rec, lane, out, U, a, log):
    addr = '0x' + rec['addr']
    d = '%s/fn/%s' % (out, addr)
    os.makedirs(d, exist_ok=True)
    u = rec['unit']; R = {'steps': {}}
    T = a.timeout

    def step(name, cmd, cwd, fname, done=None):
        f = '%s/%s' % (d, fname)
        if done and os.path.exists(done) and os.path.exists(f):
            R['steps'][name] = (0, 0, 'cached')
            return open(f, errors='replace').read()
        rc, sec, tail = run(cmd, lane, f, cwd, T)
        R['steps'][name] = (rc, sec, tail if rc else '')
        return open(f, errors='replace').read()

    def lj(p):
        try:
            return json.load(open(p))
        except Exception:
            return None
    rung = rec['rung']
    if rung == 4:
        txt = step('xjmodel', [PY, 'xjmodel.py', scratch(lane), u, addr, '--inverse'], VT, 'xj.txt', d + '/xj.txt')
        R['xj'] = p_xj(txt)
    if rung == 5:
        txt = step('slotpack', [PY, 'slotpack.py', 'need', u, addr, '--lane', str(lane), '--json', d + '/sp.json'], VA, 'sp.txt', d + '/sp.json')
        R['slot'] = p_slot(lj(d + '/sp.json'), txt)
    if rung == 7 and U.get('sched'):
        txt = step('sched', [PY, 'apply.py', U['sched'], out + '/feall.json', '--addr', rec['addr'], '-v', '--pfx', str(lane)], VS, 'sched.txt', d + '/sched.txt')
        R['sched'] = p_sched(txt)
    if rung >= 4:
        txt = step('reginverse', [PY, 'reginverse.py', u, addr, '--lane', str(lane), '--scratch', scratch(lane), '--json', d + '/ri.json'], VA, 'ri.txt', d + '/ri.json')
        R['ri'] = p_reginverse(txt, lj(d + '/ri.json'))
        if U.get('tr') and U.get('corpus'):
            txt = step('deltasearch', [PY, 'deltasearch.py', 'solve', U['tr'], U['corpus'], addr, '--json', d + '/ds.json', '--budget', '120'], VA, 'ds.txt', d + '/ds.json')
            R['ds'] = p_deltas(txt, lj(d + '/ds.json'))
            # the traced-line offset of this function (availtrace prints traced lines)
            try:
                o = subprocess.run([PY, os.path.abspath(__file__), '_lineoff', U['tr'], U['corpus'], addr], capture_output=True, text=True, timeout=300)
                R['lineoff'] = int(o.stdout.strip().splitlines()[-1])
            except Exception:
                R['lineoff'] = 0
            # a value spilled in ours and enregistered in the image: target its piece (served or not) by symbol and
            # source line, and let deltasearch size the route (serve / pass / apart)
            sp = [x for x in R['ri'].get('spilled', []) if x[2] >= 1 and re.match(r'_?[A-Za-z]\w*$', x[0])]
            if sp:
                nm, rg, n, ln = sp[0]
                nm = nm if nm.startswith('_') else '_' + nm
                tgt = '%s@L%d-%d=%s' % (nm, ln, ln, rg)
                txt = step('deltasearch_spilled', [PY, 'deltasearch.py', 'solve', U['tr'], U['corpus'], addr, '--json', d + '/dsb.json', '--budget', '120',
                                                   '--depth', '10', '--beam', '32', '--target', tgt], VA, 'dsb.txt', d + '/dsb.json')
                R['dsb'] = dict(p_deltas(txt, lj(d + '/dsb.json')), target=tgt, rows=n)
            # G8 (sm r1): a slot reading with no membership move / key fact / inversion whose count facts say a
            # value is in memory on one side over some lines is a register fact; replay it with those pieces as
            # targets (the image's memory side as =mem, ours' memory side as the image's register)
            spj = lj(d + '/sp.json') if rung == 5 else None
            if spj and not spj.get('moves') and not spj.get('keyfix') and not spj.get('order'):
                tg = []
                for f in spj.get('counts') or []:
                    if f.get('kind') != 'in memory' or len(f.get('names') or []) != 1 or not f.get('lines'):
                        continue
                    nm = '_' + f['names'][0].lstrip('_')
                    r_ = 'mem' if f.get('side') == 'img' else f.get('reg')
                    if r_:
                        tg.append('%s@L%d-%d=%s' % (nm, f['lines'][0], f['lines'][-1], r_))
                if tg:
                    cmd = [PY, 'deltasearch.py', 'solve', U['tr'], U['corpus'], addr, '--json', d + '/dss.json', '--budget', '120',
                           '--depth', '10', '--beam', '32']
                    for t_ in tg:
                        cmd += ['--target', t_]
                    txt = step('deltasearch_slots', cmd, VA, 'dss.txt', d + '/dss.json')
                    R['dss'] = dict(p_deltas(txt, lj(d + '/dss.json')), target=' '.join(tg))
        else:
            R['steps']['deltasearch'] = (1, 0, 'unit traces missing (tracecorpus/corpus failed)')
        first = (R['ri'].get('first') or {})
        piece = first.get('piece'); reg = first.get('img')
        if not piece and R.get('ds', {}).get('deltas'):
            piece = R['ds']['deltas'][0].get('piece')
        if piece and not a.no_avail:
            rx = '^' + re.escape(piece) + '$'
            txt = step('availtrace', [PY, 'availtrace.py', scratch(lane), u, addr, '--piece', rx, '--json', d + '/av.json',
                                      '--line-offset', str(R.get('lineoff', 0))], VA, 'av.txt', d + '/av.json')
            logp = '%s/trace/av_%s_%s.log' % (scratch(lane), os.path.basename(u).split('.')[0], addr)
            g = open(d + '/gates.txt', errors='replace').read() if os.path.exists(d + '/gates.txt') else ''
            if os.path.exists(logp) and U.get('tr') and U.get('corpus') and 'pressure' in open(d + '/av.txt', errors='replace').read():
                # the byte-pressure cut is on the first decision's piece: deltasearch with the gate modelled (cutgate)
                tg = (R.get('dsb') or {}).get('target')
                txt = step('deltasearch_gate', [PY, 'deltasearch.py', 'solve', U['tr'], U['corpus'], addr, '--json', d + '/dsg.json', '--budget', '120',
                                                '--depth', '10', '--beam', '32', '--avail', logp] + (['--target', tg] if tg else []), VA, 'dsg.txt', d + '/dsg.json')
                R['dsg'] = dict(p_deltas(txt, lj(d + '/dsg.json')), target=tg, rows=(R.get('dsb') or {}).get('rows'))
            if os.path.exists(logp):
                rc, sec, tail = run([PY, 'availtrace.py', '--log', logp, u, addr, '--gates', '--line-offset', str(R.get('lineoff', 0))],
                                    lane, d + '/gates.txt', VA, T)
                g = open(d + '/gates.txt', errors='replace').read()
                try:
                    os.remove(logp)   # traced logs are large; the parsed result is kept
                except OSError:
                    pass
            R['av'] = p_avail(lj(d + '/av.json'), piece, reg, g)
    R.update(classify(rec, R))
    if R.get('settled') or rec['rung'] == 7 and not (R.get('sched') or {}).get('windows'):
        shape_steps(rec, R, lane, d, u, addr, U, out, step, lj, log)
        R.update(classify(rec, R))
    if str(R.get('phase', '')).startswith(('regs: regasg round robin', 'regs: a constant kept')) and U.get('tr') and U.get('corpus'):
        # the G4 inverse (g4 r1, BACKEND 108.g4): where the pick count differs, or that it does not
        step('rrinv', [PY, 'rrinv.py', 'need', U['tr'], U['corpus'], '--only', addr, '--json', d + '/rr.json'], VA, 'rr.txt', d + '/rr.json')
        rr = lj(d + '/rr.json')
        if rr is not None:
            R['rrinv'] = rr
            sols = rr.get('solutions') or []
            if not sols:
                fr = rr.get('first_row') or [None, '-', '-', '-']
                R.update(phase='regs: not a rotation (rrinv: no tied temporary differs)',
                         why=R.get('why', '') + '; rrinv: no tied temporary differs, first fe row L%s ours `%s` image `%s`' % (fr[1], fr[2], fr[3]))
            else:
                ev = sols[0]['events']
                R['why'] = R.get('why', '') + '; rrinv: %d event(s), %d explanation(s): %s' % (
                    len(ev), len(sols), ', '.join('%s #%s L%s' % (e['kind'], e['at'], ','.join(map(str, e['lines'][:3]))) for e in ev[:4]))
                if rr.get('pre'):
                    R['why'] += '; ' + rr['pre']
    json.dump(R, open(d + '/result.json', 'w'), indent=1, default=str)
    log('fn %s %s lane %s -> %s %s' % (addr, rec['sym'][:40], lane, R['cls'], ' '.join('%s=%s/%ss' % (k, v[0], v[1]) for k, v in R['steps'].items())))
    return R


def shape_steps(rec, R, lane, d, u, addr, U, out, step, lj, log):
    """every replay target agrees (or no scheduler window differs): read the shape rows (shapeinv.py), with the
    reload creators of our loads (reloadmodel.py trace), and follow the reading to the tool that owns it:
    slots -> slotpack need, order -> vc6sched apply (the unit's schedtrace made on demand)"""
    rm = '%s/trace/rm_%s_%s.log' % (scratch(lane), os.path.basename(u).split('.')[0], addr[2:].upper())
    if not os.path.exists(d + '/si.json'):
        run([PY, 'reloadmodel.py', 'trace', scratch(lane), u, addr], lane, d + '/rm.txt', VA, a_timeout(R))
    txt = step('shapeinv', [PY, 'shapeinv.py', u, addr, '--json', d + '/si.json'] + (['--reload', rm] if os.path.exists(rm) else []),
               VA, 'si.txt', d + '/si.json')
    try:
        os.remove(rm)   # large; the creators are kept in si.json
    except OSError:
        pass
    si = lj(d + '/si.json') or {}
    R['si'] = dict(ok=bool(si), counts=si.get('counts'), first=si.get('first'),
                   hunks=[h for h in si.get('hunks', []) if h['cls'] != 'jump'][:12],
                   decisions=[('%x' % h['img_off'] if h.get('img_off') is not None else '-', h['decision'])
                              for h in si.get('hunks', []) if h.get('decision')][:6])
    f = si.get('first') or {}
    if f.get('cls') == 'slots' and not R.get('slot'):
        txt = step('slotpack', [PY, 'slotpack.py', 'need', u, addr, '--lane', str(lane), '--json', d + '/sp.json'], VA, 'sp.txt', d + '/sp.json')
        R['slot'] = p_slot(lj(d + '/sp.json'), txt)
    if f.get('cls') == 'order' and not R.get('sched'):
        sd = U.get('sched') or ('%s/units/%s/sched' % (out, utag(u)))
        gz = '%s/%s.json.gz' % (sd, re.sub(r'\W', '_', u))
        lock = sd + '.lock'
        os.makedirs(os.path.dirname(lock), exist_ok=True)
        for _ in range(720):
            if os.path.exists(gz):
                break
            try:
                fd = os.open(lock, os.O_CREAT | os.O_EXCL)
            except FileExistsError:
                time.sleep(5)
                continue
            os.close(fd)
            try:
                rc = run([PY, 'schedtrace.py', scratch(lane), u, '--jobs', '1', '--out', sd], lane, sd + '.log', VS, a_timeout(R))
                log('unit %s lane %s schedtrace (on demand) rc %s' % (u, lane, rc[0]))
            finally:
                os.remove(lock)
            break
        if os.path.exists(gz):
            txt = step('sched', [PY, 'apply.py', sd, out + '/feall.json', '--addr', rec['addr'], '-v', '--pfx', str(lane)], VS, 'sched.txt', d + '/sched.txt')
            R['sched'] = p_sched(txt)


def a_timeout(R):
    return R.get('_timeout', 2400)


# A frame-home load: `mov reg, DWORD PTR _name$[ebp]` / `-N+[ebp]` (a local, parameter or temporary home).
_HOME_LOAD = re.compile(r'\[mov (e[a-z]{2}|[a-z]{2}), (?:DWORD|WORD|BYTE) PTR (?:_\w+\$(?:\d+)?\[ebp\]|-?\d+\+\[ebp\]) @\w+ L\d+\]')


def reload_tie(w):
    """a vc6sched window whose only hypothesis is a position / lead-load tie between frame-home loads: the
    loads are reloads (edge reloads at a join or block end, first-use loads), created in ascending piece id
    (BACKEND 90 R1, 102.3, 107.16, 108.1), so their order is an id fact, not a statement or evaluation order.
    Stores and computations keep the scheduler reading (draw_commerce's row_y store was a real source fact)."""
    if not w.get('hyp') or not w['cls'].startswith(('position tie', 'lead-load tie')):
        return None
    pos = [h for h in w['hyp'] if h.startswith('flips with pos:')]
    # the first position flip names the tied pair; later ones are the same move stated against a neighbour
    # (goody_box: `before jmp`), so only the first pair is read
    if not pos or len(_HOME_LOAD.findall(pos[0])) != 2:
        return None
    return pos[0]


def reload_tie_reading(o, w, h, why, rows):
    m = re.search(r'@\w+ L(\d+)', h)
    return dict(o, cls='c', phase='regs: edge-reload order (load id tie)', value='window %d' % w['win'], lines=m.group(1) if m else '?',
                need='%s: the tied tuples are frame-home loads, emitted in creation order = ascending piece id; the image needs '
                     'the other id order (a re-split creation / id-stack fact, not a statement order)' % h,
                why=why, est=rows)


def shape_reading(rec, R, o, why):
    r = _shape_reading(rec, R, o, why)
    decs = (R.get('si') or {}).get('decisions') or []
    if r is not None and decs:
        r = dict(r)
        r['second'] = ((r.get('second') or '') + ' | ' if r.get('second') else '') + 'reload decisions (shapeinv + reloadmodel): ' + \
            ' || '.join('image %s: %s' % (a, t[:260]) for a, t in decs[:3])
    return r


def _shape_reading(rec, R, o, why):
    """the census reading of a function whose served pieces all agree, from shapeinv's first hunk"""
    si = R.get('si') or {}
    f = si.get('first') or {}
    c = f.get('cls')
    if not c:
        return None
    d = f.get('d') or {}
    rows = rec.get('diff') or 0
    io, oo = f.get('img_off'), f.get('ours_off')
    at = 'image %s / ours %s' % ('%x' % io if io is not None else '-', '%x' % oo if oo is not None else '-')
    txt = 'image [%s] | ours [%s]' % (' ; '.join(f.get('I', [])[:6]), ' ; '.join(f.get('O', [])[:6]))
    cnt = ', '.join('%s %s' % kv for kv in sorted((si.get('counts') or {}).items()))
    why = why + '; shapeinv first hunk %s at %s (rows by reading: %s)' % (c, at, cnt)
    cr = f.get('creators') or []
    loads_only = cr and len(cr) == len([t for t in f.get('O', []) if t.startswith('mov ') and '[' in t.split(',', 1)[1]])
    if c == 'slots':
        if R.get('_inshape'):
            return None
        R['_inshape'] = True
        try:
            r = classify(dict(rec, rung=5), R)
        finally:
            R.pop('_inshape', None)
        r = dict(r, why='shape rows begin with frame offsets (shapeinv): the slot rung, read by slotpack; ' + r['why'])
        return r
    if f.get('decision', '').startswith(('R1', 'R2')):
        return dict(o, cls='c', phase='regs: edge-reload order (reloadmodel R1)', value=(cr[0].get('piece') if cr else '-'), lines='-',
                    need=f['decision'], why=why + '; ' + txt, est=rows)
    if c == 'order' and loads_only and any(x.get('join') for x in cr):
        # loads of one edge-reload decision: their order is the creation order, ascending piece id (BACKEND 90 R1)
        g = cr[0]
        img_first = f.get('I', [''])[0]
        return dict(o, cls='c', phase='regs: edge-reload order (reloadmodel R1)', value=g.get('piece'), lines='-',
                    need='%s: ours creates %s (ascending piece id); the image emits %s first, so its piece ids at epoch %s are in the other order (ids reverse at each re-split: a generation-parity difference, BACKEND 90.1)' % (
                        g.get('join'), ', '.join(g.get('group') or []), img_first, g.get('epoch')),
                    why=why + '; ' + txt, est=rows)
    if c == 'order':
        sc = R.get('sched') or {}
        ws = [w for w in sc.get('windows', []) if not w['textdiff']]
        if ws and ws[0]['hyp']:
            w = ws[0]; h = w['hyp'][0]
            rt = reload_tie(w)
            if rt:
                return reload_tie_reading(o, w, rt, why + '; %s; %d windows ordered differently' % (w['cls'], len(sc['windows'])), rows)
            m = re.search(r'@\w+ L(\d+)', h)
            return dict(o, cls='a', phase='bytes: scheduler window (vc6sched)', value='window %d' % w['win'], lines=m.group(1) if m else '?',
                        need=h, why=why + '; %s; %d windows ordered differently' % (w['cls'], len(sc['windows'])), est=rows)
        return dict(o, cls='c', phase='bytes: scheduler window (vc6sched)', value='-', need=txt,
                    why=why + '; order differs, %s' % ('no single-change hypothesis: %s' % ws[0]['cls'] if ws else 'no vc6sched window reproduces it' if sc else 'vc6sched not run'))
    if c == 'operands':
        kind = 'the evaluation order of a + / * chain (which operand the chain starts from: MATCHING_GUIDE S4, BACKEND 79 key)' if d.get('assoc') \
            else 'commutative operand order (BACKEND 79: the operand key, temporary numbers inside it)'
        return dict(o, cls='c', phase='bytes: operand order', value='-', need=txt, why=why + '; ' + kind)
    if c == 'regs':
        mp = d.get('regs') or d.get('map') or {}
        return dict(o, cls='c', phase='regs: regasg round robin (temporaries)', value=','.join('%s->%s' % kv for kv in sorted(mp.items())),
                    need=txt, why=why + '; the same computation with other registers on the way (temporaries or copies no served piece covers)')
    kept = 'kept in a register: image %s, ours %s' % (', '.join(d.get('kept_img', [])[:2]) or '-', ', '.join(d.get('kept_ours', [])[:2]) or '-')
    ph = {'const': 'regs: a constant kept in a register on one side (a code-generator register content, no piece: which temporary overwrites it)',
          'copy': 'regs: a copy kept in another register (coalescing)',
          'reload': 'regs: a value loaded into a register on one side',
          'kept': 'regs: other values left in registers (a piece kept live on one side)',
          'presence': 'regs: shape rows (reload / spill / copy placement)'}[c]
    crs = '; '.join('%s: %s %s%s' % (x.get('text'), x.get('kind'), x.get('piece'), (' ' + x['join']) if x.get('join') else '') for x in cr[:3])
    return dict(o, cls='c', phase=ph, value='-', need=txt, why=why + '; ' + kept + ('; our loads: ' + crs if crs else ''))


def failed(R, name):
    s = R['steps'].get(name)
    return s is not None and s[0] != 0


_PATCHES = {}


def image_patches(unit):
    """declared post-link image patches of a unit (docs/DECOMP_MAP.md): [(start, end, text)]"""
    if unit not in _PATCHES:
        try:
            txt = open(os.path.join(ROOT, unit), errors='replace').read()
        except OSError:
            txt = ''
        _PATCHES[unit] = [(int(m.group(1), 16), int(m.group(2), 16), m.group(0).strip()) for m in
                          re.finditer(r'//\s*RECOVERY_IMAGE_PATCH: v1 (0x[0-9A-Fa-f]+) (0x[0-9A-Fa-f]+).*', txt)]
    return _PATCHES[unit]


def patched(rec):
    """a declared image patch inside the function's span (from its marker to the unit's next marker)"""
    lo = int(rec['addr'], 16)
    nxt = [int(x, 16) for x in UNIT_ADDRS.get(rec['unit'], ()) if int(x, 16) > lo]
    hi = min(nxt) if nxt else lo + 0x10000
    return [p for p in image_patches(rec['unit']) if lo <= p[0] < hi]


UNIT_ADDRS = collections.defaultdict(list)


def classify(rec, R):
    """-> dict(cls, phase, value, lines, need, why, est)"""
    rows = rec.get('diff') or 0
    out = dict(cls='c', phase='?', value='-', lines='-', need='-', why='', est=0, second='')
    rung = rec['rung']
    pt = patched(rec)
    if pt:
        # the image bytes there were overwritten after the link (measure masks them): no source requirement
        return dict(out, cls='-', phase='declared image patch', value='%x-%x' % (pt[0][0], pt[0][1]),
                    need='excluded: %s; the rung-%d difference (%s) is the patch, as recover measure masks it' % (
                        pt[0][2], rung, rung_text(rec)), why='RECOVERY_IMAGE_PATCH in %s' % rec['unit'],
                    known='declared image patch %x-%x (not a source requirement)' % (pt[0][0], pt[0][1]))
    if rung == 2:
        cs = ', '.join('%s image %d / ours %d' % (k, v[0], v[1]) for k, v in (rec.get('calls') or {}).items())
        return dict(out, cls='a', phase='calls (rung 2)', value=cs or '?', need='the call multiset: ' + (cs or '?'), est=rows,
                    why='rungs.py call multiset (no allocation model needed)')
    ri, ds = R.get('ri') or {}, R.get('ds') or {}
    # register reading (shared by rungs 4-7)
    reg = None
    if ri.get('ok') or ds.get('ok'):
        reg = reg_reading(rec, ri, ds, R.get('av') or {}, R)
    if rung == 4:
        xj = R.get('xj') or {}
        if failed(R, 'xjmodel') or not xj.get('ok', True):
            out.update(cls='d', phase='layout: xjmodel --inverse', why='xjmodel: %s' % (xj.get('err') or R['steps']['xjmodel'][2][-200:]))
            if reg:
                out['second'] = 'register stack: [%s] %s' % (reg['cls'], reg['need'])
            return out
        if xj.get('lines') and reg and not reg.get('settled') and reg['cls'] != 'd':
            # registers differ upstream: the cross-jump / placement decisions read tails whose bytes carry those
            # registers, so the allocation is the first requirement and the layout decisions follow (or not)
            r = dict(reg)
            r['second'] = 'layout: %d xjmodel decisions differ (%s), first: %s' % (len(xj['lines']), xj.get('cal'), xj['lines'][0][:300])
            return r
        if xj.get('lines'):
            l0 = xj['lines'][0]
            m = re.search(r'line (\d+|\?)', l0)
            out.update(cls='a', phase='layout: cross-jump / placement (BACKEND 9.3/9.4)', value=l0.split(':')[0],
                       lines=m.group(1) if m else '?', need=l0.split(': ', 1)[1] if ': ' in l0 else l0,
                       why='%d xjmodel decisions differ (%s)' % (len(xj['lines']), xj.get('cal')), est=rows)
            if reg:
                out['second'] = 'register stack: [%s] %s' % (reg['cls'], reg['need'])
            return out
        lay = rec.get('layout') or {}
        if reg:
            r = dict(reg)
            r['why'] = 'xjmodel names no 9.3/9.4 decision (%s); layout %s at %s %s follows the allocation (heads %s); %s' % (
                xj.get('cal'), lay.get('sub'), lay.get('line') or '', lay.get('first'), heads(lay), r['why'])
            return r
        return dict(out, phase='layout', why='no cross-jump decision and no register reading')
    if rung == 5:
        sp = R.get('slot') or {}
        if failed(R, 'slotpack') or not sp.get('ok'):
            out.update(cls='d', phase='slots: slotpack need', why='slotpack: %s' % R['steps'].get('slotpack', (0, 0, '?'))[2][-200:])
            if reg:
                out['second'] = 'register stack: [%s] %s' % (reg['cls'], reg['need'])
            return out
        if sp['moves']:
            m = sp['moves'][0]
            nm, oo, om, io, im, why = m
            need = '%s must share image slot %s with %s (ours %s with %s): %s' % (nm, io, ','.join(im) or 'nothing', oo, ','.join(om) or 'nothing', why)
            if sp.get('walk'):
                need += '; walk fact: ' + sp['walk'][0]
            c = 'a' if (why.startswith('interferes') or sp.get('walk')) else 'c'
            out.update(cls=c, phase='slots: membership (slotpack need)', value=nm, need=need, est=rows,
                       why='%d membership moves of %d bound; %d order inversions%s' % (len(sp['moves']), sp['bound'], sp['order'],
                                                                                     '' if c == 'a' else '; packing move with no walk fact (the packer replay does not find the order)'))
        elif sp['keyfix']:
            k = sp['keyfix'][0]
            nm, c_, sz, key, lo, hi, cmin, cmax = k
            out.update(cls='a', phase='slots: frame order (count*1000/size sort)', value=nm,
                       need='%s: count %d -> %s..%s (references; key %d between its image neighbours %s..%s)' % (nm, c_, cmin, cmax if cmax is not None else 'inf', key, lo, hi),
                       why='%d key facts; %s inversions left after them' % (len(sp['keyfix']), sp.get('after_keys')), est=rows)
        elif sp['order']:
            out.update(cls='c', phase='slots: frame order', why='%d inversions, no key fact (equal keys: the quicksort pivot; or creation order); walk %s' % (sp['order'], sp.get('walk')))
        else:
            # G8 (sm r1): read slotpack's count facts before calling the slots unbound
            cf = sp.get('counts') or []
            kinds = {f['kind'] for f in cf}
            facts = '; '.join('%s %s' % (f['kind'], '{%s}' % ','.join(f['names']) if f['names'] else '%+#x' % f['off']) for f in cf)
            dss = R.get('dss') or {}
            if dss.get('ok') and 'targets' in dss:
                r = reg_reading(rec, ri, dss, {}, R)
                if not r['phase'].startswith('slots'):
                    return dict(r, why='slot count facts are register facts (slotpack: %s); deltasearch with targets %s: %s' % (
                        facts, dss.get('target'), r['why']), second='slots: ' + facts)
            oh = [f for f in cf if f['kind'] == 'other home']
            sw = [f for f in cf if f['kind'] == 'spill swap']
            if oh:
                f = oh[0]
                return dict(out, cls='c', phase='regs: a copy with a home of its own', value=','.join(f['names']) or '%+#x' % f['off'],
                            lines=lines_in(f['need']), need=f['need'], est=rows,
                            why='slotpack: %s; a copy one side forwards (copy propagation) and the other keeps with its own home '
                                '(BACKEND 58 rule 2b: the forward copy stops at a second reaching definition, an escape or a '
                                'code-emitting conversion; 101.11)' % facts,
                            second='register stack: [%s] %s' % (reg['cls'], reg['need']) if reg else '')
            if sw:
                f = sw[0]
                return dict(out, cls='c', phase='regs: spill choice (which piece the slot homes)', value=','.join(f['names']) or '%+#x' % f['off'],
                            lines=lines_in(f['need']), need=f['need'], est=rows,
                            why='slotpack: %s; the slot homes a different spilled value on each side' % facts,
                            second='register stack: [%s] %s' % (reg['cls'], reg['need']) if reg else '')
            out.update(cls='c', phase='slots: binding', value='-',
                       why='slotpack binds %d of %d memory symbols and finds no move/inversion while rungs.py reports %s slots with other reference counts (img-only %s, ours-only %s): those slots are not bound to an image home (temporaries / spill homes), or differ in count only' % (
                           sp['bound'], sp['nsyms'], rec['slots'].get('refs'), rec['slots'].get('only_img'), rec['slots'].get('only_ours')))
        if reg and out['cls'] != 'a':
            out['second'] = 'register stack: [%s] %s' % (reg['cls'], reg['need'])
        elif reg:
            out['second'] = 'register stack: [%s] %s' % (reg['cls'], reg['need'])
        return out
    if rung == 7:
        if (R.get('si') or {}).get('first') and not [w for w in (R.get('sched') or {}).get('windows', []) if not w['textdiff']]:
            sr = shape_reading(rec, R, dict(out), 'no scheduler window ordered differently')
            if sr is not None:
                return sr
        sc = R.get('sched') or {}
        if failed(R, 'sched') or (sc and not sc.get('ok')):
            out.update(cls='d', phase='bytes: vc6sched apply', why='apply.py: %s' % (sc.get('err') or R['steps'].get('sched', (0, 0, '?'))[2][-200:]))
            return out
        ws = [w for w in sc.get('windows', []) if not w['textdiff']]
        if ws and ws[0]['hyp']:
            w = ws[0]; h = w['hyp'][0]
            rt = reload_tie(w)
            if rt:
                return reload_tie_reading(out, w, rt, '%s; %d windows ordered differently' % (w['cls'], len(sc['windows'])), rows)
            m = re.search(r'@\w+ L(\d+)', h)
            out.update(cls='a', phase='bytes: scheduler window (vc6sched)', value='window %d' % w['win'], lines=m.group(1) if m else '?',
                       need=h, why='%s; %d windows ordered differently' % (w['cls'], len(sc['windows'])), est=rows)
            return out
        if ws:
            out.update(cls='c', phase='bytes: scheduler window (vc6sched)', value='window %d' % ws[0]['win'], why='order differs, no single-change hypothesis: %s' % ws[0]['cls'])
            return out
        why = 'no scheduler window ordered differently'
        if ri.get('refold'):
            why += '; %d reginverse re-fold rows (BACKEND 61)' % ri['refold']
        if ri.get('reg_row'):
            why += '; first register row %s' % ri['reg_row']
        return dict(out, cls='c', phase='bytes: operand order / instruction selection', why=why + ' (no model of operand order or selection in the stack)')
    # rung 6
    if reg:
        return reg
    if failed(R, 'reginverse'):
        return dict(out, cls='d', phase='regs: reginverse', why=R['steps']['reginverse'][2][-200:])
    return dict(out, why='no register reading')


GAPS = [  # (phase prefix or marker, the model gap that blocks the function) - first match wins
    ('regs: passmodel replay (step 2', 'G1 passmodel step 2: the re-split pieces and pass ends of a changed function are not predicted (deltas on fixed step-1 inputs cannot reach every image register)'),
    ('regs: passmodel replay', 'G2 passmodel: no step-1 delta moves the first disagreement (model ceiling)'),
    ('regs: a value the trace lacks', 'G3 a register the image holds that no traced piece explains (a candidate or fixed use ours lacks): no model names the value'),
    ('regs: not a rotation', 'G4n not a rotation (rrinv): no tied temporary differs; the first register row is a candidate, constant piece or order fact for the global allocator'),
    ('regs: regasg round robin', 'G4 regasg round robin: rrinv.py names the pick events and their windows (need / levers / screen); open where no catalogue construct supplies the event'),
    ('regs: edge-reload order (load id tie)', 'G14 reloadmodel: frame-home loads tied in the scheduler window are emitted in ascending piece id; the ids come from the re-split creation order and the free-id stack (BACKEND 102.3, 108.1), which have no inverse to the source'),
    ('regs: edge-reload order', 'G14 reloadmodel: the creation order of an edge block\'s loads (ascending piece id, reversed at every re-split) has no inverse to the source'),
    ('regs: a constant kept', 'G4 regasg round robin: rrinv.py names the pick events and their windows (need / levers / screen); open where no catalogue construct supplies the event'),
    ('regs: a copy kept', 'G5k copy coalescing: one side keeps a value in a second register; no model of the coalescer'),
    ('regs: a value loaded', 'G5k copy coalescing: one side keeps a value in a second register; no model of the coalescer'),
    ('regs: other values left', 'G5k copy coalescing: one side keeps a value in a second register; no model of the coalescer'),
    ('regs: a copy with a home of its own', 'G5k copy coalescing: one side keeps a value in a second register; no model of the coalescer'),
    ('regs: spill choice', 'G5 reload / spill / copy placement: instructions on one side only after shapeinv\'s renamings (a load, store or copy the other side lacks); reloadmodel names our creators, the image side has no inverse'),
    ('regs: shape rows', 'G5 reload / spill / copy placement: instructions on one side only after shapeinv\'s renamings (a load, store or copy the other side lacks); reloadmodel names our creators, the image side has no inverse'),
    ('regs: piece outside the replay targets', 'G6 a disagreeing piece that the replay targets do not cover (votes not bound by inverse.targets)'),
    ('regs: no disagreeing piece', 'G5 reload / spill / copy placement: every replay target agrees, the residue is a shape row; reloadmodel has no image comparison (inverse)'),
    ('regs: first colouring decision', 'G7 deltasearch could not run (no trace / corpus entry): reginverse only'),
    ('slots: binding', 'G8 slotpack: the differing slots are not bound to an image home (temporaries, spill homes, count-only differences)'),
    ('slots: membership', 'G9 slotpack: a packing move with no walk-order fact (the packer replay cannot place the symbol)'),
    ('slots: frame order', 'G10 slotpack: frame order with equal keys (quicksort pivot / creation order) and no key fact'),
    ('bytes: operand order', 'G11 no model of operand order / instruction selection (registers and schedule equal)'),
    ('bytes: scheduler window', 'G12 vc6sched: the window order differs but no single scheduler-input change reproduces it'),
    ('layout', 'G13 layout: neither a cross-jump decision nor a register reading explains the block difference'),
]


def gap_of(R):
    if R.get('cls') != 'c':
        return ''
    for k, g in GAPS:
        if R.get('phase', '').startswith(k):
            return g
    return 'G? ' + R.get('phase', '')


def heads(lay):
    h = lay.get('heads') or [[], []]
    return 'img %s / ours %s' % (len(h[0]), len(h[1]))


def lines_in(s):
    m = re.search(r'lines? (\d+(?:-\d+)?)', s or '')
    return m.group(1) if m else '-'


def reg_reading(rec, ri, ds, av, R):
    rows = rec.get('diff') or 0
    first = ri.get('first') or {}
    o = dict(cls='c', phase='regs', value='-', lines='-', need='-', why='', est=0, second='')
    if failed(R, 'reginverse') and failed(R, 'deltasearch'):
        return dict(o, cls='d', phase='regs: reginverse + deltasearch', why='reginverse: %s | deltasearch: %s' % (R['steps']['reginverse'][2][-150:], R['steps']['deltasearch'][2][-150:]))
    avs = ''
    if av.get('cause'):
        avs = '; availtrace: %s excluded from %s: %s' % (first.get('img'), av.get('label'), av['cause'])
        if av.get('cut'):
            avs += ' [byte-pressure cut: %s]' % av['cut'][0][:160]
    if R['steps'].get('availtrace') and R['steps']['availtrace'][0]:
        avs += '; availtrace failed: %s' % R['steps']['availtrace'][2][-120:]
    dsg = R.get('dsg') or {}
    if dsg.get('ok') and 'targets' in dsg and 'targets' in ds:
        # the replay with the pressure cut's gate modelled (cutgate) replaces the one that holds the cut fixed
        ds = dict(dsg)
        avs += '; byte-pressure gate modelled (deltasearch --avail)'
    dsb = R.get('dsb') or {}
    if dsb.get('ok') and 'targets' in dsb:
        kb = sorted({d['kind'] for d in dsb['deltas']})
        avs += '; spilled-value route (%s, %d rows): %d/%d targets with %d deltas (%s)%s' % (
            dsb['target'], dsb['rows'], dsb['agree'], dsb['targets'], len(dsb['deltas']), ','.join(kb),
            (': ' + dsb['deltas'][0]['text'][:160]) if dsb['deltas'] else '')
    elif dsb.get('msg') or (R['steps'].get('deltasearch_spilled') or (0,))[0]:
        avs += '; spilled-value route %s: %s' % (dsb.get('target'), dsb.get('msg') or R['steps']['deltasearch_spilled'][2][-120:])
    if ds.get('ok') and 'targets' in ds:
        tg, a0, ag = ds['targets'], ds['agree0'], ds['agree']
        dl = ds['deltas']
        kinds = {d['kind'] for d in dl}
        frac = (ag - a0) / float(max(1, tg - a0))
        head = 'deltasearch %d targets, replay %d unchanged, %d with %d deltas' % (tg, a0, ag, len(dl))
        if a0 == tg:
            # every target already agrees: the residue is not a served piece's register
            o['settled'] = True
            why = head + '; no served piece disagrees'
            sr = shape_reading(rec, R, o, why)
            if sr is not None and sr['phase'].startswith('slots'):
                return dict(sr, settled=True)   # a frame difference is a higher rung than any register reading
            if ri.get('rr'):
                return dict(o, phase='regs: regasg round robin (temporaries)', value=str(ri['rr']), why=why + '; first round-robin temporary differs (invtemps.py)')
            if first.get('piece'):
                return dict(o, phase='regs: piece outside the replay targets', value=first['piece'], need='%s %s -> %s' % (first['piece'], first.get('ours'), first.get('img')),
                            why=why + '; reginverse first decision %s (votes the replay does not target: %s)' % (first.get('piece'), ri.get('hint')) + avs)
            if sr is not None:
                return dict(sr, settled=True)
            return dict(o, phase='regs: shape rows (reload / spill / copy placement)', value='-', lines=lines_in(ri.get('shape_row')),
                        need='first shape row (ours) %s' % ri.get('shape_row'),
                        why=why + '; first register row %s; reginverse disagree %s' % (ri.get('reg_row'), ri.get('disagree')))
        if not dl:
            return dict(o, phase='regs: passmodel replay', value=ds.get('disagree') or '-',
                        why=head + '; the search finds no delta (model ceiling: step-1 inputs cannot reach the image)' + avs)
        d0 = dl[0]
        val = d0.get('piece') or '-'
        need = d0['text']
        if d0['more']:
            need += ' | ' + ' | '.join(d0['more'][:3])
        lines = lines_in(d0['text'] + ' ' + ' '.join(d0['more']))
        if ag < tg:
            return dict(o, cls='c', phase='regs: passmodel replay (step 2: pass ends / new pieces)', value=val, lines=lines, need=need,
                        why=head + ': %d targets unreachable by step-1 deltas (new pieces or pass ends the replay holds fixed)' % (tg - ag) + avs,
                        est=int(rows * frac))
        if kinds & SPLIT_KINDS:
            ph = {'pass': 'worklist (re-split trigger)', 'apart': 'range split (a boundary between two pieces)',
                  'unfix': 'range across a fixed tuple (call / byte pressure)', 'serve': 'an unserved piece served',
                  'order': 'a starved re-split piece decided before its worklist\'s trigger'}
            k = next(d['kind'] for d in dl if d['kind'] in SPLIT_KINDS)
            return dict(o, cls='b', phase='regs: ' + ph[k], value=val, lines=lines, need=need,
                        why=head + '; kinds %s need split sizing (passmodel step 2 / Predict)' % ','.join(sorted(kinds)) + avs, est=int(rows * frac))
        if 'block' in kinds:
            return dict(o, cls='c', phase='regs: a value the trace lacks', value=val, lines=lines, need=need,
                        why=head + '; block: the image holds a register the traced pieces do not explain (a candidate ours lacks)' + avs, est=int(rows * frac))
        if 'unnote' in kinds:
            return dict(o, cls='b', phase='regs: neighbour note timing', value=val, lines=lines, need=need,
                        why=head + '; unnote: a neighbour preference must not count (decided later / no overlap): serving order' + avs, est=int(rows * frac))
        # prio / drop only
        keeps = any('keeps' in ' '.join([d['text']] + d['more']) for d in dl if d['kind'] == 'prio')
        concrete = all(d['kind'] in ('prio', 'drop') for d in dl)
        if concrete:
            return dict(o, cls='a', phase='regs: priority (refs / range weight)', value=val, lines=lines, need=need,
                        why=head + '; prio/drop deltas%s' % (' (block reading replayed: keeps)' if keeps else '') + avs, est=int(rows * frac))
        return dict(o, cls='c', phase='regs', value=val, lines=lines, need=need, why=head + avs)
    if ds.get('msg'):
        o['why'] = 'deltasearch: %s; ' % ds['msg']
    if failed(R, 'deltasearch'):
        o['why'] += 'deltasearch failed: %s; ' % R['steps']['deltasearch'][2][-150:]
    if first.get('piece'):
        held = first.get('holders') or []
        need = '%s %s -> %s (%s)' % (first['piece'], first.get('ours'), first.get('img'), first.get('cause'))
        if held:
            need += '; holder %s needs %s' % (held[0].get('name'), held[0].get('need'))
        c = 'd' if failed(R, 'deltasearch') else 'c'
        return dict(o, cls=c, phase='regs: first colouring decision (reginverse only)', value=first['piece'], need=need,
                    lines=lines_in(ri.get('hint')), why=o['why'] + (ri.get('hint') or '') + avs)
    if ri.get('ok'):
        return dict(o, phase='regs: no disagreeing piece', why=o['why'] + 'reginverse: no served piece disagrees; first register row %s; shape row %s; rr %s' % (ri.get('reg_row'), ri.get('shape_row'), ri.get('rr')))
    return dict(o, cls='d', phase='regs', why=o['why'] + 'reginverse failed: %s' % R['steps'].get('reginverse', (0, 0, '?'))[2][-150:])


# ------------------------------------------------------------------------------------------------ report
def detail(rec, R, path):
    L = ['# %s %s (%s)' % ('0x' + rec['addr'], rec['sym'], rec['unit']), '',
         'rung %s (%s), fe rows %s' % (rec['rung'], rung_text(rec), rec.get('diff')), '',
         '**class %s** - %s' % (R['cls'], R['phase']), '',
         '- value: %s' % R['value'], '- lines: %s' % R['lines'], '- need: %s' % R['need'], '- why: %s' % R['why']]
    if gap_of(R):
        L.append('- blocking model gap: %s' % gap_of(R))
    if R.get('second'):
        L.append('- also: %s' % R['second'])
    if R.get('known'):
        L.append('- known item: %s' % R['known'])
    L += ['', '## steps', '']
    for k, v in (R.get('steps') or {}).items():
        L.append('- %s: rc %s, %s s%s' % (k, v[0], v[1], (' - ' + v[2].strip().splitlines()[-1][:200]) if v[0] and v[2].strip() else ''))
    ri = R.get('ri') or {}
    if ri.get('block'):
        L += ['', '## reginverse (first decision)', '', '```', ri['block'][:4000], '```']
    elif ri:
        L += ['', '## reginverse', '', '- first register row: %s' % ri.get('reg_row'), '- first shape row: %s' % ri.get('shape_row'), '- round robin first: %s' % ri.get('rr')]
    ds = R.get('ds') or {}
    if ds:
        L += ['', '## deltasearch', '', '- targets %s, replay agrees %s, best %s (left out %s)' % (ds.get('targets'), ds.get('agree0'), ds.get('agree'), ds.get('left')),
              '- disagree: %s' % ds.get('disagree')]
        for d in ds.get('deltas', []):
            L.append('- DELTA %s' % d['text'])
            L += ['    - %s' % m for m in d['more'][:6]]
    dsb = R.get('dsb') or {}
    if dsb:
        L += ['', '## deltasearch, spilled-value target %s (%s rows in memory in ours)' % (dsb.get('target'), dsb.get('rows')), '',
              '- targets %s, replay agrees %s, best %s' % (dsb.get('targets'), dsb.get('agree0'), dsb.get('agree'))]
        for d in dsb.get('deltas', []):
            L.append('- DELTA %s' % d['text'])
            L += ['    - %s' % m for m in d['more'][:6]]
        if dsb.get('msg'):
            L.append('- %s' % dsb['msg'])
    av = R.get('av') or {}
    if av.get('label'):
        L += ['', '## availtrace (%s, line offset %s)' % (av['label'], R.get('lineoff')), '']
        L += ['- %s: %s' % (k, v) for k, v in (av.get('excluded') or {}).items()]
        if av.get('gates'):
            L += ['', 'gates (byte count >= 3):', '```'] + av['gates'] + ['```']
    xj = R.get('xj')
    if xj:
        L += ['', '## xjmodel --inverse (%s)' % xj.get('cal'), ''] + ['- %s' % x for x in xj.get('lines', [])[:12]] + ([] if xj.get('lines') else ['- no differing decision'])
    sp = R.get('slot')
    if sp and sp.get('ok'):
        L += ['', '## slotpack need', '', '- %s symbols, %s bound; %s moves; %s inversions; key facts %s; after keys %s; walk left %s' % (
            sp['nsyms'], sp['bound'], len(sp['moves']), sp['order'], len(sp['keyfix']), sp.get('after_keys'), sp.get('walk_left'))]
        L += ['- move %s' % (m,) for m in sp['moves'][:8]] + ['- key %s' % (k,) for k in sp['keyfix'][:8]] + ['- walk %s' % w for w in sp['walk'][:8]]
    sc = R.get('sched')
    if sc and sc.get('ok'):
        L += ['', '## vc6sched apply', ''] + ['- window %s%s: %s; %s' % (w['win'], ' [text differs]' if w['textdiff'] else '', w['cls'], ' / '.join(w['hyp'][:2])) for w in sc['windows'][:8]]
    open(path, 'w').write('\n'.join(L) + '\n')


def rung_text(rec):
    r = rec['rung']
    if r == 4:
        lay = rec['layout']
        return 'layout %s, first %s %s, heads %s' % (lay.get('sub'), lay.get('first'), lay.get('line', ''), heads(lay))
    if r == 5:
        s = rec['slots']
        return 'slots %s, img-only %s ours-only %s refs %s' % (s.get('n'), s.get('only_img'), s.get('only_ours'), s.get('refs'))
    if r == 6:
        return 'regs, masked rows %s' % (rec.get('regs') or {}).get('masked')
    if r == 2:
        return 'calls %s' % rec.get('calls')
    return {7: 'bytes', 1: 'EH', 3: 'frame'}.get(r, '?')


def short(sym):
    m = re.match(r'\?([^@]+)@(?:([^@]+)@)?@', sym)
    if m:
        return '%s::%s' % (m.group(2), m.group(1)) if m.group(2) else m.group(1)
    return sym.strip('_@').split('@')[0]


def esc(s, n=None):
    s = str(s).replace('|', '\\|').replace('\n', ' ')
    return s if n is None or len(s) <= n else s[:n - 3] + '...'


def report(out, recs, results, partial=False):
    rows = []
    for rec in recs:
        R = results.get(rec['addr'])
        if R is None:
            continue
        rows.append((rec, R))
    cnt = collections.Counter(R['cls'] for _, R in rows)
    L = ['# Model census%s (%d of %d functions; %s)' % (' - in progress' if partial else '', len(rows), len(recs), time.strftime('%Y-%m-%d %H:%M')), '',
         'Generated by recovery/tools/analysis/census.py from %s. Classes: a = concrete source fact, b = blocked on the '
         'predictor (priority / split sizing), c = model gap, d = tool failure, - = owned by another worker (not re-run) or a declared image patch (RECOVERY_IMAGE_PATCH, masked as recover measure does).' % out, '',
         ] + prov_lines(PROV) + [
         'Counts: ' + ', '.join('%s %d' % (k, cnt[k]) for k in ('a', 'b', 'c', 'd', '-')), '',
         '| addr | function | unit | rung | rows | class | gap | phase | value | lines | requirement |', '|---|---|---|---|---|---|---|---|---|---|---|']
    for rec, R in sorted(rows, key=lambda t: ('abcd-'.index(t[1]['cls']), -(t[1].get('est') or 0), -(t[0].get('diff') or 0))):
        L.append('| 0x%s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s |' % (
            rec['addr'], esc(short(rec['sym']), 34), rec['unit'].replace('src/', ''), rec['rung'], rec.get('diff'), R['cls'], gap_of(R).split(' ')[0],
            esc(R['phase'], 60), esc(R['value'], 40), esc(R['lines'], 16), esc(R['need'], 220)))
    A = sorted([(rec, R) for rec, R in rows if R['cls'] == 'a'], key=lambda t: -(t[1].get('est') or 0))
    L += ['', '## (a) ranked by estimated rows moved', '',
          'est = fe rows x the share of the disagreeing replay targets the delta set fixes (register facts), else the function\'s fe rows.', '',
          'Caveat (W7): a slot fact\'s "0 moves, 0 inversions" is per walk step of slotpack need. When that step is a count change on a '
          'compiler temporary or on a parked spill (draw_status, sub_5d35b0), no source line carries it directly and the row is dearer '
          'than its estimate; read the detail file\'s walk facts before scheduling it.', '']
    for i, (rec, R) in enumerate(A, 1):
        L.append('%d. **%s** 0x%s (%s, est %s of %s rows) - %s: %s. %s' % (i, short(rec['sym']), rec['addr'], rec['unit'], R.get('est'), rec.get('diff'),
                                                                              R['phase'], esc(R['need'], 400), esc(R['why'], 300)))
    L += ['', '## (b) blocked on the predictor', '']
    for rec, R in rows:
        if R['cls'] == 'b':
            L.append('- **%s** 0x%s: %s - %s. %s' % (short(rec['sym']), rec['addr'], R['phase'], esc(R['need'], 300), esc(R['why'], 300)))
    L += ['', '## (c) model gaps: which gap blocks how many functions', '',
          'Each class (c) function is blocked by the first gap below that its reading hits; model the top ones first.', '',
          '| gap | functions | fe rows | functions (rows) |', '|---|---|---|---|']
    byg = collections.defaultdict(list)
    for rec, R in rows:
        if R['cls'] == 'c':
            byg[gap_of(R)].append((rec, R))
    for g, fs in sorted(byg.items(), key=lambda kv: (-len(kv[1]), -sum(r.get('diff') or 0 for r, _ in kv[1]))):
        L.append('| %s | %d | %d | %s |' % (esc(g), len(fs), sum(r.get('diff') or 0 for r, _ in fs),
                                             ', '.join('%s (%s)' % (short(r['sym']), r.get('diff')) for r, _ in sorted(fs, key=lambda t: -(t[0].get('diff') or 0)))))
    L.append('')
    for rec, R in rows:
        if R['cls'] == 'c':
            L.append('- **%s** 0x%s: [%s] %s - %s' % (short(rec['sym']), rec['addr'], gap_of(R).split(' ')[0], R['phase'], esc(R['why'], 400)))
    L += ['', '## (d) tool failures', '']
    for rec, R in rows:
        if R['cls'] == 'd':
            L.append('- **%s** 0x%s: %s - %s' % (short(rec['sym']), rec['addr'], R['phase'], esc(R['why'], 400)))
    L += ['', '## owned elsewhere or excluded (declared image patches)', '']
    for rec, R in rows:
        if R['cls'] == '-':
            L.append('- **%s** 0x%s: %s' % (short(rec['sym']), rec['addr'], R.get('known')))
    tmp = '%s/summary.md.tmp' % out
    open(tmp, 'w').write('\n'.join(L) + '\n')
    os.replace(tmp, '%s/summary.md' % out)   # readers (W7) never see a half-written table
    return '%s/summary.md' % out


# ------------------------------------------------------------------------------------------------ commands
def load_recs(path, only):
    d = json.load(open(path))
    for r in d:
        if r.get('addr') and r.get('unit') and r['addr'] not in UNIT_ADDRS[r['unit']]:
            UNIT_ADDRS[r['unit']].append(r['addr'])
    recs = [r for r in d if r.get('rung') and r.get('sym') and not r.get('exact')]
    if only:
        want = {int(x, 16) for x in only.split(',')}
        recs = [r for r in recs if int(r['addr'], 16) in want]
    return d, recs


def known_result(rec):
    c, who, note = KNOWN[int(rec['addr'], 16)]
    return dict(cls=c, phase='known (%s)' % who, value='-', lines='-', need=note, why='coordinator-assigned; not re-run', est=0,
                second='', known='%s: %s' % (who, note), steps={})


def provenance(rungs, allow_stale=False):
    """the rungs report's tree against the tree this census compiles (ROOT); w2h r113: the r107 census read a
    week-old build/recovery/rungs/rungs.json without saying so"""
    import treestamp
    now = treestamp.stamp(ROOT)
    mp = os.path.join(os.path.dirname(os.path.abspath(rungs)), 'rungs.meta.json')
    meta = json.load(open(mp)) if os.path.exists(mp) else None
    st = os.stat(rungs)
    P = dict(tree=now, rungs=os.path.abspath(rungs), rungs_time=time.strftime('%Y-%m-%d %H:%M:%S', time.localtime(st.st_mtime)),
             rungs_tree=meta, fresh=bool(meta and meta.get('content') == now['content']))
    if not P['fresh']:
        why = ('%s has no rungs.meta.json (written by rungs.py since w2h r113)' % rungs if meta is None else
               'rungs.json measured %s, this census compiles %s' % (treestamp.line(meta), treestamp.line(now)))
        if not allow_stale:
            sys.exit('census: stale rungs report: %s. Re-run rungs.py on this tree (or pass --allow-stale).' % why)
        P['stale'] = why
    return P


def prov_lines(P):
    if not P:
        return ['Source tree: not recorded (a report rebuilt from kept results).', '']
    import treestamp
    L = ['Source tree: %s. Rungs report: %s (%s), measured on %s.' % (
        treestamp.line(P['tree']), P['rungs'], P['rungs_time'],
        treestamp.line(P['rungs_tree']) if P.get('rungs_tree') else 'an unrecorded tree')]
    if P.get('stale'):
        L.append('**STALE (--allow-stale): %s.**' % P['stale'])
    return L + ['']


def cmd_run(a):
    out = os.path.abspath(a.out)
    os.makedirs(out + '/detail', exist_ok=True)
    global PROV
    PROV = provenance(a.rungs, a.allow_stale)
    json.dump(PROV, open(out + '/provenance.json', 'w'), indent=1)
    allr, recs = load_recs(a.rungs, a.only)
    json.dump([dict(r, diff=r.get('diff', 0)) for r in allr if r.get('sym')], open(out + '/feall.json', 'w'))
    lanes = [int(x) for x in a.lanes.split(',')]
    lk = threading.Lock()
    logf = open(out + '/census.log', 'a')

    def log(s):
        with lk:
            print(s, flush=True); logf.write(s + '\n'); logf.flush()
    results = {}
    if a.only:
        # a subset rerun keeps every other function's kept result in the table
        _, allrecs = load_recs(a.rungs, None)
        for r in allrecs:
            f = '%s/fn/0x%s/result.json' % (out, r['addr'])
            if r not in recs and os.path.exists(f):
                R = json.load(open(f)); R.update(classify(r, R)); results[r['addr']] = R
            elif r not in recs and int(r['addr'], 16) in KNOWN:
                results[r['addr']] = known_result(r)
        table = allrecs
    else:
        table = recs
    todo = []
    redo = set((a.redo or '').split(',')) - {''}
    bad = redo - set(REDO) - {'units', 'all'}
    if bad:
        sys.exit('census: unknown --redo step(s) %s (steps: %s, units, all)' % (','.join(sorted(bad)), ','.join(REDO)))
    for r in recs:
        d = '%s/fn/0x%s' % (out, r['addr'])
        for st in (set(REDO) if 'all' in redo else redo & set(REDO)):
            for f in REDO[st]:
                os.path.exists('%s/%s' % (d, f)) and os.remove('%s/%s' % (d, f))
    if 'units' in redo or 'all' in redo:
        import shutil
        for u in {r['unit'] for r in recs}:
            shutil.rmtree('%s/units/%s' % (out, utag(u)), ignore_errors=True)
    for r in recs:
        if int(r['addr'], 16) in KNOWN and not a.rerun_known:
            results[r['addr']] = known_result(r)
            detail(r, results[r['addr']], '%s/detail/0x%s.md' % (out, r['addr']))
        else:
            todo.append(r)
    units = sorted({r['unit'] for r in todo if r['rung'] >= 4})
    sched_units = {r['unit'] for r in todo if r['rung'] == 7}
    U = {}
    ev = {u: threading.Event() for u in units}
    q = queue.Queue()
    # biggest units first, then the functions (largest rows first, so the long ones start early)
    for u in units:
        q.put(('unit', u))
    for r in sorted(todo, key=lambda r: -(r.get('diff') or 0)):
        q.put(('fn', r))
    done = [0]
    half = a.interim or (len(recs) + 1) // 2

    def worker(lane):
        while True:
            try:
                kind, x = q.get_nowait()
            except queue.Empty:
                return
            try:
                if kind == 'unit':
                    U[x] = unit_prep(x, lane, out, x in sched_units, a.timeout, log)
                    ev[x].set()
                else:
                    if x['unit'] in ev:
                        ev[x['unit']].wait()
                    R = fn_job(x, lane, out, U.get(x['unit'], {}), a, log)
                    detail(x, R, '%s/detail/0x%s.md' % (out, x['addr']))
                    with lk:
                        results[x['addr']] = R
                        done[0] += 1
                        n = len(results)
                        report(out, table, dict(results), partial=n < len(table))
                    if n == half:
                        log('INTERIM %d/%d: %s/summary.md' % (n, len(recs), out))
            except Exception:
                log('census: %s %s failed:\n%s' % (kind, x if kind == 'unit' else x['addr'], traceback.format_exc()))
                if kind == 'unit':
                    U[x] = {}
                    ev[x].set()
                else:
                    R = dict(cls='d', phase='census driver', value='-', lines='-', need='-', why=traceback.format_exc().strip().splitlines()[-1], est=0, second='', steps={})
                    with lk:
                        results[x['addr']] = R
    ts = [threading.Thread(target=worker, args=(l,)) for l in lanes]
    [t.start() for t in ts]
    [t.join() for t in ts]
    json.dump({k: v for k, v in results.items()}, open(out + '/census.json', 'w'), indent=1, default=str)
    p = report(out, table, results, partial=len(results) < len(table))
    log('written %s' % p)


def cmd_report(a):
    out = os.path.abspath(a.out)
    global PROV
    pf = out + '/provenance.json'
    PROV = json.load(open(pf)) if os.path.exists(pf) else None
    _, recs = load_recs(a.rungs, a.only)
    results = {}
    for r in recs:
        f = '%s/fn/0x%s/result.json' % (out, r['addr'])
        if int(r['addr'], 16) in KNOWN and not os.path.exists(f):
            results[r['addr']] = known_result(r)
        elif os.path.exists(f):
            R = json.load(open(f))
            R.update(classify(r, R))
            results[r['addr']] = R
        else:
            continue
        detail(r, results[r['addr']], '%s/detail/0x%s.md' % (out, r['addr']))
    print(report(out, recs, results, partial=len(results) < len(recs)))


def cmd_lineoff(a):
    sys.path.insert(0, VA); sys.path.insert(0, H); sys.path.insert(0, os.path.dirname(H))
    os.chdir(VA)
    import deltasearch, truth
    addr = int(a.addr, 16)
    f = next((g for unit, ad, g in truth.corpus_iter(a.corpus, False) if ad == addr), None)
    if f is None:
        print(0); return
    (unit, sym), tr = deltasearch.load_fn(a.trace, f['sym'])
    print(deltasearch.line_offset(f, tr))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    sp = ap.add_subparsers(dest='cmd')
    for n in ('run', 'report'):
        p = sp.add_parser(n)
        p.add_argument('--rungs', default=ROOT + '/build/recovery/rungs/rungs.json')
        p.add_argument('--out', default=OUT0)
        p.add_argument('--only')
    p = sp.choices['run']
    p.add_argument('--allow-stale', action='store_true', help='run on a rungs report of another tree or state (recorded as STALE in summary.md)')
    p.add_argument('--lanes', default='34,35,36,37,38')
    p.add_argument('--timeout', type=int, default=2400, help='seconds per tool run')
    p.add_argument('--no-avail', action='store_true', help='skip availtrace (40-80 s per function)')
    p.add_argument('--rerun-known', action='store_true')
    p.add_argument('--interim', type=int, help='log an INTERIM line after this many functions (default half; summary.md is rewritten after every function)')
    p.add_argument('--redo', help='comma list of steps whose kept outputs are discarded first, for the selected functions (a tool changed): '
                   + ','.join(REDO) + ', units (tracecorpus/corpus/schedtrace) or all; without it, kept outputs are reused')
    p = sp.add_parser('_lineoff'); p.add_argument('trace'); p.add_argument('corpus'); p.add_argument('addr')
    a = ap.parse_args()
    {'run': cmd_run, 'report': cmd_report, '_lineoff': cmd_lineoff}.get(a.cmd, lambda a: ap.print_help())(a)


if __name__ == '__main__':
    main()
