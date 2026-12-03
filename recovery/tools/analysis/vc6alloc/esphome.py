#!/usr/bin/env python3
"""esphome.py FE_ALL : frame homes of an esp frame (frame pointer omitted), image vs ours.

offb.py/smap.py read `[ebp - K]` homes; in an esp frame the same home is `[esp + K]` with K shifted by every
push, pop and esp adjustment in front of the instruction. This walks both columns of an fe `--all` diff in
address order, tracks the esp depth per side (push/pop +-4, `sub esp,N` / `add esp,N`, `call` leaves it to
the caller's `add esp`), and turns each `[esp + K]` operand into a frame offset F = K - depth (F relative to
esp right after the prologue's `sub esp,N`: locals are 0 .. N-4, saved registers and the return address
follow, parameter homes come after them). Then, as smap.py does for ebp frames, it pairs our homes with the
image's on rows whose operand shape agrees (majority vote, one-to-one), and lists:

  - the home map (ours F -> image F) with its vote count; a pair whose two sides differ is a home the image
    gives another offset;
  - a swap: two of our homes that trade offsets in the image (the usual esp-frame symptom: two slots of the
    same size ordered differently, see SLOTS.md "esp frames");
  - the differing rows with both sides' frame offsets.

The depth walk is linear in address order. VC6 keeps esp balanced at every join it emits, except that a
callee-saved push can sit inside the first arm of an `if` (shrink-wrapped prologue, e.g. sub_5cdd10's
`push ebx` after `jle`); rows after the matching `pop` on the other path are then off by 4 on one side.
Such rows show up as a constant +-4 shift of every home in a range and are reported, not hidden.
Diagnostic only."""
import sys, re, collections, argparse

MEM = re.compile(r'\[esp \+ (0x[0-9a-f]+|\d+)\]|\[esp\]')


def depth_step(text, depth):
    t = text.split()
    if not t:
        return depth
    op = t[0]
    if op == 'push':
        return depth + 4
    if op == 'pop':
        return depth - 4
    m = re.match(r'(sub|add) esp, (0x[0-9a-f]+|\d+)$', text.strip())
    if m:
        v = int(m.group(2), 0)
        return depth + v if m.group(1) == 'sub' else depth - v
    return depth


def homes(text, depth):
    out = []
    for m in MEM.finditer(text):
        k = int(m.group(1), 0) if m.group(1) else 0
        # a push's own operand is read before the push moves esp
        out.append(k - depth)
    return out


def shape(text):
    return MEM.sub('S', re.sub(r'\b(e[a-d]x|e[sd]i|ebp|[a-d][lh])\b', 'R', text)).split()


class Walker:
    """esp depth of one column. The first `sub esp, N` defines F = 0. An epilogue (the run of pop / add esp
    in front of a `ret`) is undone at the `ret`, so the code after an early return continues at the body's
    depth."""

    def __init__(self):
        self.depth, self.started, self.tail = 0, False, None

    def step(self, text):
        if not text:
            return []
        if not self.started and re.match(r'sub esp, ', text):
            self.started = True
            return []
        h = homes(text, self.depth)
        op = text.split()[0]
        if op == 'pop' or re.match(r'add esp, ', text):
            if self.tail is None:
                self.tail = self.depth
        elif op == 'ret':
            if self.tail is not None:
                self.depth = self.tail
            self.tail = None
            return h
        else:
            self.tail = None
        self.depth = depth_step(text, self.depth)
        return h


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('fe')
    a = ap.parse_args()
    rows = []
    wi, wo = Walker(), Walker()
    for l in open(a.fe):
        if '|' not in l or l.startswith('FE'):
            continue
        L, R = l[2:].split('|', 1)
        mi = re.match(r'\s*([0-9a-f]+) (.*)$', L.rstrip())
        mo = re.match(r'\s*([0-9a-f]+)\s+(.*)$', R.rstrip())
        ti = mi.group(2).strip() if mi else ''
        to = mo.group(2).strip() if mo else ''
        rows.append((mi.group(1) if mi else '', ti, wi.step(ti), mo.group(1) if mo else '', to, wo.step(to), l[:2]))
    votes = collections.defaultdict(collections.Counter)
    for ai, ti, hi, ao, to, ho, flag in rows:
        if len(hi) == 1 and len(ho) == 1 and shape(ti) == shape(to):
            votes[ho[0]][hi[0]] += 1
    P = sorted(((c, o, i) for o in votes for i, c in votes[o].items()), reverse=True)
    used_i, used_o, M = set(), set(), {}
    for c, o, i in P:
        if o in used_o or i in used_i:
            continue
        used_o.add(o); used_i.add(i); M[o] = (i, c)
    print('home map (frame offset F after the prologue sub esp; ours -> image, votes; * = differs):')
    for o in sorted(M):
        i, c = M[o]
        other = sum(votes[o].values()) - c
        print('  %s ours F=%#5x -> image F=%#5x  %d votes%s' % ('*' if o != i else ' ', o, i, c,
                                                                 ('  (%d disagree)' % other) if other else ''))
    moved = collections.Counter()
    for ai, ti, hi, ao, to, ho, flag in rows:
        if flag.startswith('!') and len(hi) == 1 and len(ho) == 1 and hi != ho and shape(ti) == shape(to):
            moved[(ho[0], hi[0])] += 1
    for (o, i), c in sorted(moved.items()):
        if o < i and (i, o) in moved:
            print('swap: values at ours F=%d and F=%d trade homes in the image (%d+%d rows)' % (o, i, c, moved[(i, o)]))
        elif (i, o) not in moved:
            print('move: a value at ours F=%d is at image F=%d (%d rows)' % (o, i, c))
    for ai, ti, hi, ao, to, ho, flag in rows:
        if flag.startswith('!') and (hi or ho):
            print('  row %s %-40s F=%s | %s %-40s F=%s' % (ai, ti, ','.join('%#x' % x for x in hi),
                                                          ao, to, ','.join('%#x' % x for x in ho)))


if __name__ == '__main__':
    main()
