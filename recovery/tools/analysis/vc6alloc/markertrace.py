#!/usr/bin/env python3
"""markertrace.py: the web set each range-walk split marker carries (sg r108, BACKEND 61.4 / 95.1).

    uv run python markertrace.py SCRATCH UNIT 0xADDR [--src ALT.cpp] [--block B] [--web RE]
    uv run python markertrace.py --log LOG UNIT 0xADDR ...
    uv run python markertrace.py SCRATCH UNIT 0xADDR --meet [--web RE] [--block B]
    uv run python markertrace.py SCRATCH UNIT 0xADDR --pairs [--block B] [--passes LO-HI]

At demand = registers the range walk 0x107159af calls 0x10724e7c (at 0x10716355: ecx = the tuple, edx = the walk's
live web set [esp+20], arg1 = [esp+8c], arg2 = a fresh empty set). Read from the disassembly (C2REAL.DLL sha1
ca6fc8ec):

    set  = copy(live)                                   0x107015e7
    set -= the tuple's operand webs (kind 2 operands of [tuple+0x1c] and [tuple+0x18])        0x10724ee4-0x10724f21
    set -= arg1                                         0x10702b18
    set |= arg2                                         0x10702230
    empty -> no marker (returns 0); else marker = 0x10723afc(set)

So a web is cut at the marker iff it is in the walk's live set at the tuple, is not an operand of the tuple and is
not in arg1. This tool logs, per call, the tuple (block, opcode, line), the live set and arg1 at entry and the final
set before the marker is built (0x10724eb8), and names the members. A set is a sorted chunk list: [set] -> chunk,
chunk = (base +0, next +4, 32-bit word +8); the hooks follow up to CHUNKS chunks."""
import sys, os, re, argparse
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import availtrace as AV  # noqa: E402
VT = AV.VT
CHUNKS = 24


def chunks(s, n=None):
    """hook expressions: base and word of the first n (CHUNKS) chunks of the set whose pointer is expression s"""
    out = []
    c = '[%s]' % s
    for _ in range(n or CHUNKS):
        out += ['[%s]' % c, '[%s+8]' % c]
        c = '[%s+4]' % c
    return ' '.join(out)


HOOKS = [
    # entry: tuple, opcode, line, block (the caller's [esp+48] block record: +12 here), live set (edx), arg1 ([esp+4])
    ('mE', 0x24e7c, '-', 'ecx [ecx+4] [ecx+10] [[esp+54]+6c] ' + chunks('edx') + ' ' + chunks('[esp+4]')),
    # before the marker is built: the final set (edi); the block record is 12 bytes further (three pushes)
    ('mB', 0x24eb8, '-', '[esp+8] ' + chunks('edi')),
]
# --meet: the re-split block walk 0x10723db6 meeting a marker for the first time (flag +0x12 clear) intersects the
# marker's set with the batch set [esp+34] (0x10723e56) and then with the block record's +0x48 set (0x10723e64:
# ecx = the marker set after the batch intersection, edx = [block+0x48]); the result decides which webs it cuts.
MEET_CHUNKS = 40
MEET_HOOKS = [
    # 0x10724f3c (end of a range walk: the walk's markers reconciled pairwise; 0x10711ecd / 0x10725c56 pick a pair):
    # 0x107250a3 subtracts the set edx from marker [ebx]'s set ([esp+18] = [[ebx]+0x14]); [esp+10] = 0x10725c56's
    # result (the other marker's list node), ebp = its +0x18
    ('mR', 0x250a3, '-', '[ebx] [esp+10] ebp [[esp+10]+4] ' + chunks('edx', MEET_CHUNKS)),
    # 0x10723e56: ecx = the marker's own set, edx = the batch set [esp+34], before the first intersection
    ('mA', 0x23e56, '-', 'edi ' + chunks('ecx', MEET_CHUNKS) + ' ' + chunks('edx', MEET_CHUNKS)),
    ('mM', 0x23e64, '-', 'edi [esp+2c] ' + chunks('ecx', MEET_CHUNKS) + ' ' + chunks('edx', MEET_CHUNKS)),
]


