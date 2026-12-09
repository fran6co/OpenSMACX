"""s2x.py: `step2.py solve` with explicit targets the vote cannot give (gt r105, 2026-12-09).

inverse.targets and step2.extra_targets vote only from paired listing rows that name a register or a frame slot. A
piece whose image side is an immediate (a constant piece the image leaves unserved, e.g. TexHeap::configure's
`const 0#3`: ours `xor eax,eax` + two register stores, the image two `mov [m], 0`) gets no target, so the solve
reports 0 deltas. This wrapper adds targets by served index, then runs step2 solve unchanged:

    S2X_TGT=35:mem uv run python s2x.py solve TRACE_DIR CORPUS_DIR 0xADDR S2.pkl [step2 solve options]

S2X_TGT is a comma list of INDEX:REG (eax, esi, ...) or INDEX:mem (keep the piece out of registers); INDEX is the
piece's position in the trace's `served` list (tracecorpus pickle, function entry). Each added target is printed as
`extra target LABEL: ours R -> image R' (explicit (s2x))`. To be folded into step2 solve as `--target`.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import step2  # noqa: E402


def parse(spec):
    out = {}
    for item in filter(None, (s.strip() for s in spec.split(','))):
        i, r = item.split(':')
        out[int(i)] = None if r == 'mem' else r
    return out


def main():
    add = parse(os.environ.get('S2X_TGT', ''))
    if not add:
        sys.exit('s2x: set S2X_TGT="INDEX:REG|mem,..."')
    orig = step2.extra_targets

    def extra(f, tr, tgt0):
        xt, why = orig(f, tr, tgt0)
        xt, why = dict(xt), dict(why)
        for i, r in add.items():
            xt[i] = r
            why[i] = 'explicit (s2x)'
        return xt, why

    step2.extra_targets = extra
    sys.argv = ['step2.py'] + sys.argv[1:]
    step2.main()


if __name__ == '__main__':
    main()
