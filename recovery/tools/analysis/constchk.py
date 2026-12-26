#!/usr/bin/env python3
"""constchk.py: constant screen. fe and `recover measure` show a wrong constant as a differing row in
a hunk that usually also differs for allocation reasons, relchk sees only relocated operands and
argchk only paired call arguments, so an invented test (communicate's `if (v >= 9999) break;`,
0x5582AC), a missing one or a wrong immediate hides among codegen noise. This compares, per
function, the multiset of constants each side uses, after normalising VC6 idioms, and prints the
constants one side has and the other lacks.

  constchk.py UNIT ADDR[,ADDR] [--src ALT] [--v] [--counts]   one unit, chosen markers
  constchk.py --tree [unit ...] [--json F] [--exact] [--counts] every marker (non-exact by fe; --exact
                                                               also the fe-exact ones, the 0-hit control)
  --classes ONLY,CMP,RET,CALL (default) picks the printed classes; --counts adds COUNT.

Token classes per side (instructions limited to fe's code rows):
  cmp   `cmp x, K` read by the next flags reader (jcc/setcc/cmovcc/sbb/adc, past up to three
        mov/lea/push/pop) as a predicate boundary: e/ne -> eq K, l/ge -> s<K, le/g -> s<K+1,
        b/ae/sbb/adc -> u<K, be/a -> u<K+1; u<1 == eq 0, so `cmp K-1/jle` and `cmp K/jl` are one
        token. A switch chain (`sub r,A; je; dec r; je`, or a cmp after it on one path) gives eq at
        the cumulative case value; an unsigned bound after one is a range [lo, lo+K); plain
        arithmetic, a jmp or a join resets the chain. `test r,r` and `cmp x,0` are the zero class
        (never reported).
  test  `test x, K` and `and r, K` read by a jcc/setcc/neg: K masked to its width, trailing zero
        bytes dropped (`test ah,1` == `test eax,100h`, `test byte [m+1],2` == `test dword [m],200h`).
  add   add/sub/inc/dec/lea-displacement constants (sub K == add -K); esp/ebp arithmetic is frame
        layout and skipped; lea through ebp/esp (frame) is skipped, other lea displacements count
        as add (a field or base-subobject address `lea r,[b+444h]` is the same as `add r,444h`).
  bit   and/or/xor: and as the bits it clears, or/xor as the bits set (`or bh,4` == `or ebx,400h`).
        A relocated mask of ours (`-(c) & &G`, the pointer-select idiom) is an address, and as many
        of the image's in-image masks as ours has relocated ones are dropped with it.
  mul   imul K, shl K (2^K), lea [r+r*s] (s+1), lea index scale: compared as prime factors (shift,
        lea and imul spellings of one multiply agree).
  div   sar/shr K (2^K, signed/unsigned) and magic-number division (mov eax,M; imul/mul; sar edx,s ->
        round(2^(32+s)/M)) and the cdq/and/add/sar power-of-two signed form; their sign fixups are
        consumed.
  val   mov r/m,K and push K (relocated and image-address immediates skipped); EH state stores
        `mov [ebp-4],K` in functions with an fs:[0] frame are the eh class (hidden).
  ret   an eax immediate (mov/xor/or -1) that reaches `ret` through pops/leave/EH restore/jmp.
  call  call targets (direct, import, virtual slot `V+disp`), by count.
Filtered idioms (paired across sides and counted, not reported): `reg` (fe pairs the row with the
same instruction spelled with a register that the other side loads with this immediate: `mov
edi,4 .. cmp ecx,edi`), `cat` (the instruction's own immediate in another class on the other
side: a cmp constant held in a register, a store through one), `width` (the own immediates equal
at 8/16 bits), `neg` (add K vs add -K, sub/neg forms), `cpl` (and ~K vs and K), `off1` (a cmp
boundary one away with the other signedness), `mul` (equal prime factors), `zero`, `eh`. Width
and class pairings use the instruction's own immediate, never the derived boundary, so `<= 1` vs
`<= 2` (boundaries 2 and 3) stays a hit.
Classes reported:
  ONLY   a value one side uses that appears nowhere (any class, any width) on the other: the
         strongest lead (an invented or missing test or constant)
  CMP    a compare/test predicate count difference whose value exists on both sides
  RET    a return-immediate count difference
  CALL   a call-target count difference (expanded vs out of line, or an extra/missing call)
  COUNT  other count differences (--counts)
Each token prints the image address / our offset (and our /FAsc source line) of its instruction
and the fe hunk (#n, None = an equal row) it sits in; surplus tokens are taken from hunks first.
Leads seen in the 2026-11-27 pass that are codegen, not source: loop exit tests on a strength
reduced counter (cmp eax,0B0h vs dec ecx), tail-merged returns and calls (RET/CALL), inline
expansion against an out-of-line call (battle_fight's range() clamps), CSE'd masks.
Screen only: read the image, the Mac twin (maccalldiff --dis) and our source before editing."""
import sys, os, re, json, struct, argparse
from collections import Counter, defaultdict
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
sys.path.insert(0, R + '/recovery/tools'); sys.path.insert(0, R + '/recovery/tools/analysis')
import fe, relchk
import capstone
from capstone import x86 as X

MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); MD.detail = True
LIMG, HIMG = 0x400000, 0xA00000
JCC = {'je': 'e', 'jne': 'ne', 'jl': 'l', 'jge': 'ge', 'jle': 'le', 'jg': 'g', 'jb': 'b', 'jae': 'ae',
       'jbe': 'be', 'ja': 'a', 'js': 's', 'jns': 'ns', 'jo': 'o', 'jno': 'no', 'jp': 'p', 'jnp': 'np'}
def ccof(x):
    m = x.mnemonic
    if m in JCC: return JCC[m]
    if m.startswith('set') and len(m) <= 6: return m[3:].replace('z', 'e').replace('nz', 'ne')
    if m.startswith('cmov'): return m[4:]
    if m in ('sbb', 'adc'): return 'b'
    return None
def sx(v, bits):
    v &= (1 << bits) - 1
    return v - (1 << bits) if v >> (bits - 1) else v
def bound(cc, K):
    """predicate -> (kind, boundary); None unknown"""
    if cc in ('e', 'ne'): return ('eq', K)
    if cc in ('l', 'ge'): return ('s', K)
    if cc in ('le', 'g'): return ('s', K + 1)
    if cc in ('b', 'ae', 'c', 'nc'): return ('eq', 0) if K == 1 else ('u', K)
    if cc in ('be', 'a', 'na', 'nbe'): return ('eq', 0) if K == 0 else ('u', K + 1)
    if cc in ('s', 'ns'): return ('sgn', K)
    return ('?', K)
def factors(n):
    n = abs(n); out = []
    if n < 2: return out
    p = 2
    while p * p <= n:
        while n % p == 0: out.append(p); n //= p
        p += 1
    if n > 1: out.append(n)
    return out

class Tok:
    __slots__ = ('cat', 'key', 'vals', 'at', 'txt', 'hunk', 'raw')
    def __init__(s, cat, key, vals, at, txt):
        s.cat, s.key, s.vals, s.at, s.txt, s.hunk = cat, key, set(vals), [at], txt, None
        m = re.search(r', (-?0x[0-9a-f]+|-?\d+)$', txt)        # the instruction's own immediate
        s.raw = int(m.group(1), 0) if m else None
    def __repr__(s): return '%s:%s' % (s.cat, s.key)

def width(op):
    return op.size * 8 if op.size in (1, 2, 4) else 32

