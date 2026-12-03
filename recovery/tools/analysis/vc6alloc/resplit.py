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
                'sx 23b3e - ecx edx', 'bt 23bc4 - eax ecx', 'sb 23dd1 - ecx [ecx+8]', 'mb 23ee0 - edi eax ebp']
REGION_CALLERS = {0x10725456, 0x107254ef, 0x10725518, 0x10725570, 0x107255d1, 0x1072560b}
WALK_CALLERS = {0x1071635a, 0x1074cfcb}


def _origin(builder):
    kind, caller, stmt = builder
    if kind == 'm1': return 'single(%x)' % caller
    if caller in REGION_CALLERS: return 'region'
    if caller in WALK_CALLERS: return 'walk'
    return 'set(%x)' % caller


def collect(log):
    names = {}; passes = []; served = []; cur = None; pend = []; curblk = None; last = {}
    blkno = {}; origin = {}; builder = None; bits = {}; batch = 0; sblk = None
    for name, v in T.parse(log):
        if name == 'blk' and v[0] is not None and v[1] is not None: blkno[v[0]] = v[1] & 0xffff
        if name in ('me', 'm1'): builder = (name, v[0] or 0, v[1] or 0)
        elif name == 'mc' and builder: origin[v[0]] = _origin(builder)
        elif name == 'sx': bits = {}; batch = 0
        elif name == 'bt':
            if v[1] == 1: batch += 1
            if names.get(v[0]): bits[(batch, v[1])] = names[v[0]]
        elif name == 'sb': sblk = blkno.get(v[1])
        elif name == 'mb' and served and served[-1] and v[1]:
            cut = served[-1][-1].setdefault('cuts', [])
            for (bt, b), lb in bits.items():
                if bt == batch and v[1] & b: cut.append((lb, sblk, origin.get(v[0], '?')))
        if name == 'class':
            cur = collections.OrderedDict(); passes.append(cur); served.append([]); pend = []
        elif cur is None:
            continue
        elif name in ('refd', 'refs'):
            c = T.Cand(v[3:]); pend.append((T.label(c, names), v[1], 'd' if name == 'refd' else 'u'))
        elif name == 'blk':
            curblk = (v[1] or 0) & 0xffff if v[1] is not None else -1
            for lb, tup, k in pend:
                cur.setdefault(lb, dict(refs=[], live=set()))['refs'].append((curblk, tup, k))
            pend = []
        elif name in ('upd', 'updl', 'thru'):
            c = T.Cand(v[1:] if name == 'thru' else v[2:]); lb = T.label(c, names)
            cur.setdefault(lb, dict(refs=[], live=set()))['live'].add(curblk)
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
    return passes, served


def show_web(lb, d):
    bl = collections.OrderedDict()
    for b, t, k in d['refs']: bl.setdefault(b, []).append(k)
    return '%-30s refs %2d  [%s]  live %s' % (lb, len(d['refs']), ' '.join('b%d:%s' % (b, ''.join(ks)) for b, ks in bl.items()),
                                              rng(sorted(x for x in d['live'] if x is not None and x < 0xffff)))


def view(log, want=()):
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
            out += body
    return '\n'.join(out)


if __name__ == '__main__':
    print(view(sys.argv[1], sys.argv[2:]))
