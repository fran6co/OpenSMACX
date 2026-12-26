#!/usr/bin/env python3
"""cfgshape.py [--from FEALL.json] [unit ...] [--addr A[,A]] [--src ALT.cpp] [--json OUT] [--md OUT] [--top N] [-v]

Lever L1 automated (r54, 2026-11-29): Mac twin BRANCH SHAPE per differing image window.

For each fe-inexact function with a Mac twin (CodeWarrior PowerPC, `.opensmacx/witness/mac`), three
control-flow views are built:
  mac   the twin: basic blocks, conditional branches, back-edges (loop form), epilogue entries, named
        `bl` calls (pef.py), TOC string literals, compare signatures (cmp kind + operand provenance inside
        the block)
  img   the pinned image span (fe.imgdis), with call names and string literals
  ours  our unit compiled as fe compiles it, with a /FAsc listing for source lines
img <-> ours are aligned by fe's instruction alignment (fe.evaluate rows); mac <-> img by a maximum common
subsequence of calls, string literals and field offsets used once on each side, loop tops/back-edges and
constants used equally often, refined inside each interval by every constant; a twin pc maps to the image by
linear interpolation between anchors and on to our source line through the aligned rows.

Every fe hunk (differing rows, merged when fewer than 6 aligned rows apart) is a WINDOW. Leads:
  REPEAT   the twin tests the same signature twice on one forward path (adjacent: the second block only
           reloads): the source repeats the test (`if (a != b || k <= c) { if (k <= c) ..}`), which VC6
           threads (world_rainfall, L1).
  TAIL     >= 2 twin arms end with the same register-exact run containing a call before one join: the source
           writes the tail per arm; VC6 cross-jumps the copies after allocation (labs_line, boom, L4).
  STEP     the same without a call, or an increment every arm makes: the step inside each arm, not after the
           if/else (Buffer::line(9), draw_map, L8).
  SHARE    our source ends every arm with the same statement and no twin STEP/TAIL is near: the twin shares
           it after the if/else (Buffer::line(5), inverse L8).
  RET      image/ours epilogue entries differ in a window; or the twin's value-setting epilogue entries
           exceed our return paths (function level: facility_avail).
  LOOP     back-edge forms (do / guarded / while / forever) or jumps into a loop's latch differ between image
           and ours in the window (x0.25 when the whole-function forms agree: placement) (L9).
  ORDER    the same compare constants in another order (conjunction / arm order).
  JCC      jcc/jmp counts differ in the window and nothing above explains it.
Function level (2026-12-02): per view a CFG (Cfg: blocks, dominator back-edges, natural loops) gives blocks,
jcc/jmp, switches, epilogue entries, loops and nesting, backward-jump forms (image/ours), the loop depth of
each call all three views make, and the order of those calls and of the common compare constants; regions
between calls all three make in the same order get jcc/jmp/epilogue entries/back-edges each. `delta` = our
distance from the image's totals; `twin` = the part the twin backs (it equals the image where ours differs,
or a twin-derived window lead lies on the differing region). SHAPE RANK lists every function with a delta or
a twin-backed region, by twin then delta.
A lead is a candidate, not a fact: the 2003 Mac source can differ, CodeWarrior expands helpers VC6 calls,
and twin lines are interpolated. Score: kind weight x (1 + window rows / 10) x 2 when the window's jcc/jmp
differ x proximity. Validation and forward checks: README, "cfgshape". Lanes FE_PFX_BASE..+FE_JOBS-1."""
import argparse, bisect, collections, json, os, re, struct, sys
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
T = os.path.dirname(H)
sys.path.insert(0, T)
sys.path.insert(0, H)
import fe  # noqa: E402
import callees  # noqa: E402
import addlea  # noqa: E402
from maccalldiff import MAC, nm, mac_calls_pc  # noqa: E402
import macshape  # noqa: E402
from macshape import is_epi, load_macruns  # noqa: E402
from witness.pef import Pef, demangle  # noqa: E402
from witness.w1 import msvc_name, norm  # noqa: E402
import capstone  # noqa: E402

R = fe.R
PPC = capstone.Cs(capstone.CS_ARCH_PPC, capstone.CS_MODE_32 | capstone.CS_MODE_BIG_ENDIAN)
NUM = re.compile(r'-?0x[0-9a-f]+|-?\d+')
LAST_ERR = ''
WEIGHT = dict(SHARE=2.0, LOOP=4.0, REPEAT=3.5, TAIL=3.0, STEP=3.0, RET=2.5, ORDER=2.0, JCC=1.0)


def _int(s):
    return int(s, 0)