def extract(ins, side, isrel, callkey, lo_hi):
    """ins: capstone list (detail) of one side's code rows; isrel(x, 'imm'|'disp') -> True when that
    operand is relocated/an address; callkey(x) -> key; lo_hi: (lo, hi) local address range"""
    toks = []; skip = set(); cum = {}
    n = len(ins); idx = {x.address: i for i, x in enumerate(ins)}
    eh = any('fs:' in x.op_str for x in ins)
    # ebp is the frame only behind `mov ebp, esp`; an FPO body uses it as a general register
    FR = ('esp', 'ebp') if any(x.mnemonic == 'mov' and x.op_str == 'ebp, esp' for x in ins[:8]) else ('esp',)
    def add(cat, key, vals, x, txt=None): toks.append(Tok(cat, key, vals, x.address, txt or '%s %s' % (x.mnemonic, x.op_str)))
    def nxt(i, k=1):
        # the flags reader: skip moves and other instructions that leave the flags alone
        j = i + k
        while j < n and ins[j].mnemonic in ('mov', 'lea', 'push', 'pop', 'movsx', 'movzx') and j < i + k + 3: j += 1
        return ins[j] if j < n else None
    def writes(x, r):
        try: _, w = x.regs_access()
        except Exception: return True
        return any(x.reg_name(q) in r for q in w)
    def reads(x, r):
        try: rd, _ = x.regs_access()
        except Exception: return True
        return any(x.reg_name(q) in r for q in rd)
    EAX = ('eax', 'ax', 'al', 'ah')
    def returns(i):
        """eax value set at i reaches ret untouched"""
        j = i + 1; steps = 0
        while j < n and steps < 14:
            y = ins[j]; steps += 1; m = y.mnemonic
            if m.startswith('ret'): return True
            if m == 'jmp':
                op = y.operands[0]
                if op.type == X.X86_OP_IMM and op.imm in idx and lo_hi[0] <= op.imm < lo_hi[1]: j = idx[op.imm]; continue
                return False
            if m.startswith('j') or m == 'call': return False
            if m in ('pop', 'leave', 'nop') or (m in ('mov', 'add', 'sub', 'lea') and not reads(y, EAX) and not writes(y, EAX)):
                if writes(y, EAX) or reads(y, EAX): return False
                j += 1; continue
            return False
        return False
    tg = set()
    for x in ins:
        if x.mnemonic.startswith('j') and x.operands and x.operands[0].type == X.X86_OP_IMM: tg.add(x.operands[0].imm)
    for i, x in enumerate(ins):
        if x.address in tg: cum.clear()                      # a join: the cumulative case offset is per path
        if x.address in skip: continue
        m = x.mnemonic; ops = x.operands; nx = nxt(i)
        if m == 'jmp': cum.clear()
        if m == 'call':
            k = callkey(x)
            if k: add('call', k, [], x)
            cum.clear(); continue
        if len(ops) >= 1 and ops[0].type == X.X86_OP_REG and m not in ('cmp', 'test', 'push'):
            r0 = x.reg_name(ops[0].reg)
            if m not in ('add', 'sub', 'inc', 'dec'): cum.pop(r0, None)
        imm = ops[-1] if ops and ops[-1].type == X.X86_OP_IMM and m not in ('call', 'ret', 'retn', 'enter') and not m.startswith('j') else None
        if imm is not None and m not in ('test', 'and', 'or', 'xor', 'shl', 'sar', 'shr', 'sal', 'imul'):
            # an address operand: relocated on our side; on the image's an immediate inside the image
            # (both sides skip those, so a flag mask 0x400000 compared with cmp is lost on both)
            if isrel(x, 'imm') or LIMG <= (imm.imm & 0xffffffff) < HIMG: continue
        if m == 'cmp' and imm is not None:
            w = width(ops[0]); K = sx(imm.imm, w); cc = ccof(nx) if nx else None
            r0 = x.reg_name(ops[0].reg) if ops[0].type == X.X86_OP_REG else None
            c0 = cum.get(r0, 0) if r0 else 0
            b = bound(cc, K)
            if c0 and b[0] == 'u': key = ('range', -c0, K + (1 if cc in ('be', 'a') else 0))
            elif c0: key = (b[0], b[1] - c0)
            else: key = b
            if K == 0 and not c0: add('zero', key, [], x); continue
            add('cmp', key, [K, key[1]] + ([key[2]] if len(key) > 2 else []), x); continue
        if m == 'test':
            if imm is None:
                if ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg:
                    cc = ccof(nx) if nx else None
                    add('zero', bound(cc, 0) if cc not in ('s', 'ns') else ('s', 0), [], x)
                continue
            w = width(ops[0]); v = imm.imm & ((1 << w) - 1)
            if ops[0].type == X.X86_OP_REG and x.reg_name(ops[0].reg) in ('ah', 'ch', 'dh', 'bh'): v <<= 8
            raw = v
            while v and not v & 0xff: v >>= 8
            add('test', v, [v, raw], x); continue
        if m in ('add', 'sub', 'inc', 'dec') and ops[0].type == X.X86_OP_REG and x.reg_name(ops[0].reg) in FR: continue
        if m in ('add', 'sub', 'inc', 'dec') and (imm is not None or m in ('inc', 'dec')):
            K = (1 if m == 'inc' else -1) if m in ('inc', 'dec') else sx(imm.imm, width(ops[0]))
            if m == 'sub': K = -K
            r0 = x.reg_name(ops[0].reg) if ops[0].type == X.X86_OP_REG else None
            cc = ccof(nx) if nx else None
            if r0:
                # a switch chain step (`sub r,K; je`): the case value is the cumulative offset;
                # plain arithmetic resets it (an induction variable is not a case chain)
                if cc in ('e', 'ne') and nx.mnemonic.startswith('j') and (m in ('sub', 'dec') or K < 0):
                    cum[r0] = cum.get(r0, 0) + K
                    add('cmp', ('eq', -cum[r0]), [-cum[r0], abs(K)], x); continue
                cum.pop(r0, None)
            if m in ('inc', 'dec'): add('add', K, [abs(K)], x); continue
            add('add', K, [K, -K], x); continue
        if m in ('and', 'or', 'xor') and imm is not None and side != 'img' and isrel(x, 'imm'):
            add('reladdr', m, [], x); continue       # `-(c) & &G` selects an address: a relocated mask
        if m in ('and', 'or', 'xor') and imm is not None:
            w = width(ops[0]); wm = (1 << w) - 1; v = imm.imm & wm
            if ops[0].type == X.X86_OP_REG and x.reg_name(ops[0].reg) in ('ah', 'ch', 'dh', 'bh'):
                v <<= 8; w = 16; wm = 0xffff                     # `or bh, 4` == `or ebx, 400h`
            cc = ccof(nx) if nx else None
            if m == 'and' and (cc in ('e', 'ne') or (nx is not None and nx.mnemonic == 'neg')) and ops[0].type == X.X86_OP_REG:
                vv = v
                while vv and not vv & 0xff: vv >>= 8
                add('test', vv, [vv, v], x); continue
            if m == 'or' and v == wm: add('val', -1, [-1], x, 'or -1'); continue
            if m == 'and' and v == 0: add('zero', ('val', 0), [], x); continue
            if m == 'and':
                clr = (~v) & wm
                add('bit', ('and', clr), [clr, v, sx(v, w), sx(clr, w)], x); continue
            add('bit', (m, v), [v, sx(v, w)], x); continue
        if m in ('xor', 'sub') and len(ops) == 2 and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg:
            r0 = x.reg_name(ops[0].reg)
            if r0 == 'eax' and returns(i): add('ret', 0, [0], x)
            else: add('zero', ('val', 0), [], x)
            continue
        if m == 'imul' and imm is not None:
            K = sx(imm.imm, 32); add('mul', K, [K], x); continue
        if m in ('shl', 'sal') and imm is not None:
            add('mul', 1 << imm.imm, [1 << imm.imm, imm.imm], x); continue
        if m == 'lea':
            mm = ops[1].mem
            b = x.reg_name(mm.base) if mm.base else None; ix = x.reg_name(mm.index) if mm.index else None
            if b in FR: continue
            if ix and b == ix: add('mul', mm.scale + 1, [mm.scale + 1], x)
            elif ix and mm.scale > 1: add('mul', mm.scale, [mm.scale], x)
            if mm.disp and not isrel(x, 'disp') and not (LIMG <= mm.disp < HIMG):
                d = sx(mm.disp, 32)
                add('add', d, [d, -d], x)
            continue
        mi = None
        if m == 'mov' and imm is not None and ops[0].type == X.X86_OP_REG and x.reg_name(ops[0].reg) == 'eax' and (imm.imm & 0xffffffff) > 0x10000:
            # the multiply may be scheduled a few instructions after the magic load
            for j in range(i + 1, min(n, i + 5)):
                y = ins[j]
                if y.mnemonic in ('imul', 'mul') and len(y.operands) == 1: mi = j; break
                if writes(y, EAX) or y.mnemonic.startswith(('j', 'call', 'ret')): break
        if mi is not None:
            nx = ins[mi]
            M = imm.imm & 0xffffffff; s_ = 0; j = mi + 1; used = [x.address, nx.address]; hi = {'edx'}
            while j < min(n, mi + 7):
                y = ins[j]
                if y.mnemonic == 'mov' and len(y.operands) == 2 and y.operands[0].type == X.X86_OP_REG and y.operands[1].type == X.X86_OP_REG and x.reg_name(y.operands[1].reg) in hi:
                    hi.add(x.reg_name(y.operands[0].reg)); j += 1; continue
                if y.mnemonic in ('sar', 'shr') and y.operands[0].type == X.X86_OP_REG and x.reg_name(y.operands[0].reg) in hi and y.operands[1].type == X.X86_OP_IMM and y.operands[1].imm != 31 and not s_:
                    s_ = y.operands[1].imm; used.append(y.address)
                elif y.mnemonic == 'add' and y.operands[0].type == X.X86_OP_REG and x.reg_name(y.operands[0].reg) == 'edx' and y.operands[1].type == X.X86_OP_REG: used.append(y.address)
                elif y.mnemonic == 'shr' and y.operands[1].type == X.X86_OP_IMM and y.operands[1].imm == 31: used.append(y.address)
                elif y.mnemonic in ('mov',) and y.operands[1].type == X.X86_OP_REG and x.reg_name(y.operands[1].reg) == 'edx': pass
                elif not reads(y, ('edx', 'dx', 'dl')) and not writes(y, ('edx', 'dx', 'dl')): pass
                else: break
                j += 1
            if M:
                d = round(2 ** (32 + s_) / M)
                add('div', ('s' if nx.mnemonic == 'imul' else 'u', d), [d, M, sx(M, 32), s_], x, 'magic %#x >> %d' % (M, s_))
                skip.update(used); continue
        if m == 'cdq' and nx is not None:
            y = nx; j = i + 1; used = []
            if y.mnemonic == 'sub' and i + 2 < n and ins[i + 2].mnemonic == 'sar' and ins[i + 2].operands[1].type == X.X86_OP_IMM:
                used = [y.address, ins[i + 2].address]; d = 1 << ins[i + 2].operands[1].imm
            elif y.mnemonic == 'and' and y.operands[1].type == X.X86_OP_IMM and i + 3 < n and ins[i + 2].mnemonic == 'add' and ins[i + 3].mnemonic == 'sar' and ins[i + 3].operands[1].type == X.X86_OP_IMM:
                used = [y.address, ins[i + 2].address, ins[i + 3].address]; d = 1 << ins[i + 3].operands[1].imm
            if used:
                add('div', ('s', d), [d], x, 'cdq sar'); skip.update(used); continue
            continue
        if m in ('sar', 'shr') and imm is not None:
            if imm.imm == 31 or imm.imm == 0x1f: add('zero', ('sign',), [], x); continue
            add('div', ('s' if m == 'sar' else 'u', 1 << imm.imm), [1 << imm.imm, imm.imm], x); continue
        if m == 'mov' and imm is not None:
            if LIMG <= (imm.imm & 0xffffffff) < HIMG: continue
            w = width(ops[0]); K = sx(imm.imm, w)
            if ops[0].type == X.X86_OP_MEM and eh and ops[0].mem.base and x.reg_name(ops[0].mem.base) == 'ebp' and ops[0].mem.disp == -4:
                add('eh', K, [], x); continue
            if ops[0].type == X.X86_OP_REG and x.reg_name(ops[0].reg) in ('eax', 'al', 'ax') and returns(i):
                add('ret', K, [K], x); continue
            if K == 0: add('zero', ('val', 0), [], x); continue
            add('val', K, [K, K & 0xff, K & 0xffff], x); continue
        if m == 'or' and imm is not None: continue
        if m == 'push' and imm is not None:
            if LIMG <= (imm.imm & 0xffffffff) < HIMG: continue
            K = sx(imm.imm, 32)
            if K == 0: add('zero', ('val', 0), [], x); continue
            add('val', K, [K, K & 0xff, K & 0xffff], x); continue
    return toks

