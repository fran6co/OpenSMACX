#!/usr/bin/env python3
"""idsim.py: replay the VC6 back end's candidate-id assignment for one function from ONE trace and predict
how the id-ordered decisions move when the unit's symbol numbering changes (BACKEND.md sections 15, 21, 22).

  uv run python idsim.py trace <scratch> <unit> <0xADDR> [--src ALT.cpp] [--tag T]   take the trace (lane VC6TRACE_LANE)
  uv run python idsim.py trace <scratch> --file probe.cpp '<decorated name>' [--tag T]
  uv run python idsim.py show  <log>                    constants/addresses, the sweep, the webs and their ids
  uv run python idsim.py pads  <log> [--good 0] [--observed "0,4-18,21"]   signature class of every pad 0..63
  uv run python idsim.py fit   <log> --observed "0,4-18" which id-order decision(s) reproduce a measured pad table
  uv run python idsim.py what  <log>                    one more / one fewer single-use constant: what moves

The trace holds, for the function: every constant/address operand turned into a candidate (kc), every
candidate record created (new) or deleted (del), the sweep marker, the drops and the reload creations.
Model (all read from C2.DLL, checked against traces):
  1. constants and symbol addresses get ids 1.. in order of first appearance;
  2. the sweep deletes the single-use ones bucket by bucket, bucket = key mod 64 (constant value, or symbol
     number for an address), newest first inside a bucket; deleted ids go on a stack;
  3. every record created afterwards pops the stack, else takes the next fresh id;
  4. loops that walk a candidate set do so in ascending id: a run of deletions that is ascending in the trace
     is re-sorted by the simulated ids, and a group of edge reloads is emitted in id order;
  5. the pieces of a re-split are created parent by parent in ascending parent id (hook ipar gives the parent the
     creator holds; the last piece of the same symbol is not always it);
  6. candidates of equal priority and equal tie key that entered the worklist in one batch are served in
     descending id (a batch is inserted in ascending id and an equal entry goes in front), each with the events
     its serving causes (hooks iins / ipk). IDSIM_NO_TIES=1 turns this off.
With 5 and 6 the replay of end_of_game at pads 1, 2, 3 and 10 gives every id of the real traces.
A pad of p declarations in front of the function adds p to the number of every symbol first numbered at or
after that point: by default the address candidates whose symbol has no name in the trace (string literals,
`$SG`) at or above the start of the function's own run of literals (`$SG` and pooled `??_C@` strings, taken as the
top cluster of literal numbers; older unnamed symbols and symbols declared in headers stay), or >= --from N. The signature of a pad is the simulated order of (a) each id-ordered
deletion run and (b) each edge-reload group; pads with the signature of a pad known to match are predicted to
match. This is a screen: confirm a chosen pad with fe.py / recover measure.
The signature holds only orders that reach the code: (d) dropped webs whose single use is the same tuple (their
loads are emitted in id order in front of it), (r) the edge reloads of one block end, limited to the pieces that
end with a register (a reload is created before serving and disappears with a piece that is dropped or split
again; IDSIM_ALL_RELOADS=1 keeps all, IDSIM_SERVED_ONLY=1 is the older "ever had a register" filter), and
(t) serving ties among candidates that take a register.
Measure pad tables with FE_SLIM=0: the reduced-unit evaluator keeps the front end's numbering only as far as
the target's code proves it (end_of_game: its table is the full compile's shifted by 3).
"""
import sys, os, re, argparse, subprocess, collections
# What-if knobs for replay() (a2 r2, BACKEND 108.2), set from a script that imports this module:
#   KEYOVR[entity idx] = sort key: create that piece at another place in its re-split (parent order)
#   EXTRA_BEFORE[entity idx] = n: push n more deleted ids on the stack just before the creation run that starts
#     with that entity (n more pieces deleted before the re-split)
KEYOVR = {}
EXTRA_BEFORE = {}
# idorder.py (id2 r75) knobs: script position -> n (n > 0: n more ids pushed, i.e. n more webs deleted, just before the run
# that starts there; n < 0: n fewer ids on the stack, i.e. n more records created first); SKIP: entity indices that do not
# exist (a temporary or web absent from the source: no pop, no push); ALIAS: entity indices that keep their parent's id
# (not re-split there: the parent is not deleted, the piece is not created); PREORDER: creation order (entity indices) of
# the constants and addresses before the sweep, in place of the trace's
EXTRA_AT = {}
SKIP = set()
ALIAS = set()
PREORDER = None
# ghost webs (idorder.py): GHOST_NEW[k] = [g, ...] are created (pop / fresh) just before script position k;
# GHOST_DEL[k] = [g, ...] are deleted with the deletion run that starts at k (sorted with it when it is id-ordered).
# g: any object with a unique (negative) .idx
GHOST_NEW = {}
# STOP_WHEN (idorder solve, em r105): a set of entity indices; replay stops once all of them have an id (ids never
# change after creation), so the returned sid holds the script up to there only and the signature is partial
STOP_WHEN = None
GHOST_DEL = {}
HERE = os.path.dirname(os.path.abspath(__file__))
HOOKS = [   # own names, one instruction after the tracer's hooks of the same events: the proxy keeps one hook per address
    'ikc 1c38f - [edx+8] [edx+18] [[edx+14]+28] [[[[edx+14]+8]]+28] [[[[[edx+14]+8]]]+18]:s [[[edx+14]]+18]:s',
    'inew 11944 - [esi+1c] edi [[edi]+18]:s [edi+4] [esp+8]-M [edi+1c]',
    'idel 11e53 - [ecx+1c] [ecx] [esp+4]-M',
    'iswp 188b9 - ecx',
    'idrp 15586 - [edx+1c] [esp+1c]-M [edx+38] [[edx+38]] [[edx+38]+c] [[edx+38]+4]',
    'irld 11d86 - [esp+4]-M [edx+1c] [esp+8] [[esp+8]+4]',
    'iasg 168b8 - [ebx+1c] [[ebx+10]+1c]',
    'ipass 16f58 - edx',
    'iins 15923 - [ecx+1c] [ecx+c] [ecx+40] [ecx+3c] [esp+4]-M',
    'ipk 208a5 - [ecx+1c] [ecx+c] [ecx+40] [ecx+3c] [ecx+24]',
    'irs 207eb - esi',
    'ipar 243f6 - [ebx+1c] [eax+1c] [ebx+c] [ebx+40]',
]
def take(a):
    cmd = ['uv', 'run', 'python', os.environ.get('VC6TRACE_HOME', HERE) + '/vc6trace.py', a.scratch]   # VC6TRACE_HOME: another checkout's tracer
    if a.file: cmd += ['--file', a.file, a.func]
    else:
        cmd += [a.unit, a.func]
        if a.src: cmd += ['--src', a.src]
    tag = a.tag or ('ids_' + re.sub(r'\W', '', a.func)[-12:])
    cmd += ['--tag', tag]
    for h in HOOKS: cmd += ['--hook', h]
    p = subprocess.run(cmd, capture_output=True, text=True)
    log = os.path.join(os.path.abspath(a.scratch), 'trace', tag + '.log')
    if not os.path.exists(log): sys.exit('no log\n' + p.stdout[-600:] + p.stderr[-600:])
    print(log)
