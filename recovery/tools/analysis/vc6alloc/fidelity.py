#!/usr/bin/env python3
"""fidelity.py: one end-to-end fidelity number for the register-allocator replay over a FIXED suite of traced
functions (ef r87, BACKEND "(next) ef").

The replay is step2.Step2 (passmodel step 1 serving + step 2 pass ends, re-split pieces, the post-pass, revisits)
run from the first serve of pass 1 with no trace re-seeding (`Step2.run(.., start=0)`): every pass end, cut and
piece after the first serve is the model's own. Trace data the model still reads (weight tables of trace pieces,
the trace's conflict edges, statement records, demand-6 tuples) is the model's input, not a restart.

Per function it reports
  prefix   serves agreeing in order (same piece, register and allocation pass) from serve 0; a pass-end
           disagreement stops the prefix after the otherwise matching serve;
  first    the first disagreement: serve index, pass, the model's and the trace's piece, and its kind (below);
  final    final register-assignment agreement: trace register serves whose piece the model also serves with the
           same register (step2.match_trace from serve 0; pieces matched by label, else by (name, reference
           blocks)), over all trace register serves;
  ids      (suite entries with an `ids` log) idsim's free-list replay against the traced piece ids: entities whose
           simulated id equals the traced id (idorder/idsim, BACKEND 142). This is the trace's own script replayed,
           not ids of the model's predicted pieces.
and for the suite: FIDELITY = sum(final ok) / sum(final n), PREFIX = sum of prefixes, and the first-disagreement
kinds ranked by count (then by summed prefix lost behind them). COMPLETE also requires the serving sequence
and pass boundaries to agree. Structural agreement takes precedence over these totals.

First-disagreement kinds (model serve o vs trace serve t at the first index where they differ):
  reg/avail        same piece, the trace's register is not in the model's available set (exclusion / holder)
  reg/pick         same piece, the trace's register is available: the colouring choice (score, notes)
  reg/memory       same piece, the model keeps it in memory (benefit <= 0 or nothing available), the trace does not
  reg/extra        same piece, the trace keeps it in memory, the model gives it a register
  passend/missed   the trace's previous serve ended the pass (re-split), the model's did not
  passend/extra    the model's previous serve ended the pass, the trace's did not
  pass/index       the matching serves occur in different allocation passes
  order/prio-new   both pieces exist on both sides; a priority differs and the differing piece is a model-made
                   (cut) piece: the priority rules of a new piece (N_b, edge blocks, two-address cost)
  order/prio       as above for a trace piece (a re-weighing the model does or does not do)
  order/tie        same priorities on both sides: the tie key (+0x40) or the candidate id
  cut/shape        the trace's piece is missing, and the model's cut made other pieces of the same web (the cut
                   rule: markers, run_start, the batch)
  piece/missing    the trace's piece is not in the model's worklist at that point (not made by the model's cut,
                   not inserted, or decided earlier)
  piece/extra      the model's piece is never served by the trace in that pass (a cut the trace does not make, a
                   revisit / push the trace does not do)

Suite traces are made from the CURRENT tree with `trace` (tracecorpus of each unit + `step2.py trace` of each
function, one lane each, in parallel): DIR/tc/<unit>.pkl, DIR/fn/<name>.tr.pkl (the function's tracecorpus entry),
DIR/fn/<name>.s2.pkl, DIR/meta.json (tree stamp). The run refuses a function whose tracecorpus serves and s2 serves
differ (traces of different compiles). s2 traces made before pwlog.NSUCC = 16 keep 5 successors per block, which
drops a switch's later cases (goody_box b53), and before resplit.GF_PREDS = 96 keep 14 predecessors per region
partition step, which drops a wide join's later edges (tour b299): retrace such a function before comparing.

    uv run python fidelity.py trace DIR --lanes 6-14 [--only NAME,..]     (~10 min; vc6trace lanes, VC6TRACE copies)
    uv run python fidelity.py run DIR [--quick | --only NAME,..] [--jobs 8] [--env STEP2_X=0 ..] [--json OUT] [--show K]
    uv run python fidelity.py adopt DIR NAME S2.pkl [--tc UNIT.pkl]        take a trace made by hand (same tree)
    uv run python fidelity.py diff A.json B.json                           per-function change between two runs

Saved run inputs may be plain .pkl or .pkl.zst (zstd executable required).
An available plain trace takes precedence. Missing requested traces remain error
rows in the report. Trace loading or replay errors make run exit 1.

Use --env STEP2_DOMAIN_AUDIT=1 to count piece-building calls whose statement
snapshots contain references outside the current re-split's recorded block
domain. JSON includes up to twenty examples per function, with pass, web,
block number and pointer. Edge blocks can share number 65535, so retain their
pointers when comparing examples. Each excluded block also identifies the pass
and serve that supplied its statement snapshot. These findings diagnose snapshot consistency;
they do not establish which recorded references the compiler should retain.
Counts distinguish earlier, same, and later passes relative to the first replay
divergence. A finding in the same pass still requires instruction-order analysis
before assigning a causal role.

Determinism: the run sets PYTHONHASHSEED=0 (re-exec) so set iteration inside the model is the same every run.
"""
import sys, os, json, pickle, argparse, collections, subprocess, time
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)


