#!/usr/bin/env python3
"""slotpack.py: VC6's frame layout (which symbols share a home, slot order, frame size) from the packer's inputs,
calibrated against our own compiles, and the facts a function's image layout needs (w3 r116; SLOTS.md,
slotmodel.py; W1's r91 pk2/pk3 replays promoted).

    slotpack.py replay J.json                       layout from a slotmodel trace dump (slotmodel.py trace --json J)
    slotpack.py diff A.json B.json                  packer inputs that differ between two dumps of one function:
                                                    symbols only on one side, counts, interference pairs
    slotpack.py corpus [--n N] [--seed K] [--units U,..] [--min-bytes 256] [--list F] [--lanes ..] [--out F.json]
                                                    trace N BYTE_EXACT functions (one per lane at a time) and check
                                                    the replay against the compiler's own offsets and frame total
    slotpack.py need UNIT 0xADDR [--src ALT.cpp] [--lane 25] [--json J] [--refs [SYM,..]]
                                                    our layout against the image homes (slotmodel's fe binding):
                                                    membership moves, order inversions with the key/walk facts that
                                                    remove them, frame size; --refs lists every counted reference
                                                    of the fact symbols (line, block, kept/rmw/folded/gone).
                                                    Image slots are grouped by home extent; a home inside a larger
                                                    symbol's extent off its top is a field read, not a home
                                                    (image_slots); a move no walk step makes is tried as one
                                                    interference pair (intf_search, census G9)
    slotpack.py ties UNIT 0xADDR [--src ALT.cpp] [--only SYM,..] [--json J]
                                                    tie groups (equal size and count) with each symbol's last
                                                    counted reference; ties --diff A.json B.json: flipped walk pairs
    slotpack.py symset TRACE.pkl.. [--sym S]        the packer's symbol set predicted from the allocation
                                                    (passmodel.memory_symbols on tracecorpus pickles) against the walk

The replay (slotmodel.replay) takes stack.c's memory symbols: size, reference count, kind (5 = parameter),
the flag-4 "interferes with everything" bit and the interference set the packer reads.  `replay` and `diff`
work on a dump, so they run in milliseconds; `corpus` and `need` trace (about 13 s per function, VC6TRACE_LANE
is set from --lanes / --lane).

What the inputs are, in allocator terms (the step that makes this independent of the packer trace): a memory
symbol is a named local, parameter or compiler temporary that keeps at least one counted stack reference after
register allocation, i.e. a web with a piece that is not served (passmodel: "not served"), an address-taken or
volatile local, a spill home (sym*: a temporary whose piece lost its register) or an EH/aggregate local.  Its
count is the number of stack references stack.c counts (deleted tuples included: slotmodel.carriers), and its
interference set is the overlap of those symbols' live ranges on the post-allocation tuples.  `diff` is the
tool for that step: compare a dump of ours with a dump of a variant, or with the counts slotmodel inverse
derives from the image.
"""
import sys, os, re, json, random, subprocess, collections, argparse, itertools
from concurrent.futures import ThreadPoolExecutor

H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import slotmodel as SM

ROOT = os.path.abspath(os.path.join(H, '../../../..'))
MAIN = os.environ.get('OPENSMACX_MAIN', '/home/fran6co/code/OpenSMACX')
SKIP_UNITS = ('src/jackal/caviar', 'libs/caviar/', 'libs/uv/')   # VC5 / separately built units


def load(path):
    J = json.load(open(path))
    S = J['syms']
    for s in S:
        s['intf'] = set(s['intf'])
    return S, J


def names(S):
    """index -> name, with ~k for the k-th symbol of a repeated name (occurrence order by index)"""
    c = collections.Counter(); N = {}
    for s in sorted(S, key=lambda s: s['idx']):
        c[s['name']] += 1
        N[s['idx']] = s['name'] + ('' if c[s['name']] == 1 else '~%d' % c[s['name']])
    return N


def layout(S, **kw):
    d = SM.replay(S, **kw)
    N = names(S)
    slots = [dict(off=sl.get('off', 'param'), size=sl.get('size'), count=sl.get('count'),
                  members=[N[m] for m in sl['members']]) for sl in d['slots']]
    return d, slots


def cmd_replay(a):
    S, J = load(a.json)
    d, slots = layout(S)
    print('total 0x%x frame 0x%x slots %d (parameters %d) sorted=%s undone=%s' % (
        d['total'], d['frame'], len(slots) - d['np'], d['np'], d['sorted'], d['undone']))
    for sl in slots:
        print('  %-7s size %-5s count %-4s %s' % (sl['off'], sl['size'], sl['count'], ' '.join(sl['members'])))
    tot = J.get('totals')
    if tot:
        print('traced total 0x%x: %s' % (tot[-1][0], 'equal' if tot[-1][0] == d['total'] else 'DIFFERS'))


def pairs(S, N):
    P = set()
    for s in S:
        for t in s['intf']:
            if t in N and N[t] != N[s['idx']]:
                P.add(tuple(sorted((N[s['idx']], N[t]))))
    return P


def cmd_diff(a):
    Sa, _ = load(a.a); Sb, _ = load(a.b)
    Na, Nb = names(Sa), names(Sb)
    ka = {Na[s['idx']]: s for s in Sa}; kb = {Nb[s['idx']]: s for s in Sb}
    print('only in A:', sorted(set(ka) - set(kb)))
    print('only in B:', sorted(set(kb) - set(ka)))
    for k in sorted(set(ka) & set(kb)):
        x, y = ka[k], kb[k]
        diffs = [f for f in ('size', 'count', 'kind', 'flag4') if x.get(f) != y.get(f)]
        if diffs:
            print('  %-24s %s' % (k, ' '.join('%s %s->%s' % (f, x.get(f), y.get(f)) for f in diffs)))
    Pa, Pb = pairs(Sa, Na), pairs(Sb, Nb)
    common = set(ka) & set(kb)
    print('interference only in A:', sorted(p for p in Pa - Pb if all(x in common for x in p)))
    print('interference only in B:', sorted(p for p in Pb - Pa if all(x in common for x in p)))
    da, sa = layout(Sa); db, sb = layout(Sb)
    mem = lambda sl: {tuple(sorted(x['members'])) for x in sl}
    print('layout: A total 0x%x, B total 0x%x; slots only in A %s; only in B %s' % (
        da['total'], db['total'], sorted(mem(sa) - mem(sb))[:12], sorted(mem(sb) - mem(sa))[:12]))


def exact_markers(units=None, min_bytes=0):
    out = []
    for dp, dn, fn in os.walk(os.path.join(ROOT, 'src')):
        for f in fn:
            if not f.endswith('.cpp'):
                continue
            p = os.path.join(dp, f); u = os.path.relpath(p, ROOT)
            if u.startswith(SKIP_UNITS) or (units and u not in units):
                continue
            for m in re.finditer(r'// ORIGINAL: 0x([0-9A-F]{8}) (\S+) 0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)([^\n]*)',
                                 open(p, encoding='latin-1').read()):
                if 'BYTE_EXACT' in m.group(5) and int(m.group(4), 16) - int(m.group(3), 16) >= min_bytes:
                    out.append((u, '0x' + m.group(1), m.group(2)))
    return sorted(out)