NAMES = {'ikc': 'kc', 'inew': 'new', 'idel': 'del', 'iswp': 'sweep', 'idrp': 'drop', 'irld': 'reload', 'iasg': 'asg', 'ipass': 'pass', 'iins': 'ins',
         'ipk': 'pick', 'irs': 'resplit', 'ipar': 'par'}
def events(path):
    ev = []
    for l in open(path, errors='replace'):
        if not l.startswith('B '): continue
        name = l.split(' ', 2)[1]
        if name not in NAMES: continue
        name = NAMES[name]
        rest = l.split(' esp=', 1)[1].split(' ', 1)
        vals = []
        byl = {}
        for m in re.finditer(r' (\S+?)=([0-9a-f?]+)(?:"([^"]*)")?', ' ' + (rest[1] if len(rest) > 1 else '')):
            x = m.group(3) if m.group(3) is not None else (None if m.group(2) == '?' else int(m.group(2), 16))
            vals.append(x); byl[m.group(1)] = x
        ev.append((name, vals))
    return ev
TIES = not os.environ.get('IDSIM_NO_TIES')              # serve equal-priority, equal-key candidates in descending id
LIVE_ONLY = not os.environ.get('IDSIM_ALL_RELOADS')      # an edge reload is an instruction only for a piece that ends with a register
SERVED_ONLY = bool(os.environ.get('IDSIM_SERVED_ONLY'))   # limit reload groups to pieces seen taking a register: coarser, but it
                                                          # drops real pairs when a piece is re-created after its reload (action_give)
