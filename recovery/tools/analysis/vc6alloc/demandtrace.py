#!/usr/bin/env python3
"""demandtrace.py: who makes up the range walk's demand at a tuple (sg r108, BACKEND 95.1).

    uv run python demandtrace.py SCRATCH UNIT 0xADDR [--src ALT.cpp] --piece RE [--block B] [--opcode X] [--pass N]
    uv run python demandtrace.py --log LOG UNIT 0xADDR ...      re-read a kept log

The range walk 0x107159af (a piece being coloured walks its blocks) decides at the end of each tuple, 0x10716151:
demand = [esp+64] + max([esp+14], [esp+28]) against the class's register count [esp+90] (6). Equal is the split
path 0x1071630b, which places a split marker on the walked piece's neighbours (the walk cuts of resplit.py).

Read from the disassembly of 0x107159af-0x10716715 (C2REAL.DLL sha1 ca6fc8ec):
  [esp+64] = [esp+18] + [esp+44], set per tuple at 0x10715d5e;
  [esp+18] = at block start the popcount of the block's busy register set (copy of block+0x28 into [esp+3c],
             0x10714ffd at 0x1071659c), +1 when the walked piece ([esp+6c]) is in the block's live set (block+0x44,
             0x107165fa); then +1 per register definition that makes a register busy (0x10715ef5), -1 per last use
             (0x10715b41, 0x10715bac, ...);
  [esp+44] = a walk-wide count, +1 at a definition tuple with flag +0x11 & 0x10 (0x10715e98), -1 at the matching
             use (0x10715add);
  [esp+14], [esp+28] = register uses and definitions at the tuple.
So undecided candidates other than the walked piece do not count: the demand is the registers held at the tuple by
pieces decided earlier (and fixed registers), plus the piece itself, plus this tuple's uses/definitions.

This tool adds one hook at 0x10716151 that logs those terms with the busy register set [esp+3c], and names each busy
register's holder from the allocator's block marks (availtrace.Model.marks: the piece last marked with that register
in that block, as of the hook). It prints, per matching tuple of the walked piece, the demand terms and the holders.
Diff two runs (e.g. a source and a variant) to find the holder that makes the demand reach 6."""
import sys, os, re, argparse
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import availtrace as AV  # noqa: E402
VT = AV.VT

HOOK = ('dG', 0x16151, '-', '[esp+30] [esp+2c] [[esp+2c]+4] [[esp+2c]+10] [[esp+48]+6c] [esp+18] [esp+44] [esp+14] '
        '[esp+28] [esp+90] [[[esp+3c]]] [[[esp+3c]]+8] [esp+50] [[esp+2c]+12]')


def run(events, want, block=None, opcode=None, npass=None):
    """availtrace.analyze follows the events (names, passes, marks, serves); a generator feeds it lazily, so at a dG
    event the model holds the state of every earlier event."""
    box = {}

    class M(AV.Model):
        def __init__(s):
            super().__init__(); box['m'] = s

    out = []

    def feed():
        for name, v in events:
            if name != 'dG':
                yield name, v
                continue
            m = box['m']
            cp, tp, op, ln, blk, c18, c44, c14, c28, c90, base, word, c50, f12 = (list(v) + [None] * 14)[:14]
            lab = m.names.get(cp, '%x' % (cp or 0))
            blk = (blk or 0) & 0xffff
            if not re.search(want, lab) or (block is not None and blk != block) or \
                    (opcode is not None and op != opcode) or (npass is not None and m.npass != npass):
                continue
            busy = AV.bits(base, word)
            hold = {}
            for r in VT.ORDER:
                if busy >> r & 1:
                    hs = m.marks[r].get(blk)
                    hold[VT.REGS[r]] = m.holder(hs[-1]).get('piece') if hs else None
            out.append(dict(npass=m.npass, piece=lab, block=blk, opcode=op, line=m.line(ln),
                            c18=c18, c44=c44, c14=c14, c28=c28, regs=c90, live=c50, marked=(f12 or 0) & 1,
                            demand=(c18 or 0) + (c44 or 0) + max(c14 or 0, c28 or 0), holders=hold))

    old = AV.Model
    AV.Model = M
    try:
        AV.analyze(feed())
    finally:
        AV.Model = old
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('scratch', nargs='?'); ap.add_argument('unit'); ap.add_argument('addr')
    ap.add_argument('--src'); ap.add_argument('--log'); ap.add_argument('--piece', required=True)
    ap.add_argument('--block', type=int); ap.add_argument('--opcode', type=lambda s: int(s, 16)); ap.add_argument('--pass', dest='npass', type=int)
    a = ap.parse_args()
    if a.log:
        log = a.log
    else:
        lane = os.environ.get('VC6TRACE_LANE')
        if not lane: sys.exit('set VC6TRACE_LANE')
        # one hook per address: dG replaces availtrace's aG at 0x16151
        AV.MINE[:] = [HOOK]  # only the tracecorpus hooks (names, passes, marks) and dG: a small log
        log, _ = AV.trace(os.path.abspath(a.scratch), a.unit, a.addr, lane, a.src, tag='dm_%s_%s%s' % (
            os.path.basename(a.unit).split('.')[0], a.addr, '_' + os.path.basename(a.src).split('.')[0] if a.src else ''))
        print('log', log)
    for d in run(AV.events_of(log), a.piece, a.block, a.opcode, a.npass):
        print('pass %-3d %-22s blk %-4d op %-4x line %-5s demand %d/%s = busy+piece %s + walk %s + max(use %s, def %s)  live %s  marked %s  held: %s' % (
            d['npass'], d['piece'], d['block'], d['opcode'] or 0, d['line'], d['demand'], d['regs'], d['c18'], d['c44'],
            d['c14'], d['c28'], d['live'], d['marked'], ' '.join('%s=%s' % kv for kv in d['holders'].items()) or '-'))


if __name__ == '__main__':
    main()