def check_one(job):
    lane, (unit, addr, sym) = job
    S = os.path.join(MAIN, '.opensmacx/work/vc6trace/l%d' % lane)
    env = dict(os.environ, VC6TRACE_LANE=str(lane))
    cmd = ['uv', 'run', 'python', SM.TRACE, S, unit, addr] + sum((['--hook', h] for h in SM.hooks()), [])
    err = ''
    import time
    t0 = time.time()
    tag = '%s/trace/%s_%s' % (S, os.path.splitext(os.path.basename(unit))[0], addr)
    for attempt in range(2):   # a failed trace is retried once (it has failed under load and passed alone)
        try:
            r = subprocess.run(cmd, capture_output=True, text=True, cwd=os.path.dirname(SM.TRACE), env=env, timeout=900)
        except subprocess.TimeoutExpired:
            return dict(unit=unit, addr=addr, sym=sym, error='timeout')
        out = r.stdout
        m = re.search(r'listing: (\S+)\s+raw log: (\S+)', out)
        if m:
            break
        # vc6trace's report can fail after the raw log is complete (an IndexError in schedsec on
        # call_off_vendetta): the packer events are in the log, so use it
        if os.path.exists(tag + '.log') and os.path.getmtime(tag + '.log') >= t0 and 'Traceback' in r.stderr:
            m = type('M', (), {'group': staticmethod(lambda k: (None, tag + '.asm', tag + '.log')[k])})()
            break
        err = (out[-200:] + ' | ' + r.stderr[-300:]).replace('\n', ' ')
    if not m:
        return dict(unit=unit, addr=addr, sym=sym, error='trace failed: ' + err)
    P = SM.parse_log(m.group(2))
    if not P['syms']:
        return dict(unit=unit, addr=addr, sym=sym, nsyms=0, ok=True, note='no memory symbols')
    kw = SM.opts(P); d = SM.replay(P['syms'], **kw)
    n, bad = SM.compare_ours(P, d)
    tot = P['totals'][-1][0] if P['totals'] else None
    return dict(unit=unit, addr=addr, sym=sym, nsyms=len(P['syms']), checked=n, bad=[str(b) for b in bad[:6]],
                total=tot, ptotal=d['total'], sorted=d['sorted'], undone=d['undone'],
                params=sum(1 for s in P['syms'] if s['kind'] == 5), flags=P['flags'],
                ok=not bad and tot == d['total'])


def cmd_corpus(a):
    units = set(a.units.split(',')) if a.units else None
    allm = exact_markers(units, a.min_bytes)
    random.Random(a.seed).shuffle(allm)
    sel = allm[:a.n]
    if a.list:   # 'unit addr' lines (a previous run's failures)
        want = {tuple(l.split()[:2]) for l in open(a.list) if l.strip()}
        sel = [m for m in exact_markers(None, 0) if (m[0], m[1]) in want]
    lanes = [int(x) for x in a.lanes.split(',')]
    res = []
    # one function per lane at a time: a lane's scratch directory is not shared
    with ThreadPoolExecutor(len(lanes)) as ex:
        for k in range(0, len(sel), len(lanes)):
            batch = list(zip(lanes, sel[k:k + len(lanes)]))
            for r in ex.map(check_one, batch):
                res.append(r)
                flag = 'ERR ' + r['error'][:80] if 'error' in r else ('ok  ' if r['ok'] else 'MISS')
                print('%s %s %s %-40s syms %s total %s/%s %s' % (
                    flag, r['unit'], r['addr'], r['sym'][:40], r.get('nsyms'), r.get('total'), r.get('ptotal'),
                    r.get('bad', '')), flush=True)
    good = [r for r in res if 'error' not in r]
    ok = sum(1 for r in good if r['ok'])
    big = [r for r in good if (r.get('total') or 0) > 0x80]
    print('reproduced %d of %d traced (%d errors); frames > 0x80: %d of %d; with parameter homes shared: %s' % (
        ok, len(good), len(res) - len(good), sum(1 for r in big if r['ok']), len(big),
        sum(1 for r in good if r.get('undone'))))
    if a.out:
        json.dump(res, open(a.out, 'w'), indent=1)


PHOMES = {}    # parameter name (no leading _) -> its home, from the listing (set by cmd_need)


def image_slots(syms, imgoff):
    """the image's slots from the bound homes: a slot is a run of overlapping home extents [off, off + size).  The
    packer puts every member of a slot at the slot's top (SM._align_down(top - size, size)), so a home inside a
    larger symbol's extent at any other offset cannot be a packing: the fe row that bound it reads a field of that
    symbol (draw_labs sym19 at -0x54 = `frame.right`: ours reloads a spilled temporary where the image reads the
    field), the symbol has no image home of its own on that evidence (census G9).
    -> ({idx: slot key (the slot's lowest offset; parameter homes: the home)}, [(idx, home, holder idx, field offset)])"""
    Sx = {s['idx']: s for s in syms}
    sz = lambda i: max(Sx[i]['size'], 1)
    fields = []
    for i, o in imgoff.items():
        if o > 0 or i not in Sx:
            continue
        for j, oj in imgoff.items():
            if j == i or oj > 0 or j not in Sx or sz(j) <= sz(i):
                continue
            if oj <= o and o + sz(i) <= oj + sz(j) and o != SM._align_down(oj + sz(j) - sz(i), sz(i)):
                fields.append((i, o, j, o - oj))
                break
    bad = {f[0] for f in fields}
    iv = sorted((o, o + sz(i), i) for i, o in imgoff.items() if i in Sx and i not in bad and o <= 0)
    key = {i: o for i, o in imgoff.items() if o > 0}
    cur_lo = cur_hi = None; grp = []
    for lo, hi, i in iv + [(None, None, None)]:
        if lo is None or cur_hi is None or lo >= cur_hi:
            for m in grp:
                key[m] = cur_lo
            grp = []; cur_lo, cur_hi = lo, hi
        else:
            cur_hi = max(cur_hi, hi)
        if i is not None:
            grp.append(i)
    return key, fields