def widen(vals):
    out = set()
    for v in vals:
        if not isinstance(v, int): continue
        out.add(v); out.add(v & 0xff); out.add(v & 0xffff); out.add(sx(v, 8)); out.add(sx(v, 16)); out.add(v & 0xffffffff); out.add(sx(v, 32))
    return out

def diff(A, B, hunks_a, hunks_b):
    """-> (reported list of (cls, side, tok), filtered Counter)"""
    filt = Counter(); rep = []
    def bykey(T):
        d = defaultdict(list)
        for t in T: d[(t.cat, t.key)].append(t)
        return d
    # cancel identical tokens inside each hunk first (moved within a hunk = codegen order)
    da, db = bykey(A), bykey(B)
    la, lb = [], []
    for k in set(da) | set(db):
        xa, xb = da.get(k, []), db.get(k, [])
        if len(xa) == len(xb): continue
        # surplus side
        if len(xa) > len(xb):
            hb = Counter(t.hunk for t in xb); ex = []
            for t in xa:
                if hb[t.hunk] > 0: hb[t.hunk] -= 1
                else: ex.append(t)
            # pair by count only: keep the surplus number of tokens, preferring the unmatched-hunk ones
            ex = (ex + [t for t in xa if t not in ex])[:len(xa) - len(xb)]
            la += ex
        else:
            ha = Counter(t.hunk for t in xa); ex = []
            for t in xb:
                if ha[t.hunk] > 0: ha[t.hunk] -= 1
                else: ex.append(t)
            ex = (ex + [t for t in xb if t not in ex])[:len(xb) - len(xa)]
            lb += ex
    # mul: prime factor multisets
    fa = Counter(p for t in la if t.cat == 'mul' for p in factors(t.key))
    fb = Counter(p for t in lb if t.cat == 'mul' for p in factors(t.key))
    if fa == fb:
        filt['mul'] += sum(1 for t in la + lb if t.cat == 'mul')
        la = [t for t in la if t.cat != 'mul']; lb = [t for t in lb if t.cat != 'mul']
    hidden = ('zero', 'eh')
    for t in la + lb:
        if t.cat in hidden: filt[t.cat] += 1
    la = [t for t in la if t.cat not in hidden]; lb = [t for t in lb if t.cat not in hidden]
    def pairoff(X_, Y_, pred, name):
        ux = []; used = set()
        for t in X_:
            for j, u in enumerate(Y_):
                if j not in used and pred(t, u): used.add(j); filt[name] += 2; break
            else: ux.append(t)
        return ux, [u for j, u in enumerate(Y_) if j not in used]
    def cmpkind(t, u): return t.cat == u.cat == 'cmp' and t.key[0] != u.key[0] and abs(t.key[1] - u.key[1]) <= 1
    def neg(t, u): return t.cat == u.cat and t.cat in ('add', 'val') and isinstance(t.key, int) and t.key == -u.key
    def cpl(t, u): return t.cat == u.cat == 'bit' and t.key[0] == u.key[0] and (t.key[1] ^ u.key[1]) in (0xff, 0xffff, 0xffffffff)
    # width and class pairings compare the instructions' own immediates only (a cmp boundary K+1
    # must not pair with another value K+1: `<= 1` vs `<= 2` is a real difference)
    def rw(t): return widen([t.raw]) if t.raw is not None else widen(t.vals) if t.cat in ('div', 'ret') else set()
    def wid(t, u): return t.cat == u.cat and t.key != u.key and t.raw is not None and u.raw is not None and t.raw != u.raw and bool(rw(t) & rw(u)) and t.cat not in ('call', 'ret')
    def cat(t, u): return t.cat != u.cat and 'call' not in (t.cat, u.cat) and bool(rw(t) & rw(u))
    la, lb = pairoff(la, lb, cmpkind, 'off1')
    la, lb = pairoff(la, lb, neg, 'neg')
    la, lb = pairoff(la, lb, cpl, 'cpl')
    la, lb = pairoff(la, lb, wid, 'width')
    la, lb = pairoff(la, lb, cat, 'cat')
    allv_a = set().union(*[widen(t.vals) for t in A]) if A else set()
    allv_b = set().union(*[widen(t.vals) for t in B]) if B else set()
    for side, L, other in (('img', la, allv_b), ('ours', lb, allv_a)):
        for t in L:
            if t.cat == 'call': rep.append(('CALL', side, t)); continue
            if t.vals and not (widen(t.vals) & other) and not all(abs(v) <= 1 for v in t.vals if isinstance(v, int)):
                rep.append(('ONLY', side, t)); continue
            if t.cat in ('cmp', 'test'): rep.append(('CMP', side, t)); continue
            if t.cat == 'ret': rep.append(('RET', side, t)); continue
            rep.append(('COUNT', side, t))
    return rep, filt