# ------------------------------------------------------------------ PowerPC twin
class Mac:
    """decoded twin: ins [(pc, mn, ops)], blocks, branches, calls"""

    def __init__(self, p, fn):
        self.fn = fn
        self.pef = p
        start, size, _ = fn
        self.start, self.end = start, start + size
        self.ins = []
        for i in PPC.disasm(bytes(p.code[start:start + size]), start):
            self.ins.append((i.address, i.mnemonic, i.op_str))
        self.idx = {pc: k for k, (pc, _, _) in enumerate(self.ins)}
        self.calls = {}
        for pc, n in mac_calls_pc(p, fn):
            self.calls[pc] = norm(n)
        self.br = {}    # pc -> (kind, target or None)
        for pc, mn, op in self.ins:
            k = self._branch(mn, op)
            if k:
                self.br[pc] = k
        self._blocks()
        self._epilogue(p)

    @staticmethod
    def _branch(mn, op):
        if not mn.startswith('b') or mn in ('bl', 'bla'):
            return None
        if mn.endswith('lr') or mn.endswith('lrl'):
            return ('ret' if mn == 'blr' else 'cret', None)
        if mn.startswith('bctr') or mn == 'bctrl':
            return ('ind', None) if mn == 'bctr' else None
        m = re.search(r'(0x[0-9a-f]+)$', op)
        if not m:
            return None
        t = int(m.group(1), 16)
        if mn == 'b':
            return ('b', t)
        if mn.startswith('bdnz') or mn.startswith('bdz'):
            return ('ctr', t)
        return ('bc', t)

    def _blocks(self):
        lead = {self.start}
        for pc, (k, t) in self.br.items():
            lead.add(pc + 4)
            if t is not None and self.start <= t < self.end:
                lead.add(t)
        self.leaders = sorted(x for x in lead if x in self.idx)
        self.block_of = {}
        self.blocks = []
        for i, b in enumerate(self.leaders):
            e = self.leaders[i + 1] if i + 1 < len(self.leaders) else self.end
            self.blocks.append((b, e))
        for bi, (b, e) in enumerate(self.blocks):
            for pc in range(b, e, 4):
                self.block_of[pc] = bi
        self.succ = collections.defaultdict(list)
        self.pred = collections.defaultdict(list)
        for bi, (b, e) in enumerate(self.blocks):
            last = e - 4
            k = self.br.get(last)
            outs = []
            if k is None or k[0] in ('bc', 'ctr', 'cret'):
                if e < self.end and e in self.idx:
                    outs.append(self.block_of.get(e))
            if k is not None and k[1] is not None and k[1] in self.block_of:
                outs.append(self.block_of[k[1]])
            for o in outs:
                if o is not None:
                    self.succ[bi].append(o)
                    self.pred[o].append(bi)

    def _epilogue(self, p):
        """pcs of the restore sequence before each blr"""
        self.epi = set()
        for pc, mn, op in self.ins:
            if mn != 'blr':
                continue
            e = pc
            while e - 4 >= self.start and is_epi(struct.unpack_from('>I', p.code, e - 4)[0]):
                e -= 4
            self.epi.update(range(e, pc + 4, 4))
        self.epi_start = {min(x for x in self.epi if x <= pc and all(y in self.epi for y in range(x, pc + 1, 4)))
                          for pc in self.epi} if self.epi else set()

    # provenance of a register at a pc, inside its block
    def prov(self, pc, reg, depth=2):
        bi = self.block_of.get(pc)
        if bi is None:
            return reg
        b = self.blocks[bi][0]
        q = pc - 4
        while q >= b:
            _, mn, op = self.ins[self.idx[q]]
            ops = [x.strip() for x in op.split(',')]
            if ops and ops[0] == reg and not mn.startswith(('st', 'cmp', 'b')):
                m = re.match(r'(-?0x[0-9a-f]+|-?\d+)\((r\d+)\)$', ops[1]) if len(ops) > 1 else None
                if mn.startswith('l') and m:
                    base = m.group(2)
                    bp = self.prov(q, base, depth - 1) if depth and base not in ('r1', 'r2') else base
                    return '%s %s(%s)' % (mn.rstrip('.'), m.group(1), bp)
                if mn == 'li' or mn == 'lis':
                    return 'K' + ops[1]
                if mn == 'mr' and len(ops) > 1:
                    return self.prov(q, ops[1], depth) if depth else ops[1]
                rest = [self.prov(q, x, depth - 1) if depth and re.fullmatch(r'r\d+', x) else x for x in ops[1:]]
                return '%s(%s)' % (mn.rstrip('.'), ','.join(rest))
            q -= 4
        return reg

    def compare(self, bi):
        """signature of the test that decides block bi's conditional branch, or None"""
        b, e = self.blocks[bi]
        k = self.br.get(e - 4)
        if not k or k[0] != 'bc':
            return None
        q = e - 8
        while q >= b:
            _, mn, op = self.ins[self.idx[q]]
            ops = [x.strip() for x in op.split(',')]
            if mn.startswith('cmp'):
                if ops and ops[0].startswith('cr'):
                    ops = ops[1:]
                a = self.prov(q, ops[0])
                c = ops[1] if mn.endswith('i') else self.prov(q, ops[1])
                return '%s %s, %s' % (mn.rstrip('i'), a, c)
            if mn.endswith('.'):
                return '%s. %s' % (mn, ','.join(self.prov(q, x) if re.fullmatch(r'r\d+', x) else x for x in ops[1:]))
            q -= 4
        return None

    def cstr(self, off):
        d = self.pef.data
        if not (0 <= off < len(d)):
            return None
        e = d.find(b'\0', off, off + 200)
        if e - off < 3:
            return None
        b = bytes(d[off:e])
        return b.decode('latin-1') if all(32 <= c < 127 or c in (9, 10, 13) for c in b) else None

    def strings(self):
        """pc -> string literal the instruction materialises (TOC load of its address, or TOC base + addi)"""
        out = {}
        toc = self.pef.toc
        if toc is None:
            return out
        base = {}
        for pc, mn, op in self.ins:
            ops = [x.strip() for x in op.split(',')]
            m = re.match(r'(-?0x[0-9a-f]+|-?\d+)\(r2\)$', ops[1]) if mn == 'lwz' and len(ops) == 2 else None
            if m:
                slot = toc + _int(m.group(1))
                if 0 <= slot <= len(self.pef.data) - 4:
                    v = struct.unpack_from('>I', self.pef.data, slot)[0]
                    st = self.cstr(v)
                    if st:
                        out[pc] = st
                    base[ops[0]] = (v, pc)
                continue
            if mn == 'addi' and len(ops) == 3 and ops[1] in base and pc - base[ops[1]][1] <= 16:
                st = self.cstr(base[ops[1]][0] + _int(ops[2]))
                if st:
                    out[pc] = st
            if ops and ops[0] in base and not mn.startswith(('st', 'cmp', 'b')):
                base.pop(ops[0], None)
        return out

    def tokens(self):
        """[(pc, token)] anchors: calls, string literals and distinctive constants"""
        out = [(pc, 's:' + st[:48]) for pc, st in self.strings().items()]
        for pc, mn, op in self.ins:
            if pc in self.calls:
                out.append((pc, 'c:' + self.calls[pc]))
                continue
            if mn in ('cmpwi', 'cmplwi', 'mulli'):
                m = NUM.findall(op.split(',')[-1])
                if m:
                    v = _int(m[-1])
                    if abs(v) >= 2:
                        out.append((pc, ('m:' if mn == 'mulli' else 'k:') + str(v)))
            m = re.match(r'[ls]t?[bhw]\w*$', mn) and re.search(r', (-?0x[0-9a-f]+|\d+)\((r\d+)\)$', op)
            if m and m.group(2) not in ('r1', 'r2') and _int(m.group(1)) >= 8:
                out.append((pc, 'f:%d' % _int(m.group(1))))
        # loop tops and back-edges: structure anchors for call-free regions
        for pc, (k, t) in self.br.items():
            if t is not None and self.start <= t <= pc and k != 'ret':
                out += [(t, 'T'), (pc, 'B')]
        return sorted(out)

    # ---- shape features inside [a, b)
    def loops(self, a, b):
        out = []
        for pc, (k, t) in sorted(self.br.items()):
            if not (a <= pc < b) or t is None or t > pc or not (self.start <= t):
                continue
            if k == 'b':
                form = 'forever'      # unconditional back-edge: top test or for (;;) with breaks
            elif k == 'ctr':
                form = 'counted'
            else:
                pk = self.br.get(t - 4)
                if pk and pk[0] == 'b' and pk[1] is not None and t < pk[1] <= pc:
                    form = 'while'    # entry jump to a bottom test
                else:
                    form = 'do'
            out.append(dict(pc=pc, top=t, form=form))
        return out

    def epi_entries(self, a, b):
        n = 0
        for pc, (k, t) in self.br.items():
            if a <= pc < b and t is not None and t in self.epi:
                n += 1
        return n

    def repeats(self, a, b):
        """forward paths with the same compare twice: [(pc1, pc2, sig, d)], d = blocks between them"""
        out = []
        for bi, (s, e) in enumerate(self.blocks):
            if not (a <= s < b):
                continue
            sig = self.compare(bi)
            if not sig or self._weak(sig) or 'lwzu' in sig or 'lbzu' in sig:
                continue
            leaves = set(re.findall(r'\br\d+\b', sig)) - {'r1', 'r2'}
            seen = {bi}
            front = [(x, 0) for x in self.succ[bi] if x > bi]
            while front:
                x, d = front.pop()
                if x in seen or d > 1:
                    continue
                seen.add(x)
                if self._clobbers(x) or self._writes(x) & leaves:
                    continue
                if self.compare(x) == sig:
                    xs, xe = self.blocks[x]
                    if self._writes(x) & leaves:
                        continue      # an unrolled step (`addi r6, r6, -1` before the same test): a new value
                    # adjacent: the repeated test's block only reloads its operands (<= 4 instructions)
                    short = (xe - xs) // 4 <= 4 and all(self.ins[self.idx[q]][1].startswith(('l', 'cmp', 'b', 'clrlwi', 'extsb', 'extsh'))
                                                        for q in range(xs, xe, 4))
                    out.append((e - 4, xe - 4, sig, d if (d or short) else 0.5))
                    continue
                front += [(y, d + 1) for y in self.succ[x] if y > x]
        return out

    @staticmethod
    def _weak(sig):
        # a materialised boolean (CodeWarrior's li 1 / clrlwi. flag) is not a source test; neither is a
        # scratch register whose definition lies in another block (no provenance: any two values)
        if sig.startswith('clrlwi.') and 'K' not in sig and '(' not in sig.split(' ', 1)[1]:
            return True
        m = re.match(r'cmpl?w (r(\d+)), (\S+)$', sig)
        return bool(m and (int(m.group(2)) == 0 or 3 <= int(m.group(2)) <= 12)
                    and re.fullmatch(r'-?(0x[0-9a-f]+|\d+)|r\d+', m.group(3)))

    def _writes(self, bi):
        s, e = self.blocks[bi]
        out = set()
        for pc in range(s, e, 4):
            _, mn, op = self.ins[self.idx[pc]]
            if not mn.startswith(('st', 'cmp', 'b')) and op:
                out.add(op.split(',')[0].strip())
        return out

    def _clobbers(self, bi):
        s, e = self.blocks[bi]
        return any(pc in self.calls or self.ins[self.idx[pc]][1].startswith('st') for pc in range(s, e, 4))

    def norm_ins(self, pc):
        _, mn, op = self.ins[self.idx[pc]]
        if pc in self.calls:
            return 'bl ' + self.calls[pc]
        # registers kept: CodeWarrior gives a variable one register, so an identical copy of a source
        # statement reads the same registers, while `if (c) f(a); else f(b);` differs in them
        return mn + ' ' + op

    def tails(self, a, b):
        """joins reached from >= 2 blocks whose last instructions agree: [(join pc, [pred pcs], run)]"""
        out = []
        for bi, (s, e) in enumerate(self.blocks):
            if not (a <= s < b) or s in self.epi:
                continue
            preds = [p_ for p_ in set(self.pred[bi]) if p_ != bi and p_ < bi]
            if len(preds) < 2:
                continue
            runs = {}
            for p_ in preds:
                ps, pe = self.blocks[p_]
                last = pe - 4
                k = self.br.get(last)
                if k and k[0] in ('bc', 'ctr'):
                    continue          # a test edge: no tail
                end = last if k else pe
                seq = [self.norm_ins(q) for q in range(ps, end, 4)]
                runs[p_] = seq
            best = None
            ks = sorted(runs)
            for i in range(len(ks)):
                for j in range(i + 1, len(ks)):
                    x, y = runs[ks[i]], runs[ks[j]]
                    n = 0
                    while n < min(len(x), len(y)) and x[-1 - n] == y[-1 - n]:
                        n += 1
                    if n >= 1 and (best is None or n > len(best[1])):
                        best = ([ks[i], ks[j]], x[len(x) - n:])
            if best and (len(best[1]) >= 2 or any(r.startswith('bl ') for r in best[1])):
                same = [p_ for p_ in ks if runs[p_][-len(best[1]):] == best[1]]
                out.append((s, [self.blocks[p_][0] for p_ in same], best[1]))
                continue
            # a variable update every arm makes, not necessarily last (`error += a; ++x1;` /
            # `error += d; ++x1; ++y1;`): the same register-exact increment or store in each arm
            exact = {}
            for p_ in ks:
                ps, pe = self.blocks[p_]
                end = pe - 4 if self.br.get(pe - 4) else pe
                exact[p_] = [self.ins[self.idx[q]][1] + ' ' + self.ins[self.idx[q]][2] for q in range(ps, end, 4)]
            for i in range(len(ks)):
                for j in range(i + 1, len(ks)):
                    com = [x for x in exact[ks[i]] if x in exact[ks[j]] and
                           re.match(r'(addi|subi|add|subf) (r\d+), \2, ', x)]
                    if com:
                        out.append((s, [self.blocks[ks[i]][0], self.blocks[ks[j]][0]], ['(each arm) ' + x for x in com]))
                        break
                else:
                    continue
                break
        return out


# ------------------------------------------------------------------ x86 views
JCC = re.compile(r'j(?!mp)\w+$')


