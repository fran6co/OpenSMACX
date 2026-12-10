#!/usr/bin/env python3
"""edgeplace.py: edge block or join head, read per join from a reloadmodel trace (sk r16, 2026-12-10).

    edgeplace.py join LOG B [--all]        per epoch, every predecessor edge of join B: its placement and loads, each
                                           load's piece instance and the re-split that ends it, and whether it is emitted
    edgeplace.py epochs LOG                the re-split that opens each epoch (trigger = the last pick before it)
    edgeplace.py at LOG OFF[,OFF..]      our emitted load offsets (hex, as fe's right column) -> their reload decision and
                                           the history of that join
    edgeplace.py lost LOG B                the loads into B that a later epoch drops: which re-split deletes their
                                           instance, and what B's edges carry afterwards

LOG is a `reloadmodel.py trace` log (the hooks eje/ejs/ejb/ejr plus the reload creators).

The placement rule (BACKEND 57, reloadmodel R2, checked here on prune_protos B202):
  - 0x10711a56 runs after each re-split for every join B with two or more predecessors. For each predecessor edge P,
    in list order, it forms the set of B's live-in pieces that P does not deliver. An empty set costs nothing.
  - P with one successor: the loads go at the end of P. P critical (two successors): a new edge block, or a retarget
    onto the block made last for B in this call when the set is equal.
  - A piece that begins inside B (or inside an edge block, which then has one successor) is not live into B: it gets
    a first-use load in front of its first reference instead, i.e. at the head of B.
  - Edge blocks are made once and kept; a later epoch only refills them. When a re-split deletes the instances whose
    loads were in an edge block and B's new pieces begin inside B, the block empties and its edge goes straight to B
    (or, after cross-jumping, to another edge block with the same tail). So "edge block or join head" is decided by
    the LAST epoch: whether B's piece is live into B on that edge after the last re-split that touches it.
  - A load made for an instance that a later re-split deletes can still be emitted (reloadmodel R3, "kept"): the
    edge block keeps the tuple and the final register. prune_protos 0xCAB/0xCAE and battle_fight 0x33DE/0x33E1 are such.
  - Two edge blocks of one join cost one block and one `jmp` (instead of two blocks) when the cross-jumper merges
    them: their load sequences must end alike, i.e. the smaller set is the highest-id suffix of the larger, because
    loads are made in ascending piece id. So "extra edge block with a jmp in the image" usually means the image's
    piece ids inside one edge block are in the other order (BACKEND 59 id order), not that a load moved.

Readings on current main (sk r16, traces in .opensmacx/work/sk/r16, logs deleted after parsing):
  prune_protos B202 (image 0x58016B): epoch 12 makes E(P201) {tmp7ec#4 edi, tmp8ed#33 ebx} (emitted 0xCAB/0xCAE,
    instances later deleted, kept) and E(P198)/E(P195) refilled in epoch 16 with {#47 edi, #63 ebx}: same order,
    cross-jumped into one. Image: E(P201) is `ebx, edi` (tmp8ed's id lower), 0x5801DB `edi, ebx`: no merge, the
    extra block and jmp. Fact: the epoch-12 id order tmp8ed < tmp7ec (nc's idorder solve).
  consider_designs B163 (image exit_b 0x581BE5): E(P161) epoch 9 {weapon#94 ebx, armor_id esi} ascending, E(P160)
    epoch 10 {armor_id#1f6 esi}: {esi} is the high-id suffix, tails merge (ours 0x97E falls into 0x981). Image
    exit_b is `esi, ebx`: armor_id's id below weapon's, no merge. Same id-order fact.
  diplomacy_check B289 (image 0x53B9B5): E(P287) epoch 30 {?#80} is the reload-only target in both; only the
    register differs (validated: the placement matches).
  probe B414 (image 0x5A1D9E): ours loads _cost#4f (epoch 3) and _veh_id#271 (epoch 4) at the end of E(P412), an
    epoch-0 edge block; both instances survive. Image has no loads: its cost/veh_id pieces are not live into B414
    (serving fact: cost's priority, fn/probe.md nm r5 margin 172).
  battle_fight B829 (image 0x509F1D): ours carries loads at the end of P828 (epoch-19 instances deleted at 22 but
    kept and emitted) and in a new edge block on P686 (epoch 22), hence the jmp; the image loads all three at the
    head of B829 (first-use: its pieces begin inside B829).
  menu_proc B279: ours loads the const-0 piece ?#1c (edi, `xor edi,edi`, epoch 3 re-split by _mask#3e) at the end
    of P278; the image's const 0 is not live into B279 in edi (serving fact).
  spot_all 0x5B83FD/0x5B8400: ours has no loads at that join at all (edi/ebx not split there): serving, not placement.
"""
import sys, os, re, argparse, collections
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import reloadmodel as RM  # noqa: E402
T = RM.T


