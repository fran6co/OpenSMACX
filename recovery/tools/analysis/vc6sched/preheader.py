"""preheader.py: named-local stores against loop-optimiser setups in scheduled windows (BACKEND 98).

The loop optimiser appends its setups (strength-reduction inits, then IV-elimination / test-replacement
stores) to a fresh preheader block that is merged after the statements written before the loop, so a
named store written before the loop always precedes every setup in tuple order.

    uv run python preheader.py calibrate CORPUS FEALL [exact|nonexact ...]   # tuple-order census (pos)
    uv run python preheader.py sweep APPLY_OUTPUT.txt                         # apply.py -v windows that move
                                                                              # a named store across a setup

A setup here is `mov DWORD PTR -N+[ebp], OFFSET ...`, or `mov reg, OFFSET ...` followed by a store of
that register into an unnamed frame temp. Call arguments loaded as `mov ecx, OFFSET` (this) are listed by
`sweep` too; read the window before treating one as a loop case.
"""
import sys, os, re, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

NAMED = re.compile(r'^mov\s+(DWORD|WORD|BYTE) PTR _\w+\$\d*\[e[bs]p[^\]]*\], ')
TMPOFF = re.compile(r'^mov\s+DWORD PTR -\d+\+\[ebp\], OFFSET')
REGOFF = re.compile(r'^mov\s+(e\w\w), OFFSET')
TMPREG = re.compile(r'^mov\s+DWORD PTR -\d+\+\[ebp\], (e\w\w)')
SETUP = re.compile(r'^mov\s+(DWORD PTR -\d+\+\[ebp\], |e\w\w, OFFSET)')


def calibrate(corpus, feall, wants):
    import data
    cnt = collections.Counter()
    for want in wants:
        for u, s, info, ws in data.corpus(corpus, feall, want):
            for wi, w in enumerate(ws):
                ns = sorted(w['nodes'], key=lambda x: x['pos'])
                txt = [(x['text'] or '') for x in ns]
                regoff, k = set(), ''
                for t in txt:
                    m = REGOFF.match(t)
                    if m: regoff.add(m.group(1))
                    m2 = TMPREG.match(t)
                    k += 'I' if TMPOFF.match(t) or (m2 and m2.group(1) in regoff) else 'N' if NAMED.match(t) else '.'
                if 'I' not in k or 'N' not in k: continue
                after = 'N' in k[k.index('I') + 1:]
                cnt[(want, 'named store after a setup' if after else 'named stores before the setups')] += 1
                if after:
                    print('%s %s %s window %d %s' % (want, info['addr'], s[:50], wi, k))
    for kv in sorted(cnt.items()): print('%s: %d' % kv)


def sweep(path):
    hdr = None
    for l in open(path, errors='replace'):
        if re.match(r'^[0-9A-F]{8} ', l):
            hdr, shown = l.strip(), False; continue
        m = re.match(r'\s+swapped: (.*?)  <->  (.*)  \((.*)\)$', l)
        if not m: continue
        a, b, d = m.groups(); k = None
        if NAMED.match(a) and SETUP.match(b): k = 'store must follow setup'
        elif SETUP.match(a) and NAMED.match(b): k = 'store must precede setup'
        if k:
            if not shown: print(hdr); shown = True
            print('    %s: %s | %s (%s)' % (k, a, b, d))


if __name__ == '__main__':
    if sys.argv[1] == 'calibrate': calibrate(sys.argv[2], sys.argv[3], sys.argv[4:] or ['exact'])
    elif sys.argv[1] == 'sweep': sweep(sys.argv[2])
    else: sys.exit(__doc__)
