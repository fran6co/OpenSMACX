#!/usr/bin/env python3
"""deadimg.py <unit> <0xADDR> [--src ALT.cpp] [--all]      (one function: every dead register write, both sides)
   deadimg.py --scan [--from FEALL.json] [unit ..] [--json F] (non-exact functions with image-only dead writes)
Dead-value screen (spot_all 0x005B69FC `and edx,0x80001000`, MATCHING_GUIDE 2.7): a register write whose value no
path reads is what VC6 leaves when a test is removed AFTER dead-code elimination (jump threading through a known
condition, a late branch-to-next): the `cmp`/`jcc` go, the `and`/`mov`/`lea` that fed them stay. The image having
one where ours does not names a source construct ours lacks; the reverse is noise or ours' own residue.
Liveness is a backward fixpoint over the reachable CFG of the 32-bit GP registers (sub-registers fold into their
full register; a partial write does not kill it; `xor r,r` / `sub r,r` do not read r). Conservative ends: `ret`
keeps eax/edx and the callee-saved registers live, an indirect `jmp` (switch) or a jump outside the span keeps all
live, a call reads ecx/edx and the stack and writes eax/ecx/edx. A write is DEAD when its register is not live
after it and the flags it sets are not read before the next flag write in its block (so `and r,K` / `jne` is not
dead; `dec ecx` / `jne` is not dead). `push`/`pop`, esp/ebp writes and calls are never reported. Rows are keyed
by (mnemonic, immediate or operand shape) and the image's dead keys that ours lacks (multiset difference) are
listed as `IMG` rows with the fe-aligned row of ours (`--all`: every dead write of both sides).
Screen only: a lead names where the image computed something it never used; find the original construct."""
import sys, os, re, json, argparse, collections, threading
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S); R = os.path.dirname(os.path.dirname(T))
sys.path.insert(0, T); sys.path.insert(0, S)
import fe
import capstone
from capstone import x86
from concurrent.futures import ThreadPoolExecutor

MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); MD.detail = True
GP = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp', 'esp')
FULL = {}
for r in GP:
    FULL[r] = r
for a, b in (('al', 'eax'), ('ah', 'eax'), ('ax', 'eax'), ('cl', 'ecx'), ('ch', 'ecx'), ('cx', 'ecx'),
             ('dl', 'edx'), ('dh', 'edx'), ('dx', 'edx'), ('bl', 'ebx'), ('bh', 'ebx'), ('bx', 'ebx'),
             ('si', 'esi'), ('di', 'edi'), ('bp', 'ebp'), ('sp', 'esp')):
    FULL[a] = b
ALL = frozenset(GP)
RET_LIVE = frozenset(('eax', 'edx', 'ebx', 'esi', 'edi', 'ebp', 'esp'))
FLAG_READ = re.compile(r'^(j(?!mp)|set|cmov|adc|sbb|rcl|rcr|pushf|lahf|into|loop)')
NO_FLAGS = re.compile(r'^(mov|lea|push|pop|call|ret|jmp|nop|xchg|cdq|cwde|cbw|movsx|movzx|not|bswap|set|cmov|rep|stos|movs|lods|fld|fst|fild|fist|fxch|fn|fwait|f)')
SKIP = re.compile(r'^(push|pop|call|ret|leave|enter|nop|int|cpuid|rdtsc|f)')


def _name(ins, r):
    return FULL.get(ins.reg_name(r))


def access(ins):
    """(reads, full_writes, partial_writes) as sets of full GP register names"""
    try:
        rd, wr = ins.regs_access()
    except Exception:
        return set(ALL), set(), set()
    reads = {_name(ins, r) for r in rd} - {None}
    full, part = set(), set()
    for r in wr:
        n = ins.reg_name(r); f = FULL.get(n)
        if f is None: continue
        (full if n == f else part).add(f)
    m = ins.mnemonic; ops = ins.operands
    # capstone 5 drops the register source of `test mem, reg`: read every register operand except a pure destination
    pure = m in ('mov', 'lea', 'movzx', 'movsx', 'pop') or m.startswith('set')
    for k, op in enumerate(ops):
        if op.type == x86.X86_OP_REG and not (k == 0 and pure):
            f = _name(ins, op.reg)
            if f: reads.add(f)
        elif op.type == x86.X86_OP_MEM:
            for rr in (op.mem.base, op.mem.index):
                if rr: f = _name(ins, rr); reads.add(f) if f else None
    if m in ('xor', 'sub', 'sbb') and len(ops) == 2 and ops[0].type == x86.X86_OP_REG and ops[1].type == x86.X86_OP_REG \
            and ops[0].reg == ops[1].reg and m != 'sbb':
        reads.discard(_name(ins, ops[0].reg))
    if m == 'call':
        reads |= {'ecx', 'edx', 'esp'}; full |= {'eax', 'ecx', 'edx'}
    reads |= part            # a partial write keeps the rest of the register
    return reads, full, part