def scan(log):
    """reloadmodel.load plus the epoch openings and instance ends"""
    D = RM.load(log)
    # reloadmodel.emitted() needs a piece name; an unnamed compiler temporary (`?#id`) whose load reads an unnamed
    # `-N+[ebp]` home was never counted (prune_protos 0xCAB, diplomacy_check 0x1029). Count it here.
    last = {}
    for k, L in enumerate(D['loads']):
        last[L.get('tup')] = k
    for k, L in enumerate(D['loads']):
        if L['emitted'] or L['kind'] == 'edge-const' or not L['id'] or L.get('name') or last.get(L.get('tup')) != k:
            continue
        w = D['tmap'].get(L['tup'])
        t = (w or {}).get('text', '')
        if w and w.get('op') == RM.LOAD_OP and re.match(r'mov [a-z]+, DWORD PTR -?\d+\+\[ebp\]$', t):
            L['emitted'] = True; L['off'] = w['off']; L['text'] = t; L['eblk'] = w.get('blk')
    ev = T.parse(log)
    epoch = 0; last_pick = None; opens = [None]
    alive = {}; ninst = 0; end = {}; inst_name = {}
    for n, v in ev:
        if n == 'pick' and len(v) > 11:
            last_pick = (v[10] if isinstance(v[10], str) else '?') + '#%x' % (v[11] or 0)
            if v[11] in alive and isinstance(v[10], str) and v[10]:
                inst_name.setdefault(alive[v[11]], v[10])
        elif n == 'resplit':
            epoch += 1; opens.append(last_pick)
        elif n == 'new':
            ninst += 1; alive[v[0]] = ninst
        elif n == 'del':
            j = alive.pop(v[0], None)
            if j is not None:
                end[j] = epoch
    D['opens'] = opens; D['end'] = end; D['inst_name'] = inst_name
    made = {}
    for d in D['decisions']:
        if d['made']:
            made[d['made']] = 'E(P%d)@%d' % (d['P'], d['epoch'])
    D['made'] = made
    return D


def pname(D, d):
    return 'P%d' % d['P'] if d['P'] != 0xffff else D['made'].get(d['pptr'], 'E?')


def lab(D, L):
    s = RM.label(L)
    if L['kind'] != 'edge-const' and L.get('inst') is not None:
        e = D['end'].get(L['inst'])
        s += '[i%d%s]' % (L['inst'], ' del@%d' % e if e is not None else '')
    if L['emitted']:
        s += '@%x' % L['off']
    return s


def cmd_epochs(a):
    D = scan(a.log)
    for e, t in enumerate(D['opens']):
        print('epoch %d opened by %s' % (e, t or '(start)'))


def cmd_join(a):
    D = scan(a.log)
    B = a.B
    prev = None
    for d in D['decisions']:
        if d['B'] != B:
            continue
        if not a.all and not d['loads'] and d['act'] is None:
            continue
        if d['epoch'] != prev:
            print('epoch %d (opened by %s)' % (d['epoch'], D['opens'][d['epoch']] or 'start'))
            prev = d['epoch']
        place = d['act'] or ('end of P' if not d['crit'] else 'edge block')
        print('  %-12s %-8s %-10s %s' % (pname(D, d), 'critical' if d['crit'] else 'one succ', place,
                                        ' '.join(lab(D, L) for L in d['loads']) or '(nothing)'))


def cmd_lost(a):
    D = scan(a.log)
    B = a.B
    byedge = collections.defaultdict(list)
    for d in D['decisions']:
        if d['B'] == B:
            byedge[pname(D, d) if d['P'] == 0xffff else 'P%d' % d['P']].append(d)
    for e, ds in byedge.items():
        last = max(x['epoch'] for x in ds)
        lastloads = [L for x in ds if x['epoch'] == last for L in x['loads']]
        emitted = [L for x in ds for L in x['loads'] if L['emitted']]
        print('%s: last epoch %d carries %s; emitted: %s' % (e, last, ' '.join(lab(D, L) for L in lastloads) or 'nothing',
                                                             ' '.join(lab(D, L) for L in emitted) or 'none'))
        for x in ds:
            for L in x['loads']:
                if L['emitted'] or L['kind'] == 'edge-const':
                    continue
                j = D['end'].get(L.get('inst'))
                if j is not None:
                    print('    %s (made epoch %d) deleted by the re-split opening epoch %d (trigger %s)' % (
                        lab(D, L), x['epoch'], j + 1, D['opens'][j + 1] if j + 1 < len(D['opens']) else '?'))


def cmd_at(a):
    """our emitted offsets -> the reload that made each (kind, decision, instance) and the join history of its B"""
    D = scan(a.log)
    offs = [int(x, 16) for x in a.offs.split(',')]
    Bs = []
    for L in D['loads']:
        if L['emitted'] and L['off'] in offs:
            d = L['dec']
            print('%x %s  kind %s  epoch %d  %s' % (L['off'], lab(D, L), L['kind'], L['epoch'],
                  'B%d <- %s %s' % (d['B'], pname(D, d), d['act'] or ('end of P' if not d['crit'] else 'edge block')) if d else 'no edge decision'))
            if d and d['B'] not in Bs:
                Bs.append(d['B'])
    seen = {L['off'] for L in D['loads'] if L['emitted']}
    for o in offs:
        if o not in seen:
            print('%x: no created load is emitted here (a join load with no creation event, or not a reload)' % o)
    for B in Bs:
        print('-- join B%d' % B)
        a.B = B; a.all = False
        cmd_join(a)


def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd', required=True)
    p = sp.add_parser('join'); p.add_argument('log'); p.add_argument('B', type=int); p.add_argument('--all', action='store_true')
    p.set_defaults(f=cmd_join)
    p = sp.add_parser('epochs'); p.add_argument('log'); p.set_defaults(f=cmd_epochs)
    p = sp.add_parser('lost'); p.add_argument('log'); p.add_argument('B', type=int); p.set_defaults(f=cmd_lost)
    p = sp.add_parser('at'); p.add_argument('log'); p.add_argument('offs'); p.set_defaults(f=cmd_at)
    a = ap.parse_args()
    a.f(a)


if __name__ == '__main__':
    main()