class X86:
    """one x86 listing from fe.dis: [(off, text, size, tgt)] (offsets relative to the function start)"""

    def __init__(self, L, names=None, strs=None):
        self.L = L
        self.strs = strs or {}
        self.off = [x[0] for x in L]
        self.names = names or {}           # off -> callee name
        self.ret_offs = [x[0] for x in L if x[1].startswith('ret')]
        self.epi = set()
        for r in self.ret_offs:
            k = self.off.index(r)
            j = k
            while j > 0 and re.match(r'(pop |mov esp, ebp|leave|add esp, )', self.L[j - 1][1]):
                j -= 1
            self.epi.update(x[0] for x in self.L[j:k + 1])

    def rng(self, a, b):
        return [x for x in self.L if a <= x[0] < b]

    def counts(self, a, b):
        c = collections.Counter()
        for off, t, sz, tg in self.rng(a, b):
            mn = t.split(' ')[0]
            if mn == 'jmp':
                c['jmp'] += 1
            elif JCC.match(mn):
                c['jcc'] += 1
            elif mn == 'ret':
                c['ret'] += 1
            if tg is not None and tg in self.epi and mn.startswith('j'):
                c['epi'] += 1
        return c

    def loops(self, a, b):
        out = []
        for i, (off, t, sz, tg) in enumerate(self.L):
            if not (a <= off < b) or tg is None or tg > off:
                continue
            mn = t.split(' ')[0]
            if not mn.startswith('j'):
                continue
            if mn == 'jmp':
                form = 'forever'
            else:
                # a guard: a jcc shortly before the top that jumps past the back-edge
                k = bisect.bisect_left(self.off, tg)
                guard = any(JCC.match(self.L[q][1].split(' ')[0]) and self.L[q][3] is not None and self.L[q][3] > off
                            for q in range(max(0, k - 4), k))
                ej = k > 0 and self.L[k - 1][1].startswith('jmp') and self.L[k - 1][3] is not None and tg < self.L[k - 1][3] <= off
                form = 'while' if ej else ('guarded' if guard else 'do')
            out.append(dict(off=off, top=tg, form=form))
        return out

    def latches(self, a, b):
        """per back-edge in [a, b): (back-edge off, jumps into its latch block): the step/stop-test block that
        `continue`s and arm ends reach"""
        out = []
        tg_all = [x[3] for x in self.L if x[3] is not None and x[1].startswith('j')]
        for lp in self.loops(a, b):
            ins_ = [t for t in tg_all if lp['top'] < t <= lp['off']]
            if not ins_:
                continue
            latch = max(ins_)
            out.append((lp['off'], sum(1 for t in tg_all if t == latch)))
        return out

    def consts(self, a, b):
        out = []
        for off, t, sz, tg in self.rng(a, b):
            if t.startswith('cmp ') or t.startswith('imul '):
                m = NUM.findall(t.split(',')[-1])
                if m and ',' in t:
                    v = _int(m[-1])
                    if v >= 0x80000000:
                        v -= 1 << 32
                    if abs(v) >= 2 and '[' not in t.split(',')[-1]:
                        out.append(('m:' if t.startswith('imul') else 'k:') + str(v))
        return out

    def tokens(self, a=None, b=None):
        out = []
        for off, t, sz, tg in self.L:
            if a is not None and not (a <= off < b):
                continue
            if off in self.names:
                out.append((off, 'c:' + self.names[off]))
                continue
            if off in self.strs:
                out.append((off, 's:' + self.strs[off][:48]))
            for k in self.consts(off, off + 1):
                out.append((off, k))
            m = re.search(r'\[(e[abcd]x|esi|edi)(?: \+ (0x[0-9a-f]+|\d+))?\]', t)
            if m and m.group(2) and _int(m.group(2)) >= 8 and not t.startswith('lea'):
                out.append((off, 'f:%d' % _int(m.group(2))))
            if tg is not None and tg <= off and t.startswith('j'):
                out += [(tg, 'T'), (off, 'B')]
        return sorted(out)


def image_names(lo, hi):
    a2s, imp = callees.addr2sym(), callees.iat()
    out = {}
    for ins in fe.md.disasm(fe.imgbytes(lo, hi), lo):
        if ins.mnemonic != 'call':
            continue
        b = ins.bytes
        if b[0] == 0xE8:
            t = int(ins.op_str, 16)
            if not lo <= t < hi:
                out[ins.address - lo] = nm(a2s.get(t, 'sub_%x' % t))
        elif b[0] == 0xFF and b[1] == 0x15:
            slot = struct.unpack_from('<I', b, 2)[0]
            out[ins.address - lo] = nm(imp.get(slot, a2s.get(slot, 'iat_%x' % slot)))
    return out


def image_strings(lo, hi):
    """image offset -> string literal an immediate operand points at (push/mov of a .rdata/.data address)"""
    out = {}
    for ins in fe.md.disasm(fe.imgbytes(lo, hi), lo):
        for m in re.finditer(r'0x([0-9a-f]{6})\b', ins.op_str):
            va = int(m.group(1), 16)
            if not 0x600000 <= va < 0x9F0000 or ins.mnemonic.startswith(('j', 'call')):
                continue
            b = fe.imgbytes(va, va + 200)
            if not b:
                continue
            e = b.find(b'\0')
            if e >= 3 and all(32 <= c < 127 or c in (9, 10, 13) for c in b[:e]):
                out[ins.address - lo] = b[:e].decode('latin-1')
    return out


def our_names(c, sym, end):
    s = c.function(sym)
    sec = c.sections[s.section - 1]
    rm = {r[0]: r for r in sec.relocations}
    out = {}
    for ins in fe.md.disasm(sec.data[:end], 0):
        if ins.mnemonic != 'call':
            continue
        b = ins.bytes
        at = ins.address + (1 if b[0] == 0xE8 else 2)
        if at in rm:
            sy = c.symbols.get(rm[at][1])
            if sy and sy.name != sym:
                out[ins.address] = nm(callees.shared_name(callees.norm_ours(sy.name)))
    return out


# ------------------------------------------------------------------ function-level CFG shape
# Three views of one function, reduced to features a compiler change should not move much:
#   loops   natural loops (back-edges grouped by their top); depth = deepest nesting
#   exits   entries into the epilogue(s): branches into the restore sequence plus each ret/blr fall-in
#   sw      indirect jumps (switch tables)
#   calldepth  (callee, loop depth) pairs for callees all three views call (a call moved into/out of a loop)
#   callorder  the order of those calls (arm order, statement order)
#   cmporder   the order of compare constants all three views test
#   blocks / jcc / jmp  reported for image and ours (CodeWarrior's counts are not comparable: booleans, &&
#           folding, rotation), shown for the twin as `bc`/`b`
# A feature is EVIDENCE when ours differs from the image and the twin agrees with the image (orders: the
# twin is strictly closer to the image than to ours); OURS-ONLY when ours differs and the twin does not
# take the image's side (a VC6-level difference or a twin/compiler difference: no routing evidence).
SHAPE_W = dict(loops=5.0, depth=4.0, exits=3.0, sw=2.0, calldepth=2.5, callorder=1.0, cmporder=1.0)
EPI_X86 = re.compile(r'(pop |mov esp, ebp|leave|add esp, |mov dword ptr fs:\[0\], e[a-d]x|'
                     r'mov e[a-d]x, dword ptr \[ebp - 0xc\])')


class Cfg:
    """basic blocks and natural loops of one instruction list [(addr, kind, target)], kind one of
    cond / jmp / ret / ind / other (fall-through for cond and other). Back-edges are edges to a dominator;
    a back-edge's natural loop is every block that reaches its source without passing the header (a loop's
    cold blocks placed after the function body count as inside, code placed between a loop's top and
    bottom that is not in it does not). Blocks with no predecessor after an indirect jump are its switch
    cases unless `tables` ({indirect jmp addr: [case addrs]}) decodes the jump table (image and ours: a
    report block reached only through another switch's table looked like a loop otherwise, menu_proc)."""

    def __init__(self, ins, tables=None):
        tables = tables or {}
        self.addrs = [a for a, _, _ in ins]
        aset = set(self.addrs)
        lead = {self.addrs[0]} if ins else set()
        for ts in tables.values():
            lead.update(x for x in ts if x in aset)
        for k, (a, kind, tg) in enumerate(ins):
            if kind in ('cond', 'jmp', 'ret', 'ind') and k + 1 < len(ins):
                lead.add(ins[k + 1][0])
            if tg is not None and tg in aset:
                lead.add(tg)
        self.heads = sorted(lead)
        self.n = n = len(self.heads)
        bidx = {h: i for i, h in enumerate(self.heads)}
        self.block_of = {}
        succ = [set() for _ in range(self.n)]
        cur = -1
        last = {}
        for k, (a, kind, tg) in enumerate(ins):
            if a in bidx:
                cur = bidx[a]
            self.block_of[a] = cur
            last[cur] = (k, kind, tg)
        for b in range(self.n):
            k, kind, tg = last[b]
            if tg is not None and tg in bidx and kind in ('cond', 'jmp'):
                succ[b].add(bidx[tg])
            if kind in ('cond', 'other') and b + 1 < self.n:
                succ[b].add(b + 1)
            if kind == 'ind' and ins[k][0] in tables:
                succ[b].update(bidx[x] for x in tables[ins[k][0]] if x in bidx)
        pred = [set() for _ in range(self.n)]
        for b in range(self.n):
            for s in succ[b]:
                pred[s].add(b)
        ind = [b for b in range(self.n) if last[b][1] == 'ind']
        for b in range(1, self.n):
            if not pred[b]:
                k_ = bisect.bisect_left(ind, b) - 1
                if k_ >= 0:
                    succ[ind[k_]].add(b)
                    pred[b].add(ind[k_])
        self.succ, self.pred = succ, pred
        dom = self._dominators()
        # back-edges by dominance, not by address: a backward jump to a shared block placed earlier
        # (cross-jumped tail, cold code) is no loop, and a loop entered by a jump to its bottom test
        # (`while` form) has the test as its header, reached again by a forward edge from the body end
        self.back = [(s, h) for s in range(n) for h in succ[s] if dom[s] >> h & 1]
        self.loops = {}                   # header block -> body block set
        for src, h in self.back:
            body = self.loops.setdefault(h, {h})
            st = [src]
            while st:
                x = st.pop()
                if x in body:
                    continue
                body.add(x)
                st.extend(self.pred[x])
        self.depth = [0] * self.n
        for h, body in self.loops.items():
            for b in body:
                self.depth[b] += 1

    def _dominators(self):
        n = self.n
        if not n:
            return []
        order, seen, st = [], {0}, [(0, iter(sorted(self.succ[0])))]
        while st:                         # reverse postorder from the entry
            b, it = st[-1]
            for s in it:
                if s not in seen:
                    seen.add(s)
                    st.append((s, iter(sorted(self.succ[s]))))
                    break
            else:
                order.append(b)
                st.pop()
        order.reverse()
        full = (1 << n) - 1
        dom = [full] * n
        dom[0] = 1
        for b in range(n):
            if b not in seen:
                dom[b] = 1 << b
        changed = True
        while changed:
            changed = False
            for b in order[1:]:
                d = full
                for p in self.pred[b]:
                    if p in seen:
                        d &= dom[p]
                d |= 1 << b
                if d != dom[b]:
                    dom[b] = d
                    changed = True
        return dom

    def depth_at(self, a):
        b = self.block_of.get(a)
        return self.depth[b] if b is not None and b >= 0 else 0

    def nest(self):
        return max(self.depth, default=0)