ALIAS = {}
def check(c, text, addr, S, unit, inferred, lmap=None):
    res = fe.evaluate(c, text, addr)
    if 'error' in res: return dict(addr=addr, error=res['error'])
    try: s = c.function(res['sym'])
    except Exception: return dict(addr=addr, sym=res['sym'], error='fragment')
    sec = c.sections[s.section - 1]; lo = res['lo']
    _, lo_, hi_ = fe.ident(text, addr)
    rows = res['rows']
    ooffs = {o[0] for k, o, cc in rows if o is not None}
    coffs = {cc[0] for k, o, cc in rows if cc is not None}
    if not ooffs or not coffs: return dict(addr=addr, sym=res['sym'], error='empty')
    # hunks: runs of non-equal rows; equal rows are hunk None
    ha, hb = {}, {}; h = 0; prev = True
    for k, o, cc in rows:
        if k == '  ': prev = True; continue
        if prev: h += 1; prev = False
        if o is not None: ha[o[0]] = h
        if cc is not None: hb[cc[0]] = h
    ib = fe.imgbytes(lo, lo + max(ooffs) + 16)
    iins = [x for x in MD.disasm(ib, lo) if x.address - lo in ooffs]
    rel = {r[0]: r for r in sec.relocations}; data = sec.data
    oins = [x for x in MD.disasm(data, 0) if x.address in coffs]
    def rname(r):
        sy = c.symbols.get(r[1]); return sy.name if sy else '?'
    def resolve(name, add):
        t = relchk._resolve(S, unit, addr, name)
        if t: return (t[1] + add) & 0xffffffff
        k = relchk._anon(name); b = inferred.get(k)
        if b is None: b = inferred.get((unit, k))
        return None if b is None else (b + add) & 0xffffffff
    def irel(x, which):
        if which == 'imm': return x.imm_size and LIMG <= (x.operands[-1].imm & 0xffffffff) < HIMG
        return x.disp_size and False
    def orel(x, which):
        if which == 'imm': return bool(x.imm_size) and (x.address + x.imm_offset) in rel
        return bool(x.disp_size) and (x.address + x.disp_offset) in rel
    def icall(x):
        op = x.operands[0]
        if op.type == X.X86_OP_IMM: return 'F%08x' % op.imm if not (lo_ <= op.imm < hi_) else 'self'
        if op.type == X.X86_OP_MEM and not op.mem.base and not op.mem.index: return 'I%08x' % (op.mem.disp & 0xffffffff)
        if op.type == X.X86_OP_MEM: return 'V%+d' % op.mem.disp
        return 'Rg'
    def ocall(x):
        op = x.operands[0]
        r = rel.get(x.address + 1) if op.type == X.X86_OP_IMM else rel.get(x.address + x.disp_offset) if x.disp_size else None
        if r is not None:
            nm = rname(r)
            if op.type == X.X86_OP_IMM:
                if nm == res['sym']: return 'self'
                v = resolve(nm, 0); return 'F%08x' % v if v is not None else 'N:' + nm
            if not op.mem.base and not op.mem.index:
                add = struct.unpack_from('<i', data, x.address + x.disp_offset)[0]; v = resolve(nm, add)
                return 'I%08x' % v if v is not None else 'N:' + nm
        if op.type == X.X86_OP_MEM: return 'V%+d' % op.mem.disp
        if op.type == X.X86_OP_IMM: return 'self'
        return 'Rg'
    A = extract(iins, 'img', irel, icall, (lo, lo + max(ooffs) + 1))
    B = extract(oins, 'ours', orel, ocall, (0, max(coffs) + 1))
    # the image's address masks (no relocations there): as many in-image bit operands as ours has
    # relocated ones are addresses
    nrel = Counter(t.key for t in B if t.cat == 'reladdr'); B = [t for t in B if t.cat != 'reladdr']
    ovals = {t.key for t in B if t.cat == 'bit'}; A2 = []
    for t in A:
        op_ = t.key[0] if t.cat == 'bit' else 'and' if t.cat == 'test' and t.txt.startswith('and') else None
        if op_ and t.key not in ovals and any(LIMG <= v < HIMG for v in t.vals if isinstance(v, int)) and nrel[op_] > 0:
            nrel[op_] -= 1; continue
        A2.append(t)
    A = A2
    for t in A: t.hunk = ha.get(t.at[0] - lo)
    for t in B: t.hunk = hb.get(t.at[0])
    # unresolved callee names of ours: alias to the one unmatched image key with that marker name
    # aligned call rows name our unresolved callees (CRT helpers have no marker): alias them
    ia = {t.at[0] - lo: t for t in A if t.cat == 'call'}; ob = {t.at[0]: t for t in B if t.cat == 'call'}
    for k, o, cc in rows:
        if o is not None and cc is not None and o[0] in ia and cc[0] in ob and ob[cc[0]].key.startswith('N:'):
            ALIAS.setdefault(ob[cc[0]].key, ia[o[0]].key)
    for t in B:
        if t.cat == 'call' and t.key in ALIAS: t.key = ALIAS[t.key]
    na = Counter(t.key for t in A if t.cat == 'call'); nb = Counter(t.key for t in B if t.cat == 'call')
    ua = [k for k in na if na[k] > nb.get(k, 0)]; ub = [k for k in nb if k.startswith('N:') and nb[k] > na.get(k, 0)]
    if len(ua) == 1 and len(ub) == 1:
        for t in B:
            if t.key == ub[0] and t.cat == 'call': t.key = ua[0]
    # a row paired by fe whose other side is the same instruction with a register in place of the
    # immediate (`cmp ecx, edi` with edi = 4 cached) is the constant held in a register
    pa, pb = {}, {}
    for k, o, cc in rows:
        if o is not None and cc is not None and k != '  ': pa[o[0]] = cc[1]; pb[cc[0]] = o[1]
    regheld = Counter()
    def regk(L):
        d = defaultdict(set)
        for x in L:
            if x.mnemonic == 'mov' and len(x.operands) == 2 and x.operands[0].type == X.X86_OP_REG and x.operands[1].type == X.X86_OP_IMM:
                d[x.reg_name(x.operands[0].reg)].add(sx(x.operands[1].imm, 32))
            elif x.mnemonic in ('xor', 'sub') and len(x.operands) == 2 and x.operands[0].type == X.X86_OP_REG and x.operands[1].type == X.X86_OP_REG and x.operands[0].reg == x.operands[1].reg:
                d[x.reg_name(x.operands[0].reg)].add(0)
        return d
    rka, rkb = regk(iins), regk(oins)
    def held(t, other_txt, rk):
        # the other side's paired row is the same instruction with a register that the other side
        # loads with this very immediate somewhere (`mov edi, 4` ... `cmp ecx, edi`)
        if other_txt is None or t.raw is None: return False
        rg = r'\b(?:e?[abcd]x|[abcd][lh]|e?[sd]i|e?[sb]p)\b'
        p1 = re.sub(rg, 'R', t.txt.rsplit(', ', 1)[0]); p2 = re.sub(rg, 'R', other_txt.rsplit(', ', 1)[0])
        m = re.search(r', (e[abcd]x|e[sd]i|ebx|ebp)$', other_txt)
        return p1 == p2 and bool(m) and t.raw in rk.get(m.group(1), ()) and t.cat in ('cmp', 'test', 'val', 'add', 'bit')
    A = [t for t in A if not (held(t, pa.get(t.at[0] - lo), rkb) and not regheld.update(['reg']))]
    B = [t for t in B if not (held(t, pb.get(t.at[0]), rka) and not regheld.update(['reg']))]
    rep, filt = diff(A, B, ha, hb)
    filt.update(regheld)
    hits = []
    for cls, side, t in rep:
        loc = ['%x' % a for a in t.at] if side == 'img' else ['+%x%s' % (a, ('@' + lmap[a]) if lmap and a in lmap else '') for a in t.at]
        hits.append(dict(cls=cls, side=side, cat=t.cat, key=keystr(t, S), txt=t.txt, at=loc, hunk=t.hunk))
    return dict(addr=addr, sym=res['sym'], exact=res['exact'], diff=res['diff'], ntok=(len(A), len(B)), hits=hits, filt=dict(filt))