class Ent:
    def __init__(s, idx, tid): s.idx = idx; s.tid = tid; s.kind = 'web'; s.key = None; s.reg = 0; s.parent = None; s.name = ''; s.sym = None; s.shift = False; s.swept = False; s.rpar = None; s.batch = 0; s.dead = False
    def label(s):
        if s.kind == 'const': return 'const %d' % s.key
        if s.kind == 'addr': return 'addr #%x%s' % (s.key, ' ' + s.name if s.name else ' (unnamed)')
        return s.name or ('sym@%x' % (s.sym or 0))
class Model:
    """Entities in creation order plus the post-sweep script of the trace."""
    def __init__(s, path, shift_from=None):
        ev = events(path); s.ents = []; s.pre = []; s.script = []; s.swept = []; cur = {}; pend = None; phase = 0
        last = {}; lastdrop = None; s.has_asg = False; s.picks = []; s.reloads = collections.OrderedDict(); s.meets = collections.OrderedDict(); drops = []
        batch = 0; inrun = None
        for name, v in ev:
            if name == 'ins':
                e = cur.get(v[0])
                if inrun != v[4]: batch += 1; inrun = v[4]
                if e is not None: e.batch = batch
                continue
            if name in ('new', 'del', 'pick', 'pass', 'resplit'): inrun = None
            if name == 'kc':
                k = (v[0] or 0) & 0xff
                if k == 7: pend = ('const', v[1], '')
                elif k == 3: pend = ('addr', v[3] if isinstance(v[3], int) else 0, v[4] or '')
                else: pend = ('addr', v[2] if isinstance(v[2], int) else 0, v[5] or '')
            elif name == 'new':
                e = Ent(len(s.ents), v[0]); s.ents.append(e); cur[v[0]] = e; e.sym = v[1]; e.parent = last.get(v[1]); last[v[1]] = e; e.name = v[2] if isinstance(v[2], str) else ''
                skind = (v[3] or 0) & 0xff
                if phase == 0 and skind == 0xd and pend:
                    e.kind, e.key, e.name = pend; e.key = e.key or 0
                    s.pre.append(e)
                elif skind == 0xd: e.kind = 'const'; e.key = -1; e.name = ''
                if phase: s.script.append(('new', e, v[4]))
                pend = None
            elif name == 'sweep': phase = 1
            elif name == 'pick':
                e = cur.get(v[0])
                if e is not None: s.picks.append((len(s.script), e, v[1], v[2], e.batch))
            elif name == 'par':
                e = cur.get(v[1]); q = cur.get(v[0])
                if e is not None and q is not None: e.rpar = q
            elif name == 'del':
                e = cur.pop(v[0], None)
                if e is None: continue
                e.dead = True
                if phase == 1 and e in s.pre and not any(x[0] == 'new' for x in s.script): e.swept = True; s.swept.append(e)
                else: s.script.append(('del', e, v[2] if not (v[2] == 0x158be and lastdrop != 0x1533f) else -v[2]))
            elif name == 'asg':
                e = cur.get(v[0]); s.has_asg = True
                if e is not None: e.reg = v[1]
            elif name == 'drop':
                e = cur.get(v[0]); lastdrop = v[1]
                if e is not None and e.kind == 'web' and v[2] and v[5] == 0x163 and v[1] == 0x1533f: drops.append((e, v[2], v[3], v[4]))
            elif name == 'reload' and v[0] in (0x11d57, 0x21195):   # RTM / SP3 edge-reload creator (reloadmodel KIND)
                e = cur.get(v[1])
                if e is not None: s.reloads.setdefault(v[2], []).append(e)
        # which address numbers a pad moves: the symbols first numbered at or after the pad, i.e. the function's own
        # unnamed literals. Unnamed symbols numbered below a named one were created earlier in the unit and stay.
        lit = lambda e: not e.name or e.name.startswith('??_C@')          # `$SG` and pooled string literals
        lits = sorted((e.key for e in s.pre if e.kind == 'addr' and lit(e)), reverse=True)
        lim = lits[0] if lits else 1 << 32
        for x in lits[1:]:                      # the function's own literals are one run at the top of the numbering
            if lim - x > 0x200: break
            lim = x
        if shift_from is not None: lim = shift_from
        s.shift_from = lim
        for e in s.pre: e.shift = e.kind == 'addr' and e.key >= lim
        # dropped webs whose load tuples are neighbours end up as loads in id order in front of one use
        par = list(range(len(drops)))
        def find(i):
            while par[i] != i: i = par[i]
            return i
        for i, (e, t, nx, pv) in enumerate(drops):
            for j, (e2, t2, _, _) in enumerate(drops):
                if i != j and t2 in (nx, pv) and e2.sym != e.sym: par[find(i)] = find(j)
        for i, d in enumerate(drops): s.meets.setdefault(find(i), []).append(d[0])
        # deletion runs of the trace: same caller, consecutive; id-ordered when ascending in the trace
        s.runs = []; s.nruns = {}; i = 0; cut = set(p[0] for p in s.picks)
        while i < len(s.script):
            if s.script[i][0] == 'del':
                j = i
                while j < len(s.script) and s.script[j][0] == 'del' and s.script[j][2] == s.script[i][2] and (j == i or j not in cut): j += 1
                ids = [x[1].tid for x in s.script[i:j]]
                # a drop made while serving (caller 0x1708a, logged with a negative address) follows the worklist, not ids
                s.runs.append((i, j, j - i > 1 and ids == sorted(ids) and s.script[i][2] >= 0)); i = j
            else:
                j = i
                while j < len(s.script) and s.script[j][0] == 'new' and s.script[j][2] == s.script[i][2] and (j == i or j not in cut): j += 1
                # only the creator at 0x243f3 (RTM; SP3 0x3f163, id r1: SP3 replays exact with it) walks the displaced set in id order;
                # 0x24be0 / 0x24b15 follow tuple order
                pids = [x[1].parent.tid if x[1].parent is not None else -1 for x in s.script[i:j]]
                if j - i > 1 and s.script[i][2] in (0x243f3, 0x3f163) and (all(x[1].rpar is not None for x in s.script[i:j]) or (min(pids) >= 0 and pids == sorted(pids) and len(set(pids)) > 1)): s.nruns[i] = j
                i = j
        # candidates of equal priority and tie key leave the worklist newest-inserted first; a batch is inserted in
        # ascending id, so they are served in descending id, each with the work its serving causes
        s.ties = {}; i = 0; P = s.picks
        while i < len(P):
            j = i + 1
            while j < len(P) and P[j][2:] == P[i][2:] and P[j][1].tid < P[j - 1][1].tid: j += 1
            if j - i > 1 and (P[j][0] if j < len(P) else len(s.script)) > P[i][0]:
                made = set(id(x[1]) for x in s.script[P[i][0]:(P[j][0] if j < len(P) else len(s.script))] if x[0] == 'new')
                if not any(id(P[t][1]) in made for t in range(i, j)):
                    s.ties[P[i][0]] = [(P[t][1], P[t][0], P[t + 1][0] if t + 1 < len(P) else len(s.script)) for t in range(i, j)]
            i = j
    def live(s, e):
        if not hasattr(s, '_live'):
            kids = collections.defaultdict(list)
            for x in s.ents:
                p = x.rpar                    # the candidate it was split from (hook ipar)
                if p is not None: kids[p.idx].append(x)
            s._live = {}
            depth = int(os.environ.get('IDSIM_LIVE_DEPTH', '1'))          # how many re-splits a reload is followed through
            def lv(x, d): return bool(x.reg and not x.dead) or (d > 0 and x.dead and any(lv(k, d - 1) for k in kids[x.idx]))
            for x in s.ents: s._live[x.idx] = lv(x, depth)
        return s._live[e.idx]
    def sweep_order(s, pad=0, drop=(), extra=()):
        """(bucket, newest first) order of the single-use constants/addresses. extra: keys of added constants."""
        items = [(e.key + (pad if e.shift else 0), e.idx, e) for e in s.swept if e.idx not in drop]
        return sorted(items, key=lambda t: ((t[0] & 0xffffffff) % 64, -t[1]))
    def replay(s, pad=0, drop=(), extra=(), extra_first=True):
        """Simulated id of every entity. drop: creation indices of single-use constants removed from the source;
        extra: values of single-use constants added in front (extra_first) of the function body."""
        sid = {}; nxt = 1; shiftn = len(extra) if extra_first else 0
        order = []                                    # creation order of the pre-sweep candidates
        ex = [('x', k) for k in extra]
        pre = s.pre if PREORDER is None else [s.ents[i] for i in PREORDER]
        seq = (ex if extra_first else []) + [e for e in pre if e.idx not in drop] + ([] if extra_first else ex)
        apar = set(s.ents[i].rpar.idx for i in ALIAS if s.ents[i].rpar is not None)
        swl = []
        for it in seq:
            if isinstance(it, tuple): swl.append(((it[1] & 0xffffffff) % 64, -(-1000 + nxt), nxt)); nxt += 1
            else:
                sid[it.idx] = nxt
                if it.swept: swl.append((((it.key + (pad if it.shift else 0)) & 0xffffffff) % 64, -nxt, nxt))
                nxt += 1
        stack = [t[2] for t in sorted(swl)]           # deleted in this order; popped from the end
        s.stream = []; tsid = s.tsid = {}
        sig = []
        runs = {i: (j, asc) for i, j, asc in s.runs}
        k = 0; n = 0; queue = []          # script ranges still to replay; a tie group is ordered when the replay reaches it
        pos = 0; stopped = False
        while True:
            if k >= n:
                if queue: k, n = queue.pop(0); continue
                if pos >= len(s.script): break
                if TIES and pos in s.ties:
                    segs = sorted(s.ties[pos], key=lambda t: -sid.get(t[0].idx, 0)); queue = [(lo, hi) for _, lo, hi in segs]; pos = max(hi for _, lo, hi in segs)
                    tsid[pos] = {t[0].idx: sid.get(t[0].idx, 0) for t in segs}
                    served = [t[0].idx for t in segs if t[0].reg or not s.has_asg]     # the order matters to those that take a register
                    if len(served) > 1: sig.append(('t',) + tuple(served))
                else:
                    nx = min([t for t in s.ties if t > pos] + [len(s.script)]) if TIES else len(s.script); queue = [(pos, nx)]; pos = nx
                continue
            op, e, _ = s.script[k]
            for g in GHOST_NEW.get(k, ()):
                sid[g.idx] = stack.pop() if stack else nxt
                if sid[g.idx] == nxt: nxt += 1
            xn = EXTRA_AT.get(k, 0)
            for _n in range(xn): stack.append(nxt); nxt += 1
            for _n in range(-xn):
                if stack: stack.pop()
                else: nxt += 1
            if op == 'new':
                j = s.nruns.get(k, k + 1); grp = [x[1] for x in s.script[k:j]]
                if j - k > 1:
                    # the displaced candidates are walked in id order; each one's pieces are made together. The parent is
                    # the candidate the creator holds (hook ipar), not the last piece of the same symbol.
                    if all(x.rpar is not None for x in grp): grp.sort(key=lambda x: KEYOVR.get(x.idx, sid.get(x.rpar.idx, 1 << 30)))
                    else: grp.sort(key=lambda x: sid.get(x.parent.idx, 1 << 30) if x.parent is not None else 1 << 30)
                for _x0 in grp[:1]:
                    for _n in range(EXTRA_BEFORE.get(_x0.idx, 0)): stack.append(nxt); nxt += 1
                for x in grp:
                    if x.idx in SKIP: continue
                    if x.idx in ALIAS and x.rpar is not None and x.rpar.idx in sid:
                        sid[x.idx] = sid[x.rpar.idx]; s.stream.append(('new', sid[x.idx], x)); continue
                    sid[x.idx] = stack.pop() if stack else nxt
                    if sid[x.idx] == nxt: nxt += 1
                    s.stream.append(('new', sid[x.idx], x))
                k = j
                if STOP_WHEN and all(i in sid for i in STOP_WHEN): stopped = True; break
            else:
                j, asc = runs.get(k, (k + 1, False)); grp = [x[1] for x in s.script[k:j]] + [g for g in GHOST_DEL.get(k, ()) if g.idx in sid]
                if asc: grp.sort(key=lambda x: sid.get(x.idx, 1 << 30))
                for x in grp:
                    if x.idx in SKIP: continue
                    s.stream.append(('del', sid.get(x.idx, -1), x))
                    if x.idx in apar: continue          # its id lives on in the piece that is not split off
                    if x.idx in sid: stack.append(sid[x.idx])
                k = j
        if stopped: return sid, ()
        for tag, groups in (('d', s.meets), ('r', s.reloads)):
            for t, grp in groups.items():
                if tag == 'r' and s.has_asg and LIVE_ONLY: grp = [x for x in grp if s.live(x)]   # the piece, or a piece split from it, ends with a register
                elif tag == 'r' and s.has_asg and SERVED_ONLY: grp = [x for x in grp if x.reg]      # a piece that never gets a register emits no reload
                if len(grp) > 1: sig.append((tag,) + tuple(x.idx for x in sorted(grp, key=lambda x: sid.get(x.idx, 1 << 30))))
        return sid, tuple(sig)