def _lcs(a, b):
    if not a or not b:
        return 0
    return sum(i2 - i1 for t, i1, i2, _, _ in fe._lcs_ops(list(a), list(b)) if t == 'equal')


def _dist(a, b):
    return max(len(a), len(b)) - _lcs(a, b)


def _table_shape(L, k):
    """(case count, byte-table operand position or None) for the indirect jmp at L[k]: the bound is the
    `cmp r, N; ja` just before it (N + 1 entries; adjacent tables of other switches follow the table, so
    reading until an entry leaves the function over-reads); `mov r8, byte ptr [r + tbl]` before the jmp is
    VC6's two-level form (a byte index table, then max + 1 dword entries)"""
    n, byte_at = None, None
    for q in range(k - 1, max(-1, k - 7), -1):
        t = L[q][1]
        if byte_at is None and re.match(r'(mov [abcd]l|movzx e[a-d]x), byte ptr \[e[a-z]{2} \+', t):
            byte_at = q
        m = re.match(r'cmp e[a-z]{2}, (0x[0-9a-f]+|\d+)$', t)
        if m:
            n = int(m.group(1), 0) + 1
            break
    return n, byte_at


def image_tables(lo, L):
    """{jmp off: [case offs]} for `jmp dword ptr [r*4 + table]` in the image span"""
    out = {}
    hi = lo + (L[-1][0] + L[-1][2] if L else 0)
    rd = lambda a, n: fe.imgbytes(a, a + n) or b''

    def opaddr(off, sz):
        ins = next(fe.md.disasm(rd(lo + off, sz), lo + off), None)
        m = ins and re.search(r'0x([0-9a-f]+)\]', ins.op_str)
        return int(m.group(1), 16) if m else None
    for k, (off, t, sz, tg) in enumerate(L):
        if not (t.startswith('jmp dword ptr [') and '*4' in t):
            continue
        tab = opaddr(off, sz)
        if tab is None:
            continue
        n, bq = _table_shape(L, k)
        if bq is not None and n:
            bt = opaddr(L[bq][0], L[bq][2])
            n = max(rd(bt, n)) + 1 if bt else None
        ts = []
        for q in range(n or 512):
            b = rd(tab + 4 * q, 4)
            v = struct.unpack('<I', b)[0] if len(b) == 4 else 0
            if not lo <= v < hi:
                break
            ts.append(v - lo)
        out[off] = ts
    return out


def our_tables(c, sym, L):
    """the same for our COMDAT: the table addresses and the entries are relocations into the function's own
    section, the addend stored in place"""
    out = {}
    try:
        s = c.function(sym)
        sec = c.sections[s.section - 1]
    except Exception:
        return out
    rel = {r[0]: r for r in sec.relocations}

    def target(off, sz):
        at = [p for p in range(off, off + sz) if p in rel]
        if not at:
            return None
        sy = c.symbols.get(rel[at[0]][1])
        if sy is None or sy.section != s.section:
            return None
        return struct.unpack_from('<I', sec.data, at[0])[0] + sy.value
    for k, (off, t, sz, tg) in enumerate(L):
        if not (t.startswith('jmp dword ptr [') and '*4' in t):
            continue
        tab = target(off, sz)
        if tab is None:
            continue
        n, bq = _table_shape(L, k)
        if bq is not None and n:
            bt = target(L[bq][0], L[bq][2])
            n = max(sec.data[bt:bt + n]) + 1 if bt is not None and bt + n <= len(sec.data) else None
        ts = []
        p = tab
        while p + 4 <= len(sec.data) and p in rel and (n is None or len(ts) < n):
            ts.append(struct.unpack_from('<I', sec.data, p)[0] + c.symbols[rel[p][1]].value)
            p += 4
        out[off] = ts
    return out


def x86_shape(X, tables=None):
    L = X.L
    jcc, jmp, sw = 0, 0, 0
    epi = set()
    offs = [x[0] for x in L]
    ins = []
    for k, (off, t, sz, tg) in enumerate(L):
        mn = t.split(' ')[0]
        if t.startswith('ret'):
            j = k
            while j > 0 and EPI_X86.match(L[j - 1][1]):
                j -= 1
            epi.update(x[0] for x in L[j:k + 1])
        if mn == 'jmp':
            kind = 'jmp' if tg is not None else 'ind'
            if tg is None and '[' in t:
                sw += 1
            elif tg is not None:
                jmp += 1
        elif JCC.match(mn):
            kind = 'cond'
            jcc += 1
        elif mn.startswith('ret'):
            kind = 'ret'
        else:
            kind = 'other'
        ins.append((off, kind, tg))
    G = Cfg(ins, tables)
    epi_heads = {min(x for x in epi if x <= e and all(y in epi for y in offs if x <= y <= e)) for e in epi} if epi else set()
    exits = sum(1 for off, kind, tg in ins if kind in ('cond', 'jmp') and tg in epi and off not in epi)
    pos = {o: k for k, o in enumerate(offs)}
    for h in epi_heads:           # each epilogue's fall-in from the code above it (not after a jmp/ret)
        k = pos[h]
        if k > 0 and not L[k - 1][1].startswith(('jmp', 'ret')):
            exits += 1
    forms = collections.Counter(x['form'] for x in X.loops(0, 1 << 30))
    return dict(blocks=G.n, jcc=jcc, jmp=jmp, sw=sw, exits=exits, loops=len(G.loops), depth=G.nest(),
                forms='do%d/guarded%d/while%d/forever%d' % tuple(forms[k] for k in ('do', 'guarded', 'while', 'forever')),
                calls=[(n, G.depth_at(off)) for off, n in sorted(X.names.items())], consts=X.consts(0, 1 << 30),
                _ins=ins, _epi=epi, _G=G, _cpos=sorted(X.names.items()))


def mac_shape_f(mac):
    bc, b, sw = 0, 0, 0
    ins = []
    for pc, mn, op in mac.ins:
        k = mac.br.get(pc)
        if not k:
            ins.append((pc, 'other', None))
            continue
        kind, tg = k
        if kind in ('bc', 'ctr'):
            bc += 1
            ins.append((pc, 'cond', tg))
        elif kind == 'b':
            b += 1
            ins.append((pc, 'jmp', tg))
        elif kind == 'ind':
            sw += 1
            ins.append((pc, 'ind', None))
        elif kind == 'cret':
            ins.append((pc, 'cond', None))
        else:
            ins.append((pc, 'ret', None))
    G = Cfg(ins)
    falls = 0
    for e in mac.epi_start:       # an epilogue entered from the block before (not after a b/blr there)
        pk = mac.br.get(e - 4)
        if e > mac.start and (pk is None or pk[0] in ('bc', 'ctr')):
            falls += 1
    exits = sum(1 for pc, (k, t) in mac.br.items() if t is not None and t in mac.epi and pc not in mac.epi) + falls
    consts = []
    for pc, mn, op in mac.ins:
        if mn in ('cmpwi', 'cmplwi'):
            m = NUM.findall(op.split(',')[-1])
            if m and abs(_int(m[-1])) >= 2:
                consts.append('k:' + str(_int(m[-1])))
    return dict(blocks=G.n, jcc=bc, jmp=b, sw=sw, exits=exits, loops=len(G.loops), depth=G.nest(),
                calls=[(n, G.depth_at(pc)) for pc, n in sorted(mac.calls.items())], consts=consts,
                _ins=ins, _epi=mac.epi, _G=G, _cpos=sorted(mac.calls.items()))


REGION_F = ('jcc', 'jmp', 'exits', 'backs')


def _region_counts(s, a, b):
    """[a, b) of one view: conditional branches, unconditional jumps, epilogue entries, loop back-edges"""
    G = s['_G']
    c = dict(jcc=0, jmp=0, exits=0, backs=0)
    backsrc = collections.Counter(G.heads[x] for x, _ in G.back)
    for addr, kind, tg in s['_ins']:
        if not a <= addr < b or addr in s['_epi']:
            continue
        if kind == 'cond':
            c['jcc'] += 1
        elif kind == 'jmp':
            c['jmp'] += 1
        if kind in ('cond', 'jmp') and tg is not None and tg in s['_epi']:
            c['exits'] += 1
    for h, n in backsrc.items():
        if a <= h < b:
            c['backs'] += n
    return c


