#!/usr/bin/env python3
"""prioties.py: colouring decisions settled by the priority tie key (pt r80, BACKEND "(next) pt").

The serve order inside a worklist is (priority desc, tie key +0x40 desc, candidate id); the tie key is the ordinal of
the range's defining tuple in the liveness walk (blocks forward, tuples of a block backward; a re-split piece inherits
its parent's key; BACKEND 4c, 90.2). When two interfering pieces tie on priority, the one with the larger key is
decided first and takes the register the other would have picked.

This tool lists, per function of a census (or one tracecorpus pickle + reginverse ri.json), every image-register
disagreement that such a tie decides:
  X (ours r1, image r2) lost r2 to Y, served just before X in the same worklist with the SAME priority, Y interferes with
  X (register-busy blocks overlap) and Y holds r2.
When the image gives Y the same register r2, the two do not overlap in the image: an `apart` fact (a range
boundary), not a tie fact. Otherwise (`key`) the rule predicts the flip: X decided first, i.e. X's defining tuple later in the walk than Y's (a later block, or the
same block and an earlier tuple). Both pieces' def lines are printed (traced line + the unit's line offset).
`--near N` also lists pairs within N priority units (a priority fact, not a key fact) for comparison.

    uv run python prioties.py census CENSUS_DIR [--near N] [--json OUT]
    uv run python prioties.py one TRACE.pkl RI.json [--sym SYM] [--lineoff N | --src UNIT.cpp] [--near N]
"""
import sys, os, json, pickle, argparse, glob

REGS = ('eax', 'ecx', 'edx', 'esi', 'edi', 'ebx')


def pick_fn(trd, labels, sym=None):
    if sym:
        return sym, trd[sym]
    best = max(trd.items(), key=lambda kv: len(labels & {s['label'] for s in kv[1]['served']}))
    return best


def defs(s, off):
    return sorted({l + off + 1 for l, d in s['lines'] if d and l is not None}) or \
        sorted({l + off + 1 for l, d in s['lines'] if l is not None})[:1]


def ties(tr, votes, off=0, near=0):
    S = tr['served']
    img = {v['label']: v['img'] for v in votes if v.get('img') in REGS and v.get('ours') in REGS}
    agree = {v['label'] for v in votes if v.get('img') in REGS and v.get('img') == v.get('ours')}
    idx = {s['label']: i for i, s in enumerate(S)}
    out = []
    for lb, r2 in img.items():
        i = idx.get(lb)
        if i is None: continue
        X = S[i]
        if X['reg'] == r2 or lb in agree: continue   # agree: the trace is older than the votes
        bx = set(X['mblocks'] or ()) - {65535}
        for j in range(i - 1, -1, -1):
            Y = S[j]
            if Y['npass'] != X['npass']: break
            if Y['reg'] != r2 or Y['prio'] is None or X['prio'] is None: continue
            d = Y['prio'] - X['prio']
            if d > near: continue
            if not (bx & (set(Y['mblocks'] or ()) - {65535})): continue
            out.append(dict(x=lb, y=Y['label'], npass=X['npass'], prio=X['prio'], yprio=Y['prio'], gap=d,
                            xkey=X['key'], ykey=Y['key'], ours=X['reg'], img=r2, yimg=img.get(Y['label']),
                            swap=img.get(Y['label']) == X['reg'], xdef=defs(X, off), ydef=defs(Y, off),
                            kind=('apart' if img.get(Y['label']) == r2 else 'key') if d == 0 else 'prio'))
            break
    return out


def fmt(t):
    s = '  %-5s np %-3d %s (ours %s, img %s) prio %s key %s  <-  %s prio %s key %s holds %s%s' % (
        t['kind'], t['npass'], t['x'], t['ours'], t['img'], t['prio'], t['xkey'], t['y'], t['yprio'], t['ykey'], t['img'],
        ' (swap: image gives it %s)' % t['yimg'] if t['swap'] else (' (image: %s)' % t['yimg'] if t['yimg'] else ''))
    if t['kind'] == 'key':
        s += '\n        flip: define %s after %s (def lines %s vs %s; larger key first)' % (
            t['x'].split('#')[0], t['y'].split('#')[0], t['xdef'][:4], t['ydef'][:4])
    return s


def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd', required=True)
    c = sp.add_parser('census'); c.add_argument('dir'); c.add_argument('--near', type=int, default=0); c.add_argument('--json')
    o = sp.add_parser('one'); o.add_argument('trace'); o.add_argument('ri'); o.add_argument('--sym')
    o.add_argument('--lineoff', type=int, default=None, help='census lineoff convention (line = traced + N + 1)')
    o.add_argument('--src', help='the traced source: line offset found by passmodel.line_offset'); o.add_argument('--near', type=int, default=0)
    a = ap.parse_args()
    if a.cmd == 'one':
        ri = json.load(open(a.ri)); trd = pickle.load(open(a.trace, 'rb'))
        sym, tr = pick_fn(trd, {v['label'] for v in ri['votes']}, a.sym)
        off = a.lineoff
        if off is None and a.src:
            sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
            import passmodel
            off = passmodel.line_offset(tr, a.src) - 1
        print('%s: %d tie-decided' % (sym, len(ties(tr, ri['votes'], off or 0, a.near))))
        for t in ties(tr, ri['votes'], off or 0, a.near): print(fmt(t))
        return
    D = a.dir; cen = json.load(open(os.path.join(D, 'census.json'))); res = {}
    cache = {}
    for ri_path in sorted(glob.glob(os.path.join(D, 'fn', '*', 'ri.json'))):
        ri = json.load(open(ri_path))
        if not isinstance(ri, dict) or 'votes' not in ri: continue
        unit = ri['unit'].replace('/', '__')
        tp = os.path.join(D, 'units', unit, 'tr', unit + '.pkl')
        if not os.path.exists(tp): continue
        if tp not in cache: cache = {tp: pickle.load(open(tp, 'rb'))}
        sym, tr = pick_fn(cache[tp], {v['label'] for v in ri['votes']})
        off = int(cen.get(ri['addr'][2:].upper(), {}).get('lineoff') or 0)
        ts = ties(tr, ri['votes'], off, a.near)
        nd = sum(1 for v in ri['votes'] if v.get('img') in REGS and v.get('ours') in REGS and v['img'] != v['ours'])
        res[ri['addr']] = dict(sym=sym, disagree=nd, ties=ts)
        if ts:
            print('%s %s: %d register disagreements, %d tie-decided (%d key, %d apart, %d prio<=%d)' % (
                ri['addr'], sym, nd, len(ts), sum(t['kind'] == 'key' for t in ts), sum(t['kind'] == 'apart' for t in ts),
                sum(t['kind'] == 'prio' for t in ts), a.near))
            for t in ts: print(fmt(t))
    if a.json: json.dump(res, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
