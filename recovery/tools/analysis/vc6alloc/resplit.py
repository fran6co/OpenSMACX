#!/usr/bin/env python3
"""resplit.py: the re-split view of one vc6trace log (BACKEND 64), used by reginverse.py --resplit.

    uv run python resplit.py LOG [NAME ...]          (or reginverse.py UNIT 0xADDR --piece NAME [--log LOG])

For every re-split (a served candidate that ends its weight pass with `[re-split pass follows]`) it prints:
  * the trigger (the candidate served last, its register) and the unserved neighbours it starved: the
    neighbours that had only that register left (`nbone` events of the trigger's colouring);
  * per web whose composition changed across the pass boundary: the parent web (references per block,
    live blocks) and the pieces created at the next weight pass, and the parent's references that no
    piece carries (they become memory operands).
  * with MARKER_HOOKS traced (reginverse.py adds them): per parent web, the 0x1b markers at which the
    re-split's block walk (0x10723db6) cut the web's bit, by block and by who placed the marker (BACKEND 61.6):
    `region` = the starved-set region partition (0x107251e5), `walk` = the colouring range walk (0x107159af,
    demand >= 3), `single` = single-web markers (0x10724c87). Each web is cut in every block of its range
    where a marker carrying it stands; the reference runs between cuts become the pieces.
NAME restricts the webs to labels containing one of the substrings (`MapWinCaptionScale`, `_variation`).
A parent that only sits out a pass (displaced, served unchanged later) is not a re-split: a web is
shown only when a piece with the same base name and new id appears."""
import sys, os, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '../vc6trace'))
import vc6trace as T  # noqa: E402


def base(lb): return lb.rsplit('#', 1)[0]


def rng(xs):
    out = []; s = p = None
    for x in xs:
        if s is None: s = p = x
        elif x == p + 1: p = x
        else: out.append('%d-%d' % (s, p) if p != s else '%d' % s); s = p = x
    if s is not None: out.append('%d-%d' % (s, p) if p != s else '%d' % s)
    return ','.join(out)


# BACKEND 61.6. Marker construction (0x10723afc ends at 0x10723b1b, eax = marker); the builder entered just before
# it: 0x10724e7c (set marker; [esp] = caller, ecx = statement) or 0x10724c87 (single web; edx = web id).
# Re-split walk: 0x10723b3e (start), 0x10723bc4 (bit 1 << k to web record eax; a new batch restarts at 1),
# 0x10723dd1 (next block: [ecx+8]), 0x10723ee0 (marker edi cuts bits eax; ebp = live bits before the cut).
MARKER_HOOKS = ['mc 23b1b - eax', 'me 24e7c - [esp] ecx', 'm1 24c87 - [esp] ecx edx',
                'sx 23b3e - ecx edx', 'bt 23bc4 - eax ecx', 'sb 23dd1 - ecx [ecx+8] [[[ecx+8]+8]+8] [[[[ecx+8]+8]+4]+8] [[[[[ecx+8]+8]+4]+4]+8] [[[[[[ecx+8]+8]+4]+4]+4]+8] [[[[[[[ecx+8]+8]+4]+4]+4]+4]+8] [[[[[[[[ecx+8]+8]+4]+4]+4]+4]+4]+8]', 'mb 23ee0 - edi eax ebp']
# BACKEND 75.4: the region partition itself. 0x10716b8b/0x10716c12 call it (gc: visit set edx, class ecx);
# 0x1072533b/0x10725345 is the per-block visit test (gv: block, result), 0x1072536b the block's held/free
# registers (gf), 0x10725311 the free set left after a predecessor region's held set (gx), 0x1072531b a join
# (gj: block, region), 0x107253f1 a new region (gn). gx also logs the predecessor block ([[esp+28]+8]: the
# edge node's block; the loop at 0x10725375 walks [block+8], the predecessor edges, in list order, skipping
# predecessors with no region yet). 0x10716a19 (gd): a web the trigger displaced and the
# registers it has left once the trigger's register is removed (empty = starved, it enters the visit set).
def _nodes(r, n=2):
    out = []; p = '[%s]' % r
    for i in range(n):
        out += ['[%s]' % p, '[%s+8]' % p]; p = '[%s+4]' % p
    return ' '.join(out)