def regions(si, so, sm):
    """split the three views at calls all three make in the same order (image<->ours and image<->twin
    call LCS; an image call matched on both sides is an anchor) and count REGION_F per region:
    [dict(i=(a,b), o=(a,b), m=(a,b), img, ours, mac, call)]"""
    ci, co, cm = si['_cpos'], so['_cpos'], sm['_cpos']
    def pairs(A, B):
        return {i1 + q: j1 + q for t, i1, i2, j1, j2 in fe._lcs_ops([n for _, n in A], [n for _, n in B]) if t == 'equal'
                for q in range(i2 - i1)}
    po, pm = pairs(ci, co), pairs(ci, cm)
    anc = [(ci[k][0], co[po[k]][0], cm[pm[k]][0], ci[k][1]) for k in range(len(ci)) if k in po and k in pm]
    big = 1 << 40
    cuts = [(0, 0, sm['_ins'][0][0] if sm['_ins'] else 0, '<entry>')] + anc + [(big, big, big, '<end>')]
    out = []
    for (i0, o0, m0, n0), (i1, o1, m1, n1) in zip(cuts, cuts[1:]):
        out.append(dict(i=(i0, i1), o=(o0, o1), m=(m0, m1), after=n0, before=n1,
                        img=_region_counts(si, i0, i1), ours=_region_counts(so, o0, o1), mac=_region_counts(sm, m0, m1)))
    return out


def compare_shapes(si, so, sm):
    """-> (score, [feature rows]) ; a row: dict(f, img, ours, mac, verdict) with verdict EVIDENCE / OURS-ONLY"""
    rows = []
    for f in ('loops', 'depth', 'exits', 'sw'):
        if si[f] != so[f]:
            ev = sm[f] == si[f]
            rows.append(dict(f=f, img=si[f], ours=so[f], mac=sm[f], verdict='EVIDENCE' if ev else 'OURS-ONLY',
                             w=SHAPE_W[f] * min(3, abs(si[f] - so[f]))))
    common = {n for n, _ in si['calls']} & {n for n, _ in so['calls']} & {n for n, _ in sm['calls']}
    pi = {x for x in si['calls'] if x[0] in common}
    po = {x for x in so['calls'] if x[0] in common}
    pm = {x for x in sm['calls'] if x[0] in common}
    if pi != po:
        dif = sorted((pi ^ po))
        sup = [x for x in dif if (x in pi) == (x in pm) and (x in po) != (x in pm)]
        rows.append(dict(f='calldepth', img=sorted(pi - po), ours=sorted(po - pi),
                         mac=sorted({x for x in pm if x[0] in {d[0] for d in dif}}),
                         verdict='EVIDENCE' if sup and len(sup) * 2 >= len(dif) else 'OURS-ONLY',
                         w=SHAPE_W['calldepth'] * min(4, len(sup) or len(dif))))
    for f, key in (('callorder', 'calls'), ('cmporder', 'consts')):
        if key == 'calls':
            ci, co, cm = ([n for n, _ in s['calls'] if n in common] for s in (si, so, sm))
        else:
            kc = set(si['consts']) & set(so['consts']) & set(sm['consts'])
            ci, co, cm = ([x for x in s['consts'] if x in kc] for s in (si, so, sm))
        d_io = _dist(ci, co)
        if not d_io:
            continue
        d_mi, d_mo = _dist(cm, ci), _dist(cm, co)
        ev = d_mi < d_mo
        rows.append(dict(f=f, img=d_io, ours=0, mac='%d vs %d' % (d_mi, d_mo), verdict='EVIDENCE' if ev else 'OURS-ONLY',
                         w=SHAPE_W[f] * min(5, d_mo - d_mi if ev else d_io),
                         where=_order_hint(ci, co)))
    score = round(sum(r['w'] for r in rows if r['verdict'] == 'EVIDENCE'), 2)
    return score, rows


TWIN_KINDS = ('REPEAT', 'TAIL', 'STEP', 'SHARE', 'RET', 'LOOP')
TOT_W = dict(blocks=1.0, jcc=1.0, jmp=1.0, loops=5.0, depth=4.0, exits=3.0, sw=2.0)


def route_score(shape, leads, lines_of):
    """function-level routing rank: `delta` = how far our CFG is from the image's (TOT_W over the totals);
    `twin` = how much of that the twin explains: function-level EVIDENCE rows, plus per differing region
    2 when the twin's count equals the image's there and 1.5 when a twin-derived window lead (TWIN_KINDS
    with a twin pc, or SHARE/RET) lies on the region's source lines; a region whose feature totals agree
    over the whole function is block placement across a call anchor and counts 0.4"""
    i, o = shape['img'], shape['ours']
    delta = sum(w * abs(i[k] - o[k]) for k, w in TOT_W.items())
    # back-edge forms (VC6 rotation: do / guarded / entry-jump while / unconditional): 2 per loop that moved
    fi, fo = (list(map(int, re.findall(r'\d+', s['forms']))) for s in (i, o))
    delta += sum(abs(x - y) for x, y in zip(fi, fo))
    twin = shape['score']
    support = []
    for g in shape['regions']:
        if not g['diff']:
            continue
        r_ = lines_of(g['src'])
        near = [l for l in leads if l['kind'] in TWIN_KINDS and (l['mac'] != '-' or l['kind'] in ('SHARE', 'RET'))
                and r_ and lines_of(l['src']) and lines_of(l['src'])[1] - lines_of(l['src'])[0] <= 60
                and lines_of(l['src'])[0] <= r_[1] + 3 and r_[0] - 3 <= lines_of(l['src'])[1]]
        place = all(i.get('jcc' if f == 'jcc' else f, None) == o.get(f, None) for f in g['diff'] if f in ('jcc', 'jmp'))
        s = (2.0 if g['evidence'] else 0) + (1.5 if near else 0)
        s *= 0.4 if place and not set(g['diff']) & {'backs', 'exits'} else 1.0
        if s:
            support.append(dict(src=g['src'], img=g['img'], twin_pc=g['twin'], diff=g['diff'], evidence=g['evidence'],
                                counts=g['counts'], leads=['%s %s %s' % (l['kind'], l['src'], l['mac']) for l in near[:3]],
                                placement=place, score=round(s, 2)))
        twin += s
    if not delta and not support and not shape['rows']:
        twin = 0
    return dict(delta=round(delta, 2), twin=round(twin, 2), support=support)


def _core_span(ls):
    """`Lx-Ly` over the middle 80% of a region's branch lines: a region between two call anchors can hold
    a cold block VC6 placed at the function's end, whose line would stretch the span to the end"""
    ls = sorted(x for x in ls if x)
    if not ls:
        return '?'
    k = len(ls) // 10
    ls = ls[k:len(ls) - k] or ls
    return 'L%d' % ls[0] if ls[0] == ls[-1] else 'L%d-L%d' % (ls[0], ls[-1])


def _order_hint(a, b):
    """first differing stretch of two sequences: `img [..] ours [..]`"""
    ops = fe._lcs_ops(list(a), list(b))
    for t, i1, i2, j1, j2 in ops:
        if t != 'equal':
            return 'img %s / ours %s' % (a[max(0, i1 - 1):i1 + 3], b[max(0, j1 - 1):j1 + 3])
    return ''


# ------------------------------------------------------------------ alignment and windows
def _match(mtok, itok):
    """a maximum common subsequence (fe._lcs_ops), not difflib's longest-block-first matching: the image's
    cross-jumped copies reorder call runs, and a greedy longest block then skips whole regions"""
    A = [t for _, t in mtok]
    B = [t for _, t in itok]
    out = []
    if not A or not B:
        return out
    for t, i1, i2, j1, j2 in fe._lcs_ops(A, B):
        if t == 'equal':
            for q in range(i2 - i1):
                out.append((mtok[i1 + q][0], itok[j1 + q][0]))
    return out


def anchors(mtok, itok):
    """monotone (mac pc, image off) pairs. Pass 1: calls, loop tops/back-edges, and constants used equally
    often on both sides (fields: once on each side). Pass 2, inside each pass-1 interval: every constant."""
    cm = collections.Counter(t for _, t in mtok)
    ci = collections.Counter(t for _, t in itok)
    keep = lambda t: (t[:2] not in ('k:', 'm:') or cm[t] == ci[t]) and (t[:2] not in ('f:', 's:') or cm[t] == ci[t] == 1)
    out = _match([x for x in mtok if keep(x[1])], [x for x in itok if keep(x[1])])
    ref = []
    bounds = [(-1, -1)] + out + [(1 << 40, 1 << 40)]
    for (m1, i1), (m2, i2) in zip(bounds, bounds[1:]):
        sub = _match([x for x in mtok if m1 < x[0] < m2 and x[1][:2] in ('k:', 'm:')],
                     [x for x in itok if i1 < x[0] < i2 and x[1][:2] in ('k:', 'm:')])
        ref += sub
    allp = sorted(set(out + ref))
    # keep the pairs monotone in both coordinates
    res = []
    for m, i in allp:
        if not res or (m > res[-1][0] and i > res[-1][1]):
            res.append((m, i))
    return res


