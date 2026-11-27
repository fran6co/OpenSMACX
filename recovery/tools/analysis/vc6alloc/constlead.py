#!/usr/bin/env python3
"""constlead.py CORPUS_DIR [--addr A,..]: constant-register formation on both sides of the non-exact functions
(candform's store gate, MATCHING_GUIDE 2.7b "Constant formation gate"): per value, the gate on each side, whether a
`#K` unit formed, and the store sites (our source lines) where the sides differ."""
import sys, os, re, pickle, argparse, collections
os.environ['VA_LIVE'] = '1'
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import features
import candform as C


def side(f, s):
    g = features.analyse(f, s)
    if not g:
        return None
    sites, real = C.const_sites(g)
    out = {}
    for v, ss in sites.items():
        ss = sorted(set(ss))
        st = [i for i in ss if C.store_weight(g, i)]
        out[v] = dict(gate=C.gate_of(g, v, ss, real.get(v)), formed=v in real, reg=real[v]['reg'] if v in real else None,
                      nsites=len(ss), stores=st, offs=[g['offs'][i] for i in st], texts=[g['texts'][i] for i in st])
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('corpus')
    ap.add_argument('--addr')
    a = ap.parse_args()
    want = {int(x, 16) for x in a.addr.split(',')} if a.addr else None
    for fn in sorted(os.listdir(a.corpus)):
        if not fn.endswith('.pkl'):
            continue
        d = pickle.load(open(os.path.join(a.corpus, fn), 'rb'))
        for addr, f in d.items():
            if f['exact'] or (want and addr not in want):
                continue
            try:
                I, O = side(f, 'image'), side(f, 'ours')
            except Exception as e:
                continue
            if not I or not O:
                continue
            lst = {off: ln for off, ln, tx in f['cod'][0]} if f['cod'] else {}
            o2i = {c[0]: o[0] for k, o, c in f['rows'] if o is not None and c is not None}
            for v in sorted(set(I) | set(O)):
                i, o = I.get(v), O.get(v)
                fi, fo = bool(i and i['formed']), bool(o and o['formed'])
                if fi == fo:
                    continue
                gi = i['gate'] if i else 0
                go = o['gate'] if o else 0
                print('%08X %-42s #%-6s image %s gate %.1f | ours %s gate %.1f %s' % (
                    addr, f['sym'][:42], v if v < 0x80000000 else v - (1 << 32), 'FORMED' if fi else 'imm   ', gi,
                    'FORMED' if fo else 'imm   ', go,
                    'gate-explained' if (gi >= C.GATE) == fi and (go >= C.GATE) == fo else 'not-gate'))
                if o:
                    unal = [(lst.get(off), t) for off, t in zip(o['offs'], o['texts']) if off not in o2i]
                    print('     our store sites (line): %s' % ' '.join(str(lst.get(off)) for off in o['offs']))
                    if unal:
                        print('     our stores with no image row: %s' % unal[:6])


if __name__ == '__main__':
    main()
