#!/usr/bin/env python3
"""lealead.py CORPUS_DIR [--addr A,..]: member-address temporaries (`lea r,[this+K]`) on both sides of the non-exact
functions, by candform's count rule (MATCHING_GUIDE 2.7b: a member address with 3+ sites forms a callee-saved
temporary, 2 sites almost never): per displacement, sites and formation per side, and our source lines."""
import sys, os, re, pickle, argparse
os.environ['VA_LIVE'] = '1'
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import features
import candform as C


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('corpus')
    ap.add_argument('--addr')
    ap.add_argument('--only', help='file of addresses (hex, one per line) to keep')
    a = ap.parse_args()
    want = {int(x, 16) for x in a.addr.split(',')} if a.addr else None
    only = {int(x, 16) for x in open(a.only).read().split()} if a.only else None
    for fn in sorted(os.listdir(a.corpus)):
        if not fn.endswith('.pkl'):
            continue
        d = pickle.load(open(os.path.join(a.corpus, fn), 'rb'))
        for addr, f in d.items():
            if f['exact'] or (want and addr not in want) or (only and addr not in only):
                continue
            try:
                gi, go = features.analyse(f, 'image'), features.analyse(f, 'ours')
            except Exception:
                continue
            if not gi or not go:
                continue
            I = {r['v']: r for r in C.lea_cands(gi)}
            O = {r['v']: r for r in C.lea_cands(go)}
            lst = {off: ln for off, ln, tx in f['cod'][0]} if f['cod'] else {}
            for k in sorted(set(I) | set(O)):
                i, o = I.get(k), O.get(k)
                if bool(i and i['formed']) == bool(o and o['formed']) and (i and i['n']) == (o and o['n']):
                    continue
                lines = sorted({lst.get(go['offs'][j]) for j, t in enumerate(go['texts'])
                                if re.search(r'\+ %s\]' % hex(k), t) and go['offs'][j] in lst})
                print('%08X %-40s this+%-7s image %-6s n=%-2s | ours %-6s n=%-2s  our lines %s' % (
                    addr, f['sym'][:40], hex(k), 'FORMED' if i and i['formed'] else '-', i['n'] if i else 0,
                    'FORMED' if o and o['formed'] else '-', o['n'] if o else 0, lines[:10]))


if __name__ == '__main__':
    main()
