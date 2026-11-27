#!/usr/bin/env python3
"""density.py DUMP FE_ALL [--listing ASM --sym SYM] [--max-delta N] [--pairs K]

Frame-slot ORDER for frames over 0x80 bytes (SLOTS.md): VC6 re-sorts the packed slot records before handing out
offsets (0x10750f58, a K&R quicksort: middle element swapped to lo as pivot, records with a strictly greater key
moved in front, key = slot reference count * 1000 / slot size, signed idiv).  The first slot after the sort gets
the address nearest ebp.  This tool

  1. reads the tracer dump (vc6trace.py without --explain): the packing walk (each symbol's size and counted
     references) and the slot membership (which symbols share a slot, and the final offset of each slot);
  2. simulates the sort and checks it reproduces our own offsets (`ours: order reproduced`);
  3. maps each of our slots to the image offset it has on fe-aligned rows (as smap.py does) and so gets the
     image's slot order;
  4. searches the smallest reference-count changes (one slot, then pairs among the misplaced slots) under which
     the simulated sort gives the image's order, and prints each slot's members and, with --listing/--sym, the
     source lines that reference the slot (where a read or store would be added or removed).

A count change is a change of static references (each operand occurrence counts 1, a read-modify-write 2, no loop
weight; references are counted before cross-jumping, so a merged tail still counts all its copies).  Membership
first (smap.py bijection-off), order second: this tool assumes the slots themselves are right."""
import sys, re, argparse, collections, itertools


def parse_dump(path):
    t = open(path, errors='replace').read()
    walk = {}
    m = re.search(r'== frame packing walk[^\n]*\n(.*?)\n\n', t, re.S)
    if m:
        for nm, sz, rf in re.findall(r'(\S+)\[size (\d+), refs (\d+)\]', m.group(1)):
            walk[nm] = (int(sz), int(rf))
    slots = []
    m = re.search(r'== slot membership[^\n]*\n(.*?)\n\n', t, re.S)
    if m:
        for l in m.group(1).split('\n'):
            mm = re.match(r'\s+slot (\d+)\s+offset (\S+)\s+(.*)', l)
            if not mm:
                continue
            mem = [(a.lstrip('*'), int(b)) for a, b in re.findall(r'(\*?[^\s(]+)\((\d+)\)', mm.group(3))]
            off = mm.group(2)
            slots.append(dict(idx=int(mm.group(1)), off=int(off.rstrip('?')) if off.rstrip('?').lstrip('-').isdigit() else None,
                              guess=off.endswith('?'), members=mem))
    for s in slots:
        s['size'] = max((walk.get(n, (4, 0))[0] for n, _ in s['members']), default=4)
        s['count'] = sum(c for _, c in s['members'])
    slots.sort(key=lambda s: s['idx'])
    # parameter home slots (printed with a negative offset, i.e. above ebp) are not sorted
    return [s for s in slots if s['off'] is None or s['off'] > 0]


def key(count, size):
    return int(count * 1000 / size)


def qsort_order(recs):
    """recs: list of (id, count, size) in creation order -> list of ids after 0x10750f58"""
    a = list(recs)

    def k(i):
        return key(a[i][1], a[i][2])

    def qs(lo, hi):
        while lo < hi:
            mid = (lo + hi) // 2
            a[lo], a[mid] = a[mid], a[lo]
            last = lo
            for j in range(lo + 1, hi + 1):
                if k(j) > k(lo):
                    last += 1
                    a[last], a[j] = a[j], a[last]
            a[lo], a[last] = a[last], a[lo]
            qs(lo, last - 1)
            lo = last + 1
    qs(0, len(a) - 1)
    return [r[0] for r in a]


def image_offsets(fe):
    pairs = collections.defaultdict(collections.Counter)
    for l in open(fe):
        if '|' not in l:
            continue
        a, b = l[2:].split('|', 1)
        ra = re.findall(r'ebp ([-+]) (0x[0-9a-f]+)\]', a)
        rb = re.findall(r'ebp ([-+]) (0x[0-9a-f]+)\]', b)
        if len(ra) == 1 and len(rb) == 1 and ra[0][0] == '-' and rb[0][0] == '-':
            oa = re.sub(r'ebp [-+] 0x[0-9a-f]+', 'S', a).split()[1:2]
            ob = re.sub(r'ebp [-+] 0x[0-9a-f]+', 'S', b).split()[1:2]
            if oa == ob:
                pairs[int(rb[0][1], 16)][int(ra[0][1], 16)] += 1
    return pairs


