#!/usr/bin/env python3
"""eip5.py: compare two single-step traces of the VC5 back end (c5trace `t` flag; <log>.eip, one RVA per
executed instruction of C2REAL.EXE) and report where they diverge.

  uv run python eip5.py first <eipA> <eipB> [--n K] [--ctx C]   the first K divergence points: index, the
        call stack (function entries) at that point and the last C instructions before it, with the two
        successors; after each divergence the traces are re-synchronised at the next common return
  uv run python eip5.py stack <eip> <index>                      call stack at one trace index

Disassembly comes from the read-only image (~/opt/vc5/BIN/C2.EXE, VC5TRACE_C2 overrides); it is a screen
only. Uses ../vc6trace/eiptrace.py for decoding."""
import sys, os, array, argparse
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'vc6trace'))
sys.path.append(os.environ.get('OPENSMACX_MAIN', '/home/fran6co/code/OpenSMACX') + '/recovery/tools/analysis/vc6trace')   # a worktree older than vc6trace
os.environ.setdefault('VC6TRACE_C2', os.environ.get('VC5TRACE_C2', os.path.expanduser('~/opt/vc5/BIN/C2.EXE')))
import eiptrace


def load(p):
    a = array.array('I'); a.frombytes(open(p, 'rb').read()); return a


def stack_at(img, tr, idx):
    st = []
    for i in range(idx):
        ins = img.ins(tr[i])
        if ins is None: continue
        m = ins[0]
        if m == 'call' and i + 1 < len(tr) and tr[i + 1] != tr[i] + ins[2]:
            st.append((tr[i + 1], tr[i]))
        elif m == 'ret' and st:
            st.pop()
    return st


def desc(img, rva):
    ins = img.ins(rva)
    return '%06x  %s %s' % (rva, ins[0], ins[1]) if ins else '%06x ?' % rva


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('cmd'); ap.add_argument('a'); ap.add_argument('b', nargs='?')
    ap.add_argument('--n', type=int, default=3); ap.add_argument('--ctx', type=int, default=8)
    a = ap.parse_args(); img = eiptrace.Image(os.environ['VC6TRACE_C2'])
    if a.cmd == 'stack':
        tr = load(a.a); idx = int(a.b)
        for f, site in stack_at(img, tr, idx): print('  %06x (called from %06x)' % (f, site))
        return
    A, B = load(a.a), load(a.b); i = j = 0; found = 0
    while found < a.n:
        while i < len(A) and j < len(B) and A[i] == B[j]: i += 1; j += 1
        if i >= len(A) or j >= len(B): print('end: A %d/%d B %d/%d' % (i, len(A), j, len(B))); break
        found += 1
        print('== divergence %d at A[%d] B[%d]' % (found, i, j))
        for f, site in stack_at(img, A, i): print('  in %06x (called from %06x)' % (f, site))
        for k in range(max(0, i - a.ctx), i): print('     ' + desc(img, A[k]))
        print('  A> ' + desc(img, A[i])); print('  B> ' + desc(img, B[j]))
        # re-synchronise: skip to the return of the innermost function in both traces
        sa = len(stack_at(img, A, i)); sb = len(stack_at(img, B, j))
        def to_ret(T, k, depth):
            d = 0
            while k < len(T):
                ins = img.ins(T[k])
                if ins and ins[0] == 'call' and k + 1 < len(T) and T[k + 1] != T[k] + ins[2]: d += 1
                elif ins and ins[0] == 'ret':
                    if d == 0: return k + 1
                    d -= 1
                k += 1
            return k
        i = to_ret(A, i, sa); j = to_ret(B, j, sb)


if __name__ == '__main__':
    main()