def windows(rows, gap=6):
    """fe rows -> [dict(ia, ib, oa, ob, n)]: hunks merged when fewer than `gap` aligned rows apart"""
    hs = []
    cur = None
    eq_run = 0
    lastI = lastO = 0
    for k, o, c in rows:
        if k == '  ':
            lastI, lastO = o[0], c[0]
            if cur is not None:
                eq_run += 1
                if eq_run >= gap:
                    hs.append(cur)
                    cur = None
            continue
        eq_run = 0
        if cur is None:
            cur = dict(ia=lastI, ib=lastI, oa=lastO, ob=lastO, n=0)
        cur['n'] += 1
        if o:
            cur['ib'] = max(cur['ib'], o[0] + o[2])
        if c:
            cur['ob'] = max(cur['ob'], c[0] + c[2])
    if cur is not None:
        hs.append(cur)
    # extend each window to the next aligned row
    nxt = [(o[0], c[0]) for k, o, c in rows if k == '  ']
    for h in hs:
        later = [x for x in nxt if x[0] >= h['ib'] and x[1] >= h['ob']]
        if later:
            h['ib'], h['ob'] = later[0][0] + 1, later[0][1] + 1
    return hs


def src_form(line):
    s = line.strip()
    if re.match(r'for\s*\(\s*;\s*;\s*\)', s) or re.match(r'while\s*\(\s*(1|true)\s*\)', s):
        return 'forever'
    if re.match(r'}\s*while\b', s) or (s.startswith('while') and s.endswith(';')):
        return 'do'
    if s.startswith('for'):
        return 'for'
    if s.startswith('while'):
        return 'while'
    if s.startswith('do'):
        return 'do'
    return None


SUGGEST = {
    'do': 'do { .. } while (c) (no guard: VC6 tests at the bottom only)',
    'guarded': 'while (c) { .. } / for (..; c; ..) (VC6 rotates: guard test + bottom test)',
    'while': 'while/for with the test reached by an entry jump',
    'forever': 'for (;;) { if (!c) break; .. } (unconditional back-edge, top test)',
}


# ------------------------------------------------------------------ per function
def armcopies(text, addr):
    """our source's if/else chains (every arm braced, with a final else) whose arms all end with the same
    simple statement: [(stmt, [line of each copy], chain first line, chain last line)]"""
    sys.path.insert(0, os.path.join(H, 'vc6alloc'))
    import search as SR
    import fnsweep
    try:
        lo, hi, _, _ = fnsweep.span(text, addr)
    except Exception:
        return []
    mt = SR.mask(text)
    out = []
    for m in re.finditer(r'\bif\b', mt[lo:hi]):
        s0 = lo + m.start()
        if mt[mt.rfind('\n', 0, s0) + 1:s0].strip():
            continue
        ch = SR._chain(mt, s0)
        if not ch or not ch[1]:
            continue
        arms, fin, end = ch
        lasts = []
        for b0, b1 in [(x[2], x[3]) for x in arms] + [fin]:
            body = mt[b0 + 1:b1].rstrip()
            if not body.endswith(';'):
                lasts = None
                break
            k = max(body.rfind(';', 0, len(body) - 1), body.rfind('{'), body.rfind('}'))
            st = ' '.join(body[k + 1:].split())
            if SR.JUMP.match(st) or not st or re.match(r'(if|else|for|while|do)\b', st):
                lasts = None
                break
            lasts.append((st, text.count('\n', 0, b0 + 1 + k + 1) + 1 + (1 if body[k + 1:k + 2] == '\n' else 0)))
        if lasts and len({x for x, _ in lasts}) == 1:
            out.append((lasts[0][0], [l for _, l in lasts], text.count('\n', 0, s0) + 1, text.count('\n', 0, end) + 1))
    return out


def compile_listing(unit, src, pfx):
    """tailscan.compile_listing in a per-lane directory: with /Fd dropped the compiler writes vc60.pdb/.idb in
    its working directory, so parallel lanes sharing fe.SCR collide (\"compile failed\" under FE_JOBS > 1)"""
    import subprocess
    cmd = fe.compile_cmd(unit)
    if not cmd:
        return None, None
    d = os.path.join(fe.SCR, 'cfgshape_%s' % pfx)
    os.makedirs(d, exist_ok=True)
    obj, asm = d + '/u.obj', d + '/u.cod'
    out = []
    for t in cmd:
        if t.startswith('/Fo'):
            t = '/Fo' + obj
        elif t.startswith('/Fd') or t.startswith('--repro-root') or t == '/W4':
            continue
        elif t == fe.R + '/' + unit:
            t = os.path.abspath(src)
        out.append(t)
    out[-1:-1] = ['/FAsc', '/Fa' + asm]
    for p_ in (obj, asm):
        os.path.exists(p_) and os.remove(p_)
    env = dict(os.environ, VC6_PREFIX='%s/.opensmacx/wine/worker-%s' % (fe.MAIN, pfx))
    global LAST_ERR
    for attempt in range(3):          # a Wine start-up failure under load is transient
        r_ = subprocess.run(out, cwd=d, env=env, capture_output=True, text=True)
        if os.path.exists(obj):
            break
        LAST_ERR = ('rc %s ' % r_.returncode) + (r_.stdout + r_.stderr)[-300:]
        import time
        time.sleep(2 + 3 * attempt)
    if not os.path.exists(obj):
        return None, None
    return fe.Coff(open(obj, 'rb').read()), (open(asm, errors='replace').read() if os.path.exists(asm) else '')


def interp(anc, pc, mac):
    """twin pc -> image offset (linear between the surrounding anchors), and whether it is bracketed"""
    if not anc:
        return None, False
    ms = [m for m, _ in anc]
    k = bisect.bisect_right(ms, pc)
    if k == 0:
        return anc[0][1], False
    if k == len(anc):
        return anc[-1][1], False
    (m1, i1), (m2, i2) = anc[k - 1], anc[k]
    if m2 == m1:
        return i1, True
    return int(i1 + (pc - m1) * (i2 - i1) / float(m2 - m1)), True