# --pairs: the reconciliation 0x10724f3c at the end of a range walk. Per marker tuple T (flag +0x12 == 1, set meeting
# the walk's set) 0x10725c56(T) returns a related tuple R (0 = none; for a split marker, the op-0x149 operand read of
# T's block). The union of the other markers' sets meeting T's (inner loop, 0x10724fd9) is intersected with T's set;
# the common webs are SUBTRACTED from T's marker (0x1072509d) when that intersection is empty or R's operand
# candidate ([R+0x18]) has benefit [+0x3c] <= 0 (0x10724ff8-0x1072500e); otherwise T keeps them and cuts there.
PAIR_HOOKS = [
    ('mE', 0x24e7c, '-', 'ecx [ecx+4] [ecx+10] [[esp+54]+6c]'),
    # after 0x10725c56: ebx = T, eax = R (0 = no pairing)
    ('mP', 0x2506e, '-', 'ebx [ebx+4] eax [eax+4] [eax+18]'),
    # the gate: [edi] = the intersection (0 = empty), ebp = R's operand candidate
    ('mQ', 0x25009, '-', '[edi] ' + VT.cand('ebp')),
    # inner loop: ebp = another marker's list node, [ebp+4] its tuple
    ('mI', 0x24fd9, '-', 'ebp [ebp+4] [[ebp+4]+4]'),
    ('mR', 0x250a3, '-', '[ebx] [esp+10] ebp [[esp+10]+4] ' + chunks('edx', MEET_CHUNKS)),
]


def pairs(events, block=None, passes=None):
    """per reconciliation step: T (block, opcode), R, the gate (intersection, R's operand, benefit), the other
    markers met and the webs removed from T's marker"""
    box = {}

    class M(AV.Model):
        def __init__(s):
            super().__init__(); box['m'] = s

    tblk = {}
    out = []

    def feed():
        for name, v in events:
            if name not in ('mE', 'mP', 'mQ', 'mI', 'mR'):
                yield name, v
                continue
            m = box['m']
            if passes and not passes[0] <= m.npass <= passes[1]:
                continue
            if name == 'mE':
                tblk[v[0]] = ((v[3] or 0) & 0xffff, v[1] or 0)
            elif name == 'mP':
                out.append(dict(npass=m.npass, tuple=v[0] or 0, op=v[1] or 0, block=tblk.get(v[0], (-1,))[0],
                                related=v[2] or 0, rop=v[3] or 0, gate=None, others=[], removed=None))
            elif out and name == 'mQ':
                c = VT.Cand(v[1:14])
                out[-1]['gate'] = (bool(v[0]), m.names.get(c.ptr, '%x' % (c.ptr or 0)), c.benefit)
            elif out and name == 'mI':
                out[-1]['others'].append((tblk.get(v[1], (-1,))[0], v[2] or 0))
            elif out and name == 'mR':
                byid = {}
                for p, lb in m.names.items():
                    if isinstance(lb, str) and '#' in lb:
                        try: byid[VT.label_id(lb)] = lb
                        except ValueError: pass
                out[-1]['removed'] = [byid.get(i, '#%x' % i) for i in members(v[4:4 + 2 * MEET_CHUNKS])]

    old = AV.Model
    AV.Model = M
    try:
        AV.analyze(feed())
    finally:
        AV.Model = old
    return [d for d in out if block is None or d['block'] == block]


