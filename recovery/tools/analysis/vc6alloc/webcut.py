#!/usr/bin/env python3
"""webcut.py S2.pkl WEB [--blocks B,B..]: why a web (typically a load-CSE temporary) was cut (sg r108, MATCHING_GUIDE 4.0zk2).

Reads a `step2.py trace` pickle (S2.pkl) and prints:
  - the web as first built (re-split snapshot 0): references (block, d/u) and live blocks;
  - its serve index and register, or the re-split that replaced it and the pieces it became;
  - every walk that reached demand = regs in the web's blocks (serve, walking web, block, tuple opcode),
    with the walks that ran while the web was still unserved marked CUT;
  - for each of those walks, the webs live in that block that were already served (they hold registers and
    count in the demand) and the ones still unserved (they do not count).
A load-CSE web cut this way re-reads its source at each piece (BACKEND 75.13). Compare two sources (ours and a
variant that keeps the web) to find the served web that adds the one unit of demand.
WEB is a label as the trace prints it (tmp4ba#4e); a prefix (tmp4ba) lists every web of that symbol."""
import argparse, pickle


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('s2'); ap.add_argument('web')
    ap.add_argument('--blocks', help='blocks to inspect instead of the web\'s own live blocks')
    a = ap.parse_args()
    d = pickle.load(open(a.s2, 'rb'))
    snaps = d['col'][0]
    serve_of = {}
    for i, s in enumerate(d['serves']):
        serve_of.setdefault(s['name'], (i, s['out'], s['split']))
    batches = {i: names for i, names in d['batches']}
    first = snaps[0]
    # every web of every re-split snapshot (a piece made by a later re-split can hold a register too)
    allwebs = {}
    for s in snaps:
        for k, kv in s.items():
            allwebs.setdefault(k, kv)
    webs = [k for k in first if k == a.web or k.split('#')[0] == a.web]
    if not webs:
        raise SystemExit('webcut: %s not in the first snapshot' % a.web)
    for w in webs:
        v = first[w]
        live = sorted(v['live'])
        print('%s refs %s live %s' % (w, [(b, t) for b, _, t in v['refs']], live))
        if w in serve_of:
            i, reg, sp = serve_of[w]
            print('  served #%d -> %s%s' % (i, reg, ' (its walk split)' if sp else ''))
            unserved_until = i
        else:
            cut = [i for i in sorted(batches) if w in batches[i]]
            unserved_until = cut[0] if cut else len(d['serves'])
            print('  never served whole; re-split after serve(s) %s' % cut)
            sym = w.split('#')[0]
            for n, s in enumerate(snaps[1:], 1):
                for k, pv in s.items():
                    if k.split('#')[0] == sym and set(pv['live']) & set(live):
                        print('    snapshot %d piece %s refs %s -> %s' % (n, k, [(b, t) for b, _, t in pv['refs']],
                                                                      serve_of.get(k, 'not served')))
        blocks = set(map(int, a.blocks.split(','))) if a.blocks else set(live)
        seen = set()
        for g in d['gates']:
            if g['block'] in blocks and g['demand'] >= g['regs'] and (g['serve'], g['block']) not in seen:
                seen.add((g['serve'], g['block']))
                s = g['serve']; name = d['serves'][s]['name']
                tag = 'CUT' if s < unserved_until or (w not in serve_of and s == unserved_until) else '   '
                held = sorted('%s:%s#%d' % (k, serve_of[k][1], serve_of[k][0]) for k, kv in allwebs.items()
                              if g['block'] in kv['live'] and k in serve_of and serve_of[k][0] < s)
                free = sorted(k for k, kv in first.items()
                              if g['block'] in kv['live'] and not k.startswith('const ')
                              and (k not in serve_of or serve_of[k][0] > s) and k != name)
                print('  %s walk of serve %d %s: demand %d at b%d op %d' % (tag, s, name, g['demand'], g['block'], g['op']))
                print('      served before it, live in b%d: %s' % (g['block'], ', '.join(held) or '-'))
                print('      unserved first-snapshot webs live in b%d (not counted): %s' % (g['block'], ', '.join(free) or '-'))


if __name__ == '__main__':
    main()
