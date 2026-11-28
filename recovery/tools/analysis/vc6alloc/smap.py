#!/usr/bin/env python3
"""smap.py FE_ALL [LISTING SYM] : frame-slot comparison of one function, from a `fe.py --all` dump.

Every aligned fe row whose image and ours operands each name one [ebp +- K] slot and have the same mnemonic
gives a pair (our offset, image offset).  Printed:

  - per our offset that does not map 1:1: the image offsets it feeds (with our listing names when LISTING and
    SYM, the decorated name, are given);
  - `offset-mismatched`: rows whose image offset differs from ours;
  - `bijection-off`: rows outside a greedy maximum one-to-one matching between our offsets and image offsets.

For frames over 0x80 bytes the slots are re-sorted by references per byte (SLOTS.md), so offsets move with any
count change; `bijection-off` measures slot MEMBERSHIP (which values share a slot) and does not move with the
sort.  Use it as the slot rung there (coordinator decision 2026-11-27).  offb.py lists the off-matching rows."""
import sys, re, collections


def names_of(asm, sym):
    names = collections.defaultdict(list)
    if not asm or not sym:
        return names
    pre = []
    for l in open(asm, errors='replace'):
        m = re.match(r'(\S+)\$ = (-?\d+)', l)
        if m:
            pre.append((m.group(1), int(m.group(2))))
        if l.startswith(sym + ' PROC'):
            for n, o in pre:
                names[o].append(n)
            break
        if re.match(r'\S+\s+PROC', l):
            pre = []
    return names


def pairs_of(fe):
    pairs = collections.defaultdict(collections.Counter)
    for l in open(fe):
        if '|' not in l:
            continue
        a, b = l[2:].split('|', 1)
        ra = re.findall(r'ebp ([-+]) (0x[0-9a-f]+|[0-9]+)\]', a)
        rb = re.findall(r'ebp ([-+]) (0x[0-9a-f]+|[0-9]+)\]', b)
        if len(ra) == 1 and len(rb) == 1:
            ia = int(ra[0][1], 0) * (-1 if ra[0][0] == '-' else 1)
            ib = int(rb[0][1], 0) * (-1 if rb[0][0] == '-' else 1)
            oa = re.sub(r'ebp [-+] (?:0x[0-9a-f]+|[0-9]+)', 'S', a).split()[1:2]
            ob = re.sub(r'ebp [-+] (?:0x[0-9a-f]+|[0-9]+)', 'S', b).split()[1:2]
            if oa == ob:
                pairs[ib][ia] += 1
    return pairs


def bijection(pairs):
    P = sorted(((c, ib, ia) for ib in pairs for ia, c in pairs[ib].items()), reverse=True)
    ua, ub, M = set(), set(), {}
    for c, ib, ia in P:
        if ib in ub or ia in ua:
            continue
        ub.add(ib); ua.add(ia); M[ib] = ia
    return M


def main():
    fe = sys.argv[1]
    asm = sys.argv[2] if len(sys.argv) > 3 else None
    sym = sys.argv[3] if len(sys.argv) > 3 else None
    names = names_of(asm, sym)
    pairs = pairs_of(fe)
    bad = tot = 0
    for ib in sorted(pairs):
        c = pairs[ib]
        tot += sum(c.values())
        bad += sum(c.values()) - c.get(ib, 0)
        if c.most_common(1)[0][0] != ib or len(c) > 1:
            print('%6d %-40s %s' % (ib, ','.join(names.get(ib, []))[:40], dict(c.most_common(4))))
    M = bijection(pairs)
    on = sum(pairs[ib][ia] for ib, ia in M.items())
    print('rows', tot, 'offset-mismatched', bad)
    print('bijection-off', tot - on)


if __name__ == '__main__':
    main()
