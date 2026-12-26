#!/usr/bin/env python3
"""argchk.py: call-argument order screen. fe and relchk compare rows; a call whose arguments are the
right values in the wrong order (parse_num(count, 0) where the image calls parse_num(0, count),
NetWin::pick_map 0x47D6B2) can sit in rows that differ only in registers or immediates, which no
relocation check sees. For each call site paired between the image and ours this rebuilds every
argument's value source on both sides and compares the argument vectors.

  argchk.py UNIT ADDR[,ADDR] [--src ALT] [--all] [--v]  one unit, chosen markers
  argchk.py --tree [unit ...] [--json F] [--all]          every marker of every unit (exact ones too)

Value sources (a forward pass over the function's blocks; registers, the pushed-argument stack, the
esp delta and frame-slot stores are carried along fallthrough and jump edges and merged at joins,
two passes so loop heads see their back edges):
  #K immediate (xor r,r / sub r,r = #0, or r,-1 = #-1); &G<addr> address of a global (image operand,
  our DIR32 target resolved as relchk does: markers, objects, parents, imports, inferred bases);
  G<addr> load of a global; p<n> parameter slot n, l<off> local slot (entry-relative, either frame
  form; a slot stored in the block reads back the stored source); &l<off> lea of a slot; E:ecx/E:edx
  the register parameters at entry; R(<callee>) a call result; [base+idx*s+disp] loads through
  registers (by their sources); &[...] lea / add-immediate forms; F(..) an x87 value stored to the
  stack. Everything else (arithmetic, merges that disagree, entry scratch registers) is weak (`?`)
  and never decides a hit.
Arguments: stack slots top-down (arity from our symbol's demangled signature, else the image
callee's `ret N`, else the cleanup right after the call); thiscall adds ecx as `this`, fastcall
ecx/edx. Calls pair by callee (LCS over the call sequences; an unresolved callee of ours pairs with
any image callee in the same gap).
Classes (only strong sources on both sides decide; locals at different offsets are layout, not a
difference):
  PERM   the differing positions hold the same multiset of sources: argument order
  POS    an immediate the image passes at i sits at another position of ours
  CONST  the same position holds different immediates
  DIFF   any other definite difference (another parameter, global, callee result) [--all]
SHIFT (hidden): the image's vector matches another of our calls to the same callee (or ours matches
another image call), i.e. calls paired one statement off.
Screen only: read the image at each hit and the callee's parameter meaning before editing."""
import sys, os, re, json, struct, argparse, bisect, subprocess
from collections import Counter
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
sys.path.insert(0, R + '/recovery/tools'); sys.path.insert(0, R + '/recovery/tools/analysis')
import fe, relchk
import capstone
from capstone import x86 as X

MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); MD.detail = True
REG32 = {}
for r32, subs in (('eax', 'al ah ax'), ('ecx', 'cl ch cx'), ('edx', 'dl dh dx'), ('ebx', 'bl bh bx'),
                  ('esi', 'si sil'), ('edi', 'di dil'), ('ebp', 'bp bpl'), ('esp', 'sp spl')):
    REG32[r32] = r32
    for s in subs.split(): REG32[s] = r32
GPR = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp')
MAXTOK = 120
LIMG, HIMG = 0x400000, 0xA00000

def weak(t): return t is None or '?' in t

# ---------------------------------------------------------------- callee conventions
_RETN = {}
def img_retn(addr):
    """bytes the image callee pops (`ret N`), from a linear walk to its first ret; None unknown"""
    if addr in _RETN: return _RETN[addr]
    v = None; b = fe.imgbytes(addr, addr + 0x4000)
    if b:
        for ins in MD.disasm(b, addr):
            if ins.mnemonic == 'ret':
                v = int(ins.op_str, 0) if ins.op_str else 0; break
            if ins.mnemonic in ('int3',) or ins.address - addr > 0x3f00: break
    _RETN[addr] = v; return v

def _psplit(s):
    out, d, cur = [], 0, ''
    for ch in s:
        if ch in '<(': d += 1
        elif ch in '>)': d -= 1
        if ch == ',' and d == 0: out.append(cur.strip()); cur = ''
        else: cur += ch
    if cur.strip(): out.append(cur.strip())
    return out

def parse_sig(text):
    """llvm-undname text -> (conv, slots or None, varargs)"""
    m = re.search(r'__(cdecl|stdcall|thiscall|fastcall)\b', text)
    if not m: return None
    conv = m.group(1); rest = text[m.end():]
    # parameter list: the first top-level parenthesis after the name
    i = rest.find('('); d = 0; j = i
    if i < 0: return conv, None, False
    for j in range(i, len(rest)):
        if rest[j] == '(': d += 1
        elif rest[j] == ')':
            d -= 1
            if d == 0: break
    ps = _psplit(rest[i + 1:j]); slots = 0; va = False
    if ps == ['void']: ps = []
    for p in ps:
        if p == '...': va = True; continue
        if '*' in p or '&' in p: slots += 1
        elif re.search(r'\b(double|__int64)\b', p): slots += 2
        elif re.match(r'(const )?(struct|class|union) ', p): return conv, None, va
        else: slots += 1
    return conv, slots, va

