#!/usr/bin/env python3
"""eiptrace.py: read a c2proxy single-step trace (<log>.eip, one little-endian RVA per executed
instruction inside the back end) and summarise it.

  uv run python eiptrace.py tree  <eip> [--depth N] [--min K] [--from RVA] : call tree, instruction counts
  uv run python eiptrace.py funcs <eip>                    : per-callee calls / inclusive / exclusive counts
  uv run python eiptrace.py diff  <eipA> <eipB> [--funcs]  : addresses (or callees) executed in one trace only,
                                                             and count differences
  uv run python eiptrace.py dis   <rva> [n]                : disassemble n instructions (screen only)
C2 defaults to ~/.cache/opensmacx/toolchain/vc6/BIN/C2.DLL (read only); VC6TRACE_C2 overrides."""
import sys, os, struct, array, collections, argparse
import capstone
C2 = os.environ.get('VC6TRACE_C2', os.path.expanduser('~/.cache/opensmacx/toolchain/vc6/BIN/C2.DLL'))
class Image:
    def __init__(self, path=C2):
        d = self.d = open(path, 'rb').read()
        pe = struct.unpack_from('<I', d, 0x3c)[0]; n = struct.unpack_from('<H', d, pe + 6)[0]; opt = struct.unpack_from('<H', d, pe + 20)[0]
        self.base = struct.unpack_from('<I', d, pe + 24 + 28)[0]; self.secs = []
        for i in range(n):
            o = pe + 24 + opt + 40 * i; vs, va, rs, ro = struct.unpack_from('<IIII', d, o + 8); self.secs.append((va, max(vs, rs), ro, rs))
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); self.cache = {}
    def bytes(self, rva, n):
        for va, vs, ro, rs in self.secs:
            if va <= rva < va + vs:
                o = rva - va; return self.d[ro + o:ro + min(o + n, rs)]
        return b''
    def u32(self, rva):
        b = self.bytes(rva, 4); return struct.unpack('<I', b)[0] if len(b) == 4 else None
    def ins(self, rva):
        r = self.cache.get(rva)
        if r is None:
            for i in self.md.disasm(self.bytes(rva, 16), rva):
                r = (i.mnemonic, i.op_str, i.size); break
            else: r = ('?', '', 1)
            self.cache[rva] = r
        return r
    def dis(self, rva, n=20):
        out = []
        for _ in range(n):
            m, o, s = self.ins(rva); out.append('%06x  %s %s' % (rva, m, o)); rva += s
        return out
def load(path):
    a = array.array('I'); a.frombytes(open(path, 'rb').read()); return a
def calls(img, tr):
    """yield (index, depth, callee, caller_site) for every call entered, plus returns as (index, depth, None, None)"""
    stack = []; n = len(tr)
    for i in range(n - 1):
        e = tr[i]; m, o, s = img.ins(e)
        if m == 'call':
            nx = tr[i + 1]
            if nx != e + s: stack.append(e + s); yield (i + 1, len(stack), nx, e)
        elif m.startswith('ret'):
            nx = tr[i + 1]
            while stack and stack[-1] != nx: stack.pop()
            if stack: stack.pop()
            yield (i + 1, len(stack), None, None)
def tree(img, tr, depth, minc, start=None):
    ev = list(calls(img, tr)); n = len(tr)
    # subtree size: until depth returns below
    out = []; open_ = []
    for idx, d, callee, site in ev:
        while open_ and (open_[-1][1] > d or (callee is None and open_[-1][1] > d)):
            j = open_.pop(); out[j[0]][3] = idx - out[j[0]][0]
        if callee is not None:
            while open_ and open_[-1][1] >= d:
                j = open_.pop(); out[j[0]][3] = idx - out[j[0]][0]
            out.append([idx, d, callee, n - idx, site]); open_.append((len(out) - 1, d))
    on = start is None; sd = 0
    for idx, d, callee, size, site in out:
        if start is not None:
            if callee == start and not on: on = True; sd = d - 1
            elif on and d <= sd: on = False
        if on and d - sd <= depth and size >= minc:
            print('%8d %s%06x  [%d]  from %06x' % (idx, '  ' * (d - sd - 1), callee, size, site))
def funcs(img, tr):
    cnt = collections.Counter(); 
    for idx, d, callee, site in calls(img, tr):
        if callee is not None: cnt[callee] += 1
    return cnt
if __name__ == '__main__':
    ap = argparse.ArgumentParser(); ap.add_argument('cmd'); ap.add_argument('a'); ap.add_argument('b', nargs='?')
    ap.add_argument('--depth', type=int, default=4); ap.add_argument('--min', type=int, default=0); ap.add_argument('--from', dest='start'); ap.add_argument('--funcs', action='store_true')
    a = ap.parse_args(); img = Image()
    if a.cmd == 'dis':
        print('\n'.join(img.dis(int(a.a, 16), int(a.b or 20))))
    elif a.cmd == 'tree':
        tree(img, load(a.a), a.depth, a.min, int(a.start, 16) if a.start else None)
    elif a.cmd == 'funcs':
        tr = load(a.a); c = funcs(img, tr)
        for k, v in sorted(c.items()): print('%06x %d' % (k, v))
    elif a.cmd == 'diff':
        A, B = load(a.a), load(a.b)
        if a.funcs: ca, cb = funcs(img, A), funcs(img, B)
        else: ca, cb = collections.Counter(A), collections.Counter(B)
        print('A %d instructions, B %d' % (len(A), len(B)))
        for k in sorted(set(ca) | set(cb)):
            if ca[k] != cb[k] and (a.funcs or ca[k] == 0 or cb[k] == 0 or True):
                m, o, s = img.ins(k); print('%06x %6d %6d  %s %s' % (k, ca[k], cb[k], m, o))