# gf's predecessor records: the first GF_PREDS nodes of [block+8] (node+8 = block, node+4 = next). Four were too few:
# a join with more predecessors lost its later edges (enemy_strategy's b246 has 10), so the marker step (region_markers
# in Predict.regions) and region_rule missed them (w3k r4, BACKEND 102.23). 14 is the marker hooks' depth (104.16).
GF_PREDS = 96   # 14 cut tour's b299 (a return block with ~40 predecessors; the trace's end markers at b238-298 missing), ef r87


def _pred(i):
    p = '[ebx+8]'
    for _ in range(i): p = '[%s+4]' % p
    return '[%s+8]' % p


REGION_HOOKS = ['gc 251e5 - ecx edx',
                'gv 25345 - ebx eax',
                'gf 2536b - ebx ' + _nodes('[ebx+4c]') + ' ' + _nodes('ebp')
                + ' ' + ' '.join(_pred(i) for i in range(GF_PREDS)),
                'gx 25311 - ebx ' + _nodes('[esi+4]') + ' ' + _nodes('ebp') + ' [[esp+28]+8]',
                'gj 2531b - ebx edi', 'gn 253f1 - ebx eax',
                'gd 16a19 - ebx [edi] ' + _nodes('edi') + ' ' + T.cand('esi')]
MARKER_HOOKS = MARKER_HOOKS + REGION_HOOKS
# r101: the splitter's backward statement walk (0x10723fa3: edi = tuple, [edi+4] = opcode; w3 r15's `st`), so every
# marker's position among the block's references is known at the split (collect: t['seq'][block] = [(tuple, op)],
# program order)
MARKER_HOOKS = MARKER_HOOKS + ['st 23fa3 - edi [edi+4]']
REGNAME = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 5: 'esp', 6: 'ebp', 7: 'esi', 8: 'edi'}


def _regs(vals):
    o = []
    for i in range(0, len(vals) - 1, 2):
        b, bits = vals[i], vals[i + 1]
        if b is None or bits is None: break
        o += [REGNAME.get(b + k, str(b + k)) for k in range(32) if bits >> k & 1]
    return o


REGION_CALLERS = {0x10725456, 0x107254ef, 0x10725518, 0x10725570, 0x107255d1, 0x1072560b}
WALK_CALLERS = {0x1071635a, 0x1074cfcb}
# the same call sites in the SP3 back end (Jackal units; w1 r26 sp3_map_r26)
REGION_CALLERS |= {0x1073fcc4, 0x1073fd5d, 0x1073fd86, 0x1073fdde, 0x1073fe3f, 0x1073fe79}
WALK_CALLERS |= {0x10724152, 0x1074c58a}
# the VC5 SP3 C2.EXE (Caviar units; ../vc6trace/vc5_map.json): the region partition 0x438f79 and the range walk 0x41a985 /
# 0x45a444 call the set builder 0x437d7c; VC5 has no single-web builder (its callers use the set builder too)
REGION_CALLERS |= {0x4391ab, 0x4391e4, 0x43924a, 0x43927e, 0x4392c2}
WALK_CALLERS |= {0x41b2fa, 0x45a4f7}


def _origin(builder):
    kind, caller, stmt = builder
    if kind == 'm1': return 'single(%x)' % caller
    if caller in REGION_CALLERS: return 'region'
    if caller in WALK_CALLERS: return 'walk'
    return 'set(%x)' % caller