def compare_layout(syms, d, imgoff, out=print):
    """our replayed layout `d` against image homes {idx: offset}: slots matched one to one by shared members
    (greedy, largest overlap first), then
      membership  symbols whose image home is not the home of their slot's partner, with the reason:
                  'interferes' (the image puts it with a symbol it interferes with in ours: a live range to
                  shorten), else 'packing' (it would fit: walk order, size or count)
      order       for frames <= 0x80 the slots are laid out in creation order (the walk order of each slot's
                  first member); above, by count*1000/size: the partner pairs whose order differs
      size        our total against the span of the bound image homes
    -> dict(moves, order, frame)"""
    N = names(syms); Sx = {s['idx']: s for s in syms}
    np_ = d['np']
    # parameter homes take part in membership (a local or spill home sharing a parameter's home: the packer's
    # first fit over the parameters, G8 battle_compute / process_message), not in the frame order
    ours = {i: (o if isinstance(o, int) else PHOMES.get(N[o[1]].lstrip('_'), o))
            for i, o in d['offs'].items()}
    slot_of = {}
    for k, sl in enumerate(d['slots']):
        for m in sl['members']:
            slot_of[m] = k
    # image slots by home extent (a 64-byte array at the top of an 80-byte slot shares it); a home that is a
    # field of a larger bound symbol is no home (image_slots)
    ikey, fields = image_slots(syms, imgoff)
    home = dict(imgoff)
    imgoff = {i: ikey[i] for i in imgoff if i in ikey}
    for i, o, j, rel in fields:
        out('  %-20s bound to %d inside %s\'s image home (+%d): not a packing position; the aligned image row '
            'reads that field, so %s has no image home on this evidence (the image keeps the value out of memory: '
            'a register or spill fact, not a slot fact)' % (N[i], o, N[j], rel, N[i]))
    oslots = collections.defaultdict(set); islots = collections.defaultdict(set)
    for i, o in imgoff.items():
        if i in slot_of:
            oslots[slot_of[i]].add(i); islots[o].add(i)
    # named symbols outweigh temporaries: two temporaries that swap partners must not move the named slots
    wt = lambda ms: sum(1 if N[m].startswith('sym') else 100 for m in ms)
    ov = sorted(((wt(oslots[k] & islots[o]), k, o) for k in oslots for o in islots), reverse=True)
    pk, po = {}, {}
    for n, k, o in ov:
        if n and k not in pk and o not in po:
            pk[k] = o; po[o] = k
    moves = []
    for i, o in sorted(imgoff.items(), key=lambda t: -t[1]):
        if i not in slot_of or pk.get(slot_of[i]) == o:
            continue
        mates = islots[o] - {i}
        bad = sorted(N[j] for j in mates if j in Sx[i]['intf'])
        moves.append((N[i], ours.get(i), sorted(N[j] for j in oslots[slot_of[i]] - {i}), home[i], sorted(N[j] for j in mates),
                      'interferes with ' + ','.join(bad) if bad else 'packing'))
    out('membership: %d of %d bound symbols in the partner slot; %d moves' % (
        len(imgoff) - len(moves), len(imgoff), len(moves)))
    for nm, oo, om, io, im, why in moves:
        out('  %-20s ours %-6s with %-34s image %-6s with %-34s %s' % (
            nm, oo, ','.join(om)[:34], io, ','.join(im)[:34], why))
    locs = d['slots']
    inv = []
    for k1, k2 in itertools.combinations(sorted(k for k in pk if k >= np_), 2):
        if (locs[k1]['off'] - locs[k2]['off']) * (pk[k1] - pk[k2]) < 0:
            inv.append((k1, k2))
    lab = lambda k: N[locs[k]['members'][0]]
    rule = 'count*1000/size (sorted)' if d['sorted'] else 'creation order (walk order of the first member)'
    nl = sum(1 for k in pk if k >= np_)
    out('order (%s): %d of %d partner pairs inverted' % (rule, len(inv), nl * (nl - 1) // 2))
    for k1, k2 in inv[:12]:
        s1, s2 = locs[k1], locs[k2]
        out('  %-20s ours %-6s image %-6s key %-5d | %-20s ours %-6s image %-6s key %d' % (
            lab(k1), s1['off'], pk[k1], s1['count'] * 1000 // max(s1['size'], 1),
            lab(k2), s2['off'], pk[k2], s2['count'] * 1000 // max(s2['size'], 1)))
    keyfix = []
    if d['sorted'] and inv:
        # the image's order of the partner slots (nearest ebp first) must be descending in count*1000/size; the
        # slots off the longest non-increasing run are the ones whose count must change, each into the key
        # interval its image neighbours on that run leave (equal keys: quicksort is unstable, the pivot decides)
        seq = sorted((k for k in pk if k >= np_), key=lambda k: -pk[k])
        key = lambda k: locs[k]['count'] * 1000 // max(locs[k]['size'], 1)
        best = [1] * len(seq); prev = [-1] * len(seq)
        for j in range(len(seq)):
            for i in range(j):
                if key(seq[i]) >= key(seq[j]) and best[i] + 1 > best[j]:
                    best[j] = best[i] + 1; prev[j] = i
        j = max(range(len(seq)), key=lambda j: best[j]); run = set()
        while j >= 0:
            run.add(seq[j]); j = prev[j]
        for p, k in enumerate(seq):
            if k in run:
                continue
            hi = next((key(seq[q]) for q in range(p - 1, -1, -1) if seq[q] in run), None)
            lo_k = next((key(seq[q]) for q in range(p + 1, len(seq)) if seq[q] in run), 0)
            sz = locs[k]['size']
            cmin = -(-lo_k * sz // 1000); cmax = ((hi + 1) * sz - 1) // 1000 if hi is not None else None
            keyfix.append((lab(k), locs[k]['count'], sz, key(k), lo_k, hi, cmin, cmax))
        out('  key facts: %d slots off the image order (count needed so count*1000/size falls between its image '
            'neighbours):' % len(keyfix))
        for nm, c, sz, k, lo_k, hi, cmin, cmax in keyfix:
            out('    %-20s count %-3d size %-4d key %-5d -> key in [%d, %s]: count %d..%s' % (
                nm, c, sz, k, lo_k, hi if hi is not None else 'inf', cmin, cmax if cmax is not None else 'inf'))
    lo = min(imgoff.values()) if imgoff else 0
    out('frame: ours total 0x%x (lowest slot %s); lowest bound image home %s' % (
        d['total'], min((o for o in ours.values() if isinstance(o, int)), default=None), lo))
    return dict(moves=moves, order=inv, keyfix=keyfix, frame=(d['total'], lo),
                fields=[(N[i], o, N[j], rel) for i, o, j, rel in fields])


def nmoves(syms, d, imgoff):
    """membership moves first, then order inversions"""
    r = compare_layout(syms, d, imgoff, out=lambda *x: None)
    return len(r['moves']) * 10000 + len(r['order'])


def walk_search(syms, kw, imgoff, steps=12, out=print):
    """greedy over the walk order: move one local (same size) to another position, keep the move that leaves the
    fewest membership moves; each kept step is a walk-order fact, printed with the count that gives it
    (the walk is size ascending, count descending, earlier last reference first)"""
    N = names(syms); Sx = {s['idx']: s for s in syms}
    cur = [s['idx'] for s in syms]
    best_n = nmoves(syms, SM.replay(syms, order=cur, **kw), imgoff)
    fmt = lambda n: '%d moves, %d inversions' % divmod(n, 10000)
    out('walk-order search: %s with the traced walk' % fmt(best_n))
    for _ in range(steps):
        best = None
        loc = [i for i in cur if Sx[i]['kind'] != 5]
        xs = loc
        if len(loc) > 60:   # large frame (base_build 184 symbols): move only the symbols of the current
            # membership moves; all pairs would be ~33k packer replays per step
            mv = {r[0] for r in compare_layout(syms, SM.replay(syms, order=cur, **kw), imgoff, out=lambda *q: None)['moves']}
            xs = [i for i in loc if N[i] in mv]
        for x in xs:
            for y in loc:
                if x == y or Sx[x]['size'] != Sx[y]['size']:
                    continue
                o = list(cur); o.remove(x); o.insert(o.index(y), x)
                n = nmoves(syms, SM.replay(syms, order=o, **kw), imgoff)
                # among equal results prefer the smallest count change (0: a tie between equal counts)
                p0, p1 = cur.index(x), o.index(x)
                over = cur[p1:p0] if p1 < p0 else cur[p0 + 1:p1 + 1]
                cost = max(abs(Sx[z]['count'] - Sx[x]['count']) for z in over) if over else 0
                if best is None or (n, cost) < best[0]:
                    best = ((n, cost), x, y, o)
        if best is None or best[0][0] >= best_n:
            break
        prev = cur
        (best_n, _), x, y, cur = best
        # the symbols x jumps over, and the count x needs to sit there (walk: count descending, ties by the
        # earlier last reference)
        p0, p1 = prev.index(x), cur.index(x)
        over = prev[p1:p0] if p1 < p0 else prev[p0 + 1:p1 + 1]
        cs = [Sx[z]['count'] for z in over]; cx = Sx[x]['count']
        if p1 < p0:
            need = max(cs); how = 'earlier: count %d -> %s' % (cx, '%d (tie: the earlier last reference)' % need
                                                                if cx >= need else '>= %d' % need)
        else:
            need = min(cs); how = 'later: count %d -> %s' % (cx, '%d (tie: the later last reference)' % need
                                                              if cx <= need else '<= %d' % need)
        out('  %s %s, past %s: %s left' % (N[x], how, ','.join(N[z] for z in over)[:60], fmt(best_n)))
        if best_n == 0:
            break
    return best_n, cur


def _with_intf(syms, a, b, on):
    S = []
    for s in syms:
        t = dict(s, intf=set(s['intf']))
        if s['idx'] == a:
            (t['intf'].add if on else t['intf'].discard)(b)
        if s['idx'] == b:
            (t['intf'].add if on else t['intf'].discard)(a)
        S.append(t)
    return S


def intf_search(syms, kw, imgoff, moves, out=print):
    """census G9: a membership move the walk cannot make (no single walk move lowers the moves) is tried as an
    interference change: the moved symbol interfering with each of its slot mates in ours (it then cannot join
    them), or no longer interfering with its image mates.  The packer reads interference from memory definitions
    only (BACKEND 90.23), so an added pair is a live range in memory that must overlap: one of the two is stored
    while the other is still read from its home later (draw_tech `fake_vehicle` - `rect`: the image reads rect
    from [ebp+0xc] after fake_vehicle's store, ours keeps rect in a register there).
    -> [(x, y, 'add'|'drop', moves, inversions)]"""
    N = names(syms); byname = {v: k for k, v in N.items()}
    base = nmoves(syms, SM.replay(syms, **kw), imgoff)
    facts = []
    for nm, _, omates, _, imates, _ in moves:
        x = byname.get(nm)
        if x is None:
            continue
        for ys, on in ((omates, True), (imates, False)):
            for ym in ys:
                y = byname.get(ym)
                if y is None or (y in next(s for s in syms if s['idx'] == x)['intf']) == on:
                    continue
                S2 = _with_intf(syms, x, y, on)
                n = nmoves(S2, SM.replay(S2, **kw), imgoff)
                if n < base:
                    facts.append((nm, ym, 'add' if on else 'drop') + divmod(n, 10000))
    out('interference search: %d single pair change(s) lower the moves' % len(facts))
    for x, y, how, m, i in facts:
        out('  %s %s - %s: %d moves, %d inversions left' % (how, x, y, m, i))
    return facts


def intf_reading(syms, rv, facts, out=print):
    """per interference fact, where the two memory ranges are in ours (counted references, listing lines): an added
    pair needs one symbol stored inside the other's memory range, i.e. a memory reference of the other after it"""
    N = names(syms); byname = {v: k for k, v in N.items()}
    for x, y, how, _, _ in facts:
        rx = rv.get(byname[x], []); ry = rv.get(byname[y], [])
        lx = sorted({r['lst'] for r in rx if r['lst']}); ly = sorted({r['lst'] for r in ry if r['lst']})
        px = [r['pos'] for r in rx]; py = [r['pos'] for r in ry]
        if how == 'add' and px and py and min(py) < min(px):
            # y is in memory before x is: its memory range has to reach x's store
            out('  %s %s - %s: ours %s at L%s, %s at L%s (all before); the image needs %s read from its home after %s '
                'is stored: %s kept in memory (not in a register) over %s\'s range, a register fact on %s' % (
                    how, x, y, x, ','.join(map(str, lx)) or '-', y, ','.join(map(str, ly)) or '-', y, x, y, x, y))
        elif how == 'add':
            out('  %s %s - %s: ours %s at L%s, %s at L%s (after it): %s\'s memory range would have to reach %s\'s; '
                'weak (no range extension of %s gives it)' % (how, x, y, x, ','.join(map(str, lx)) or '-', y,
                                                              ','.join(map(str, ly)) or '-', x, y, y))
        else:
            out('  %s %s - %s: ours %s at L%s, %s at L%s; the image needs their memory ranges apart' % (
                how, x, y, x, ','.join(map(str, lx)) or '-', y, ','.join(map(str, ly)) or '-'))


def cmd_need(a):
    """trace our function on one lane, bind the image homes on fe rows (slotmodel), compare the layouts"""
    S = os.path.join(MAIN, '.opensmacx/work/vc6trace/l%d' % a.lane)
    os.environ['VC6TRACE_LANE'] = str(a.lane)
    out, asm, log = SM.run_trace(S, a.unit, a.addr, a.src)
    P = SM.parse_log(log); syms = P['syms']; kw = SM.opts(P); d = SM.replay(syms, **kw)
    fe = log.replace('.log', '.fe')
    r = subprocess.run(['uv', 'run', 'python', os.path.join(ROOT, 'recovery/tools/fe.py'), a.unit, a.addr, '--all'] +
                       (['--src', a.src] if a.src else []), capture_output=True, text=True, cwd=ROOT,
                       env=dict(os.environ, FE_PFX_BASE=str(a.lane), FE_JOBS='1'))
    open(fe, 'w').write(r.stdout)
    fsym = re.search(r'^FE \S+ (\S+)', r.stdout, re.M).group(1)
    procs = [m.group(1) for m in re.finditer(r'^(\S+)\s+PROC', open(asm, errors='replace').read(), re.M)]
    full = [p for p in procs if p.startswith(fsym)]
    if fsym not in procs and len(full) == 1:
        fsym = full[0]
    lo_ = SM.listing_offsets(asm, fsym)
    img, lines = SM.image_offsets(fe, asm, fsym, lo_)
    homes = SM.param_homes(asm, fsym)
    PHOMES.update({k.lstrip('_'): v for k, v in homes.items()})
    # bind with the parameter homes resolved, so a local or temporary sharing a parameter's home binds by its
    # listing offset (positive); the replays below keep the ('param', p) form
    dr = SM.resolve_params(dict(d, offs=dict(d['offs'])), syms, homes)
    target, _ = SM.bind(img, lines, lo_, syms, dr, SM.symlines(log, asm, fsym))
    imgoff = {k: v.most_common(1)[0][0] for k, v in target.items()}
    two = {k: dict(v) for k, v in target.items() if len(v) > 1}
    print('%s %s: %d memory symbols, %d bound to an image home%s' % (
        a.unit, a.addr, len(syms), len(imgoff), ('; two image homes: %s' % {names(syms)[k]: v for k, v in two.items()})
        if two else ''))
    res = compare_layout(syms, d, imgoff)
    if res['keyfix']:
        # apply each key fact at its lowest count (on the slot's first member, walk order kept) and re-sort
        N = names(syms); byname = {v: k for k, v in N.items()}
        cnt = {byname[nm]: next(x['count'] for x in syms if x['idx'] == byname[nm]) + (cmin - c)
               for nm, c, sz, k, lo_k, hi, cmin, cmax in res['keyfix']}
        syms2 = [dict(x, count=cnt.get(x['idx'], x['count'])) for x in syms]
        d2 = SM.replay(syms2, order=[x['idx'] for x in syms], **kw)
        r2 = compare_layout(syms2, d2, imgoff, out=lambda *x: None)
        print('with the key facts applied (walk kept): %d inversions left%s' % (
            len(r2['order']), ' (equal keys: the quicksort pivot order)' if r2['order'] and not r2['keyfix'] else ''))
        res['after_keys'] = len(r2['order'])
        if r2['order'] and not res['moves']:
            print('pre-sort slot order (the pivot order of equal keys follows creation order):')
            left, _ = walk_search(syms2, kw, imgoff)
            res['walk_left'] = left
    if res['moves']:
        print()
        left, _ = walk_search(syms, kw, imgoff)
        res['walk_left'] = left
        if left >= 10000:
            print()
            res['intf'] = intf_search(syms, kw, imgoff, res['moves'])
            if res['intf']:
                intf_reading(syms, ref_view(log, asm, fsym, syms), res['intf'])
    # count-only differences: every frame offset (locals, spill homes, parameter homes) whose image row count
    # differs from ours, bound by reference pattern on the fe rows (census gap G8)
    print()
    cv = count_view(fe, asm, fsym, lo_)
    print_counts(cv)
    res['counts'] = count_facts(cv)
    for f in res['counts']:
        print('  count fact %+#x [%s]: %s' % (f['off'], f['kind'], f['need']))
    if a.refs is not None:
        N = names(syms)
        # a key fact is a slot's count, the sum of its members' counts: list every member of that slot
        mates = {}
        for sl in d['slots']:
            mem = [N[m] for m in sl['members']]
            for nm in mem:
                mates[nm] = mem
        want = set(a.refs.split(',')) if a.refs else {x[0] for x in res['moves']}
        if not a.refs and not res['moves'] and not res['keyfix']:
            # no layout fact: list the members of the count-fact slots (named; a temporary by our offset)
            offs = {f['off'] for f in res['counts']}
            for s_ in syms:
                o = d['offs'].get(s_['idx'])
                if o in offs or any(s_['name'].lstrip('_') in f['names'] for f in res['counts']):
                    want.add(N[s_['idx']])
        need = {}
        for x in res['keyfix']:
            if a.refs and x[0] not in want:
                continue
            mem = mates.get(x[0], [x[0]])
            want |= set(mem)
            print('slot of %s: members %s, slot count %d; the key fact needs %s (slot count %s..%s)' % (
                x[0], ', '.join(mem), x[1], '%+d' % (x[6] - x[1]) if x[6] is not None else 'None',
                x[6], 'inf' if x[7] is None else x[7]))
        print()
        print_refs(syms, ref_view(log, asm, fsym, syms), want, need)
    if a.json:
        json.dump(dict(unit=a.unit, addr=a.addr, nsyms=len(syms), bound=len(imgoff), two=len(two),
                       moves=res['moves'], counts=res['counts'], walk_left=res.get('walk_left', 0), order=len(res['order']), keyfix=res['keyfix'], after_keys=res.get('after_keys'), frame=res['frame'], sorted=d['sorted'],
                       fields=res.get('fields', []), intf=res.get('intf', [])),
                  open(a.json, 'w'))


def Sx_idx(N, name):
    for i, n in N.items():
        if n == name:
            return i


def symset(tr):
    """the packer's symbol set predicted from the allocation (passmodel.memory_symbols): a candidate is a memory
    symbol when it has no pieces (address-taken, aggregate, never weighted), when one of its pieces is not in a
    register, or when its last pass references a block that no register piece of it covers.
    -> {name: (predicted, in the traced walk, kind, reason)}; constants and globals are left out"""
    import passmodel as PM
    M = PM.memory_symbols(tr)
    refb = collections.defaultdict(set)
    for x in tr['blocks']:
        R = x['refs']
        for lab, rs in (R.items() if isinstance(R, dict) else R):
            if any(r[2] != 355 for r in rs):   # 355: the boundary note, not a reference
                refb[(x['npass'], lab.split('#')[0])].add(x['num'])
    out = {}
    for n, d in M.items():
        if d['kind'] == 'const' or n.startswith(('?', '__imp')):
            continue
        regp = [p for p in d['pieces'] if p['fate'] in PM.ORDER]
        if not d['pieces']:
            pred, why = True, 'no pieces'
        else:
            np_ = max(p['epoch'] for p in d['pieces']) + 1
            cov = set().union(*[set(p['mblocks']) for p in regp]) if regp else set()
            unc = (refb.get((np_, n)) or set()) - cov
            pred = bool(unc) or len(regp) < len(d['pieces'])
            why = 'uncovered blocks %s' % sorted(unc)[:4] if unc else ('a piece not in a register' if pred else 'covered')
        out[n] = (pred, bool(d['walk']), d['kind'], why)
    return out


def cmd_symset(a):
    import pickle
    C = collections.Counter(); bad = []
    for f in a.pkl:
        T = pickle.load(open(f, 'rb'))
        for fn, tr in T.items():
            if a.sym and a.sym not in fn or not tr.get('served'):
                continue
            for n, (p, w, k, why) in symset(tr).items():
                C[(k, p, w)] += 1
                if p != w:
                    bad.append((fn, n, k, p, w, why))
    ok = sum(v for (k, p, w), v in C.items() if p == w)
    print('memory symbols predicted from the allocation: %d of %d candidates agree with the traced walk' % (ok, sum(C.values())))
    for (k, p, w), v in sorted(C.items(), key=str):
        print('  %-6s predicted %-5s traced %-5s %d' % (k, p, w, v))
    for fn, n, k, p, w, why in bad[:a.show]:
        print('  miss %-40s %-20s %-6s predicted %s traced %s (%s)' % (fn[:40], n, k, p, w, why))


def tie_view(log, asm, fsym, syms):
    """per memory symbol: count, walk position, and every counted reference in stack.c's stream order (the
    pre-scheduling tuple order the walk tie reads), each as (stream position, block, source line, emitted listing
    line or None); the last one decides ties among equal size and count (0x35188: the earlier finisher first)"""
    sys.path.insert(0, os.path.dirname(SM.TRACE))
    import vc6trace as V
    ev = V.parse(log); lt = {}
    lst = dict(lines=V.listing_lines(asm, fsym, lt), text=lt)
    tmap, _ = V.emission(ev, lst)
    refs = collections.defaultdict(list)
    for q, (n, v) in enumerate(ev):
        if n != 'stkref' or len(v) < 6:
            continue
        w = tmap.get(v[5])
        ll, st, it = None, '', ''
        if w is not None and w.get('off') is not None:
            ll, st = lst['lines'].get(w['off'], (None, ''))
            it = lt.get(w['off'], '')
        src = (v[6] + 1) if len(v) > 6 and isinstance(v[6], int) else None
        refs[v[0]].append((q, (v[3] or 0) & 0xffff, src, ll, st, it))
    N = names(syms); out = []; seen = collections.Counter()
    for pos, s in enumerate(syms):
        r = refs.get(s['sym'], [])
        # a temporary's identity across spellings: the source text of its first emitted reference (sym numbers
        # follow creation order and shift when a statement moves)
        key = N[s['idx']]
        if key.startswith('sym'):
            k0 = 'tmp@' + _value_of(r, lt)
            seen[k0] += 1
            key = k0 + ('' if seen[k0] == 1 else ' #%d' % seen[k0])
        out.append(dict(name=N[s['idx']], key=key, size=s['size'], count=s['count'], kind=s['kind'], walk=pos,
                        refs=r, last=r[-1] if r else None))
    return out


def ref_view(log, asm, fsym, syms):
    """{symbol index: [reference]} for every memory symbol: each counted stack reference (stack.c's stkref, the count
    the frame sort and the walk read; one count each, an RMW instruction counts twice) in stack.c's stream order, as
    dict(pos, blk, line (function-relative tuple line + 1), lst (listing source line of the emitted instruction, or
    of the last emitted one before it for a reference with none), cls, text). cls as slotmodel.carriers: kept (an
    instruction names it), rmw (the second count of a read-modify-write), folded (tuple gone, block emitted: a load
    the peephole folded into its user), gone (the whole block is gone: a cross-jumped or deleted copy). A folded or
    gone reference counts with no instruction of its own (w7 r1)."""
    sys.path.insert(0, os.path.dirname(SM.TRACE))
    import vc6trace as V
    ev = V.parse(log); lt = {}
    lst = dict(lines=V.listing_lines(asm, fsym, lt), text=lt)
    tmap, _ = V.emission(ev, lst)
    eblk = {w['blk'] for w in tmap.values()}
    bysym = {s['sym']: s['idx'] for s in syms}
    res = collections.defaultdict(list); last = 0; prev = None
    for q, (n, v) in enumerate(ev):
        if n != 'stkref' or len(v) < 6:
            continue
        b = ((v[6] if len(v) > 6 and v[6] is not None else v[3]) or 0) & 0xffff
        w = tmap.get(v[5]); text = ''
        if w is not None and w.get('off') is not None:
            last = lst['lines'].get(w['off'], (0, ''))[0]
            text = lt.get(w['off'], '')
            m = re.match(r'(\w+)\s+(?:DWORD|WORD|BYTE) PTR (\S+)', w.get('text', '') or text)
            cls = 'rmw' if (v[0], v[5]) == prev and m and m.group(1) in V.RMW else 'kept'
        else:
            cls = 'folded' if b in eblk else 'gone'
        prev = (v[0], v[5])
        src = (v[6] + 1) if len(v) > 6 and isinstance(v[6], int) else None
        if v[0] in bysym:
            res[bysym[v[0]]].append(dict(pos=q, blk=(v[3] or 0) & 0xffff, line=src, lst=last, cls=cls, text=text))
    return res


def print_refs(syms, rv, want, need=None, out=print):
    """per wanted symbol: its count, the counted references grouped by listing line, and for a key fact how many
    references the fact removes (or adds) and which of them carry no instruction (folded / gone: the cheapest
    to lose, a source change that drops a deleted copy or a folded load)"""
    N = names(syms)
    for s in sorted(syms, key=lambda s: s['idx']):
        nm = N[s['idx']]
        if nm not in want:
            continue
        r = rv.get(s['idx'], [])
        d = (need or {}).get(nm)
        out('refs %s: count %d, %d counted references traced%s' % (
            nm, s['count'], len(r), '' if d is None else '; the key fact needs %+d (count %d..%d)' % (
                d[0] - s['count'], d[0], d[1])))
        g = collections.OrderedDict()
        for x in r:
            g.setdefault((x['lst'], x['cls']), []).append(x)
        for (ll, cls), xs in g.items():
            out('  L%-6s %-6s x%-2d blocks %s  %s' % (ll, cls, len(xs), ','.join(sorted({'b%d' % x['blk'] for x in xs})),
                                                   '; '.join(sorted({x['text'] for x in xs if x['text']}))[:90]))
        cheap = [x for x in r if x['cls'] in ('folded', 'gone')]
        if cheap:
            out('  no-instruction references: %d (%s)' % (len(cheap), ', '.join(
                '%s b%d L%s' % (x['cls'], x['blk'], x['lst']) for x in cheap)))



REGS = r'\b(e?[abcd]x|e?[sd]i|[abcd][lh])\b'


FEOP = re.compile(r'\[ebp ([-+]) (0x[0-9a-f]+|[0-9]+)\]')


def _feslots(t):
    return [int(v, 0) * (-1 if s == '-' else 1) for s, v in FEOP.findall(t)]


def count_view(fe, asm, fsym, loffs):
    """the slot rung's count differences bound by reference pattern (w7b, census gap G8).  rungs.py's slot rung
    compares, per frame offset (locals, spill homes and parameter homes alike), the number of instructions that
    name it; slotpack's membership/order view binds only symbols whose rows fe pairs one to one, so a slot whose
    image rows hold another value, or that one side reloads where the other keeps a register, is never bound.
    Here every fe row is walked once; per offset each image row naming it is paired with ours on the same aligned
    row.  A row naming the offset on one side only is a difference, classed by what the other side has there:
      reg     the same instruction with a register in the slot's place: the value is in memory on one side and
              in a register on the other (a register-rung fact: which piece is unserved / spilled)
      other   another instruction (a different value or shape on that row)
      none    no instruction (a reference the other side does not have: a store or reload the other side omits)
    Each difference carries our source line (of our instruction, or of the last of ours before it) and, for a
    store, the value stored: the nearest earlier instruction on that side writing the stored register.
    -> [dict(off, names, img, ours, rows=[(side, cls, line, text, other)], value={side: [values]})]"""
    ins = SM.listing_rows(asm, fsym)
    names = collections.defaultdict(set)
    for k, o in loffs.items():
        names[o].add(k.split('$')[0].lstrip('_'))
    rows = []; last = None
    for l in open(fe):
        if '|' not in l:
            continue
        a, b = l[2:].split('|', 1)
        ma = re.match(r'\s*([0-9a-f]+)\s+(.*?)\s*$', a); mb = re.match(r'\s*([0-9a-f]+)\s+(.*?)\s*$', b)
        if mb:
            last = int(mb.group(1), 16)
        rows.append((int(ma.group(1), 16) if ma else None, ma.group(2) if ma else '', int(mb.group(1), 16) if mb else None,
                     mb.group(2) if mb else '', last))
    ci = collections.Counter(); co = collections.Counter()
    for ia, ta, ob, tb, lo in rows:
        for k in _feslots(ta):
            ci[k] += 1
        for k in _feslots(tb):
            co[k] += 1
    line_of = lambda o: ins.get(o, ('', None))[1] if o is not None else None

    def stored(side, j, reg):
        """the instruction before row j on `side` that writes reg (registers masked), or None"""
        for q in range(j - 1, max(j - 40, -1), -1):
            t = rows[q][1] if side == 'img' else rows[q][3]
            if re.match(r'\w+\s+%s\b' % reg, t) and not t.startswith(('cmp', 'test', 'push')):
                return t
        return None
    res = []
    for k in sorted(set(ci) | set(co)):
        if ci[k] == co[k]:
            continue
        diff = []; val = collections.defaultdict(list)
        for j, (ia, ta, ob, tb, lo) in enumerate(rows):
            si, so = k in _feslots(ta), k in _feslots(tb)
            if si == so:
                continue
            side, t, u = ('img', ta, tb) if si else ('ours', tb, ta)
            if not u:
                cls = 'none'
            elif _feslots(u):
                cls = 'slot:%+#x' % _feslots(u)[0]
            else:
                pat = re.escape(FEOP.sub('@', t)).replace('@', r'(?:\w+|\[[^\]]*\])')
                cls = 'reg' if re.fullmatch(re.sub(r'(?:dword|word|byte) ptr ', '', pat), re.sub(r'(?:dword|word|byte) ptr ', '', u)) \
                    or t.split()[0] == u.split()[0] else 'other'
            m = re.match(r'mov\s+(?:dword|word|byte) ptr \[ebp [-+] \w+\], (\w+)$', t)
            if m:
                v = stored(side, j, m.group(1))
                if v:
                    val[side].append(v)
            diff.append((side, cls, line_of(ob if side == 'ours' else lo), t, u, ia, ob))
        res.append(dict(off=k, names=sorted(names.get(k, ())), img=ci[k], ours=co[k], rows=diff, value=dict(val)))
    return res


def print_counts(cv, out=print):
    """count_view per offset: the differing rows grouped by side, class and our source line"""
    out('count differences (rows naming a frame offset, image vs ours): %d offsets' % len(cv))
    for c in cv:
        out('  %+#x {%s}: image %d, ours %d' % (c['off'], ','.join(c['names']) or '-', c['img'], c['ours']))
        g = collections.OrderedDict()
        for side, cls, ln, t, u, ia, ob in c['rows']:
            g.setdefault((side, cls, ln), []).append((t, u, ia, ob))
        for (side, cls, ln), xs in g.items():
            out('    %-4s %-5s L%-6s x%-2d %s' % (side, cls, ln, len(xs), '; '.join(
                '%s%s [%s]' % (('%x ' % ia) if ia else '', t, u or '-') for t, u, ia, ob in xs[:3])[:150]))
        for side, vs in c['value'].items():
            out('    %s stores here: %s' % (side, '; '.join(sorted(set(vs)))[:150]))


def count_facts(cv):
    """one fact per differing offset: 'reg' rows on both sides with the same lines = the slot holds another value
    in the image (a spill-home swap: which piece loses its register); 'reg' rows on one side only = the slot's
    value is in memory on that side over those lines (an unserved piece); 'none' rows only = references one side
    lacks (a count fact: a store / reload that the source adds or drops)"""
    F = []
    for c in cv:
        by = collections.defaultdict(lambda: collections.Counter())
        lines = collections.defaultdict(set)
        for side, cls, ln, t, u, ia, ob in c['rows']:
            by[side][cls] += 1; lines[side].add(ln)
        kinds = {cls for s in by for cls in by[s]}
        other = sorted({k[5:] for k in kinds if k.startswith('slot:')})
        if other:
            kind = 'other home'
            need = '{%s} and %s trade references at L%s: one side reads the value from another home (a copy with a home of its own on one side, or a spill-home swap)%s' % (
                ','.join(c['names']) or '%+#x' % c['off'], ','.join(other),
                ','.join(str(x) for x in sorted(x for x in lines['img'] | lines['ours'] if x)),
                '; image stores here: %s' % '; '.join(sorted(set(c['value']['img']))) if c['value'].get('img') else '')
        elif by['img'] and by['ours'] and (c['value'].get('img') or c['value'].get('ours')) and \
                set(c['value'].get('img', ())) != set(c['value'].get('ours', ())):
            kind = 'spill swap'
            need = 'the image spills %s here where ours spills %s (L%s): a register fact, which piece loses its register' % (
                '/'.join(sorted(set(c['value'].get('img', ['?'])))), '/'.join(sorted(set(c['value'].get('ours', ['?'])))),
                ','.join(str(x) for x in sorted(x for x in lines['img'] | lines['ours'] if x)))
        elif kinds <= {'reg'} or (by[max(by, key=lambda s: sum(by[s].values()))]['reg'] > 0 and 'none' not in kinds):
            more = 'img' if c['img'] > c['ours'] else 'ours'
            kind = 'in memory'
            need = '%s keeps {%s} in memory at L%s where %s has a register: %+d reloads/stores (a register fact: deltasearch target =mem)' % (
                'the image' if more == 'img' else 'ours', ','.join(c['names']) or '%+#x' % c['off'],
                ','.join(str(x) for x in sorted(x for x in lines[more] if x)), 'ours' if more == 'img' else 'the image',
                c['img'] - c['ours'])
        else:
            kind = 'count'
            need = '{%s}: references %d -> %d (rows on one side only at L%s img / L%s ours)' % (
                ','.join(c['names']) or '%+#x' % c['off'], c['ours'], c['img'],
                ','.join(str(x) for x in sorted(x for x in lines['img'] if x)) or '-',
                ','.join(str(x) for x in sorted(x for x in lines['ours'] if x)) or '-')
        f = dict(off=c['off'], names=c['names'], img=c['img'], ours=c['ours'], kind=kind, need=need)
        if kind == 'in memory':
            # G8 (sm r1): the fact as a deltasearch target. The side with more references keeps the value in memory
            # over `lines`; the other side's register comes from the paired row's operand in the slot's place.
            f['side'] = more
            f['lines'] = sorted(x for x in lines[more] if x)
            regs = collections.Counter()
            for side, cls, ln, t, u, ia, ob in c['rows']:
                if side == more and cls == 'reg':
                    r_ = _slot_reg(t, u)
                    if r_:
                        regs[r_] += 1
            f['reg'] = regs.most_common(1)[0][0] if regs else None
        F.append(f)
    return F


def _slot_reg(mem_text, reg_text):
    """the register that stands where the [ebp+d] operand stands: `cmp dword ptr [ebp + 0x1c], 6` against
    `cmp ebx, 6` gives ebx"""
    def ops(t):
        t = (t or '').strip()
        mn, _, rest = t.partition(' ')
        return mn, [o.strip() for o in rest.split(',')] if rest else []
    m1, o1 = ops(mem_text); m2, o2 = ops(reg_text)
    if m1 != m2 or len(o1) != len(o2):
        return None
    for a, b in zip(o1, o2):
        if '[ebp' in a and re.match(r'^e?[a-d]x$|^e?[sd]i$|^[a-d][lh]$', b):
            return b if b.startswith('e') or len(b) == 2 and b[1] in 'lh' else 'e' + b
    return None


def _value_of(r, lt):
    """what a temporary holds, independent of spelling and register choice: for its first emitted store
    (`mov $T[ebp], reg`) the nearest earlier instruction that writes that register, registers masked; else the
    first emitted reference's own text, masked"""
    offs = sorted(lt)
    for x in r:
        it = x[5]
        m = re.match(r'mov\s+DWORD PTR [^,]*\[ebp\],\s*(\w+)$', it or '')
        if not m:
            continue
        reg = m.group(1)
        off = next((o for o in offs if lt[o] == it), None)
        if off is None:
            continue
        for o in reversed([o for o in offs if o < off]):
            t = lt[o]
            if re.match(r'\w+\s+%s\b' % reg, t):
                return re.sub(REGS, 'r', re.sub(r'\$T\d+', '$T', t))
        break
    first = next((x for x in r if x[5]), None)
    return re.sub(REGS, 'r', re.sub(r'\$T\d+', '$T', first[5])) if first else '?'


def _tie_groups(view):
    g = collections.OrderedDict()
    for t in view:
        if t['kind'] != 5:
            g.setdefault((t['size'], t['count']), []).append(t)
    return [v for v in g.values() if len(v) > 1]


def _fmt_last(t):
    l = t['last']
    if not l:
        return 'no reference'
    return 'pos %-6d b%-4d src L%-5s %s' % (l[0], l[1], l[2], ('listing %d' % l[3]) if l[3] else 'not emitted')


def cmd_ties(a):
    if a.diff:
        A = json.load(open(a.diff[0])); B = json.load(open(a.diff[1]))
        wa = {t['key']: t for t in A}; wb = {t['key']: t for t in B}
        order = lambda V: [t['key'] for t in V if t['kind'] != 5]
        oa, ob = order(A), order(B)
        flips = [(x, y) for i, x in enumerate(oa) for y in oa[i + 1:]
                 if x in ob and y in ob and ob.index(x) > ob.index(y)]
        print('walk pairs flipped A -> B: %d' % len(flips))
        for x, y in flips[:30]:
            print('  %s (%s) / %s (%s): A counts %s,%s  B counts %s,%s%s' % (
                x[:50], wa[x]['name'], y[:50], wa[y]['name'], wa[x]['count'], wa[y]['count'], wb[x]['count'], wb[y]['count'],
                '   (tie: last reference)' if wa[x]['count'] == wa[y]['count'] and wb[x]['count'] == wb[y]['count'] else ''))
        only = sorted(set(wa) ^ set(wb))
        if only:
            print('symbols on one side only: %s' % only)
        return
    S = os.path.join(MAIN, '.opensmacx/work/vc6trace/l%d' % a.lane)
    os.environ['VC6TRACE_LANE'] = str(a.lane)
    out, asm, log = SM.run_trace(S, a.unit, a.addr, a.src)
    P = SM.parse_log(log)
    procs = [m.group(1) for m in re.finditer(r'^(\S+)\s+PROC', open(asm, errors='replace').read(), re.M)]
    fsym = next((p for p in procs if a.unit and p in out), None) or re.search(r'^FE \S+ (\S+)', out, re.M)
    # the traced function's PROC: vc6trace prints the decorated name in its header
    m = re.search(r'(\?\S+@@\S+|_\w+)', out)
    cand = [p for p in procs if m and p == m.group(1)]
    fsym = cand[0] if cand else (procs[0] if len(procs) == 1 else None)
    if fsym is None:
        fsym = max(procs, key=lambda p: out.count(p))
    view = tie_view(log, asm, fsym, P['syms'])
    if a.json:
        json.dump(view, open(a.json, 'w'))
    groups = _tie_groups(view)
    if a.only:
        want = set(a.only.split(','))
        groups = [g for g in groups if want & {t['name'] for t in g}]
    print('%s %s: %d memory symbols, %d tie groups (equal size and count; walk = last reference order)' % (
        a.unit, a.addr, len(view), len(groups)))
    for g in groups:
        print('size %d count %d:' % (g[0]['size'], g[0]['count']))
        for t in g:
            print('  walk %-3d %-8s %s   %s' % (t['walk'], t['name'], _fmt_last(t),
                                              t['key'][4:60] if t['key'].startswith('tmp@') else ''))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    sp = ap.add_subparsers(dest='cmd', required=True)
    p = sp.add_parser('replay'); p.add_argument('json')
    p = sp.add_parser('diff'); p.add_argument('a'); p.add_argument('b')
    p = sp.add_parser('corpus'); p.add_argument('--n', type=int, default=40); p.add_argument('--seed', type=int, default=1)
    p.add_argument('--units'); p.add_argument('--lanes', default='22,23,24,25'); p.add_argument('--out')
    p.add_argument('--min-bytes', type=int, default=0x100); p.add_argument('--list')
    p = sp.add_parser('need'); p.add_argument('unit'); p.add_argument('addr')
    p.add_argument('--src'); p.add_argument('--lane', type=int, default=25); p.add_argument('--json')
    p.add_argument('--refs', nargs='?', const='', default=None,
                   help='list each counted reference of the key-fact and moved symbols (or of SYM,..)')
    p = sp.add_parser('ties'); p.add_argument('unit', nargs='?'); p.add_argument('addr', nargs='?')
    p.add_argument('--src'); p.add_argument('--lane', type=int, default=22); p.add_argument('--json')
    p.add_argument('--only'); p.add_argument('--diff', nargs=2)
    p = sp.add_parser('symset'); p.add_argument('pkl', nargs='+'); p.add_argument('--sym'); p.add_argument('--show', type=int, default=20)
    a = ap.parse_args()
    dict(replay=cmd_replay, diff=cmd_diff, corpus=cmd_corpus, need=cmd_need, symset=cmd_symset, ties=cmd_ties)[a.cmd](a)


if __name__ == '__main__':
    main()
