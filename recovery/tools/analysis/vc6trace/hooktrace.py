#!/usr/bin/env python3
"""hooktrace.py: one traced compile of a unit with only the hooks of a hook file (w4m r120, BACKEND 104.25).

    VC6TRACE_LANE=<lane> uv run python hooktrace.py UNIT FN HOOKFILE --tag TAG [--src ALT.cpp] [--scratch DIR]

UNIT is a project unit (game/faction.cpp), FN the decorated name the hooks are active for, HOOKFILE one hook per
line in run.sh's syntax without the leading `b` (`<rva hex> <name> <flags> <exprs>`; `#` comments). The function
gate hook (0x58355 `fn`) is always added. The log is SCRATCH/trace/TAG.log (SCRATCH defaults to
.opensmacx/work/vc6trace/l<lane>); its path is printed. Use it for a back-end stage the allocator hook table does not
cover, e.g. the global CSE hash and kills of BACKEND 104.25:

    d67a lkb - ecx edx [[[esp+4]+14]+1c] [[esp+8]+c] [[esp+4]+8]     # hash lookup: opcode, type, operands
    e451 deltest - eax [[[esi+1c]+14]+1c]                             # pass 2: redundant definition test

Every hook costs a breakpoint per hit: hooks on hot helpers (the bit test 0x10702317) make a compile take minutes
and logs of tens of MB. Delete the raw log once read."""
import argparse, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import vc6trace as V


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit')
    ap.add_argument('fn')
    ap.add_argument('hooks')
    ap.add_argument('--tag', required=True)
    ap.add_argument('--src', help='compile this file in place of the unit')
    ap.add_argument('--scratch')
    a = ap.parse_args()
    lane = os.environ.get('VC6TRACE_LANE')
    if not lane:
        sys.exit('hooktrace: set VC6TRACE_LANE to your own lane (no default)')
    S = os.path.abspath(a.scratch or '%s/.opensmacx/work/vc6trace/l%s' % (V.MAIN, lane))
    work = S + '/trace'
    src = os.path.abspath(a.src) if a.src else '%s/%s' % (V.ROOT, a.unit)   # the tree the tool runs from
    cmd = V.unit_command(a.unit, src, '%s/%s.obj' % (work, a.tag), '%s/%s.asm' % (work, a.tag))
    cfg, log = '%s/%s.cfg' % (work, a.tag), '%s/%s.log' % (work, a.tag)
    with open(cfg, 'w') as f:
        f.write('fn %s\n' % a.fn)
        f.write('b 58355 fn g [[eax]+18]:s\n')
        for line in open(a.hooks):
            line = line.split('#', 1)[0].strip()
            if line:
                f.write('b %s\n' % line)
    if os.path.exists(log):
        os.remove(log)
    p = subprocess.run([HERE + '/run.sh', S, cfg] + cmd, cwd=work, capture_output=True, text=True)
    if not os.path.exists(log):
        sys.exit('hooktrace: no log\n' + p.stdout[-2000:] + p.stderr[-2000:])
    print(log)


if __name__ == '__main__':
    main()