def trace_path(path):
    if os.path.isfile(path):
        return path
    compressed = path + '.zst'
    return compressed if os.path.isfile(compressed) else path


def load_trace(path):
    path = trace_path(path)
    if path.endswith('.zst'):
        decoded = subprocess.run(['zstd', '-dc', '--', path], check=True, capture_output=True)
        return pickle.loads(decoded.stdout)
    with open(path, 'rb') as stream:
        return pickle.load(stream)


def summarize_domain_audit(events, first):
    outside = [event for event in events if event[1] == 'outside-domain']
    first_pass = first.get('npass_trace') if first else None
    counts = collections.Counter()
    for p, _, _, _ in outside:
        phase = ('no_divergence' if first is None else
                 'unknown_pass' if first_pass is None else
                 'earlier_pass' if p < first_pass else
                 'same_pass' if p == first_pass else 'later_pass')
        counts[phase] += 1
    return dict(
        cuts_with_outside_references=len(outside),
        first_divergence_pass=first_pass,
        by_divergence_pass=dict(counts),
        examples=[dict(npass=p, web=web, excluded=blocks)
                  for p, _, web, blocks in outside[:20]],
    )

# name, unit, address, decorated symbol. Chosen to span the non-exact functions the G1 work is about (r87):
# re-split-heavy large functions, the per-web small ones, and the id-order case.
SUITE = [
    # ef3 r93 (coordinator / user decision 2026-12-08): the register-allocation-class functions (census G1-G6) of at
    # most ~450 rows, autoloop-r4/census/summary.md. Headline metric: how many of them the model predicts completely
    # (every final register assignment agrees); total agreement is the secondary number
    ('draw_map', 'game/mapwin.cpp', '0x0046A550', '?draw_map@MapWin@@QAEXH@Z'),
    ('pixel_to_tile', 'game/mapwin.cpp', '0x00463040', '?pixel_to_tile@MapWin@@QAEHHHPAH0@Z'),
    ('tour', 'game/tutor.cpp', '0x004BC6E0', '?tour@TutWin@@QAEXXZ'),
    ('go_to', 'game/console_commands.cpp', '0x004D61A0', '?go_to@Console@@QAEXHHH@Z'),
    ('BasePop::exec', 'libs/jackal/basepop.cpp', '0x00602600', '?exec@BasePop@@QAEHHP6AHXZ@Z'),
    ('BasePop::calculate_dimensions', 'libs/jackal/basepop.cpp', '0x00603800', '?calculate_dimensions@BasePop@@QAEHXZ'),
    ('give_hints', 'game/console.cpp', '0x00511BB0', None),
    ('diplomacy_check', 'game/faction.cpp', '0x0053A980', '?diplomacy_check@@YAXHHH@Z'),
    ('consider_designs', 'game/veh.cpp', '0x00581260', '?consider_designs@@YAXH@Z'),
    ('probe', 'game/probe.cpp', '0x0059F120', '?probe@@YAHHHHH@Z'),
    ('prune_protos', 'game/veh.cpp', '0x0057F4B0', '?prune_protos@@YAXHHH@Z'),
    ('ReportIF::on_status', 'game/reports.cpp', '0x004A41D0', '?on_status@ReportIf@@QAEXH@Z'),
    ('Console::on_key_click', 'game/console.cpp', '0x005178C0', '?on_key_click@Console@@QAEHHH@Z'),
    ('NetSessionPickerWin::initialize', 'libs/jackal/net_session_picker.cpp', '0x0063BF10',
     '?initialize@NetSessionPickerWin@@QAEHPAVNet@@PADPAVFont@@HHH@Z'),
    ('Video::decode_frame', 'libs/jackal/video.cpp', '0x00637910', '?decode_frame@Video@@QAEHH@Z'),
    ('veh_draw', 'game/draw.cpp', '0x005594F0', '?veh_draw@@YAHPAUBuffer@@HHHHHH@Z'),
    ('polygon', 'libs/jackal/polygon.cpp', '0x00626620', '?polygon@@YAHPAUBuffer@@PAUVert@@HH@Z'),
    ('polygon_dest', 'libs/jackal/polygon.cpp', '0x00626E10', '?polygon_dest@@YAHPAUBuffer@@PAUVert@@HPAE@Z'),
    ('TutWin::tut_win', 'game/tutor.cpp', '0x004BDFE0', '?tut_win@TutWin@@QAEHPAUGraphicWin@@PBDHHPAUSprite@@HHH@Z'),
    ('air_power', 'game/enemy.cpp', '0x005678C0', '?air_power@@YAHHHHPAH0@Z'),
    ('spot_all', 'game/stack.cpp', '0x005B6260', '?spot_all@@YAXHH@Z'),
    ('setup_player', 'game/setup.cpp', '0x005B0E00', '?setup_player@@YAHHHH@Z'),
    ('control_turn', 'game/control.cpp', '0x005275B0', '?control_turn@@YAXXZ'),
]
# regression only (`run --regress`): the big functions and goody_box (byte-exact since 78692cba00); communicate,
# base_build and gen_terrain_poly with --with-big
REGRESS = [
    ('battle_fight', 'game/battle.cpp', '0x00506AF0', '?battle_fight@@YAHHHHHHHPAH@Z'),
    ('enemy_strategy', 'game/enemy.cpp', '0x00561080', None),
    ('order_veh', 'game/orders.cpp', '0x005947C0', None),
    ('goody_box', 'game/goals.cpp', '0x0057A660', '?goody_box@@YAHHH@Z'),
]
BIG = [
    ('communicate', 'game/faction.cpp', '0x0054FFD0', '?communicate@@YAXHHH@Z'),
    ('base_build', 'game/base_build.cpp', '0x004F81A0', '?base_build@@YAHHPAH00@Z'),
    ('gen_terrain_poly', 'game/mapwin.cpp', '0x004632D0', '?gen_terrain_poly@MapWin@@QAAHPAUBuffer@@PAUMapWin@@HHHHHHHH@Z'),
]
ALL = SUITE + REGRESS + BIG
IDS = {'goody_box'}
# the fast part of the suite for iterating on a rule; accept a rule on the whole suite (and --regress)
QUICK = ['diplomacy_check', 'draw_map', 'pixel_to_tile', 'give_hints', 'tour']
MAIN = os.environ.get('OPENSMACX_MAIN', '/home/fran6co/code/OpenSMACX')
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(H))))