def collect(log, order=False):
    """-> (passes, served); with order=True also orders: per weight pass {block: [(tuple, label, 'd'|'u'), ...]} in
    the weight pass's walk order (statement order inside the block; BACKEND 92)"""
    names = {}; passes = []; served = []; cur = None; pend = []; curblk = None; last = {}; orders = []
    blkno = {}; origin = {}; builder = None; bits = {}; batch = 0; sblk = None; mkof = {}; sbrec = None
    for name, v in T.parse(log):
        if name == 'new': T.newgen(v, names)
        if name == 'blk' and v[0] is not None and v[1] is not None: blkno[v[0]] = v[1] & 0xffff
        if name in ('me', 'm1'): builder = (name, v[0] or 0, v[1] or 0)
        elif name == 'mc' and builder: origin[v[0]] = _origin(builder); mkof[v[0]] = builder
        elif name == 'sx': bits = {}; batch = 0
        elif name == 'bt':
            if v[1] == 1: batch += 1
            if names.get(v[0]): bits[(batch, v[1])] = names[v[0]]
        elif name == 'sb': sblk = blkno.get(v[1]); sbrec = None
        elif name in ('st', 'stm', 'stx') and served and served[-1] and sblk is not None:
            sq = served[-1][-1].setdefault('seq', {})
            if sbrec is None: sbrec = []; sq.setdefault(sblk, []).append(sbrec)
            sbrec.insert(0, (v[0], v[1]))
        elif name in ('gc', 'gv', 'gf', 'gx', 'gj', 'gn', 'gd') and served and served[-1]:
            t = served[-1][-1]; parts = t.setdefault('parts', [])
            if name == 'gd':
                # (label, starved, registers left as the vc6trace register bit mask: [web+0x20] after the trigger's
                # register is removed)
                c = T.Cand(v[6:]); lb = T.label(c, names)
                t.setdefault('displaced', []).append((lb, not v[1], _regs(v[2:6])))
                # the web's flag byte [web+5] and kind ([[web]+4] & 0xff, 0xd = constant): the commit sends a starved
                # web with flag 0x80 that is not a constant to the byte-register partition (BACKEND 92)
                t.setdefault('wflags', {})[lb] = (((c.flags or 0) >> 8) & 0xff, (c.symkind or 0) & 0xff)
            elif name == 'gc': parts.append(dict(visit=0, ev=[]))
            elif parts:
                b = blkno.get(v[0], -1); P = parts[-1]
                if name == 'gv' and v[1]: P['visit'] += 1
                # the last field is the block record itself: the pseudo blocks numbered 65535 are several
                # gf also logs the block's first GF_PREDS predecessor records ([block+8] = the predecessor edge list:
                # node+8 block, node+4 next). The pseudo blocks (65535) are edge blocks a re-split inserts, so the
                # predecessor lists change between passes.
                elif name == 'gf':
                    pp = [x for x in v[9:9 + GF_PREDS] if x]
                    # e[6]: the predecessors' block numbers, for naming edge blocks whose predecessor is not visited
                    P['ev'].append(('f', b, _regs(v[1:5]), _regs(v[5:9]), v[0], pp, [blkno.get(x, -1) for x in pp]))
                elif name == 'gx': P['ev'].append(('x', b, _regs(v[1:5]), _regs(v[5:9]), blkno.get(v[9], -1) if len(v) > 9 else None, v[0], v[9] if len(v) > 9 else None))
                elif name in ('gj', 'gn'): P['ev'].append((name, b, v[1], v[0]))
        if name == 'mb' and served and served[-1] and sblk is not None and 'seq' in served[-1][-1]:
            sq = served[-1][-1]['seq']   # r101: the marker's place in the backward statement walk
            if sbrec is None: sbrec = []; sq.setdefault(sblk, []).append(sbrec)
            sbrec.insert(0, (v[0], 'M'))
        if name == 'mb' and served and served[-1] and v[1]:
            cut = served[-1][-1].setdefault('cuts', [])
            mk = served[-1][-1].setdefault('mk', [])
            for (bt, b), lb in bits.items():
                if bt == batch and v[1] & b:
                    cut.append((lb, sblk, origin.get(v[0], '?')))
                    # r101: the marker itself (its tuple, builder caller and the statement the builder was given), and
                    # whether the web's bit was live in the block before it (ebp)
                    bd = mkof.get(v[0], (None, 0, 0))
                    mk.append((lb, sblk, origin.get(v[0], '?'), v[0], bd[1], bd[2], bool((v[2] or 0) & b)))
        if name == 'class':
            cur = collections.OrderedDict(); passes.append(cur); served.append([]); pend = []; orders.append({})
        elif cur is None:
            continue
        elif name in ('refd', 'refs'):
            c = T.Cand(v[3:]); pend.append((T.label(c, names), v[1], 'd' if name == 'refd' else 'u'))
        elif name == 'blk':
            curblk = (v[1] or 0) & 0xffff if v[1] is not None else -1
            for lb, tup, k in pend:
                cur.setdefault(lb, dict(refs=[], live=set()))['refs'].append((curblk, tup, k))
            if order: orders[-1].setdefault(curblk, []).extend(pend)
            pend = []
        elif name in ('upd', 'updl', 'thru'):
            c = T.Cand(v[1:] if name == 'thru' else v[2:]); lb = T.label(c, names)
            d = cur.setdefault(lb, dict(refs=[], live=set())); d['live'].add(curblk)
            # live into the block (updl: referenced and live in; thru: live through, not referenced)
            if name != 'upd': d.setdefault('livein', set()).add(curblk)
            if name == 'thru': d.setdefault('thru', set()).add(curblk)
        elif name == 'ins':
            T.label(T.Cand(v[1:]), names)
        elif name == 'pick':
            s = dict(name=T.label(T.Cand(v), names), out='?', starved=[]); served[-1].append(s)
        elif name == 'skip' and served and served[-1]:
            served[-1][-1]['out'] = 'unserved'
        elif name == 'assign':
            for s in reversed(served[-1]):
                if names.get(v[0]) == s['name']: s['out'] = T.REGS.get(v[2], v[2]); break
        elif name == 'nbone' and served and served[-1]:
            served[-1][-1]['starved'].append('%s(%s)' % (names.get(v[0], '%x' % v[0]), T.REGS.get(v[1], v[1])))
        elif name == 'resplit' and served and served[-1]:
            served[-1][-1]['split'] = True
    if order: return passes, served, orders
    return passes, served


