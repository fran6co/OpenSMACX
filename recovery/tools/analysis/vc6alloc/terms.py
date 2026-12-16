"""terms.py PKL FUNC NPASS LABEL... : per-block priority terms (upd: + A*w for a referenced block, -A live-through)
of each piece LABEL in weight pass NPASS, with the sum. upd exists only in the pass that created the piece: use the
piece's creation pass (a --resplit view names it). (sg, 2026-12-16)"""
import sys, pickle
pkl, fn, np = sys.argv[1], sys.argv[2], int(sys.argv[3])
f = pickle.load(open(pkl, 'rb'))[fn]
for lab in sys.argv[4:]:
    tot, rows = 0, []
    for b in f['blocks']:
        if b['npass'] != np: continue
        for (l, sg, A, w) in b.get('upd', []):
            if l != lab: continue
            t = A * w if sg == '+' else -A
            tot += t; rows.append('b%d d%d nb%d %s A%d w%d =%+d' % (b['num'], b['depth'], b['nb'], sg, A, w, t))
    print('%s pass %d sum %d: %s' % (lab, np, tot, '  '.join(r for r in rows if not r.endswith('=+0'))))