def meet(events, block=None, web=None):
    """per first meeting of a marker in the re-split walk: block, marker, (marker & batch), block+0x48, and the webs
    the +0x48 intersection removes"""
    box = {}

    class M(AV.Model):
        def __init__(s):
            super().__init__(); box['m'] = s

    blkno = {}
    out = []
    pre = {}
    rem = []

    def feed():
        for name, v in events:
            if name == 'blk' and v and v[0] is not None and len(v) > 1 and v[1] is not None:
                blkno[v[0]] = v[1] & 0xffff
            if name not in ('mM', 'mA', 'mR'):
                yield name, v
                continue
            m = box['m']
            byid = {}
            for p, lb in m.names.items():
                if isinstance(lb, str) and '#' in lb:
                    try: byid[VT.label_id(lb)] = lb
                    except ValueError: pass
            n2 = 2 * MEET_CHUNKS
            nm = lambda i: byid.get(i, '#%x' % i)
            if name == 'mR':
                rem.append(dict(npass=m.npass, marker=v[0], other=v[1], ebp=v[2], other4=v[3],
                                removed=[nm(i) for i in members(v[4:4 + n2])]))
                continue
            if name == 'mA':
                pre[v[0]] = ([nm(i) for i in members(v[1:1 + n2])], [nm(i) for i in members(v[1 + n2:1 + 2 * n2])])
                continue
            mk, brec = v[0], v[1]
            a = members(v[2:2 + n2]); b = set(members(v[2 + n2:2 + 2 * n2]))
            nm = lambda i: byid.get(i, '#%x' % i)
            out.append(dict(npass=m.npass, block=blkno.get(brec, -1), marker=mk, marked=[nm(i) for i in a],
                            kept=[nm(i) for i in a if i in b], dropped=[nm(i) for i in a if i not in b],
                            web48=[nm(i) for i in sorted(b)], own=pre.get(mk, ([], []))[0],
                            batch=pre.get(mk, ([], []))[1]))

    old = AV.Model
    AV.Model = M
    try:
        AV.analyze(feed())
    finally:
        AV.Model = old
    meet.removals = [r for r in rem if not web or any(re.search(web, x) for x in r['removed'])]
    return [d for d in out if (block is None or d['block'] == block) and
            (not web or any(re.search(web, x) for x in d['marked'] + d['web48']))]


def members(vals):
    ids = []
    for k in range(0, len(vals) - 1, 2):
        base, word = vals[k], vals[k + 1]
        if base is None or word is None:
            break
        ids += [base + b for b in range(32) if word >> b & 1]
    return ids