def show_web(lb, d):
    bl = collections.OrderedDict()
    for b, t, k in d['refs']: bl.setdefault(b, []).append(k)
    return '%-30s refs %2d  [%s]  live %s' % (lb, len(d['refs']), ' '.join('b%d:%s' % (b, ''.join(ks)) for b, ks in bl.items()),
                                              rng(sorted(x for x in d['live'] if x is not None and x < 0xffff)))


def show_partition(t):
    """BACKEND 75.4: per partition call, the regions (block spans) and why each new region opened.

    Events are keyed by the block record pointer (f: e[4], x: e[5], gj/gn: e[3]): the edge blocks a re-split
    inserts are all numbered 65535, so keying by number merged their held sets and predecessor tries. An edge
    block is shown as e<pred> (the edge after block <pred>; e? when its predecessor is not known)."""
    out = []
    starved = [lb for lb, empty, *_ in t.get('displaced', ()) if empty]
    if starved: out.append('  displaced and starved (the visit set): ' + ' '.join(starved[:40]) + (' ...' if len(starved) > 40 else ''))
    for k, P in enumerate(t.get('parts', ()), 1):
        num = {}; preds = {}
        for e in P['ev']:
            if e[0] == 'f':
                num[e[4]] = e[1]; preds[e[4]] = e[5] if len(e) > 5 else []
                for pp, pn in zip(e[5] if len(e) > 5 else (), e[6] if len(e) > 6 else ()): num.setdefault(pp, pn)
            elif e[0] == 'x': num[e[5]] = e[1]
            elif e[0] in ('gj', 'gn'): num[e[3]] = e[1]

        def name(ptr, n=None):
            n = num.get(ptr, n)
            if n != 0xffff: return 'b%s' % n
            ps = [num.get(p) for p in preds.get(ptr, ())]
            return 'e%s' % ('/'.join('%s' % x for x in ps if x is not None and x != 0xffff) or '?')
        reg = collections.OrderedDict(); edges = collections.OrderedDict(); held = {}; tried = collections.defaultdict(list); why = []
        for e in P['ev']:
            if e[0] == 'f': held[e[4]] = e
            elif e[0] == 'x': tried[e[5]].append((e[2], e[6] if len(e) > 6 else None, e[4]))
            elif e[0] in ('gj', 'gn'):
                if e[1] == 0xffff: edges.setdefault(e[2], []).append(name(e[3], e[1]))
                else: reg.setdefault(e[2], []).append(e[1])
                edges.setdefault(e[2], []); reg.setdefault(e[2], [])
                if e[0] == 'gn' and e[3] in held:
                    f = held[e[3]]; pr = tried.get(e[3])
                    why.append('%s opens region %s: held {%s}, free {%s}%s' % (
                        name(e[3], e[1]), e[2], ' '.join(f[2]), ' '.join(f[3]),
                        ', each predecessor region already holds them: ' + ' / '.join(
                            '%s {%s}' % (name(pp, pn) if pp else 'b%s' % pn, ' '.join(r)) for r, pp, pn in pr)
                        if pr else ', no predecessor in a region'))
        spans = '; '.join('r%s %s' % (r, ' '.join(x for x in (('b' + rng(sorted(set(reg[r])))) if reg[r] else '',
                                                              ','.join(edges[r])) if x)) for r in reg)
        if not P['visit'] and not P['ev']:
            out.append('  partition %d: per-web fallback (fewer than 3 webs, or a function under 100 blocks): '
                       'per-statement register exhaustion, BACKEND 75.4 (0x1072561a/0x1072588b, partly read)' % k)
            continue
        out.append('  region partition %d (%d blocks visited): %s' % (k, P['visit'], spans[:600]))
        out += ['    ' + w for w in why[:40]]
    return out