def keystr(t, S):
    k = t.key
    if t.cat == 'call' and isinstance(k, str) and k[0] in 'FI':
        try: return relchk_inv(S).get(int(k[1:], 16), k)
        except ValueError: return k
    if isinstance(k, tuple): return '(' + ','.join(('%#x' % v if isinstance(v, int) and abs(v) > 9 else str(v)) for v in k) + ')'
    if isinstance(k, int): return '%#x' % k if abs(k) > 9 else str(k)
    return str(k)
_INV = None
def relchk_inv(S):
    global _INV
    if _INV is None:
        _INV = {}
        for k, v in S['funcs'].items():
            if isinstance(k, str): _INV.setdefault(v, k)
    return _INV

def run_unit(args):
    unit, objs, S, inferred, want_exact, pfx, only = args
    from match_recovery.pe_coff import Coff
    import tailscan
    text = open(R + '/' + unit, encoding='latin-1').read()
    if not objs.get(unit): return [dict(unit=unit, addr=0, error='COMPILE FAIL')]
    cache = {}; cod = [None]
    def load(u):
        if u not in cache: cache[u] = Coff(open(objs[u], 'rb').read()) if objs.get(u) else None
        return cache[u]
    out = []
    for a in [int(x, 16) for x in re.findall(r'// ORIGINAL: 0x([0-9A-F]{8}) \S+ 0x[0-9A-Fa-f]+-0x', text)]:
        if only and a not in only: continue
        cu = relchk._ctx(text, a) or unit
        cc = load(cu) or load(unit)
        try:
            r = check(cc, text, a, S, unit, inferred)
            if 'error' not in r and r['exact'] and not want_exact: continue
            if 'error' not in r and r['hits'] and cu == unit:
                if cod[0] is None: cod[0] = tailscan.compile_listing(unit, R + '/' + unit, pfx)[1] or ''
                lm = tailscan.lines_of(cod[0], r['sym'], os.path.basename(unit).lower()) if cod[0] else {}
                r = check(cc, text, a, S, unit, inferred, lm)
        except Exception:
            import traceback; r = dict(addr=a, error='EXC ' + traceback.format_exc()[-400:])
        r['unit'] = unit; r['claimed'] = bool(re.search(r'// ORIGINAL: 0x%08X [^\n]*BYTE_EXACT' % a, text))
        out.append(r)
    return out