def analyse(mac, c, cod, text, unitbase, addr):
    ev = fe.evaluate(c, text, addr)
    if 'error' in ev:
        return None
    sym, lo = ev['sym'], ev['lo']
    rows = ev['rows']
    O = sorted(r[1] for r in rows if r[1] is not None)
    C = sorted(r[2] for r in rows if r[2] is not None)
    oend = C[-1][0] + C[-1][2] if C else 0
    ihi = lo + (O[-1][0] + O[-1][2] if O else 0)
    I = X86(O, image_names(lo, ihi), image_strings(lo, ihi))
    Y = X86(C, our_names(c, sym, oend))
    lm = addlea.listing_lines(cod or '', sym, unitbase) if cod else {}
    lines = text.split('\n')
    eqI = [(o[0], c_[0]) for k, o, c_ in rows if k == '  ']
    eqk = [x for x, _ in eqI]

    def ln(off):
        return addlea.line_at(lm, off)[0] if lm else 0

    def our_at(ioff):
        k = bisect.bisect_left(eqk, ioff)
        if k < len(eqI):
            return eqI[k][1]
        return eqI[-1][1] if eqI else 0

    def lspan(xs):
        xs = sorted(set(xs) - {0})
        if not xs:
            return '?'
        return 'L%d' % xs[0] if len(xs) == 1 else 'L%d-L%d' % (xs[0], xs[-1])

    anc = anchors(mac.tokens(), I.tokens())
    # the entries and the ends pair too: a region before the first (after the last) anchor interpolates
    iend = O[-1][0] + O[-1][2] if O else 0
    if not anc or anc[0][0] > mac.start:
        anc.insert(0, (mac.start, 0))
    if anc[-1][0] < mac.end - 4 and anc[-1][1] < iend:
        anc.append((mac.end, iend))
    W = windows(rows)
    for w in W:
        w['ci'], w['co'] = I.counts(w['ia'], w['ib']), Y.counts(w['oa'], w['ob'])
        w['blockdiff'] = (w['ci']['jcc'], w['ci']['jmp']) != (w['co']['jcc'], w['co']['jmp'])
        w['src'] = lspan(ln(x[0]) for x in Y.rng(w['oa'], w['ob']))

    def place(ioff):
        """the window holding an image offset (or the nearest), and a proximity factor"""
        best = None
        for w in W:
            d = 0 if w['ia'] - 8 <= ioff <= w['ib'] + 8 else min(abs(ioff - w['ia']), abs(ioff - w['ib']))
            if best is None or d < best[0]:
                best = (d, w)
        if best is None:
            return None, 0.1
        d, w = best
        return w, (1.0 if d == 0 else 0.5 if d <= 0x40 else 0.15)

    leads = []

    def add(kind, w, prox, what, suggest, mac_pcs=(), src=None, k=1.0):
        if w is None:
            return
        mult = (1 + w['n'] / 10.0) * (2 if w['blockdiff'] else 1) * prox * k
        leads.append(dict(kind=kind, score=round(WEIGHT[kind] * mult, 2), img='0x%X-0x%X' % (lo + w['ia'], lo + w['ib']),
                          mac=','.join('0x%X' % x for x in mac_pcs) or '-', src=src or w['src'], wsrc=w['src'], rows=w['n'],
                          img_jcc=w['ci']['jcc'], img_jmp=w['ci']['jmp'], our_jcc=w['co']['jcc'], our_jmp=w['co']['jmp'],
                          what=what, suggest=suggest))

    def mac_place(pcs):
        offs = [interp(anc, pc, mac) for pc in pcs]
        io = [o for o, _ in offs if o is not None]
        if not io:
            return None, 0.1, '?', None
        w, prox = place(io[0])
        if not all(b for _, b in offs):
            prox *= 0.5
        return w, prox, lspan(ln(our_at(x)) for x in io), io[0]

    # ---- twin-side leads, placed by interpolation
    for p1, p2, sig, d in mac.repeats(mac.start, mac.end):
        w, prox, src, io = mac_place([p1, p2])
        add('REPEAT', w, prox, 'twin tests `%s` at 0x%X and again at 0x%X (%s)' % (sig, p1, p2, {0: 'adjacent', 0.5: 'next block, with work'}.get(d, '%d block between' % d)),
            'write the test twice as the twin: the first test falls (or branches) into the repeated test '
            '(e.g. `if (a != b || c) { if (c) .. }`); VC6 threads the repeat', (p1, p2), src, k={0: 1.0, 0.5: 0.5}.get(d, 0.3))
    for j, preds, run in mac.tails(mac.start, mac.end):
        calls = [r[3:] for r in run if r.startswith('bl ')]
        if calls and len(run) < 2:
            continue                 # one call with different arguments per arm: if/else of the same callee
        kind = 'TAIL' if calls else 'STEP'
        if kind == 'STEP' and not any(r.replace('(each arm) ', '').split(' ')[0] in ('addi', 'add', 'subf', 'stw', 'stb', 'sth', 'subi', 'addic', 'stwx', 'stbx')
                                      for r in run):
            continue
        w, prox, src, io = mac_place(preds)
        add(kind, w, prox, '%d twin arms (%s) end with the same %d-instruction run before join 0x%X: %s' % (
            len(preds), ','.join('0x%X' % x for x in preds[:6]) + (',..' if len(preds) > 6 else ''), len(run), j, ' ; '.join(run[-4:])),
            ('write the tail (%s) in each arm instead of once at a shared join' % ','.join(calls)) if calls else
            'write the step/store in each arm (inside the if/else) instead of once after it', preds, src,
            k=min(1.0, 0.4 + 0.15 * len(run)) * (1 + 0.5 * (len(preds) - 2)))
    # ---- our per-arm copies: a twin STEP/TAIL already written per arm is settled; a copy the twin does not
    # show per arm (no twin STEP/TAIL placed near it) is a SHARE lead (the inverse of L8: Buffer::line(5))
    copies = armcopies(text, addr)
    def _lines(sp):
        m_ = re.match(r'L(\d+)(?:-L(\d+))?', sp or '')
        return (int(m_.group(1)), int(m_.group(2) or m_.group(1))) if m_ else None
    for l in leads:
        if l['kind'] in ('STEP', 'TAIL'):
            r_ = _lines(l['src'])
            if r_ and any(c0 - 3 <= r_[1] and r_[0] <= c1 + 3 for _, _, c0, c1 in copies):
                l['score'] = round(l['score'] * 0.3, 2)
                l['what'] += ' [ours already writes a per-arm copy here]'
        if l['kind'] == 'TAIL' and 'already' not in l['what']:
            r_ = _lines(l['src'])
            calls_ = re.findall(r'bl (\S+)', l['what'])
            if r_ and calls_:
                nm_ = calls_[-1].split('::')[-1]
                near_ = '\n'.join(lines[max(0, r_[0] - 26):r_[1] + 25])
                n_ = len(re.findall(r'\b%s\s*\(' % re.escape(nm_), near_, re.I))
                if n_ >= int(re.match(r'(\d+) twin arms', l['what']).group(1)):
                    l['score'] = round(l['score'] * 0.5, 2)
                    l['what'] += ' [ours calls %s %d times nearby: may already be per-arm]' % (nm_, n_)
    inv = collections.defaultdict(list)       # our line -> our offsets
    for off_, (ul, _) in lm.items():
        inv[ul].append(off_)
    oeq = sorted((c_[0], o[0]) for k, o, c_ in rows if k == '  ')
    for st, cls, c0, c1 in copies:
        offs = sorted(x for l_ in cls for x in inv.get(l_, ()))
        if not offs:
            continue
        k_ = bisect.bisect_left(oeq, (offs[0], -1))
        io = oeq[min(k_, len(oeq) - 1)][1] if oeq else 0
        w, prox = place(io)
        # the twin's lines are interpolated: allow a margin
        near = [l for l in leads if l['kind'] in ('STEP', 'TAIL') and _lines(l['src']) and
                c0 - 20 <= _lines(l['src'])[1] and _lines(l['src'])[0] <= c1 + 20]
        if near or w is None:
            continue
        add('SHARE', w, prox, 'ours writes `%s` at the end of every arm (L%s); the twin shows no per-arm copy there' % (
            st[:60], ',L'.join(map(str, cls))), 'try the statement once after the if/else (search.py tout), as the twin shares it',
            (), 'L%d-L%d' % (c0, c1), k=0.6)
    # ---- image vs ours window leads
    mloops = [dict(x, io=interp(anc, x['pc'], mac)[0]) for x in mac.loops(mac.start, mac.end)]
    # whole-function loop forms: when they agree, a window's difference is block placement, not a form
    gI = collections.Counter(x['form'] for x in I.loops(0, 1 << 30))
    gO = collections.Counter(x['form'] for x in Y.loops(0, 1 << 30))
    lk = 1.0 if gI != gO else 0.25
    for w in W:
        ia, ib, oa, ob = w['ia'], w['ib'], w['oa'], w['ob']
        ci, co = w['ci'], w['co']
        li, lo_ = I.loops(ia, ib), Y.loops(oa, ob)
        fi = collections.Counter(x['form'] for x in li)
        fo = collections.Counter(x['form'] for x in lo_)
        if fi != fo:
            near = [x for x in mloops if x['io'] is not None and ia - 0x40 <= x['io'] <= ib + 0x40]
            ours_src = []
            for x in lo_:
                n_ = ln(x['off'])
                f_ = src_form(lines[n_ - 1]) if n_ and n_ <= len(lines) else None
                q_ = n_
                while not f_ and n_ and q_ > max(1, n_ - 60):     # the loop header above the back-edge's line
                    q_ -= 1
                    f_ = src_form(lines[q_ - 1])
                ours_src.append('L%d %s' % (q_, f_ or '?'))
            want = fi - fo
            sug = '; '.join('image loop %s: %s' % (k, SUGGEST.get(k, k)) for k in want) or \
                'ours has an extra %s back-edge here' % ','.join(fo - fi)
            add('LOOP', w, lk, 'loop back-edges img %s vs ours %s%s; twin nearby %s; our source %s' % (
                dict(fi), dict(fo), '' if gI != gO else ' (function totals agree: placement)', ','.join('%s@0x%X' % (x['form'], x['pc']) for x in near) or '-',
                ', '.join(ours_src) or '-'), sug, [x['pc'] for x in near])
        lti = sorted(n for _, n in I.latches(ia, ib))
        lto = sorted(n for _, n in Y.latches(oa, ob))
        if lti and lto and len(lti) == len(lto) and lti != lto:
            add('LOOP', w, 0.8, 'jumps into the loop latch (step/stop test) img %s vs ours %s' % (lti, lto),
                'image has %s entries into the step: %s' % ('more' if sum(lti) > sum(lto) else 'fewer',
                'more arms reach the step/stop test on their own: write the step in each arm (Buffer::line(9)) or a '
                '`continue` per failed test (goody_box) where ours shares one path' if sum(lti) > sum(lto)
                else 'merge the arms that jump to the step into one path (nest instead of continue)'))
        if ci['epi'] != co['epi']:
            add('RET', w, 1.0, 'epilogue entries in the window: img %d ours %d' % (ci['epi'], co['epi']),
                '%s an early return here (image %d, ours %d)' % ('add' if ci['epi'] > co['epi'] else 'remove/merge',
                                                                ci['epi'], co['epi']))
        ki, ko = I.consts(ia, ib), Y.consts(oa, ob)
        if ki != ko and sorted(ki) == sorted(ko) and ki:
            add('ORDER', w, 1.0, 'compare constants img %s ours %s' % (ki, ko),
                'swap the conjunction / arm order to test %s' % ' then '.join(ki))
    # function-level return paths: the twin's value-returning epilogue entries against our `return`s
    # (an `if (a || b) return 0;` is one source return where the twin shows one per test: facility_avail)
    try:
        b_ = macshape.body(text, addr, sym)
        if b_ is not None and re.search(r'\breturn\s*[^;\s]', b_) and W:
            tret, _ = macshape.text_shape(b_)
            _, mval, _, _ = macshape.mac_shape(mac.pef, mac.fn)
            if mval > tret:
                w = max(W, key=lambda w_: w_['n'])
                add('RET', w, 1.0, 'the twin reaches its epilogue with a value %d times, our source has %d return paths' % (mval, tret),
                    'split a shared return (`if (a || b) return x;`, a result variable) into one return per test/arm as the twin',
                    (), '%s (function)' % w['src'], k=min(2.0, 0.5 * (mval - tret)))
    except Exception:
        pass
    # JCC for windows with a block delta and no other lead
    has = {l['img'] for l in leads}
    for w in W:
        im = '0x%X-0x%X' % (lo + w['ia'], lo + w['ib'])
        if w['blockdiff'] and im not in has:
            add('JCC', w, 1.0, 'jcc/jmp img %d/%d ours %d/%d' % (w['ci']['jcc'], w['ci']['jmp'], w['co']['jcc'], w['co']['jmp']),
                'block-shape delta with no twin explanation found: read the twin around the window')
    leads.sort(key=lambda l: -l['score'])
    si, so, sm = x86_shape(I, image_tables(lo, O)), x86_shape(Y, our_tables(c, sym, C)), mac_shape_f(mac)
    sscore, srows = compare_shapes(si, so, sm)
    brief = lambda s: {k: v for k, v in s.items() if k not in ('calls', 'consts') and not k.startswith('_')}
    regs = []
    for r in regions(si, so, sm):
        dif = [f for f in REGION_F if r['img'][f] != r['ours'][f]]
        same = [f for f in REGION_F if r['img'][f] == r['ours'][f]]
        lo_o, hi_o = r['o']
        r_ = dict(img='0x%X' % (lo + r['i'][0]) if r['i'][0] < 1 << 40 else 'end', twin='0x%X' % r['m'][0] if r['m'][0] < 1 << 40 else 'end',
                  src=_core_span([ln(x[0]) for x in Y.rng(lo_o, hi_o) if x[1].startswith('j')] or
                                 [ln(x[0]) for x in Y.rng(lo_o, hi_o)]), after=r['after'], before=r['before'],
                  counts={f: (r['img'][f], r['ours'][f], r['mac'][f]) for f in REGION_F},
                  diff=dif, evidence=[f for f in dif if r['mac'][f] == r['img'][f]],
                  agree=[f for f in same if r['mac'][f] == r['img'][f]], same=same)
        regs.append(r_)
    shape = dict(score=sscore, rows=srows, img=brief(si), ours=brief(so), mac=brief(sm), regions=regs)
    shape.update(route_score(shape, leads, _lines))
    return dict(sym=sym, diff=ev['diff'], leads=leads, anchors=len(anc), shape=shape)