def cfg(data, org, lo=None, hi=None):
    """reachable instructions {addr: ins} and successors {addr: [addr|'ALL'|'RET']}"""
    ins = {}; order = []
    for i in MD.disasm(data, org):
        ins[i.address] = i; order.append(i.address)
    nxt = {a: order[k + 1] for k, a in enumerate(order[:-1])}
    succ = {}; seen = set(); work = [org]
    while work:
        a = work.pop()
        if a in seen or a not in ins: continue
        seen.add(a); i = ins[a]; m = i.mnemonic; s = []
        tgt = None
        if i.operands and i.operands[0].type == x86.X86_OP_IMM: tgt = i.operands[0].imm
        if m == 'ret' or m == 'retn':
            s = ['RET']
        elif m == 'jmp':
            s = [tgt] if tgt is not None and tgt in ins else ['ALL']
        elif m.startswith('j') or m.startswith('loop'):
            s = [nxt.get(a, 'ALL')] + ([tgt] if tgt is not None and tgt in ins else ['ALL'])
        else:
            s = [nxt.get(a, 'RET')]
        succ[a] = s
        for t in s:
            if isinstance(t, int): work.append(t)
    return {a: ins[a] for a in seen}, succ


def dead_writes(data, org):
    ins, succ = cfg(data, org)
    acc = {a: access(i) for a, i in ins.items()}
    live_in = {a: frozenset() for a in ins}
    def live_out(a):
        s = set()
        for t in succ[a]:
            if t == 'RET': s |= RET_LIVE
            elif t == 'ALL': s |= ALL
            else: s |= live_in.get(t, ALL)
        return s
    changed = True
    order = sorted(ins, reverse=True)
    while changed:
        changed = False
        for a in order:
            r, w, _ = acc[a]
            li = frozenset((live_out(a) - w) | r)
            if li != live_in[a]: live_in[a] = li; changed = True
    # flags: read before the next writer along the fall-through/branch chain (straight-line, then successors' heads)
    addrs = sorted(ins)
    def flags_read(a, depth=0):
        for t in succ[a]:
            if not isinstance(t, int): continue
            b = t
            while b in ins:
                m = ins[b].mnemonic
                if FLAG_READ.match(m): return True
                if not NO_FLAGS.match(m): break
                if m in ('jmp',) or m.startswith('ret'):
                    if m == 'jmp' and depth < 2 and flags_read(b, depth + 1): return True
                    break
                b = succ[b][0] if succ[b] and isinstance(succ[b][0], int) else None
        return False
    out = []
    for a in addrs:
        i = ins[a]; m = i.mnemonic
        if SKIP.match(m): continue
        r, w, part = acc[a]
        w = w - {'esp', 'ebp'}
        if not w and not part: continue
        lo_ = live_out(a)
        regs = (w | part) - {'esp', 'ebp'}
        if not regs or regs & lo_: continue
        if not NO_FLAGS.match(m) and flags_read(a): continue
        if any(op.type == x86.X86_OP_MEM for op in i.operands) and m not in ('mov', 'lea', 'movsx', 'movzx') and \
                i.operands and i.operands[0].type == x86.X86_OP_MEM:
            continue          # a memory destination: the register is only a source
        out.append((a, m, i.op_str))
    return out


def key(m, op):
    ps = [p.strip() for p in op.split(',')]
    imm = [p for p in ps[1:] if re.fullmatch(r'-?(0x[0-9a-f]+|\d+)', p)]
    if imm: return '%s %s' % (m, imm[0])
    shape = re.sub(r'\b(e[a-d]x|e[sd]i|[a-d][lh]|[sd]i)\b', 'R', ','.join(ps[1:]))
    shape = re.sub(r'\[(ebp|esp) [-+] 0x[0-9a-f]+\]', '[S]', shape)
    shape = re.sub(r'(\[[^]]*?)( [-+] )?(0x[0-9a-f]+|\d+)\]', r'\1 D]', shape)   # displacements (ours: relocated 0)
    shape = re.sub(r"0x[0-9a-f]{6,}", "G", shape)
    return '%s %s' % (m, shape)