def ranges(xs):
    xs = sorted(xs); out = []; i = 0
    while i < len(xs):
        j = i
        while j + 1 < len(xs) and xs[j + 1] == xs[j] + 1: j += 1
        out.append(str(xs[i]) if i == j else '%d-%d' % (xs[i], xs[j])); i = j + 1
    return ', '.join(out)
def parse_set(t):
    r = set()
    for p in t.replace(' ', '').split(','):
        if not p: continue
        a, _, b = p.partition('-'); r |= set(range(int(a), int(b or a) + 1))
    return r
def main():
    ap = argparse.ArgumentParser(); sub = ap.add_subparsers(dest='cmd', required=True)
    t = sub.add_parser('trace'); t.add_argument('scratch'); t.add_argument('unit', nargs='?'); t.add_argument('func'); t.add_argument('--file'); t.add_argument('--src'); t.add_argument('--tag')
    for n in ('show', 'pads', 'what', 'fit'):
        p = sub.add_parser(n); p.add_argument('log'); p.add_argument('--from', dest='frm', type=lambda x: int(x, 16), default=None, help='shift symbol numbers >= this (hex)')
        if n == 'fit': p.add_argument('--observed', required=True, help='pads measured to match')
        if n == 'pads': p.add_argument('--good', type=int, default=0); p.add_argument('--observed', default=None, help='pads measured to match, e.g. "0,4-18"')
    a = ap.parse_args()
    if a.cmd == 'trace': return take(a)
    m = Model(a.log, a.frm)
    if a.cmd == 'show':
        sid, sig = m.replay()
        print('constants and addresses in order of first appearance (trace id; * = single use, deleted by the sweep; s = number moves with a pad)')
        for e in m.pre: print('  #%-3x %s%s bucket %2d  %s' % (e.tid, '*' if e.swept else ' ', 's' if e.shift else ' ', (e.key & 0xffffffff) % 64, e.label()))
        print('sweep order:', ' '.join('#%x' % t[2].tid for t in m.sweep_order()))
        print('records created after the sweep (trace id -> simulated id):')
        bad = 0
        for op, e, _ in m.script:
            if op == 'new':
                ok = sid.get(e.idx) == e.tid; bad += not ok
                print('  #%-3x -> #%-3x %s %s' % (e.tid, sid.get(e.idx, 0), '' if ok else '!!', e.label()))
        print('replay of the trace itself: %s' % ('exact' if not bad else '%d ids differ (an id-ordered step the model does not cover)' % bad))
        print('id-ordered deletion runs:', sum(1 for r in m.runs if r[2]))
        for tag, groups in (('dropped webs loaded in front of one tuple', m.meets), ('edge reloads of one block end', m.reloads)):
            for t, grp in groups.items():
                if tag.startswith('edge') and m.has_asg and SERVED_ONLY: grp = [x for x in grp if x.reg]
                if len(grp) > 1: print('  %s: %s' % (tag, '  '.join('%s#%x' % (e.label(), sid.get(e.idx, 0)) for e in sorted(grp, key=lambda x: sid.get(x.idx, 1 << 30)))))
    elif a.cmd == 'pads':
        sigs = {p: m.replay(p)[1] for p in range(64)}; good = sigs[a.good]
        cls = collections.defaultdict(list)
        for p, s_ in sigs.items(): cls[s_].append(p)
        pred = sorted(cls[good]); print('predicted to behave like pad %d: %s' % (a.good, ranges(pred)))
        for s_, ps in sorted(cls.items(), key=lambda kv: kv[1][0]):
            if s_ != good: print('  other class: %s' % ranges(ps))
        if a.observed is not None:
            ob = parse_set(a.observed); pr = set(pred)
            print('observed matching: %s' % ranges(ob))
            print('agree on %d of 64 pads; predicted-but-not-observed: %s; observed-but-not-predicted: %s' % (64 - len(ob ^ pr), ranges(pr - ob) or '-', ranges(ob - pr) or '-'))
            mixed = [ranges(ps) for s_, ps in cls.items() if 0 < len(set(ps) & ob) < len(ps)]
            print('signature classes split by the observation: %s' % ('; '.join(mixed) if mixed else 'none (every class is all-match or all-miss)'))
    elif a.cmd == 'fit':
        import itertools
        ob = parse_set(a.observed); non = frozenset(range(64)) - ob; sids = {p: m.replay(p)[0] for p in range(64)}
        big = 1 << 30; flips = collections.OrderedDict()
        tsids = {}
        for p in range(64): m.replay(p); tsids[p] = dict(m.tsid)
        ties = collections.OrderedDict((k, [t[0] for t in v]) for k, v in m.ties.items())
        for tag, groups in (('dropped-web loads', m.meets), ('edge reloads', m.reloads), ('served in order', ties)):
            for t, grp in groups.items():
                for x, y in itertools.combinations(grp, 2):
                    if tag == 'served in order':
                        end = max(h for _, _, h in m.ties[t]); f = frozenset(p for p in range(64) if (tsids[p][end][x.idx] < tsids[p][end][y.idx]) != (tsids[0][end][x.idx] < tsids[0][end][y.idx]))
                        if f and f <= non: flips.setdefault(f, []).append('%s: %s#%x / %s#%x' % (tag, x.label(), x.tid, y.label(), y.tid))
                        continue
                    if x.sym == y.sym: continue
                    f = frozenset(p for p in range(64) if (sids[p].get(x.idx, big) < sids[p].get(y.idx, big)) != (sids[0].get(x.idx, big) < sids[0].get(y.idx, big)))
                    if f and f <= non: flips.setdefault(f, []).append('%s: %s#%x / %s#%x' % (tag, x.label(), x.tid, y.label(), y.tid))
        print('%d id-order pairs flip only at non-matching pads' % sum(len(v) for v in flips.values()))
        done = False
        for f, names in flips.items():
            if f == non:
                done = True; print('ONE decision explains the table (flips exactly at %s):' % ranges(f))
                for n_ in sorted(set(names))[:6]: print('   ' + n_)
        if not done:
            for f1, f2 in itertools.combinations(flips, 2):
                if f1 | f2 == non:
                    done = True; print('TWO decisions explain the table:')
                    for f in (f1, f2):
                        print('  flips at %s' % ranges(f))
                        for n_ in sorted(set(flips[f]))[:4]: print('     ' + n_)
                    break
        if not done: print('no one or two id-order pairs reproduce the observed pads (the residue is not, or not only, an id-ordered load order)')
    elif a.cmd == 'what':
        base = m.replay()[1]
        print('single-use constants/addresses of the function; removing one from the source:')
        for e in m.swept:
            print('  drop %-28s -> %s' % (e.label(), 'no id-ordered change' if m.replay(drop=(e.idx,))[1] == base else 'CHANGES an id-ordered order'))
        ch = [k for k in range(64) if m.replay(extra=(1000 * 64 + k,))[1] != base]
        print('adding one single-use constant in front of the body: changes for value mod 64 in {%s}; no change for the rest' % ranges(ch))
if __name__ == '__main__': main()
