#!/usr/bin/env python3
"""ejz.py: the edge-reload sets of one join block, per re-split epoch (gt2 r27, enemy_strategy B715 / battle_fight B468).

    VC6TRACE_LANE=<lane> uv run python vc6trace.py <scratch> <unit> <0xADDR> --tag T --raw \\
        --hook "eje 11a56 - [edx+6c]" \\
        --hook "ejz 11ab1 - [edi+6c] [[esi+8]+6c] [ebp]:Z [[edi+40]]:Z [[[esi+8]+44]]:Z"
    uv run python ejz.py <scratch>/trace/T.log BLOCK [--piece ID] [-v]

0x10711a56 (RTM; the edge-reload routine, BACKEND 57) runs after each re-split for every join B with two or more
predecessors. At 0x11ab1 it has formed, for one predecessor P, the set S = B[+0x40] (B's entry pieces) minus
P[+0x44] (P's exit pieces); S is loaded on that edge in ascending piece id (end of P, or an edge block when P has
two successors). Both sets come from the re-split's availability fixpoint 0x107240bd (BACKEND 102.x):
avail in = live in & OR of the predecessors' avail out. So:
  - a piece of B's entry becomes an edge reload exactly on the predecessors that do not deliver it, and only
    when at least one predecessor does; when none delivers it, it is a first-use load inside B instead;
  - colouring plays no part: every web in the re-split's visit set gets entry/exit pieces, served or not.
Epoch = number of `resplit` events (vc6trace's default hook) before the call, as in reloadmodel.
The piece ids pop a LIFO free stack in each re-split while parents are visited in ascending id, so of two webs cut
in one re-split the one cut first gets the higher id and loads last; each joint re-split flips such a pair
(idorder.py lineage / solve). The `:Z` suffix needs the c2proxy of 84b099c693 or later (rebuild with build.sh).
Delete the raw log after use (tens of MB)."""
import re, sys, argparse

R = re.compile(r'\[edi\+6c\]=(\w+) \[\[esi\+8\]\+6c\]=(\w+) \[ebp\]=\w+\{([^}]*)\} \[\[edi\+40\]\]=\w+\{([^}]*)\} '
               r'\[\[\[esi\+8\]\+44\]\]=\w+\{([^}]*)\}')
NEW = re.compile(r'\[esi\+1c\]=(\w+) edi=\w+ \[\[edi\]\+18\]=\S*?"([^"]*)" .*\[edi\+1c\]=(\w+)')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('log'); ap.add_argument('block', type=int)
    ap.add_argument('--piece', help='hex id: also print whether it is in B entry / P exit')
    ap.add_argument('-v', action='store_true', help="also print B's whole entry set")
    a = ap.parse_args()
    w = int(a.piece, 16) if a.piece else None
    ep = 0; alive = {}

    def lab(i):
        return '%s#%x' % (alive.get(i, '?'), i)
    for ln in open(a.log, errors='replace'):
        if ln.startswith('B resplit '):
            ep += 1; continue
        if ln.startswith('B new '):
            m = NEW.search(ln)
            if m:
                nm, t = m.group(2), m.group(3)
                alive[int(m.group(1), 16)] = nm or ('tmp' + t if t not in ('0', '?') else 'const')
            continue
        if not ln.startswith('B ejz '):
            continue
        m = R.search(ln)
        if not m or int(m.group(1), 16) & 0xffff != a.block:
            continue
        p = int(m.group(2), 16) & 0xffff
        bl = [int(x, 16) for x in m.group(4).split()]; pl = set(int(x, 16) for x in m.group(5).split())
        s = [x for x in bl if x not in pl]
        extra = '' if w is None else '  [%x: entry %d exit %d]' % (w, w in bl, w in pl)
        print('epoch %-3d P%-5d %s%s' % (ep, p, ' '.join(lab(x) for x in s) or '-', extra))
        if a.v:
            print('    entry: ' + ' '.join(lab(x) for x in bl))


if __name__ == '__main__':
    main()