def sides(c, text, addr):
    idn = fe.ident(text, addr)
    if not idn: return None
    sym, lo, hi = idn
    s = c.function(sym); sec = c.sections[s.section - 1]
    di = dead_writes(fe.imgbytes(lo, hi), lo)
    do = dead_writes(bytes(sec.data), 0)
    return sym, lo, hi, di, do


def leads(di, do):
    co = collections.Counter(key(m, op) for _, m, op in do)
    res = []
    for a, m, op in di:
        k = key(m, op)
        if co[k] > 0: co[k] -= 1; continue
        res.append((a, m, op, k))
    return res


def one_fn(unit, addr, src=None, show_all=False):
    unit = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
    path = src or R + '/' + unit; text = open(path, encoding='latin-1').read()
    c, _ = fe.compile_unit(unit, path, fe.PFX)
    r = sides(c, text, addr)
    if not r: print('no marker'); return
    sym, lo, hi, di, do = r
    ev = fe.evaluate(c, text, addr)
    img2ours = {}
    for k_, o, c_ in ev['rows']:
        if o is not None: img2ours[lo + o[0]] = c_
    print('%08X %s: image dead writes %d, ours %d' % (addr, sym, len(di), len(do)))
    for a, m, op, k in leads(di, do):
        c_ = img2ours.get(a)
        print('IMG  %x %-36s | ours %s' % (a, m + ' ' + op, ('%x %s' % (c_[0], c_[1])) if c_ else '(no row)'))
    if show_all:
        for a, m, op in di: print('  img  %x %s %s' % (a, m, op))
        for a, m, op in do: print('  ours %x %s %s' % (a, m, op))


_lanes = threading.Lock(); _free = None
def lane():
    global _free
    with _lanes:
        if _free is None:
            b = int(os.environ.get('FE_PFX_BASE', '21')); _free = list(range(b, b + int(os.environ.get('FE_JOBS', '5'))))
        return _free.pop(0)
def rel(k):
    with _lanes: _free.append(k)


def scan(fe_json, only_units=None):
    base = json.load(open(fe_json))
    by = collections.defaultdict(list)
    for x in base:
        if not x['exact'] and (not only_units or x['unit'] in only_units or os.path.basename(x['unit']) in only_units):
            by[x['unit']].append(int(x['addr'], 16))
    def one(item):
        u, addrs = item
        text = open(R + '/' + u, encoding='latin-1').read(); k = lane()
        try: c, _ = fe.compile_unit(u, R + '/' + u, str(k))
        finally: rel(k)
        if c is None: return []
        res = []
        for a in addrs:
            try: r = sides(c, text, a)
            except Exception: continue
            if not r: continue
            sym, lo, hi, di, do = r
            ls = leads(di, do)
            if ls:
                res.append(dict(unit=u, addr='%08X' % a, sym=sym, img=len(di), ours=len(do),
                                leads=[('%x' % a_, m + ' ' + op) for a_, m, op, _ in ls]))
        return res
    out = []
    with ThreadPoolExecutor(int(os.environ.get('FE_JOBS', '5'))) as ex:
        for r in ex.map(one, sorted(by.items())): out += r
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('args', nargs='*'); ap.add_argument('--src'); ap.add_argument('--all', action='store_true')
    ap.add_argument('--scan', action='store_true'); ap.add_argument('--json')
    ap.add_argument('--from', dest='fej', default=T + '/feall.json')
    a = ap.parse_args()
    if a.scan:
        hits = scan(a.fej, set(a.args) or None)
        for h in hits:
            print('DEAD %s %s %-40s img=%d ours=%d' % (h['unit'], h['addr'], h['sym'][:40], h['img'], h['ours']))
            for ad, t in h['leads']: print('    %s %s' % (ad, t))
        print('functions', len(hits), 'image-only dead writes', sum(len(h['leads']) for h in hits))
        if a.json: json.dump(hits, open(a.json, 'w'), indent=1)
        return
    one_fn(a.args[0], int(a.args[1], 16), a.src, a.all)


if __name__ == '__main__':
    main()