def load_inferred():
    p = fe.SCR + '/relchk_inferred.json'; inf = {}
    if os.path.exists(p):
        for k, v in json.load(open(p)): inf[tuple(k) if isinstance(k, list) else k] = v
    return inf

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit', nargs='?'); ap.add_argument('addrs', nargs='?'); ap.add_argument('--src')
    ap.add_argument('--tree', nargs='*'); ap.add_argument('--json'); ap.add_argument('--exact', action='store_true')
    ap.add_argument('--counts', action='store_true'); ap.add_argument('--v', action='store_true')
    ap.add_argument('--classes', default='ONLY,CMP,RET,CALL')
    a = ap.parse_args(); S = relchk._scan(); inferred = load_inferred()
    show = set(a.classes.split(',')) | ({'COUNT'} if a.counts else set())
    jobs = int(os.environ.get('FE_JOBS', '8')); base = int(fe.PFX)
    if a.tree is None:
        unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
        units = sorted({unit} | {u for u in S['members']})
    else:
        cc = json.load(open(fe.MAIN + '/build/compile_commands.json'))
        units = [e['file'][len(fe.MAIN) + 1:] for e in cc if e['file'].startswith((fe.MAIN + '/game/', fe.MAIN + '/libs/')) and e['file'].endswith(('.cpp', '.c'))]
    p1 = relchk._lanes(relchk.phase1, [(u, str(base + i % jobs), S) for i, u in enumerate(units)], jobs)
    S['parents'] = {}
    for u, path, par in p1: S['parents'].update(par)
    paths = {u: p for u, p, _ in p1}
    if a.tree is None:
        from match_recovery.pe_coff import Coff
        import tailscan
        src = os.path.abspath(a.src) if a.src else R + '/' + unit
        c, cod = tailscan.compile_listing(unit, src, fe.PFX)
        if c is None: sys.exit('COMPILE FAIL')
        text = open(src, encoding='latin-1').read(); res = []
        for x in a.addrs.split(','):
            ad = int(x, 16); cu = relchk._ctx(text, ad)
            cx = Coff(open(paths[cu], 'rb').read()) if cu and paths.get(cu) else c
            r = check(cx, text, ad, S, unit, inferred, None if cu else tailscan.lines_of(cod, fe.ident(text, ad)[0], os.path.basename(unit).lower()))
            r['unit'] = unit; r['claimed'] = None; res.append(r)
    else:
        sel = [u for u in units if not a.tree or u in a.tree or os.path.basename(u) in a.tree]
        res = relchk._lanes(run_unit, [(u, paths, S, inferred, a.exact, str(base + i % jobs), None) for i, u in enumerate(sel)], jobs)
    filt = Counter(); cls = Counter(); nf = 0; nfh = 0; nex = 0; nexh = 0
    for r in sorted(res, key=lambda r: (r.get('unit', ''), r.get('addr', 0))):
        if 'error' in r:
            if r['error'] not in ('fragment', 'empty') and not r['error'].startswith(('nosymbol', 'no ORIGINAL')): print('%08X %s ERROR %s' % (r['addr'], r.get('unit', ''), r['error']))
            continue
        nf += 1; filt.update(r['filt']); nex += r['exact']
        hs = [h for h in r['hits'] if h['cls'] in show]
        for h in r['hits']: cls[h['cls']] += 1
        if hs: nfh += 1; nexh += r['exact']
        if hs or a.tree is None:
            print('%08X %-24s %-36s %s%s tok=%d/%d hits=%d' % (r['addr'], r['unit'][4:28], r['sym'][:36], 'EXACT' if r['exact'] else 'diff=%d' % r['diff'], ' CLAIMED' if r.get('claimed') else '', r['ntok'][0], r['ntok'][1], len(hs)))
            for h in sorted(hs, key=lambda h: ('ONLY CMP RET CALL COUNT'.split().index(h['cls']), h['side'])):
                print('    %-5s %-4s %-4s %-22s #%-3s %-30s %s' % (h['cls'], h['side'], h['cat'], h['key'][:22], h['hunk'], h['txt'][:30], ' '.join(h['at'][:4])))
            if a.v: print('    filtered', r['filt'])
    print('functions %d (fe-exact %d) with hits %d (exact %d); hits %s; filtered %s' % (
        nf, nex, nfh, nexh, ' '.join('%s=%d' % kv for kv in sorted(cls.items())), ' '.join('%s=%d' % kv for kv in sorted(filt.items()))))
    if a.json: json.dump(res, open(a.json, 'w'), indent=0, default=str)

if __name__ == '__main__': main()