def run(events, block=None, web=None):
    box = {}

    class M(AV.Model):
        def __init__(s):
            super().__init__(); box['m'] = s

    out = []
    cur = {}

    def feed():
        for name, v in events:
            if name not in ('mE', 'mB'):
                yield name, v
                continue
            m = box['m']
            byid = {}
            for p, lb in m.names.items():
                if isinstance(lb, str) and '#' in lb:
                    try: byid[VT.label_id(lb)] = lb
                    except ValueError: pass
            if name == 'mE':
                tp, op, ln, blk = v[:4]
                n2 = 2 * CHUNKS
                live = members(v[4:4 + n2]); a1 = members(v[4 + n2:4 + 2 * n2])
                cur.clear()
                cur.update(tuple=tp, opcode=op, line=m.line(ln), block=(blk or 0) & 0xffff, npass=m.npass,
                           live=[byid.get(i, '#%x' % i) for i in live], arg1=[byid.get(i, '#%x' % i) for i in a1],
                           final=None)
                out.append(cur.copy())
            else:
                if out and v[0] == out[-1]['tuple']:
                    out[-1]['final'] = [byid.get(i, '#%x' % i) for i in members(v[1:])]

    old = AV.Model
    AV.Model = M
    try:
        AV.analyze(feed())
    finally:
        AV.Model = old
    res = []
    for d in out:
        if block is not None and d['block'] != block:
            continue
        if web and not any(re.search(web, x) for x in d['live'] + d['arg1'] + (d['final'] or [])):
            continue
        res.append(d)
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('scratch', nargs='?'); ap.add_argument('unit'); ap.add_argument('addr')
    ap.add_argument('--src'); ap.add_argument('--log'); ap.add_argument('--block', type=int); ap.add_argument('--web')
    ap.add_argument('--meet', action='store_true', help='the re-split walk\'s first meeting of each marker (MEET_HOOKS)')
    ap.add_argument('--pairs', action='store_true', help='the end-of-walk marker reconciliation (PAIR_HOOKS)')
    ap.add_argument('--passes', help='LO-HI weight passes (--pairs)')
    a = ap.parse_args()
    if a.log:
        log = a.log
    else:
        lane = os.environ.get('VC6TRACE_LANE')
        if not lane: sys.exit('set VC6TRACE_LANE')
        AV.MINE[:] = PAIR_HOOKS if a.pairs else MEET_HOOKS if a.meet else HOOKS
        log, _ = AV.trace(os.path.abspath(a.scratch), a.unit, a.addr, lane, a.src, tag='mk_%s_%s%s' % (
            os.path.basename(a.unit).split('.')[0], a.addr, '_' + os.path.basename(a.src).split('.')[0] if a.src else ''))
        print('log', log)
    if a.pairs:
        rng = tuple(int(x) for x in a.passes.split('-')) if a.passes else None
        for d in pairs(AV.events_of(log), a.block, rng):
            g = d['gate']
            print('pass %-3d blk %-4d tuple %x op %-4x related %s%s' % (
                d['npass'], d['block'], d['tuple'], d['op'], '%x op %x' % (d['related'], d['rop']) if d['related'] else 'none',
                ('  gate: intersection %s, R operand %s benefit %s -> %s' % (
                    'nonempty' if g[0] else 'EMPTY', g[1], g[2],
                    'subtract' if not g[0] or (g[2] or 0) <= 0 else 'keep')) if g else ''))
            if d['others']:
                print('    met: %s' % ' '.join('b%d/op%x' % o for o in d['others']))
            if d['removed'] is not None:
                print('    removed: %s' % ' '.join(d['removed']))
        return
    if a.meet:
        for d in meet(AV.events_of(log), a.block, a.web):
            f = (lambda L: [x for x in L if re.search(a.web, x)]) if a.web else (lambda L: L)
            print('pass %-3d blk %-4d marker %x  marked %d kept %d  dropped by +0x48: %s  | +0x48 has %d webs%s' % (
                d['npass'], d['block'], d['marker'] or 0, len(d['marked']), len(d['kept']), ' '.join(d['dropped']),
                len(d['web48']), ('; web in +0x48: %s' % ' '.join(f(d['web48']))) if a.web else ''))
            print('    own %d (web: %s)  batch %d (web: %s)  marked (web: %s)  own-not-batch: %s' % (
                len(d['own']), ' '.join(f(d['own'])), len(d['batch']), ' '.join(f(d['batch'])), ' '.join(f(d['marked'])),
                ' '.join(x for x in d['own'] if x not in d['batch'])))
        for r in meet.removals:
            print('removal pass %-3d marker %x other-node %x (+4 %x, ebp %x): removed %s' % (
                r['npass'], r['marker'] or 0, r['other'] or 0, r['other4'] or 0, r['ebp'] or 0,
                ' '.join(x for x in r['removed'] if not a.web or re.search(a.web, x)) + ' (+%d)' % len(r['removed'])))
        return
    for d in run(AV.events_of(log), a.block, a.web):
        hit = (lambda L: ' '.join(x for x in L if re.search(a.web, x))) if a.web else (lambda L: '')
        print('pass %-3d blk %-4d op %-4x line %-5s live %d arg1 %d final %s%s' % (
            d['npass'], d['block'], d['opcode'] or 0, d['line'], len(d['live']), len(d['arg1']),
            '-' if d['final'] is None else len(d['final']),
            ('  [web] live: %s | arg1: %s | final: %s' % (hit(d['live']), hit(d['arg1']), hit(d['final'] or []))) if a.web else ''))
        if not a.web:
            print('    final:', ' '.join(d['final'] or []))


if __name__ == '__main__':
    main()
