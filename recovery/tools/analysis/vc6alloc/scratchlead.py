#!/usr/bin/env python3
"""scratchlead.py CORPUS [--model v3] [--json OUT] [--only 0xADDR,..] [-v]
Scratch-register leads for the non-exact functions (v3, 2026-11-27).

For each non-exact function of a corpus (corpus.py) whose callee-saved registers already agree on every aligned
row (no `callee` class row, classes.py normalisation), the scratch model (scratch.py, --model) runs on both
listings. Every scratch value is mapped to its fe row; values whose rows pair up are compared:

  diverge   the first paired cursor value whose register differs while the paired cursor values before it agree:
            the window between the last in-step pair and it holds the cause
  window    in that window, per side: cursor values with no partner on the other side (a step one side has and
            the other lacks), values whose class differs between the sides (p1 on one side = a named / multi-use /
            compared value on that side; S7), and argument-order differences (arg values paired out of push order)
  explains  whether the model, run on each side's own code, predicts that side's register at the divergence
            (both = the window's difference is the whole cause; image-only = our source makes a decision the
            model does not see)

Ranked by: explained by the model on both sides, then by the number of differing scratch rows the window's
fix would rotate back (rows from the divergence to the next desynchronisation), smallest window first.
The lead names our source lines of the window; the lever per window kind is in MATCHING_GUIDE 3.2 S1/S7."""
import sys, os, re, json, pickle, argparse, collections
from multiprocessing import Pool
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
sys.path.insert(0, os.path.dirname(H))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)))
import scratch as SC
import candset
import classes


def image_code(f):
    rows = f['rows']
    ins = [(x[0], x[1], x[3]) for k, x, cc in rows if x is not None]
    if not ins:
        return None
    try:
        tabs = candset.image_tables(f['lo'], f['lo'] + max(o[0] for o in ins) + 16, rows)
    except Exception:
        tabs = {}
    return candset.Code(ins, tabs)


def side(f, model, which):
    code = image_code(f) if which == 'image' else SC.side_code(f)
    if code is None or len(code.ins) < 3:
        return None
    lm = {off: ln for off, ln, tx in f['cod'][0]} if f['cod'] else {}
    code.lines = {i: lm[o] for i, (o, t, g) in enumerate(code.ins) if o in lm} if which == 'ours' else {}
    R = SC.rw_of(code, f['sym'])
    ws = []
    for r in SC.SCR:
        ws += SC.webs(code, r, R[r], model)
    for w in ws:
        if not w['fixed']:
            w['cls'] = SC.classify(code, w, model)
            w['ctx'] = SC.context(code, w)
    res = SC.predict(code, ws, model)
    return code, ws, res


def callee_agree(f):
    for k, o, c in f['rows']:
        if o is not None and c is not None and o[1] != c[1]:
            if classes.classify(o[1], c[1]) in ('callee', 'regs'):
                return False
    return True


