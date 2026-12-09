#!/usr/bin/env python3
"""servewhy.py: why one allocator piece got (or did not get) a register, from a vc6trace report.

    servewhy.py REPORT LABEL [LABEL ...]       (REPORT = vc6trace.py text output, RTM or SP3)
    servewhy.py REPORT --list PATTERN          (serve records whose label matches PATTERN)

For each LABEL (e.g. 'tmp7c6#a5') it prints the piece's serve record (pass, priority, benefit, refs, outcome,
available set), the blocks it covers in the weight pass it was served from, and for every register the pieces
served on that register before it whose block sets meet its own (the competitors). A register with no such
piece is free over the whole piece, so a piece with benefit > 0 and at least one free register is served
(priority only orders the worklist; a negative priority is no bar). A piece with no free register goes to the
no-register path (BACKEND, "The no-register path 0x1071700b"): requeued once, then split at a pass end; the
split pieces of an address CSE whose source register is decided are forwarded into their uses by the
0x107683e3 pre-check ('deferred (pre-check 1)'), the image's re-formed [reg+K] operands.

Block sets come from the weight-pass listing (a piece is in a block when the pass lists a reference to it or
a 'live in' / 'live through' priority step there). The 'held by' lines of the serving table are truncated by
the tracer, so they are not used.
"""
import re, sys, argparse

REGS = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp')
PASS = re.compile(r'^== register class (\d+): weight pass (\d+) ==')
BLOCK = re.compile(r'^ block (\d+) ')
REF = re.compile(r'^    (\S.*?)\s+refs \d+')
STEP = re.compile(r'^    [+-] (\S.*?)\s+priority ')
SERVE = re.compile(r'^  (\d+)\s{2,}(\S.*?)\s+(-?\d+)\s+(-?\d+)\s+(\d+)\s+([0-9a-f]+)\s{2}(.*)$')


def parse(path):
    blocks = {}        # (class, pass) -> {label: set(blocks)}
    serves = []        # in serving order
    cur = blk = None; in_serve = False
    for line in open(path, errors='replace'):
        line = line.rstrip('\n')
        m = PASS.match(line)
        if m:
            cur = (int(m.group(1)), int(m.group(2))); blocks.setdefault(cur, {}); in_serve = False; continue
        if line.startswith('== serving order'):
            in_serve = True; cur = None; continue
        if line.startswith('== '):
            in_serve = False; cur = None; continue
        if in_serve:
            m = SERVE.match(line)
            if m:
                p, lab, prio, ben, refs, key, rest = m.groups()
                rest = rest.strip()
                if rest.startswith('not served') or rest.startswith('deferred'):
                    out = rest[:rest.index(')') + 1] if ')' in rest else rest; avail = []
                else:
                    parts = rest.split('|')[0].split()
                    out, avail = parts[0], parts[1:]
                serves.append(dict(npass=int(p), label=lab, prio=int(prio), benefit=int(ben), refs=int(refs),
                                   out=out, avail=avail, resplit='[re-split pass follows]' in rest))
            continue
        if cur is None: continue
        m = BLOCK.match(line)
        if m: blk = int(m.group(1)); continue
        m = REF.match(line) or STEP.match(line)
        if m and blk is not None:
            blocks[cur].setdefault(m.group(1), set()).add(blk)
    return blocks, serves


def piece_blocks(blocks, label, npass):
    """the piece's blocks in the latest weight pass <= npass that lists it (class 0)"""
    for p in range(npass, 0, -1):
        s = blocks.get((0, p), {}).get(label)
        if s: return s, p
    return set(), None


def rng(s):
    s = sorted(s); out = []; i = 0
    while i < len(s):
        j = i
        while j + 1 < len(s) and s[j + 1] == s[j] + 1: j += 1
        out.append(str(s[i]) if i == j else '%d-%d' % (s[i], s[j])); i = j + 1
    return ' '.join(out)


def explain(blocks, serves, label):
    idx = [i for i, s in enumerate(serves) if s['label'] == label]
    if not idx: return '%s: no serve record' % label
    i = idx[-1]; s = serves[i]
    mine, wp = piece_blocks(blocks, label, s['npass'])
    L = ['%s: pass %d, priority %d, benefit %d, refs %d -> %s (available: %s)%s' % (
        label, s['npass'], s['prio'], s['benefit'], s['refs'], s['out'], ' '.join(s['avail']) or '-',
        ', re-split follows' if s['resplit'] else ''),
        '  blocks (weight pass %s): %s' % (wp, rng(mine))]
    free = []
    for r in REGS:
        comp = []
        for t in serves[:i]:
            if t['out'] != r: continue
            tb, _ = piece_blocks(blocks, t['label'], t['npass'])
            both = tb & mine
            if both: comp.append('%s (pass %d, prio %d; shared blocks %s)' % (t['label'], t['npass'], t['prio'], rng(both)))
        if comp: L.append('  %-3s held: %s' % (r, '; '.join(comp[:4]) + (' ...+%d' % (len(comp) - 4) if len(comp) > 4 else '')))
        else: free.append(r)
    L.append('  free over the whole piece: %s' % (' '.join(free) or 'none (starved: no-register path)'))
    return '\n'.join(L)


if __name__ == '__main__':
    ap = argparse.ArgumentParser(); ap.add_argument('report'); ap.add_argument('labels', nargs='*'); ap.add_argument('--list')
    a = ap.parse_args(); blocks, serves = parse(a.report)
    if a.list:
        for s in serves:
            if re.search(a.list, s['label']):
                print('%2d %-28s prio %6d ben %4d refs %3d -> %s' % (s['npass'], s['label'], s['prio'], s['benefit'], s['refs'], s['out']))
    for lab in a.labels: print(explain(blocks, serves, lab))