def _arity(msvc_sym, cw_name):
    """crude overload distance: int parameters (MSVC H vs CodeWarrior i) and parameter-string lengths"""
    mp = msvc_sym.split('@@', 1)[1] if '@@' in msvc_sym else ''
    mp = re.sub(r'^(?:[A-Z]{2}E|YA|Y[GI])', '', mp)[1:].rstrip('Z@')
    cp = re.split(r'__\d+\w+F', cw_name)[-1] if '__' in cw_name else ''
    return abs(mp.count('H') - cp.count('i')) * 10 + abs(len(mp) - len(cp))


def twin_for(p, mac_by, runs, addr, sym, c=None):
    tw = None
    cands = mac_by.get(norm(msvc_name(sym))) or []
    if addr in runs and len(cands) <= 1:      # macruns maps every overload to one offset
        tw = p._by_start.get(runs[addr])
    if tw is None:
        if not cands:
            return None
        if len(cands) == 1:
            return cands[0]
        try:
            ours = collections.Counter(callees.our_calls(c, sym)) if c is not None else collections.Counter()
            ours = collections.Counter({nm(k): v for k, v in ours.items()})
        except Exception:
            ours = collections.Counter()
        tw = max(cands, key=lambda t_: (sum((collections.Counter(norm(x) for _, x in mac_calls_pc(p, t_)) & ours).values()),
                                        -_arity(sym, t_[2])))
    return tw


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('units', nargs='*')
    ap.add_argument('--from', dest='frm', default=os.path.join(T, 'feall.json'))
    ap.add_argument('--addr')
    ap.add_argument('--src', help='alternative source for the one unit given')
    ap.add_argument('--json')
    ap.add_argument('--md')
    ap.add_argument('--mac', default=MAC)
    ap.add_argument('--top', type=int, default=8, help='leads shown per function')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()

    p = Pef(a.mac)
    mac_by = collections.defaultdict(list)
    for f in p.functions:
        mac_by[norm(demangle(f[2]))].append(f)
    runs = load_macruns()
    want = {int(x, 16) for x in (a.addr or '').split(',') if x}
    work = collections.defaultdict(list)
    if a.src:
        assert len(a.units) == 1 and want, '--src needs one unit and --addr'
        for ad in want:
            work[a.units[0] if a.units[0].startswith(('game/', 'libs/')) else 'game/' + a.units[0]].append(dict(addr='%08X' % ad))
    else:
        for r in json.load(open(a.frm)):
            ad = int(r['addr'], 16)
            if want and ad not in want:
                continue
            if not want and (r.get('exact') or (r.get('diff') or 0) < 0):
                continue
            if a.units and r['unit'] not in a.units:
                continue
            work[r['unit']].append(r)
    units = sorted(work)
    fe.compile_cmd(units[0] if units else '')   # fill fe's compile database once: lazily filled from
    # several lanes it was read half-built ("compile failed" with no compiler output, base_build)
    jobs = int(os.environ.get('FE_JOBS', '5'))
    base = int(fe.PFX)

    def do_unit(unit, pfx):
        src = os.path.abspath(a.src) if a.src else R + '/' + unit
        text = open(src, encoding='latin-1').read()
        c, cod = compile_listing(unit, src, pfx)
        out = []
        if c is None:
            return [dict(unit=unit, error='compile failed: ' + LAST_ERR.replace('\n', ' '))]
        for r in work[unit]:
            ad = int(r['addr'], 16)
            idn = fe.ident(text, ad)
            if not idn:
                continue
            tw = twin_for(p, mac_by, runs, ad, idn[0], c)
            if tw is None:
                continue
            try:
                mac = Mac(p, tw)
                res = analyse(mac, c, cod, text, os.path.basename(unit).lower(), ad)
            except Exception as e:  # keep the tree run going
                res = dict(error=repr(e))
            if res is None:
                continue
            for l in res.get('leads', ()):
                pcs = [int(x, 16) for x in re.findall(r'0x[0-9A-F]+', l.get('mac', ''))]
                if pcs:
                    lo_, hi_ = min(pcs) - 16, min(max(pcs) + 8, min(pcs) + 4 * 30)
                    l['twin_snip'] = ['%x %s %s' % (x, mn, op) + ('  ; ' + mac.calls[x] if x in mac.calls else '')
                                      for x, mn, op in mac.ins if lo_ <= x <= hi_]
            res.update(unit=unit, addr='0x%08X' % ad, twin=demangle(tw[2]), twin_off='0x%X' % tw[0])
            out.append(res)
        return out

    def lane(i):
        res = []
        for k in range(i, len(units), jobs):
            res += do_unit(units[k], base + i)
        return res

    report = []
    with ThreadPoolExecutor(jobs) as ex:
        for o in ex.map(lane, range(min(jobs, max(1, len(units))))):
            report += o
    report.sort(key=lambda r: (-(r['leads'][0]['score'] if r.get('leads') else 0), r.get('diff') or 0))
    if a.json:
        json.dump(report, open(a.json, 'w'), indent=1)
    md = []
    for r in report:
        if r.get('error'):
            print('ERR', r.get('unit'), r.get('addr', ''), r['error'])
            continue
        head = '%s %s rows %s twin %s@%s anchors %d' % (r['addr'], msvc_name(r['sym'])[:50], r['diff'], r['twin'][:40], r['twin_off'], r['anchors'])
        print(head)
        md.append('## %s `%s` (%s, rows %s)\n\ntwin `%s` @%s, %d anchors\n' % (r['addr'], msvc_name(r['sym']), r['unit'], r['diff'], r['twin'], r['twin_off'], r['anchors']))
        for l in r['leads'][:a.top]:
            print('  %5.1f %-6s img %s src %s (win %s, %d rows) | %s' % (l['score'], l['kind'], l['img'], l['src'], l['wsrc'], l['rows'], l['what'][:150]))
            if a.v:
                print('         -> %s' % l['suggest'])
                for x in l.get('twin_snip', ()):
                    print('            | ' + x)
            md.append('- **%s** %.1f, image %s, twin %s, our %s (%d rows; jcc/jmp img %d/%d ours %d/%d): %s. Suggest: %s' % (
                l['kind'], l['score'], l['img'], l['mac'], l['src'], l['rows'], l['img_jcc'], l['img_jmp'], l['our_jcc'], l['our_jmp'], l['what'], l['suggest']))
        md.append('')
    # function-level ranking: our CFG differs from the image's, ordered by how much the twin explains
    ranked = sorted((r for r in report if r.get('shape') and (r['shape']['delta'] or r['shape']['support'] or r['shape']['rows'])),
                    key=lambda r: (-r['shape']['twin'], -r['shape']['delta']))
    if ranked:
        print('\nSHAPE RANK (twin = twin-explained share, delta = CFG distance from the image)')
        md.append('# Shape rank\n\n| # | function | rows | twin | delta | img b/jcc/jmp/loops/exits | ours | twin-backed sites |\n|---|---|---|---|---|---|---|---|')
    for k, r in enumerate(ranked, 1):
        s = r['shape']
        tot = lambda v: '%d/%d/%d/%d/%d' % (v['blocks'], v['jcc'], v['jmp'], v['loops'], v['exits']) + (
            ' ' + v['forms'] if s['img'].get('forms') != s['ours'].get('forms') else '')
        sites = ['%s %s%s' % (x['src'], ','.join(x['diff']), (' =twin ' + ','.join(x['evidence'])) if x['evidence'] else '')
                 + (' [%s]' % '; '.join(x['leads']) if x['leads'] else '') + (' (placement)' if x['placement'] else '')
                 for x in sorted(s['support'], key=lambda x: -x['score'])]
        sites += ['fn %s %s img %s ours %s twin %s' % (q['f'], q['verdict'], q['img'], q['ours'], q['mac']) for q in s['rows']
                  if q['verdict'] == 'EVIDENCE']
        print('%3d %6.1f %6.1f %s %-40s rows %s img %s ours %s' % (k, s['twin'], s['delta'], r['addr'], msvc_name(r['sym'])[:40], r['diff'], tot(s['img']), tot(s['ours'])))
        for x in sites[:a.top]:
            print('              ' + x[:220])
        md.append('| %d | %s `%s` (%s) | %s | %.1f | %.1f | %s | %s | %s |' % (k, r['addr'], msvc_name(r['sym']), r['unit'], r['diff'], s['twin'], s['delta'],
                                                                     tot(s['img']), tot(s['ours']), '<br>'.join(x.replace('|', '/') for x in sites[:a.top]) or '-'))
    if a.md:
        open(a.md, 'w').write('\n'.join(md))
    print('CFGSHAPE: %d functions, %d with leads' % (len(report), sum(1 for r in report if r.get('leads'))))


if __name__ == '__main__':
    main()