_DEM = {}
def demangle(names):
    todo = [n for n in names if n not in _DEM and n.startswith('?')]
    if todo:
        p = subprocess.run(['llvm-undname'], input='\n'.join(todo) + '\n', capture_output=True, text=True)
        lines = [l for l in p.stdout.split('\n')]
        # output: name, demangled, blank per input
        k = 0
        for n in todo:
            while k < len(lines) and lines[k].strip() != n: k += 1
            _DEM[n] = parse_sig(lines[k + 1]) if k + 1 < len(lines) else None; k += 2
    for n in names:
        if n not in _DEM:
            m = re.fullmatch(r'(?:__imp_)?_(\w+)@(\d+)', n)
            _DEM[n] = ('stdcall', int(m.group(2)) // 4, False) if m else (('fastcall', None, False) if n.startswith('@') else None)
    return {n: _DEM[n] for n in names}

# ---------------------------------------------------------------- simulation
class St:
    __slots__ = ('reg', 'stk', 'delta', 'ebp', 'mem', 'fpu', 'taint', 'since', 'floor')
    def __init__(s): s.reg = {}; s.stk = []; s.delta = 0; s.ebp = None; s.mem = {}; s.fpu = None; s.taint = False; s.since = 0; s.floor = None
    def copy(s):
        n = St(); n.reg = dict(s.reg); n.stk = list(s.stk); n.delta = s.delta; n.ebp = s.ebp; n.mem = dict(s.mem); n.fpu = s.fpu; n.taint = s.taint; n.since = s.since; n.floor = s.floor
        return n

def merge(a, b):
    if a is None: return b.copy()
    n = a.copy()
    for r in GPR:
        if n.reg.get(r) != b.reg.get(r): n.reg[r] = '?m'
    if len(n.stk) == len(b.stk): n.stk = [x if x == y else '?m' for x, y in zip(n.stk, b.stk)]
    else: n.stk = ['?m'] * max(len(n.stk), len(b.stk)); n.taint = True
    if n.delta != b.delta: n.delta = None
    if n.ebp != b.ebp: n.ebp = None
    n.mem = {k: v for k, v in n.mem.items() if b.mem.get(k) == v}
    if n.fpu != b.fpu: n.fpu = '?m'
    n.taint = n.taint or b.taint; n.since = min(n.since, b.since)
    if n.floor != b.floor: n.floor = None
    return n

def entry_state():
    s = St()
    for r in GPR: s.reg[r] = '?e'
    s.reg['ecx'] = 'E:ecx'; s.reg['edx'] = 'E:edx'
    return s

def _cap(t): return t if t is None or len(t) <= MAXTOK else '?long'

class Side:
    """one side's instructions: (off, ins, relmap) and a resolver for relocated operands"""
    def __init__(self, ins, org, glob):
        self.pstore = set(); self.taken = set(); self.ins = ins; self.org = org; self.glob = glob   # glob(ins, which) -> address token or None

def slotname(o):
    if o >= 4: return 'p%d' % ((o - 4) // 4) if (o - 4) % 4 == 0 else 'p%d.%d' % ((o - 4) // 4, (o - 4) % 4)
    return 'l%d' % o

def simulate(side, conv_of):
    """-> list of call records (in address order)"""
    ins = side.ins; n = len(ins)
    offs = [x.address for x in ins]; idx = {a: i for i, a in enumerate(offs)}
    lo, hi = offs[0], ins[-1].address + ins[-1].size
    starts = {0}; succ = {}
    for i, x in enumerate(ins):
        m = x.mnemonic
        if m.startswith('j') or m.startswith('loop'):
            if x.operands and x.operands[0].type == X.X86_OP_IMM:
                t = x.operands[0].imm
                if lo <= t < hi and t in idx: starts.add(idx[t]); succ.setdefault(i, []).append(idx[t])
            if i + 1 < n: starts.add(i + 1)
        elif m == 'ret' and i + 1 < n: starts.add(i + 1)
    blocks = sorted(starts)
    bend = {b: (blocks[k + 1] if k + 1 < len(blocks) else n) for k, b in enumerate(blocks)}
    preds = {}
    for b in blocks:
        e = bend[b] - 1; x = ins[e]
        for t in succ.get(e, []): preds.setdefault(t, []).append(b)
        if x.mnemonic not in ('jmp', 'ret') and bend[b] < n: preds.setdefault(bend[b], []).append(b)
    out_state = {}; calls = {}; ijmp = {}; zf = {}
    def edge(p, b):
        """p's out state on the edge to b: `test r,r` / `cmp r,0` then je/jne makes r #0 on one edge"""
        z = zf.get(p)
        if not z: return out_state[p]
        r, on_jump = z; e = bend[p] - 1
        jumped = b in succ.get(e, []) and not (b == bend[p] and not on_jump)
        if jumped != on_jump: return out_state[p]
        st = out_state[p].copy(); st.reg[r] = '#0'; return st
    for _pass in range(2):
        for b in blocks:
            if b == 0: s = entry_state()
            else:
                s = None
                for p in preds.get(b, []):
                    if p in out_state: s = merge(s, edge(p, b))
                if s is None and not preds.get(b):
                    for p in ijmp.values(): s = merge(s, p)
                if s is None:
                    s = St(); s.delta = None; s.taint = True
                    for r in GPR: s.reg[r] = '?u'
            for i in range(b, bend[b]):
                x = ins[i]
                if x.mnemonic == 'jmp' and x.operands and x.operands[0].type != X.X86_OP_IMM: ijmp[i] = s.copy()
                rec = step(side, x, s, conv_of, ins[i + 1] if i + 1 < n else None)
                if rec is not None: calls[i] = rec
            out_state[b] = s; zf.pop(b, None)
            e = bend[b] - 1
            if e > b and ins[e].mnemonic in ('je', 'jne'):
                y = ins[e - 1]; yo = y.operands
                if len(yo) == 2 and yo[0].type == X.X86_OP_REG and (
                        y.mnemonic in ('test', 'or') and yo[1].type == X.X86_OP_REG and yo[0].reg == yo[1].reg or
                        y.mnemonic == 'cmp' and yo[1].type == X.X86_OP_IMM and yo[1].imm == 0 and side.glob(y, 'imm') is None):
                    r = y.reg_name(yo[0].reg)
                    if REG32.get(r) == r: zf[b] = (r, ins[e].mnemonic == 'je')
    out = [calls[k] for k in sorted(calls)]
    if side.pstore:     # a written parameter home holds a compiler-chosen local: layout, like a local slot
        f = lambda tk: PRE.sub(lambda m_: 'l+%s' % m_.group(1) if int(m_.group(1)) in side.pstore else m_.group(0), tk) if tk else tk
        for r_ in out: r_['stk'] = [f(x) for x in r_['stk']]; r_['ecx'] = f(r_['ecx']); r_['edx'] = f(r_['edx'])
    return out
PRE = re.compile(r'(?<![A-Za-z0-9_])p(\d+)(?![\d.])')

def memtok(side, x, op, s, lea=False):
    m = op.mem
    if m.segment != 0: return '?seg'
    base = x.reg_name(m.base) if m.base else None; index = x.reg_name(m.index) if m.index else None
    g = side.glob(x, 'disp')
    if base in ('ebp', 'esp') and index is None and g is None and not (base == 'ebp' and s.ebp is None):
        if base == 'ebp': o = None if s.ebp is None else s.ebp + m.disp
        else: o = None if s.delta is None else -s.delta + m.disp
        if o is None: return '?slot'
        nm = slotname(o)
        if base == 'esp' and s.taint: return '?' + nm
        if lea: return '&' + nm
        return s.mem.get(o, nm)
    parts = []
    bt = s.reg.get(REG32.get(base, base), '?r') if base else None
    fm = re.fullmatch(r'&\[([^\[\]]+|\[[^\[\]]*\])\+(-?0x[0-9a-f]+)\]', bt) if bt and not index and g is None else None
    if fm:      # [&[A+d1]+d2] -> [A+(d1+d2)]: an address built by lea/add, then a load through it
        dd = int(fm.group(2), 16) + m.disp
        return _cap(('&[' if lea else '[') + fm.group(1) + ('+%#x' % dd if dd else '') + ']')
    if base: parts.append(bt)
    if index: parts.append('%s*%d' % (s.reg.get(REG32.get(index, index), '?r'), m.scale))
    if g is not None: dt = g
    elif base is None and index is None or LIMG <= (m.disp & 0xffffffff) < HIMG: dt = '&G%08x' % (m.disp & 0xffffffff)
    else: dt = '%#x' % m.disp if m.disp else None
    if not base and not index:
        return ('&' if lea else '') + dt[1:] if dt.startswith('&') else (dt if lea else '?abs')
    if dt: parts.append(dt)
    return _cap(('&[' if lea else '[') + '+'.join(parts) + ']')

def immtok(side, x, op):
    g = side.glob(x, 'imm')
    if g is not None: return g
    v = op.imm & 0xffffffff
    if LIMG <= v < HIMG: return '&G%08x' % v
    return '#%d' % (op.imm if op.imm < 0x80000000 else op.imm - 0x100000000)

def srctok(side, x, op, s):
    if op.type == X.X86_OP_REG:
        r = x.reg_name(op.reg); r32 = REG32.get(r)
        if r32 is None: return '?fp'
        t = s.reg.get(r32, '?r')
        return t if r == r32 else '?part'
    if op.type == X.X86_OP_IMM: return immtok(side, x, op)
    if op.type == X.X86_OP_MEM: return memtok(side, x, op, s)
    return '?'

def slot_of(side, x, op, s):
    m = op.mem
    if m.segment or m.index or side.glob(x, 'disp') is not None: return None
    base = x.reg_name(m.base) if m.base else None
    if base == 'ebp' and s.ebp is not None: return s.ebp + m.disp
    if base == 'esp' and s.delta is not None and not s.taint: return -s.delta + m.disp
    return None

def push(s, t, n=1):
    for _ in range(n): s.stk.append(t)
    if t != '?e' and not (t == '?s' and n >= 8): s.since += n      # saved registers and frame allocation are not arguments
    if s.delta is not None: s.delta += 4 * n

def pop(s, n=1):
    v = None
    for _ in range(n):
        v = s.stk.pop() if s.stk else '?pop'
    s.since = max(0, s.since - n)
    if s.floor is not None and len(s.stk) < s.floor: s.floor = None
    if s.delta is not None: s.delta -= 4 * n
    return v

def setreg(s, r, t):
    r32 = REG32.get(r)
    if r32 == 'ebp': s.ebp = None
    if r32 and r32 != 'esp': s.reg[r32] = _cap(t) if r == r32 else '?part'

def step(side, x, s, conv_of, nxt):
    m = x.mnemonic; ops = x.operands
    regn = lambda o: x.reg_name(o.reg) if o.type == X.X86_OP_REG else None
    if m == 'push':
        push(s, srctok(side, x, ops[0], s)); return None
    if m == 'pop':
        v = pop(s); r = regn(ops[0])
        if r == 'ebp': s.ebp = None; s.reg['ebp'] = '?e'
        elif r: setreg(s, r, v)
        return None
    if m == 'call':
        key, tgt = side.callkey(x, s)
        conv = conv_of(side, key, tgt, x.address)
        rec = dict(off=x.address, key=key, stk=list(s.stk[-24:]), ecx=s.reg.get('ecx'), edx=s.reg.get('edx'),
                   conv=conv, depth=len(s.stk), since=s.since, floor=s.floor, vbase=getattr(side, 'vbase', None))
        cl = None
        if nxt is not None:
            if nxt.mnemonic == 'add' and regn(nxt.operands[0]) == 'esp' and nxt.operands[1].type == X.X86_OP_IMM: cl = nxt.operands[1].imm
            elif nxt.mnemonic == 'pop' and regn(nxt.operands[0]) in ('ecx', 'edx', 'eax'): cl = 4
        rec['cleanup'] = cl
        if cl is None and conv and not conv.get('pop') and conv.get('slots'): s.floor = len(s.stk)   # cdecl with arguments, cleanup deferred
        if conv and conv.get('chkstk'):
            ev = s.reg.get('eax', '')
            if ev.startswith('#'): push(s, '?s', int(ev[1:]) // 4)
            else: s.delta = None; s.taint = True
            s.reg['eax'] = '?c'; return None
        popn = conv.get('pop') if conv else None
        if popn is None: s.taint = s.taint or False   # cdecl assumed; cleanup restores the stack
        elif popn: pop(s, popn // 4)
        if conv is None or conv.get('pop') is None and conv.get('unknown_pop'):
            s.taint = True
        s.since = 0
        for so in side.taken: s.mem.pop(so, None)
        for r in ('eax', 'ecx', 'edx'): s.reg[r] = '?c'
        s.reg['eax'] = _cap('R(%s)' % key); s.fpu = '?c'
        return rec
    if m in ('add', 'sub') and regn(ops[0]) == 'esp':
        if ops[1].type == X.X86_OP_IMM:
            k = ops[1].imm // 4
            if m == 'add': pop(s, k)
            else: push(s, '?s', k)
        else: s.delta = None; s.taint = True
        return None
    if m == 'mov' and regn(ops[0]) == 'ebp' and regn(ops[1]) == 'esp':
        s.ebp = None if s.delta is None else -s.delta; s.reg['ebp'] = '?fp'; return None
    if m == 'mov' and regn(ops[0]) == 'esp':
        if regn(ops[1]) == 'ebp' and s.ebp is not None: s.delta = -s.ebp; s.stk = []
        else: s.delta = None; s.taint = True
        return None
    if m == 'leave':
        if s.ebp is not None: s.delta = -s.ebp
        s.stk = []; pop(s); return None
    if m in ('mov', 'movzx', 'movsx') and ops[0].type == X.X86_OP_REG:
        setreg(s, regn(ops[0]), srctok(side, x, ops[1], s)); return None
    if m == 'mov' and ops[0].type == X.X86_OP_MEM:
        t = srctok(side, x, ops[1], s); so = slot_of(side, x, ops[0], s)
        if so is not None:
            if so >= 4: side.pstore.add((so - 4) // 4)        # a parameter home reused as a local
            if ops[0].size == 4: s.mem[so] = t
            else: s.mem.pop(so, None)
            # a store into the pushed-argument area (mov [esp+d], r)
            if s.delta is not None and not s.taint:
                k = (s.delta + so) // 4          # items from the top: esp-relative d = so + delta
                if 0 <= k < len(s.stk) and ops[0].size == 4: s.stk[-1 - k] = t
        return None
    if m == 'lea':
        so = slot_of(side, x, ops[1], s)
        if so is not None: side.taken.add(so)          # an address-taken slot: a call may write it
        setreg(s, regn(ops[0]), memtok(side, x, ops[1], s, lea=True)); return None
    if m in ('xor', 'sub') and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg:
        setreg(s, regn(ops[0]), '#0'); return None
    if m == 'or' and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_IMM and ops[1].imm == -1:
        setreg(s, regn(ops[0]), '#-1'); return None
    if m in ('add', 'sub') and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_IMM and side.glob(x, 'imm') is None and not LIMG <= ops[1].imm & 0xffffffff < HIMG:
        r = regn(ops[0]); cur = s.reg.get(REG32.get(r, r), '?r'); d = ops[1].imm if m == 'add' else -ops[1].imm
        d = (d + 0x80000000) % 0x100000000 - 0x80000000
        setreg(s, r, '?' if weak(cur) else '&[%s+%#x]' % (cur, d)); return None
    if m in ('fld', 'fild') and ops and ops[0].type == X.X86_OP_MEM:
        s.fpu = 'F(%s)' % memtok(side, x, ops[0], s); return None
    if m in ('fstp', 'fst') and ops and ops[0].type == X.X86_OP_MEM:
        so = slot_of(side, x, ops[0], s)
        if so is not None and s.delta is not None and not s.taint:
            k = (s.delta + so) // 4; w = ops[0].size // 4
            for j in range(w):
                if 0 <= k + j < len(s.stk): s.stk[-1 - k - j] = '%s.%d' % (s.fpu, j) if s.fpu else '?f'
        if m == 'fstp': s.fpu = '?f'
        return None
    if m.startswith('f'):
        s.fpu = '?f'
        if not m.startswith(('fnstsw', 'fstsw')): return None
    if m in ('rep movsd', 'rep stosd', 'rep movsb', 'rep stosb', 'movsd', 'stosd', 'movsb', 'stosb'):
        for r in ('ecx', 'esi', 'edi'): s.reg[r] = '?str'
        return None
    if m == 'cdq': s.reg['edx'] = '?cdq'; return None
    # register arithmetic keeps a structured source (both sides spell matching code alike); a weak
    # operand makes the result weak
    if ops and ops[0].type == X.X86_OP_REG and REG32.get(regn(ops[0])) not in (None, 'esp') and regn(ops[0]) == REG32.get(regn(ops[0])):
        r = regn(ops[0]); cur = s.reg.get(r, '?r')
        if m in ('add', 'sub', 'and', 'or', 'xor', 'shl', 'shr', 'sar', 'imul') and len(ops) == 2:
            o2 = srctok(side, x, ops[1], s)
            if weak(cur) or weak(o2): setreg(s, r, '?'); return None
            if m == 'add' and o2.startswith('&G'): setreg(s, r, '&[%s+%s]' % (cur, o2)); return None   # = lea [r+sym]
            a_, b_ = (sorted((cur, o2)) if m in ('add', 'and', 'or', 'xor', 'imul') else (cur, o2))
            setreg(s, r, '%s(%s,%s)' % (m, a_, b_)); return None
        if m == 'imul' and len(ops) == 3:
            o2 = srctok(side, x, ops[1], s); setreg(s, r, '?' if weak(o2) else 'imul(%s,%s)' % (o2, ops[2].imm)); return None
        if m in ('inc', 'dec'):
            setreg(s, r, '?' if weak(cur) else '&[%s+%#x]' % (cur, 1 if m == 'inc' else -1)); return None
        if m in ('neg', 'not'):
            setreg(s, r, '?' if weak(cur) else '%s(%s)' % (m, cur)); return None
    # anything else: invalidate written registers
    try: _, w = x.regs_access()
    except Exception: w = []
    for r in w:
        r32 = REG32.get(x.reg_name(r))
        if r32 == 'esp': s.delta = None; s.taint = True
        elif r32: s.reg[r32] = '?w'
    if m == 'xchg':
        pass
    return None

# ---------------------------------------------------------------- per-function
def build_sides(c, s, sec, coffs, lo, ooffs, S, unit, addr, inferred):
    """image side and our side, limited to fe's instruction offsets"""
    ib = fe.imgbytes(lo, lo + max(ooffs) + 16)
    iins = [x for x in MD.disasm(ib, lo) if x.address - lo in ooffs]
    rel = {}
    for r in sec.relocations: rel[r[0]] = r
    data = sec.data
    oins = [x for x in MD.disasm(data, 0) if x.address in coffs]
    def rname(r):
        sy = c.symbols.get(r[1]); return sy.name if sy else '?'
    def resolve(name, add):
        if name == '__except_list': return None
        t = relchk._resolve(S, unit, addr, name)
        if t: return (t[1] + add) & 0xffffffff
        k = relchk._anon(name)
        b = inferred.get(k)
        if b is None: b = inferred.get((unit, k))
        return None if b is None else (b + add) & 0xffffffff
    def oglob(x, which):
        off = x.address + (x.disp_offset if which == 'disp' else x.imm_offset)
        if (which == 'disp' and not x.disp_size) or (which == 'imm' and not x.imm_size): return None
        r = rel.get(off)
        if not r: return None
        nm = rname(r); add = struct.unpack_from('<i', data, off)[0]
        sy = c.symbols.get(r[1])
        if sy and sy.section == s.section: return '?self'
        if nm.startswith(('$SG', '??_C@', '__real@')):
            v = resolve(nm, add)
            if v is not None: return '&G%08x' % v
            if sy and sy.section > 0 and c.sections[sy.section - 1].data:     # unbound literal: by content
                d_ = c.sections[sy.section - 1].data; o_ = sy.value + add; e_ = d_.find(b'\0', o_)
                if 0 <= o_ and e_ >= 0 and e_ - o_ <= 48: return '&S' + d_[o_:e_].hex()
            return '&L:%s+%d' % (nm, add)
        v = resolve(nm, add)
        return '&G%08x' % v if v is not None else '&?%s+%d' % (nm, add)
    def iglob(x, which): return None
    I = Side(iins, lo, iglob); O = Side(oins, 0, oglob)
    def icall(x, st):
        op = x.operands[0]
        if op.type == X.X86_OP_IMM: return 'F%08x' % op.imm, op.imm
        if op.type == X.X86_OP_MEM and not op.mem.base and not op.mem.index: return 'I%08x' % (op.mem.disp & 0xffffffff), None
        if op.type == X.X86_OP_MEM:
            I.vbase = st.reg.get(REG32.get(x.reg_name(op.mem.base), ''), None) if op.mem.base and st is not None else None
            return 'V%+d' % op.mem.disp, None
        return 'Rg', None
    def ocall(x, st):
        op = x.operands[0]
        r = rel.get(x.address + 1) if op.type == X.X86_OP_IMM else rel.get(x.address + x.disp_offset) if x.disp_size else None
        if r is not None:
            nm = rname(r); sy = c.symbols.get(r[1])
            if op.type == X.X86_OP_IMM:
                v = resolve(nm, 0)
                return ('F%08x' % v if v is not None else 'N:' + nm), nm
            if not op.mem.base and not op.mem.index:
                add = struct.unpack_from('<i', data, x.address + x.disp_offset)[0]; v = resolve(nm, add)
                return ('I%08x' % v if v is not None else 'N:' + nm), nm
        if op.type == X.X86_OP_MEM:
            O.vbase = st.reg.get(REG32.get(x.reg_name(op.mem.base), ''), None) if op.mem.base and st is not None else None
            return 'V%+d' % op.mem.disp, None
        if op.type == X.X86_OP_IMM: return 'L%x' % op.imm, None
        return 'Rg', None
    I.callkey = icall; O.callkey = ocall; I.name = 'img'; O.name = 'ours'
    return I, O

def conv_from(dem, retn):
    """-> dict(conv, slots, pop) ; pop None = caller cleans"""
    d = dict(conv=None, slots=None, pop=None, va=False)
    if dem:
        conv, slots, va = dem; d.update(conv=conv, slots=slots, va=va)
        if conv in ('stdcall', 'thiscall') and slots is not None and not va: d['pop'] = 4 * slots
        if conv == 'fastcall' and slots is not None: d['pop'] = 4 * max(0, slots - 2)
        if conv == 'thiscall' and va: d['pop'] = None
    if d['pop'] is None and d['conv'] is None and retn:
        d['pop'] = retn; d['slots'] = retn // 4; d['conv'] = 'stdcall?'
    return d

def pair_calls(A, B):
    """LCS over callee keys; unresolved ours keys (N:) equal any image F/I key"""
    def eq(a, b):
        if a['key'] == b['key']: return True
        if b['key'].startswith('N:') and a['key'][0] in 'FI': return True
        return False
    n, m = len(A), len(B)
    if n * m > 4000000: return []
    L = [[0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            L[i][j] = L[i + 1][j + 1] + 1 if eq(A[i], B[j]) else max(L[i + 1][j], L[i][j + 1])
    i = j = 0; out = []
    while i < n and j < m:
        if eq(A[i], B[j]) and L[i][j] == L[i + 1][j + 1] + 1: out.append((i, j)); i += 1; j += 1
        elif L[i + 1][j] >= L[i][j + 1]: i += 1
        else: j += 1
    return out

def args_of(rec, slots, conv):
    st = rec['stk']; a = []
    for k in range(slots):
        a.append(st[-1 - k] if k < len(st) else '?missing')
    if conv in ('thiscall',): a = [rec['ecx']] + a
    if conv == 'fastcall': a = [rec['ecx'], rec['edx']] + a[:max(0, slots - 2)]
    return a

ALIAS = {}
LOCRE = re.compile(r'&?l[-+]?\d+')
COMM = ('add', 'and', 'or', 'xor', 'imul')
def _split(s):
    out, d, cur = [], 0, ''
    for ch in s:
        if ch in '([': d += 1
        elif ch in ')]': d -= 1
        if ch in ',+' and d == 0: out.append((cur, ch)); cur = ''
        else: cur += ch
    out.append((cur, ''))
    return out
def _norm(t):
    """commutative operands sorted: op(a,b) for COMM ops; add(a,b) and nested &[..] flattened into
    one address sum whose terms (base, index*1, constants summed) are sorted"""
    m = re.fullmatch(r'([a-z]+)\((.*)\)', t)
    if m and m.group(1) == 'add':
        parts = [x for x, _ in _split(m.group(2))]
        if len(parts) == 2: return _norm('&[%s+%s]' % tuple(parts))
    if m and m.group(1) in COMM:
        parts = [_norm(x) for x, _ in _split(m.group(2))]
        if len(parts) == 2: return '%s(%s)' % (m.group(1), ','.join(sorted(parts)))
    m = re.fullmatch(r'(&?)\[(.*)\]', t)
    if m:
        terms, k = [], 0
        for x, _ in _split(m.group(2)):
            x = re.sub(r'\*1$', '', x)
            if re.fullmatch(r'-?0x[0-9a-f]+', x): k += int(x, 16); continue
            x = _norm(x)
            mm = re.fullmatch(r'&\[(.*)\]', x)
            if mm:
                for y, _ in _split(mm.group(1)):
                    if re.fullmatch(r'-?0x[0-9a-f]+', y): k += int(y, 16)
                    else: terms.append(y)
            else: terms.append(x)
        if k: terms.append('%#x' % k)
        return '%s[%s]' % (m.group(1), '+'.join(sorted(terms)))
    m = re.fullmatch(r'([a-z]+)\((.*)\)', t)
    if m: return '%s(%s)' % (m.group(1), ','.join(_norm(x) for x, _ in _split(m.group(2))))
    return t
_CAN = {}
def canon(t):
    v = _CAN.get(t)
    if v is None:
        v = LOCRE.sub('L', t)
        try: v = _norm(v)
        except RecursionError: pass
        _CAN[t] = v
    return v
def strong(t): return not weak(t) and '&?' not in t and '&L:' not in t and 'N:' not in t
def litfix(A, B):
    """image &G tokens whose bytes are the text of one of our unbound literals (&S) take that token"""
    ss = {b for b in B if b and b.startswith('&S')}
    if not ss: return A
    out = []
    for a in A:
        if a and a.startswith('&G'):
            v = int(a[2:], 16)
            for b in ss:
                n = len(b) // 2 - 1
                if fe.imgbytes(v, v + n + 1) == bytes.fromhex(b[2:]) + b'\0': a = b; break
        out.append(a)
    return out

def definite(a, b):
    if not (strong(a) and strong(b)) or a == b: return False
    if canon(a) == canon(b): return False          # locals at different offsets: frame layout
    # a parameter home written on one side (l+N) is a local there: it may still hold the parameter
    if ('l+' in a or 'l+' in b) and PRE.sub('L', canon(a)) == PRE.sub('L', canon(b)): return False
    return True

def compare(A, B):
    """-> (cls, detail) or None"""
    k = min(len(A), len(B)); D = [i for i in range(k) if definite(A[i], B[i])]
    if not D: return None
    ca = Counter(canon(A[i]) for i in D); cb = Counter(canon(B[i]) for i in D)
    if len(D) >= 2 and ca == cb: return 'PERM', D
    swaps = [(i, j) for i in D for j in D if i < j and canon(A[i]) == canon(B[j]) and canon(A[j]) == canon(B[i])]
    if swaps: return 'PERM', D
    for i in D:
        if A[i].startswith('#'):
            for j in range(k):
                if j != i and B[j] == A[i] and A[j] != A[i] and strong(A[j]) and not A[j].startswith('#' if False else '\0'):
                    return 'POS', D
    for i in D:
        if A[i].startswith('#') and B[i].startswith('#'): return 'CONST', D
    return 'DIFF', D

def check(c, text, addr, S, unit, inferred, show_all=False, verbose=False):
    res = fe.evaluate(c, text, addr)
    if 'error' in res: return dict(addr=addr, error=res['error'])
    try: s = c.function(res['sym'])
    except Exception: return dict(addr=addr, sym=res['sym'], error='fragment')
    sec = c.sections[s.section - 1]; lo = res['lo']
    ooffs = {o[0] for k, o, cc in res['rows'] if o is not None}
    coffs = {cc[0] for k, o, cc in res['rows'] if cc is not None}
    if not ooffs or not coffs: return dict(addr=addr, sym=res['sym'], error='empty')
    I, O = build_sides(c, s, sec, coffs, lo, ooffs, S, unit, addr, inferred)
    # conventions: ours from the demangled symbol, image by the paired... computed per key
    names = set()
    for x in O.ins:
        if x.mnemonic == 'call':
            k, nm = O.callkey(x, None)
            if nm: names.add(nm)
    dem = demangle(names)
    keyconv = {}; atconv = {}
    def chk(a):
        b = fe.imgbytes(a, a + 6) if a else None
        return b == b'\x51\x3d\x00\x10\x00\x00'
    def conv_of(side, key, tgt, at):
        if side is O:
            ia = int(key[1:], 16) if key[0] == 'F' else None
            d = conv_from(dem.get(tgt) if tgt else None, img_retn(ia) if ia else None)
            if tgt in ('__chkstk', '__alloca_probe') or chk(ia): d['chkstk'] = True
            if d['conv'] is None and d['pop'] is None and key[0] in 'VRI': d['unknown_pop'] = True
            keyconv.setdefault(key, d)
            return d
        d = atconv.get(at) or keyconv.get(key)
        if d is None:
            d = conv_from(None, img_retn(tgt) if tgt else None)
            if chk(tgt): d['chkstk'] = True
            if key[0] in 'VRI' and d['pop'] is None: d['unknown_pop'] = True
        return d
    oc = simulate(O, conv_of)          # ours first: it fills keyconv for the image side
    ic = simulate(I, conv_of)
    # second image pass: each paired image call takes our call's convention
    for i, j in pair_calls(ic, oc): atconv[ic[i]['off']] = oc[j]['conv']
    ic = simulate(I, conv_of)
    pairs = pair_calls(ic, oc)
    for i, j in pairs:
        if oc[j]['key'].startswith('N:') and ic[i]['key'][0] in 'FI': ALIAS.setdefault(oc[j]['key'], ic[i]['key'])
    def unal(t):
        return re.sub(r'N:[^)\]+]*?(?=[)\]+]|$)', lambda m: ALIAS.get(m.group(0), m.group(0)), t) if t and 'N:' in t else t
    for rec in oc:
        rec['stk'] = [unal(t) for t in rec['stk']]; rec['ecx'] = unal(rec['ecx']); rec['edx'] = unal(rec['edx'])
    out = dict(addr=addr, sym=res['sym'], exact=res['exact'], diff=res['diff'], sites=len(pairs), checked=0, skipped=0, hits=[], shift=[])
    def vec(rec, slots, conv): return args_of(rec, slots, conv)
    pair_of = dict(pairs); rpair = {j: i for i, j in pairs}
    for i, j in pairs:
        a, b = ic[i], oc[j]; cv = b['conv'] or {}
        slots = cv.get('slots'); conv = cv.get('conv')
        if slots is None or cv.get('va'):
            cl = a['cleanup'] if a['cleanup'] is not None else b['cleanup']
            base = slots or 0
            slots = cl // 4 if cl is not None and cl // 4 >= base else (base if cv.get('va') else None)
            # a merged cleanup also pops an earlier call's arguments: only the items above that call count
            fl = [r_['depth'] - r_['floor'] for r_ in (a, b) if r_.get('floor') is not None]
            if slots is not None and cl is not None and fl: slots = max(base, min([slots] + fl))
        if slots is None:
            # no signature, no callee ret N, no cleanup: the pushes since the previous call
            slots = min(a['since'], b['since'])
            if b['key'][0] == 'V' and b.get('vbase') and b['vbase'] == '[%s]' % b['ecx'] and a.get('vbase') == '[%s]' % a['ecx']: conv = 'thiscall'
            out['approx'] = out.get('approx', 0) + 1
        if slots == 0 and conv not in ('thiscall', 'fastcall'): out['zero'] = out.get('zero', 0) + 1; continue
        A = vec(a, slots, conv); B = vec(b, slots, conv); out['checked'] += 1; A = litfix(A, B)
        if os.environ.get('ARGCHK_MISS') and '?missing' in A + B and len(out.setdefault('miss', [])) < 2: out['miss'].append('%x %s %s %s %s' % (a['off'], b['key'], conv, A, B))
        if os.environ.get('ARGCHK_WEAK'):
            for p_ in A + B:
                if not strong(p_):
                    w_ = re.search(r'\?[a-z]*|&L:|N:|&\?', p_ or '?None'); out.setdefault('weak', Counter())[w_.group(0) if w_ else p_] += 1
        out['pos'] = out.get('pos', 0) + len(A); out['strong'] = out.get('strong', 0) + sum(1 for p_, q_ in zip(A, B) if strong(p_) and strong(q_))
        r = compare(A, B)
        if verbose: print('  %x/%x %s %s | %s %s' % (a['off'], b['off'], a['key'], A, B, r[0] if r else ''))
        if not r: continue
        cls, D = r
        # shift: the image's vector equals another of our calls to the callee, or ours another image call
        def same(P, Q): return not any(definite(P[t], Q[t]) for t in range(min(len(P), len(Q))))
        # Only a call that is itself unpaired or mismatched there can be the misplaced partner: a call
        # whose own pair agrees is just another statement with the same arguments.
        def free_o(jj):
            ii = rpair.get(jj)
            return ii is None or not same(litfix(vec(ic[ii], slots, conv), vec(oc[jj], slots, conv)), vec(oc[jj], slots, conv))
        def free_i(ii):
            jj = pair_of.get(ii)
            return jj is None or not same(litfix(vec(ic[ii], slots, conv), vec(oc[jj], slots, conv)), vec(oc[jj], slots, conv))
        sh = any(oc[jj]['key'] == b['key'] and jj != j and free_o(jj) and same(A, vec(oc[jj], slots, conv)) for jj in range(len(oc))) or \
             any(ic[ii]['key'] == a['key'] and ii != i and free_i(ii) and same(vec(ic[ii], slots, conv), B) for ii in range(len(ic)))
        h = dict(cls=cls, at=a['off'], ours_at=b['off'], key=b['key'] if not b['key'].startswith('F') else a['key'], img=A, ours=B, pos=D)
        if sh: out['shift'].append(h)
        elif cls != 'DIFF' or show_all: out['hits'].append(h)
        else: out.setdefault('diffs', []).append(h)
    return out

def run_unit(args):
    unit, objs, S, inferred, show_all = args
    from match_recovery.pe_coff import Coff
    text = open(R + '/' + unit, encoding='latin-1').read()
    if not objs.get(unit): return [dict(unit=unit, addr=0, error='COMPILE FAIL')]
    cache = {}
    def load(u):
        if u not in cache: cache[u] = Coff(open(objs[u], 'rb').read()) if objs.get(u) else None
        return cache[u]
    out = []
    for a in [int(x, 16) for x in re.findall(r'// ORIGINAL: 0x([0-9A-F]{8}) \S+ 0x[0-9A-Fa-f]+-0x', text)]:
        cc = load(relchk._ctx(text, a) or unit) or load(unit)
        try: r = check(cc, text, a, S, unit, inferred, show_all)
        except Exception as e:
            import traceback; r = dict(addr=a, error='EXC ' + traceback.format_exc()[-300:])
        r['unit'] = unit; r['claimed'] = bool(re.search(r'// ORIGINAL: 0x%08X [^\n]*BYTE_EXACT' % a, text))
        out.append(r)
    return out

def keyname(key, S):
    if key[0] in 'FI':
        try: v = int(key[1:], 16)
        except ValueError: return key
        inv = _inv(S)
        return inv.get(v, key)
    return key
_INV = None
def _inv(S):
    global _INV
    if _INV is None:
        _INV = {}
        for k, v in S['funcs'].items():
            if isinstance(k, str): _INV.setdefault(v, k)
    return _INV

def load_inferred():
    p = fe.SCR + '/relchk_inferred.json'; inf = {}
    if os.path.exists(p):
        for k, v in json.load(open(p)): inf[tuple(k) if isinstance(k, list) else k] = v
    return inf

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit', nargs='?'); ap.add_argument('addrs', nargs='?'); ap.add_argument('--src')
    ap.add_argument('--tree', nargs='*'); ap.add_argument('--json'); ap.add_argument('--all', action='store_true')
    ap.add_argument('--v', action='store_true'); ap.add_argument('--shift', action='store_true')
    a = ap.parse_args(); S = relchk._scan(); inferred = load_inferred()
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
        src = os.path.abspath(a.src) if a.src else R + '/' + unit
        if a.src:
            c, err = fe.compile_unit(unit, src, fe.PFX)
            if c is None: sys.exit('COMPILE FAIL ' + str(err))
        else: c = Coff(open(paths[unit], 'rb').read())
        text = open(src, encoding='latin-1').read(); res = []
        for x in a.addrs.split(','):
            r = check(c, text, int(x, 16), S, unit, inferred, a.all, a.v); r['unit'] = unit; r['claimed'] = None; res.append(r)
    else:
        sel = [u for u in units if not a.tree or u in a.tree or os.path.basename(u) in a.tree]
        res = relchk._lanes(run_unit, [(u, paths, S, inferred, a.all) for u in sel], jobs)
    nh = 0; cls = Counter(); nsh = 0
    for r in sorted(res, key=lambda r: (r.get('unit', ''), r.get('addr', 0))):
        if 'error' in r:
            if r['error'] not in ('fragment', 'empty') and not r['error'].startswith('nosymbol'): print('%08X %s ERROR %s' % (r['addr'], r.get('unit', ''), r['error']))
            continue
        hs = r['hits'] + (r['shift'] if a.shift else [])
        nsh += len(r['shift'])
        if hs or a.tree is None:
            tag = 'EXACT' if r['exact'] else 'diff=%d' % r['diff']
            print('%08X %-26s %-36s %s%s sites=%d checked=%d skipped=%d hits=%d' % (r['addr'], r['unit'][4:30], r['sym'][:36], tag, ' CLAIMED' if r['claimed'] else '', r['sites'], r['checked'], r['skipped'], len(hs)))
            for h in hs:
                nh += 1; cls[h['cls']] += 1
                print('    %-5s %x/%x %-28s img=%s ours=%s pos=%s' % (h['cls'], h['at'], h['ours_at'], keyname(h['key'], S)[:28], h['img'], h['ours'], h['pos']))
    ok = [r for r in res if 'error' not in r]
    print('argument positions %d, strong on both sides %d' % (sum(r.get('pos', 0) for r in ok), sum(r.get('strong', 0) for r in ok)))
    if os.environ.get('ARGCHK_MISS'):
        mm = [(r['unit'], m_) for r in ok for m_ in r.get('miss', [])]
        print(len(mm)); [print(*x) for x in mm[::max(1, len(mm) // 25)]]
    if os.environ.get('ARGCHK_WEAK'): print('weak sources:', sum((Counter(r.get('weak', {})) for r in ok), Counter()).most_common(20))
    print('functions %d sites %d checked %d (arity from pushes %d) no-args %d skipped %d hits %d (%s; in %d functions, %d exact-by-fe) shift %d diff %d errors %d' % (
        len(ok), sum(r['sites'] for r in ok), sum(r['checked'] for r in ok), sum(r.get('approx', 0) for r in ok), sum(r.get('zero', 0) for r in ok), sum(r['skipped'] for r in ok), nh,
        ' '.join('%s=%d' % kv for kv in sorted(cls.items())), sum(1 for r in ok if r['hits']), sum(1 for r in ok if r['hits'] and r['exact']),
        nsh, sum(len(r.get('diffs', [])) for r in ok), len(res) - len(ok)))
    if a.json: json.dump(res, open(a.json, 'w'), indent=0, default=str)

if __name__ == '__main__': main()