def slot_lines(asm, sym, slots):
    """our source lines per slot offset (instructions that address -off+[ebp] or a member name)"""
    if not asm or not sym:
        return {}
    on = False; line = None; out = collections.defaultdict(set)
    names = {}
    for s in slots:
        for n, _ in s['members']:
            names[n] = s['idx']
    offs = {s['off']: s['idx'] for s in slots if s['off'] is not None}
    for l in open(asm, errors='replace'):
        if l.startswith(sym + ' PROC'):
            on = True; continue
        if on and l.startswith(sym + ' ENDP'):
            break
        if not on:
            continue
        m = re.match(r'; (\d+)\s*:', l)
        if m:
            line = int(m.group(1)); continue
        for nm in re.findall(r'(_\w+)\$\d*\[ebp\]', l):
            if nm in names:
                out[names[nm]].add(line)
        for o in re.findall(r'-(\d+)\+\[ebp\]', l):
            if int(o) in offs:
                out[offs[int(o)]].add(line)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('dump'); ap.add_argument('fe')
    ap.add_argument('--listing'); ap.add_argument('--sym')
    ap.add_argument('--max-delta', type=int, default=24)
    ap.add_argument('--pairs', type=int, default=10, help='misplaced slots tried in pairs')
    ap.add_argument('--show', type=int, default=8)
    a = ap.parse_args()
    slots = parse_dump(a.dump)
    if not slots:
        sys.exit('no slot membership in the dump')
    byidx = {s['idx']: s for s in slots}
    recs = [(s['idx'], s['count'], s['size']) for s in slots]
    sim = qsort_order(recs)
    known = [s['idx'] for s in sorted((s for s in slots if s['off'] is not None and not s['guess']), key=lambda s: s['off'])]
    simk = [i for i in sim if i in set(known)]
    print('slots %d; ours: order %s' % (len(slots), 'reproduced' if simk == known else 'NOT reproduced (sim %s, ours %s)' % (simk, known)))
    pairs = image_offsets(a.fe)
    img = {}
    for s in slots:
        if s['off'] is not None and s['off'] in pairs:
            img[s['idx']] = pairs[s['off']].most_common(1)[0][0]
    # one image offset per our slot; when two of ours claim one image offset keep the stronger
    claim = {}
    for i, o in img.items():
        c = pairs[byidx[i]['off']][o]
        if o not in claim or c > claim[o][1]:
            claim[o] = (i, c)
    img = {i: o for o, (i, c) in claim.items()}
    target = [i for i, _ in sorted(img.items(), key=lambda x: x[1])]

    def order_ok(rs):
        o = [i for i in qsort_order(rs) if i in img]
        return o == target, o

    ok, cur = order_ok(recs)
    mis = [i for p, i in enumerate(cur) if target[p] != i]
    print('image order over %d mapped slots: %s; misplaced %d' % (len(target), 'MATCHES' if ok else 'differs', len(mis)))
    for i in target:
        s = byidx[i]
        print('  slot %-3d ours -%-5s image -%-5s count %3d size %4d key %6d  %s' % (
            i, s['off'], img[i], s['count'], s['size'], key(s['count'], s['size']),
            ' '.join('%s(%d)' % m for m in s['members'][:6])))
    if ok:
        return
    lines = slot_lines(a.listing, a.sym, slots)
    sols = []
    for i in byidx:
        for d in range(-a.max_delta, a.max_delta + 1):
            if d == 0 or byidx[i]['count'] + d < 1:
                continue
            rs = [(j, c + (d if j == i else 0), sz) for j, c, sz in recs]
            if order_ok(rs)[0]:
                sols.append((abs(d), [(i, d)]))
    if not sols:
        cand = list(dict.fromkeys(mis))[:a.pairs]
        rng = range(-a.max_delta // 2, a.max_delta // 2 + 1)
        for i, j in itertools.combinations(cand, 2):
            for di in rng:
                for dj in rng:
                    if not di or not dj or byidx[i]['count'] + di < 1 or byidx[j]['count'] + dj < 1:
                        continue
                    rs = [(k, c + (di if k == i else dj if k == j else 0), sz) for k, c, sz in recs]
                    if order_ok(rs)[0]:
                        sols.append((abs(di) + abs(dj), [(i, di), (j, dj)]))
    sols.sort(key=lambda x: x[0])
    if not sols:
        print('no single or pair count change reproduces the image order (membership may still differ: smap.py)')
        return
    print('smallest count changes that give the image order:')
    seen = set()
    for cost, ch in sols:
        k = tuple(ch)
        if k in seen:
            continue
        seen.add(k)
        print('  cost %d: %s' % (cost, '; '.join('slot %d %+d refs (%s)%s' % (
            i, d, ' '.join(n for n, _ in byidx[i]['members'][:4]),
            ' lines %s' % sorted(x for x in lines.get(i, ()) if x)[:12] if lines else '') for i, d in ch)))
        if len(seen) >= a.show:
            break


if __name__ == '__main__':
    main()
