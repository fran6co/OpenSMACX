#!/usr/bin/env python3
"""run.py [--uv] [--oy] [-f RX] [--cut RX[@K]] [--upto RX] <probe.cpp>...: instruction-scheduler probes
(MATCHING_GUIDE 3.2 "S9. The Pentium list scheduler"). Compiles with the game unit flags (/Og /Ot /Gs /Gy /Ob2
/GX /Oy-; --oy for /Oy; --uv for the uV library recipe /Og /Oi /Ot /Oy /Ob1) through ../../sched/run.py and prints one
line per function (prologue/epilogue trimmed). Lane: FE_PFX_BASE."""
import sys, os, re, argparse
HERE = os.path.dirname(os.path.abspath(__file__))
import importlib.util
_spec = importlib.util.spec_from_file_location('sched_base_run', HERE + '/../../sched/run.py')
base = importlib.util.module_from_spec(_spec); _spec.loader.exec_module(base)


def compile_fns(src, pfx, uv=False, oy=False, extra=()):
    if uv:
        extra = ('/Oi',) + tuple(extra)
        asm = base.compile_asm(src, pfx, True, extra)
    else:
        asm = base.compile_asm(src, pfx, oy, extra)
    return base.functions(asm)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('src', nargs='+')
    ap.add_argument('--uv', action='store_true'); ap.add_argument('--oy', action='store_true')
    ap.add_argument('--pfx', default=os.environ.get('FE_PFX_BASE', '0'))
    ap.add_argument('-f'); ap.add_argument('--cut'); ap.add_argument('--upto')
    ap.add_argument('--flags', default='', help='extra cl flags, comma separated (e.g. /G6)')
    a = ap.parse_args()
    for s in a.src:
        print('== %s' % os.path.basename(s))
        for name, ins in compile_fns(s, a.pfx, a.uv, a.oy, tuple(x for x in a.flags.split(',') if x)):
            if a.f and not re.search(a.f, name):
                continue
            if a.cut:
                rx, _, k = a.cut.partition('@')
                hits = [i for i, x in enumerate(ins) if re.search(rx, x)]
                k = int(k or 1)
                ins = ins[hits[k - 1] + 1:] if len(hits) >= k else ['<no cut>']
            if a.upto:
                hit = [i for i, x in enumerate(ins) if re.search(a.upto, x)]
                if hit:
                    ins = ins[:hit[0] + 1]
            print('%-14s %s' % (name, '; '.join(ins)))


if __name__ == '__main__':
    main()