def fname(name):
    """a suite name as a file name / trace tag (Class::method -> Class__method)"""
    return name.replace('::', '__')


def lanes_of(s):
    out = []
    for part in s.split(','):
        lo, _, hi = part.partition('-'); out += list(range(int(lo), int(hi or lo) + 1))
    return out


# ------------------------------------------------------------------ trace
def _pick_sym(fns, name, sym, s2):
    if sym and sym in fns: return sym
    want = [s['name'] for s in s2['serves']] if s2 else None
    cands = [k for k in fns if name.split('::')[-1] in k]
    if want is not None:
        for k in cands:
            if [s['label'] for s in fns[k]['served']] == want: return k
    return cands[0] if len(cands) == 1 else None


def extract(D, suite):
    """the function's own tracecorpus entry (DIR/fn/NAME.tr.pkl), so a run loads megabytes, not the unit"""
    for name, unit, addr, sym in suite:
        tp = D + '/tc/' + unit.replace('/', '__') + '.pkl'; sp = D + '/fn/%s.s2.pkl' % fname(name)
        if not (os.path.exists(tp) and os.path.exists(sp)): print('missing', name); continue
        fns = pickle.load(open(tp, 'rb')); s2 = pickle.load(open(sp, 'rb'))
        k = _pick_sym(fns, name, sym, s2)
        if k is None: print('no tracecorpus entry for', name); continue
        pickle.dump(dict(fns[k], sym=k), open(D + '/fn/%s.tr.pkl' % fname(name), 'wb'))