def view(log, want=()):
    # A piece id changes at every cut, so a web is selected by its base name: `name#id` means `name`.
    want = [w.split('#', 1)[0] for w in want if w.split('#', 1)[0]]
    passes, served = collect(log)
    seen = {}  # label -> (pass index, web) at its last weighting
    out = []
    for k, P in enumerate(passes):
        for lb, d in P.items():
            if lb not in seen: seen.setdefault(lb, (k, d))
        if k + 1 >= len(passes): break
        trig = [s for s in served[k] if s.get('split')]
        if not trig: continue
        t = trig[-1]; Q = passes[k + 1]
        newb = collections.defaultdict(list)
        for lb in Q:
            if lb not in seen and lb not in P: newb[base(lb)].append(lb)
        body = []
        for n, kids in sorted(newb.items()):
            if want and not any(w in n for w in want): continue
            kt = set(tup for x in kids for _, tup, _ in Q[x]['refs'])
            parents = [lb for lb, (_, d) in seen.items() if base(lb) == n and lb not in Q and set(tup for _, tup, _ in d['refs']) & kt]
            body.append('  %s' % n)
            for p in parents:
                body.append('    parent ' + show_web(p, seen[p][1]))
                cuts = collections.OrderedDict()
                for lb, b, o in t.get('cuts', ()):
                    if lb == p and b is not None: cuts.setdefault(o, []).append(b)
                if cuts: body.append('      cut at markers: ' + '; '.join('%s b%s' % (o, rng(sorted(set(bs)))) for o, bs in cuts.items()))
            for x in kids: body.append('    piece  ' + show_web(x, Q[x]))
            lost = [b for p in parents for b, tup, _ in seen[p][1]['refs'] if tup not in kt]
            if lost: body.append('    to memory: ' + ' '.join('b%d' % b for b in lost))
        for lb in Q: seen[lb] = (k + 1, Q[lb])
        if body or not want:
            out.append('== re-split after weight pass %d: %s -> %s; starved: %s' % (k + 1, t['name'], t['out'], ' '.join(t['starved']) or '-'))
            out += show_partition(t)
            out += body
    if want and not out: return 'no re-split cut a web named %s: never in a visit set (or no such web)' % ' / '.join(want)
    return '\n'.join(out)


if __name__ == '__main__':
    print(view(sys.argv[1], sys.argv[2:]))