def analyse(f, model):
    rows = f['rows']
    ri, ro = {}, {}
    ni = no = 0
    for n, (k, o, c) in enumerate(rows):
        if o is not None:
            ri[ni] = n
            ni += 1
        if c is not None:
            ro[no] = n
            no += 1
    I = side(f, model, 'image')
    O = side(f, model, 'ours')
    if not I or not O:
        return None
    vi = {ri[w['defs'][0]]: (w, p, nf) for w, p, nf in I[2]}
    vo = {ro[w['defs'][0]]: (w, p, nf) for w, p, nf in O[2]}
    fixedi = {ri[w['defs'][0]]: w for w in I[1] if w['fixed']}
    fixedo = {ro[w['defs'][0]]: w for w in O[1] if w['fixed']}
    srow = [n for n, (k, o, c) in enumerate(rows) if o is not None and c is not None and o[1] != c[1]
            and classes.classify(o[1], c[1]) == 'scratch']
    # paired cursor values in row order
    pairs = sorted(set(vi) & set(vo))
    last_ok = -1
    div = None
    for n in pairs:
        wi, pi, _ = vi[n]
        wo, po, _ = vo[n]
        if wi['cls'] != 'cur' and wo['cls'] != 'cur':
            continue
        if wi['reg'] == wo['reg'] and wi['cls'] == wo['cls']:
            last_ok = n
            continue
        div = n
        break
    if div is None:
        return dict(sym=f['sym'], diff=f['diff'], srows=len(srow), div=None)
    wi, pi, _ = vi[div]
    wo, po, _ = vo[div]
    win = range(last_ok + 1, div + 1)
    only_i = [n for n in win if n in vi and n not in vo and n not in fixedo]
    only_o = [n for n in win if n in vo and n not in vi and n not in fixedi]
    clsdiff = [n for n in win if n in vi and n in vo and vi[n][0]['cls'] != vo[n][0]['cls']]
    lines = sorted({O[0].lines.get(O[0].idx.get(rows[n][2][0]), 0) for n in win if rows[n][2] is not None} - {0})
    # rows the window's fix would rotate back: scratch rows from div to the next paired cursor resync failure
    after = [n for n in srow if n >= div]
    expl = ('both' if pi == wi['reg'] and po == wo['reg'] else 'image' if pi == wi['reg'] else 'ours' if po == wo['reg']
            else 'neither')
    def desc(V, n, k):
        w = V[n][0]
        t = rows[n][k][1]
        return '%s %s %s' % (w['cls'], w['reg'], t)
    return dict(sym=f['sym'], diff=f['diff'], srows=len(srow), div=div, last_ok=last_ok,
                img=desc(vi, div, 1), ours=desc(vo, div, 2), explains=expl,
                only_img=[desc(vi, n, 1) for n in only_i], only_ours=[desc(vo, n, 2) for n in only_o],
                cls_diff=['%s | %s' % (desc(vi, n, 1), desc(vo, n, 2)) for n in clsdiff],
                lines=lines, after=len(after),
                kind=('step-image' if len(only_i) > len(only_o) else 'step-ours' if len(only_o) > len(only_i)
                      else 'class' if clsdiff else 'order'))


def do_file(args):
    path, model, only = args
    d = pickle.load(open(path, 'rb'))
    unit = os.path.basename(path)[:-4].replace('__', '/')
    out = []
    for addr, f in d.items():
        if f['exact'] or (only and addr not in only) or not f['cod']:
            continue
        if not callee_agree(f):
            continue
        try:
            r = analyse(f, SC.MODELS[model])
        except Exception as e:
            r = dict(sym=f['sym'], error=str(e)[:100])
        if r:
            r.update(unit=unit, addr='0x%08X' % addr)
            out.append(r)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('corpus')
    ap.add_argument('--model', default='v3')
    ap.add_argument('--json')
    ap.add_argument('--only', default='')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    only = {int(x, 16) for x in a.only.split(',') if x}
    files = sorted(os.path.join(a.corpus, x) for x in os.listdir(a.corpus) if x.endswith('.pkl'))
    res = []
    with Pool(12) as p:
        for o in p.imap_unordered(do_file, [(f, a.model, only) for f in files]):
            res += o
    rank = {'both': 0, 'image': 1, 'ours': 2, 'neither': 3}
    res.sort(key=lambda r: (r.get('div') is None, rank.get(r.get('explains'), 9), -(r.get('after') or 0) / max(1, r.get('diff') or 1),
                            (r.get('div') or 0) - (r.get('last_ok') or 0)))
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)
    print('non-exact functions with agreeing callee-saved rows: %d; with a scratch divergence: %d' % (
        len(res), sum(1 for r in res if r.get('div') is not None)))
    print('by kind:', dict(collections.Counter(r.get('kind') for r in res if r.get('div') is not None)),
          'explained:', dict(collections.Counter(r.get('explains') for r in res if r.get('div') is not None)))
    for r in res:
        if r.get('div') is None:
            if a.v:
                print('%s %s %-40s diff %d  no scratch divergence (scratch rows %d)' % (r['addr'], r['unit'], r['sym'][:40], r.get('diff', -1), r.get('srows', 0)))
            continue
        print('%s %s %s diff %d scratch-rows %d (after div %d)  %s  explains=%s  lines %s' % (
            r['addr'], r['unit'], r['sym'][:44], r['diff'], r['srows'], r['after'], r['kind'], r['explains'], r['lines'][:8]))
        print('     at row %d: image %s | ours %s' % (r['div'], r['img'], r['ours']))
        for x in r['only_img'][:4]:
            print('     image-only step: %s' % x)
        for x in r['only_ours'][:4]:
            print('     ours-only step:  %s' % x)
        for x in r['cls_diff'][:4]:
            print('     class differs:   %s' % x)


if __name__ == '__main__':
    main()