def cmd_adopt(a):
    """take an existing step2 trace (and tracecorpus unit pickle) of the same tree into DIR"""
    import shutil
    D = os.path.abspath(a.dir); os.makedirs(D + '/tc', exist_ok=True); os.makedirs(D + '/fn', exist_ok=True)
    ent = next(x for x in ALL if x[0] == a.name)
    if a.tc: shutil.copy(a.tc, D + '/tc/' + ent[1].replace('/', '__') + '.pkl')
    shutil.copy(a.s2, D + '/fn/%s.s2.pkl' % fname(a.name))
    extract(D, [ent])


def cmd_trace(a):
    D = os.path.abspath(a.dir); os.makedirs(D + '/tc', exist_ok=True); os.makedirs(D + '/fn', exist_ok=True)
    only = set(a.only.split(',')) if a.only else None
    suite = [x for x in (ALL if a.all else SUITE + REGRESS) if not only or x[0] in only]
    lanes = lanes_of(a.lanes)
    env = dict(os.environ, TMPDIR=os.environ.get('TMPDIR', MAIN + '/build/tmp-fidelity'))
    os.makedirs(env['TMPDIR'], exist_ok=True)
    py = ['uv', 'run', 'python']
    jobs = []
    for l in lanes:   # step2/idsim traces write into the lane's trace/ dir (r90: those dirs get cleaned)
        os.makedirs(MAIN + '/.opensmacx/work/vc6trace/l%d/trace' % l, exist_ok=True)
    for u in sorted({x[1] for x in suite}):
        if a.reuse_tc and os.path.exists(D + '/tc/' + u.replace('/', '__') + '.pkl'): continue
        jobs.append(('tc', u, py + [H + '/tracecorpus.py', MAIN + '/.opensmacx/work/vc6trace/l%d', u, '--out', D + '/tc']))
    for name, unit, addr, sym in suite:
        jobs.append(('s2', name, py + [H + '/step2.py', 'trace', '%d', unit, addr, 'fid_' + fname(name)]))
        if name in IDS:
            jobs.append(('ids', name, py + [H + '/../vc6trace/idsim.py', 'trace', MAIN + '/.opensmacx/work/vc6trace/l%d', unit, addr, '--tag', 'fidid_' + fname(name)]))
    free = list(lanes); run = []; t0 = time.time()
    logs = D + '/log'; os.makedirs(logs, exist_ok=True)
    while jobs or run:
        while jobs and free:
            kind, what, cmd = jobs.pop(0); lane = free.pop(0)
            cmd = [c % lane if '%d' in c else c for c in cmd]
            e = dict(env, FE_PFX_BASE=str(lane), FE_JOBS='1', VC6TRACE_LANE=str(lane))
            f = open('%s/%s_%s.log' % (logs, kind, fname(what).replace('/', '_')), 'w')
            run.append((subprocess.Popen(cmd, cwd=ROOT, env=e, stdout=f, stderr=subprocess.STDOUT), lane, kind, what))
        time.sleep(2)
        for r in list(run):
            if r[0].poll() is not None:
                run.remove(r); free.append(r[1])
                print('%6.0fs %s %s lane %d exit %d' % (time.time() - t0, r[2], r[3], r[1], r[0].returncode), flush=True)
                if r[2] == 's2':
                    src = MAIN + '/.opensmacx/work/vc6trace/l%d/trace/fid_%s.s2.pkl' % (r[1], fname(r[3]))
                    if os.path.exists(src): os.replace(src, D + '/fn/%s.s2.pkl' % fname(r[3]))
                if r[2] == 'ids':
                    src = MAIN + '/.opensmacx/work/vc6trace/l%d/trace/fidid_%s.log' % (r[1], fname(r[3]))
                    if os.path.exists(src): os.replace(src, D + '/fn/%s.ids.log' % fname(r[3]))
    extract(D, suite)
    stamp = subprocess.run(['git', 'rev-parse', 'HEAD'], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    dirty = subprocess.run(['git', 'status', '--porcelain', '--', 'src'], cwd=ROOT, capture_output=True, text=True).stdout
    json.dump(dict(head=stamp, src_dirty=dirty.splitlines(), root=ROOT, when=time.strftime('%Y-%m-%d %H:%M')), open(D + '/meta.json', 'w'), indent=1)


# ------------------------------------------------------------------ run
def _key_model(o, made, is_cut, name_of):
    lb = o['label']
    if lb in made and is_cut(lb): return (name_of(made[lb]['parent']), frozenset(made[lb]['R']))
    return lb


def _key_trace(tr, i):
    S = tr['served']; lb = S[i]['label']
    qs = [b['npass'] for b in tr['blocks'] if b['npass'] <= S[i]['npass'] and lb in b['refs']]
    if not qs: return lb, lb
    q = max(qs)
    return lb, (S[i]['name'], frozenset(int(b['num']) for b in tr['blocks'] if b['npass'] == q and lb in b['refs']) - {65535})


def _pass_end_detail(model, traced):
    result = dict(kind='passend/extra' if model.get('split') else 'passend/missed',
                  at='%s (pass %d)' % (traced['label'], traced['npass']))
    if model.get('split'):
        result['why'] = ('starve ' + ','.join(model.get('starved') or [])) if model.get('starved') else \
                        ('walk' if model.get('walk') else ('revisit' if model.get('revisit') else 'batch'))
    return result


def classify(tr, st, made, k):
    import step2
    S = tr['served']
    if k >= len(st) or k >= len(S):
        if 0 < k <= min(len(st), len(S)) and bool(st[k - 1].get('split')) != bool(S[k - 1].get('split')):
            previous, traced = st[k - 1], S[k - 1]
            return dict(_pass_end_detail(previous, traced), serve=k - 1,
                        npass_model=previous['npass'], npass_trace=traced['npass'],
                        model=previous['label'], trace=traced['label'],
                        reg_model=previous['reg'], reg_trace=traced['reg'], terminal=True)
        return dict(kind='length', detail='model %d serves, trace %d' % (len(st), len(S)))
    o, t = st[k], S[k]
    tl, tk = _key_trace(tr, k)
    ok_ = _key_model(o, made, step2.is_cut, step2.name_of)
    same = o['label'] == tl or ok_ == tk
    d = dict(serve=k, npass_model=o['npass'], npass_trace=t['npass'], model=o['label'], trace=tl,
             reg_model=o['reg'], reg_trace=t['reg'], prio_model=o.get('prio'), prio_trace=t.get('prio'))
    if k > 0 and bool(st[k - 1].get('split')) != bool(S[k - 1].get('split')):
        d.update(_pass_end_detail(st[k - 1], S[k - 1]))
        return d
    if o['npass'] != t['npass']:
        d['kind'] = 'pass/index'
        # Empty weighting passes are real compiler epochs, not serving passes
        # to renumber away. Preserve their caller when diagnosing the gap.
        previous_pass = S[k - 1]['npass'] if k else 0
        between = [q for q in tr.get('weight_passes', ())
                   if previous_pass < q['npass'] < t['npass'] and q['serves'] == 0]
        if between:
            d['empty_weight_passes'] = between
        return d
    if same:
        if t['reg'] is None: d['kind'] = 'reg/extra'
        elif o['reg'] is None: d['kind'] = 'reg/memory'
        elif t['reg'] in (o.get('avail') or ()): d['kind'] = 'reg/pick'
        else: d['kind'] = 'reg/avail'
        d['avail_model'] = list(o.get('avail') or ()); d['avail_trace'] = list(t.get('avail') or ())
        return d
    # different pieces: where does each side serve the other's piece in this pass?
    p = t['npass']
    m_of_t = next((j for j in range(k, len(st)) if st[j]['npass'] == p and (st[j]['label'] == tl or _key_model(st[j], made, step2.is_cut, step2.name_of) == tk)), None)
    t_of_o = None
    for j in range(k, len(S)):
        if S[j]['npass'] != p: continue
        a_, b_ = _key_trace(tr, j)
        if a_ == o['label'] or b_ == ok_: t_of_o = j; break
    earlier = any(st[j]['label'] == tl for j in range(k))
    if m_of_t is None:
        # the model cut the same web into other pieces: a cut-shape fact (pieces of the trace piece's web name made at
        # this pass's cut, with their reference blocks against the trace piece's)
        nm = t['name']
        def cutpass(lb):   # the pass whose end made a model piece (label web@P.n)
            try: return int(lb.rsplit('@', 1)[1].split('.')[0])
            except (IndexError, ValueError): return None
        born = min([b['npass'] for b in tr['blocks'] if tl in b['refs']] or [p])
        same_web = [j for j in range(k, len(st)) if step2.is_cut(st[j]['label']) and st[j]['label'] in made
                    and step2.name_of(made[st[j]['label']]['parent']) == nm and (st[j]['npass'] == p or cutpass(st[j]['label']) == born - 1)]
        if same_web:
            d['kind'] = 'cut/shape'
            d['why'] = 'model %s vs trace %s' % (' '.join('%s%s' % (st[j]['label'], sorted(made[st[j]['label']]['R'])) for j in same_web[:3]),
                                                 sorted(tk[1]) if isinstance(tk, tuple) else tk)
        else:
            d['kind'] = 'piece/missing'; d['why'] = 'decided earlier' if earlier else ('model has no such piece' if not any(x['label'] == tl for x in st) else 'served in another pass')
        return d
    if t_of_o is None:
        d['kind'] = 'piece/extra'; d['why'] = 'model-made' if step2.is_cut(o['label']) else 'trace piece served elsewhere'
        return d
    pm_t, pt_o = st[m_of_t].get('prio'), S[t_of_o].get('prio')
    d['prio_model_of_trace'] = pm_t; d['prio_trace_of_model'] = pt_o
    if pm_t == t.get('prio') and pt_o == o.get('prio'):
        d['kind'] = 'order/tie'
    else:
        diff = o['label'] if pt_o != o.get('prio') else tl
        d['kind'] = 'order/prio-new' if step2.is_cut(diff) or step2.is_cut(o['label']) else 'order/prio'
        d['piece'] = diff
    return d


def compare_serves(tr, predicted, made):
    """The canonical prefix and first disagreement, including pass boundaries."""
    import step2
    served = tr['served']
    k = 0
    while k < min(len(predicted), len(served)):
        model, traced = predicted[k], served[k]
        label, key = _key_trace(tr, k)
        same = model['label'] == label or _key_model(model, made, step2.is_cut, step2.name_of) == key
        if not (same and model['reg'] == traced['reg'] and model['npass'] == traced['npass']):
            break
        if bool(model.get('split')) != bool(traced.get('split')):
            k += 1
            break
        k += 1
    boundary_differs = (0 < k <= min(len(predicted), len(served)) and
                       bool(predicted[k - 1].get('split')) != bool(served[k - 1].get('split')))
    exact = k == len(served) == len(predicted) and not boundary_differs
    return k, None if exact else classify(tr, predicted, made, k)


def run_one(D, name, show):
    import step2
    t0 = time.time()
    tp, sp = D + '/fn/%s.tr.pkl' % fname(name), D + '/fn/%s.s2.pkl' % fname(name)
    try:
        tr, s2 = load_trace(tp), load_trace(sp)
    except (OSError, ValueError, pickle.UnpicklingError, EOFError, subprocess.CalledProcessError) as error:
        return dict(name=name, error=f'trace loading: {error}')
    S = tr['served']
    if [s['label'] for s in S] != [s['name'] for s in s2['serves']]:
        return dict(name=name, error='tracecorpus and s2 serves differ (%d / %d): different compiles' % (len(S), len(s2['serves'])))
    M = step2.Step2(tr, s2)
    try:
        st = M.run(1 << 20, start=0)
    except Exception as e:
        import traceback
        return dict(name=name, error='replay: %r' % e, tb=traceback.format_exc()[-1500:])
    made = M._made
    # (a serve that agrees but ends the pass on one side only counts in the prefix; the pass end is the disagreement
    # classified at the next serve)
    prefix, first = compare_serves(tr, st, made)
    ok, bad, miss, bads, misses = step2.match_trace(tr, s2, st, made, 0)
    r = dict(name=name, sym=tr.get('sym'), serves=len(S), model_serves=len(st), passes=max(s['npass'] for s in S),
             prefix=prefix, first=first, final_ok=ok, final_n=ok + bad + miss, final_bad=bad, final_miss=miss,
             secs=round(time.time() - t0, 1))
    if os.environ.get('STEP2_DOMAIN_AUDIT', '0') == '1':
        r['domain_audit'] = summarize_domain_audit(M.events, first)
    if show:
        r['window'] = []
        for j in range(max(0, prefix - 2), min(max(len(st), len(S)), prefix + show)):
            o = st[j] if j < len(st) else {}; t = S[j] if j < len(S) else {}
            r['window'].append('%4d | P%-3s %-30s %-5s %6s %s | P%-3s %-30s %-5s %6s %s' % (
                j, o.get('npass'), str(o.get('label'))[:30], o.get('reg'), o.get('prio'), 'S' if o.get('split') else ' ',
                t.get('npass'), str(t.get('label'))[:30], t.get('reg'), t.get('prio'), 'S' if t.get('split') else ' '))
    il = D + '/fn/%s.ids.log' % fname(name)
    if os.path.exists(il):
        sys.path.insert(0, os.path.dirname(H) + '/vc6trace')
        import idsim as IS
        m = IS.Model(il); sid, _ = m.replay()
        ents = [e for e in m.ents if e.tid]
        r['ids_ok'] = sum(1 for e in ents if sid.get(e.idx) == e.tid); r['ids_n'] = len(ents)
    return r


def cmd_run(a):
    if os.environ.get('PYTHONHASHSEED') != '0':
        os.environ['PYTHONHASHSEED'] = '0'
        os.execv(sys.executable, [sys.executable] + sys.argv)
    for kv in a.env or ():
        k, _, v = kv.partition('='); os.environ[k] = v
    D = os.path.abspath(a.dir)
    only = a.only.split(',') if a.only else (QUICK if a.quick else [x[0] for x in SUITE] +
            ([x[0] for x in REGRESS] if a.regress or a.with_big else []) + ([x[0] for x in BIG] if a.with_big else []))
    from concurrent.futures import ProcessPoolExecutor
    t0 = time.time()
    # the slow replays first (serves), so the pool's wall time is the slowest one's
    def size(n):
        try: return os.path.getsize(trace_path(D + '/fn/%s.s2.pkl' % fname(n)))
        except OSError: return 0
    order = sorted(only, key=lambda n: -size(n))
    with ProcessPoolExecutor(a.jobs) as ex:
        got = dict(zip(order, ex.map(run_one, [D] * len(order), order, [a.show] * len(order))))
    res = [got[n] for n in only]
    errors = sum('error' in row for row in res)
    print('COVERAGE %d/%d requested functions replayed; %d errors' % (len(res) - errors, len(only), errors))
    suite = {x[0] for x in SUITE}
    sres = [r for r in res if r['name'] in suite and 'error' not in r]
    complete = sum(1 for r in sres if r.get('final_n') and r['final_ok'] == r['final_n'] and r.get('first') is None)
    s_ok = sum(r.get('final_ok', 0) for r in sres); s_n = sum(r.get('final_n', 0) for r in sres)
    tot_ok = sum(r.get('final_ok', 0) for r in res); tot_n = sum(r.get('final_n', 0) for r in res)
    pre = sum(r.get('prefix', 0) for r in res); ns = sum(r.get('serves', 0) for r in res)
    kinds = collections.Counter(); lost = collections.Counter()
    print('%-31s %6s %7s %12s %8s  %s' % ('function', 'serves', 'prefix', 'final', 'ids', 'first disagreement'))
    for r in res:
        if 'error' in r:
            print('%-31s ERROR %s' % (r['name'], r['error'])); continue
        f = r['first']
        if f:
            kinds[f['kind']] += 1; lost[f['kind']] += r['serves'] - r['prefix']
            fd = '%s @%d P%s: model %s %s / trace %s %s' % (f['kind'], f.get('serve', -1), f.get('npass_trace'), f.get('model'), f.get('reg_model'), f.get('trace'), f.get('reg_trace'))
            if f.get('piece'): fd += ' [prio of %s]' % f['piece']
            if f.get('at'): fd += ' after ' + f['at']
            if f.get('why'): fd += ' (%s)' % f['why']
        else: fd = 'exact'
        print('%-31s %6d %7d %5d/%-6d %8s  %s' % (r['name'], r['serves'], r['prefix'], r['final_ok'], r['final_n'],
              '%d/%d' % (r['ids_ok'], r['ids_n']) if 'ids_n' in r else '-', fd))
        for w in r.get('window', ()): print('      ' + w)
        if 'domain_audit' in r:
            print('      %d piece-building calls have references outside the recorded block domain' %
                  r['domain_audit']['cuts_with_outside_references'])
            print('      timing against first divergent pass: ' +
                  json.dumps(r['domain_audit']['by_divergence_pass'], sort_keys=True))
    print()
    print('COMPLETE %d/%d suite functions fully predicted   SUITE %d/%d final (%.4f)' % (
        complete, len(sres), s_ok, s_n, s_ok / s_n if s_n else 0))
    print('FIDELITY %.4f  (%d/%d final register assignments)   PREFIX %d/%d serves   (%.0f s)' % (
        tot_ok / tot_n if tot_n else 0, tot_ok, tot_n, pre, ns, time.time() - t0))
    print('first-disagreement kinds:', ', '.join('%s %d (%d serves behind)' % (k, v, lost[k]) for k, v in sorted(kinds.items(), key=lambda kv: (-kv[1], -lost[kv[0]]))))
    if a.json:
        json.dump(dict(complete=complete, suite_ok=s_ok, suite_n=s_n, fidelity=tot_ok / tot_n if tot_n else 0, final_ok=tot_ok, final_n=tot_n, prefix=pre, serves=ns,
                       requested=len(only), replayed=len(res) - errors, errors=errors,
                       env=a.env or [], kinds=dict(kinds), functions=res), open(a.json, 'w'), indent=1, default=str)
    return int(not res or errors != 0)


def cmd_diff(a):
    A = {r['name']: r for r in json.load(open(a.a))['functions']}; B = {r['name']: r for r in json.load(open(a.b))['functions']}
    for n in A:
        x, y = A[n], B.get(n, {})
        if 'error' in x or 'error' in y: print(n, 'error'); continue
        print('%-31s prefix %5d -> %-5d final %5d -> %-5d  %s -> %s' % (n, x['prefix'], y['prefix'], x['final_ok'], y['final_ok'],
              (x['first'] or {}).get('kind'), (y['first'] or {}).get('kind')))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest='cmd')
    t = sp.add_parser('trace'); t.add_argument('dir'); t.add_argument('--lanes', required=True); t.add_argument('--only')
    t.add_argument('--reuse-tc', action='store_true', help='keep DIR/tc unit pickles that exist (same tree)')
    t.add_argument('--all', action='store_true', help='also BIG (communicate, base_build, gen_terrain_poly)')
    r = sp.add_parser('run'); r.add_argument('dir'); r.add_argument('--only'); r.add_argument('--jobs', type=int, default=8)
    r.add_argument('--env', action='append'); r.add_argument('--json'); r.add_argument('--show', type=int, default=0)
    r.add_argument('--quick', action='store_true', help='the fast six only (QUICK)')
    r.add_argument('--regress', action='store_true', help='also the regression functions (REGRESS)')
    r.add_argument('--with-big', action='store_true', help='also REGRESS and BIG (communicate, base_build, gen_terrain_poly)')
    o = sp.add_parser('adopt'); o.add_argument('dir'); o.add_argument('name'); o.add_argument('s2'); o.add_argument('--tc')
    d = sp.add_parser('diff'); d.add_argument('a'); d.add_argument('b')
    a = ap.parse_args()
    if a.cmd == 'trace': cmd_trace(a)
    elif a.cmd == 'run': return cmd_run(a)
    elif a.cmd == 'diff': cmd_diff(a)
    elif a.cmd == 'adopt': cmd_adopt(a)
    else: ap.print_help()


if __name__ == '__main__':
    sys.exit(main())
