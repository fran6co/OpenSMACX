#!/usr/bin/env python3
"""memlive.py: frame-slot memory liveness over emitted code (image span or our compile), per instruction.

    uv run python memlive.py image 0xLO 0xHI [--slots -0x34,-0x44] [--webs -0x44]
    uv run python memlive.py ours OBJ SYMBOL [--slots ...] [--webs ...]

A slot reference is classified from the instruction: `mov [slot], x` defines; inc/dec/add/sub/and/or/xor/neg/not/
shl/sar/shr on [slot] read and define; every other mention (loads, cmp/test, imul/idiv operands, lea) reads.
Backward dataflow over the CFG (jump tables read from the image, or from our relocations) gives, per slot, the
instructions where the slot holds a value that a later read may see.  --webs splits one slot's references into
def-use webs (union of every def reaching a use) and prints each web's references and live instructions, so two
symbols packed into one image slot can be told apart.  Used to compare memory-live ranges of packed slots with the
image (px r109 round 9, base_build l_44 x w)."""
import sys, re, struct, subprocess, collections, os

EXE = '/home/fran6co/code/OpenSMACX/.opensmacx/game/terranx_original.exe'
SLOT = re.compile(r'\[ebp ([-+]) (0x[0-9a-f]+|\d+)\]')
RMW = {'inc', 'dec', 'add', 'sub', 'and', 'or', 'xor', 'neg', 'not', 'shl', 'sar', 'shr', 'adc', 'sbb'}


def pe_reader(path):
    b = open(path, 'rb').read()
    pe = struct.unpack_from('<I', b, 0x3c)[0]
    nsec = struct.unpack_from('<H', b, pe + 6)[0]
    opt = struct.unpack_from('<H', b, pe + 20)[0]
    base = struct.unpack_from('<I', b, pe + 24 + 28)[0]
    secs = []
    for i in range(nsec):
        o = pe + 24 + opt + 40 * i
        va, rs, rp = struct.unpack_from('<I', b, o + 12)[0], struct.unpack_from('<I', b, o + 16)[0], struct.unpack_from('<I', b, o + 20)[0]
        secs.append((base + va, rs, rp))

    def dword(a):
        for va, rs, rp in secs:
            if va <= a < va + rs:
                return struct.unpack_from('<I', b, rp + a - va)[0]
        return None
    return dword


def image_insns(lo, hi):
    out = subprocess.run(['llvm-objdump', '-d', '--no-show-raw-insn', '-M', 'intel', '--start-address=%#x' % lo,
                          '--stop-address=%#x' % hi, EXE], capture_output=True, text=True).stdout
    ins = []
    for l in out.split('\n'):
        m = re.match(r'\s+([0-9a-f]+):\s+(\S+)\s*(.*)', l)
        if m:
            ins.append([int(m.group(1), 16), m.group(2), m.group(3).split('<')[0].strip()])
    dword = pe_reader(EXE)
    succ = {}
    addrs = [i[0] for i in ins]
    nxt = {a: addrs[k + 1] if k + 1 < len(addrs) else None for k, a in enumerate(addrs)}
    starts = sorted(int(m.group(1), 16) for a_, mn_, op_ in ins if mn_ == 'jmp'
                    for m in [re.match(r'dword ptr \[4\*\w+ \+ (0x[0-9a-f]+)\]', op_)] if m)
    for a, mn, op in ins:
        s = []
        if mn == 'jmp':
            m = re.match(r'dword ptr \[4\*\w+ \+ (0x[0-9a-f]+)\]', op)
            if m:
                t = int(m.group(1), 16)
                stop = min([x for x in starts if x > t] + [1 << 40])
                while t < stop:
                    v = dword(t)
                    if v is None or not (lo <= v < hi):
                        break
                    s.append(v); t += 4
            elif re.match(r'0x[0-9a-f]+$', op):
                s.append(int(op, 16))
        elif mn.startswith('j'):
            s += [int(op, 16), nxt[a]]
        elif mn.startswith('ret'):
            pass
        else:
            s.append(nxt[a])
        succ[a] = [x for x in s if x is not None and lo <= x < hi]
    return ins, succ


def ours_insns(obj, sym):
    out = subprocess.run(['llvm-objdump', '-d', '-r', '--no-show-raw-insn', '-M', 'intel', '--disassemble-symbols=' + sym, obj],
                         capture_output=True, text=True).stdout
    ins = []; rel = {}
    last = None
    for l in out.split('\n'):
        m = re.match(r'\s+([0-9a-f]+):\s+(\S+)\s*(.*)', l)
        if m:
            ins.append([int(m.group(1), 16), m.group(2), m.group(3).split('<')[0].strip()]); last = ins[-1]
            continue
        m = re.match(r'\s+([0-9a-f]+):\s+(IMAGE_REL_I386_\w+)\s+(\S+)', l)
        if m and last:
            rel[last[0]] = m.group(3)
    # jump tables: VC6 puts them after the code inside the COMDAT, as DIR32 relocations to the function symbol + off;
    # llvm-objdump disassembles them as junk.  Read the tables from the section bytes via relocations.
    tbl = subprocess.run(['llvm-objdump', '-r', obj], capture_output=True, text=True).stdout
    return ins, rel


def analyse(ins, succ, slots):
    addrs = [i[0] for i in ins]
    acc = {}  # addr -> {slot: (use, def)}
    for a, mn, op in ins:
        for m in SLOT.finditer(op):
            off = int(m.group(2), 0) * (1 if m.group(1) == '+' else -1)
            if slots and off not in slots:
                continue
            first = op.split(',')[0]
            dest = SLOT.search(first) is not None and m.start() < len(first)
            if mn == 'mov' and dest:
                u, d = False, True
            elif mn in RMW and dest:
                u, d = True, True
            elif mn in ('movsx', 'movzx', 'lea') or not dest:
                u, d = True, False
            elif mn.startswith('set') or mn in ('pop', 'fstp', 'fistp'):
                u, d = False, True
            else:
                u, d = True, False
            pu, pd = acc.get(a, {}).get(off, (False, False))
            acc.setdefault(a, {})[off] = (pu or u, pd or d)
    pred = collections.defaultdict(list)
    for a in addrs:
        for s in succ.get(a, ()):
            pred[s].append(a)
    live = {}
    for sl in slots:
        lin = {a: False for a in addrs}
        work = list(reversed(addrs))
        inq = set(addrs)
        while work:
            a = work.pop(); inq.discard(a)
            out = any(lin.get(s) for s in succ.get(a, ()))
            u, d = acc.get(a, {}).get(sl, (False, False))
            v = u or (out and not d)
            if v != lin[a]:
                lin[a] = v
                for p in pred[a]:
                    if p not in inq:
                        work.append(p); inq.add(p)
        live[sl] = lin
    return acc, live, pred


def webs(ins, succ, acc, sl):
    """def-use webs of one slot: reaching definitions over the CFG"""
    addrs = [i[0] for i in ins]
    defs = [a for a in addrs if acc.get(a, {}).get(sl, (0, 0))[1]]
    pred = collections.defaultdict(list)
    for a in addrs:
        for s in succ.get(a, ()):
            pred[s].append(a)
    rin = {a: frozenset() for a in addrs}
    rout = {a: frozenset() for a in addrs}
    work = list(addrs); inq = set(addrs)
    while work:
        a = work.pop(0); inq.discard(a)
        i = frozenset().union(*[rout[p] for p in pred[a]]) if pred[a] else frozenset()
        u, d = acc.get(a, {}).get(sl, (False, False))
        o = frozenset([a]) if d else i
        rin[a] = i
        if o != rout[a]:
            rout[a] = o
            for s in succ.get(a, ()):
                if s not in inq:
                    work.append(s); inq.add(s)
    parent = {d: d for d in defs}

    def f(x):
        while parent[x] != x:
            parent[x] = parent[parent[x]]; x = parent[x]
        return x
    uses = collections.defaultdict(set)
    for a in addrs:
        u, d = acc.get(a, {}).get(sl, (False, False))
        if u:
            ds = list(rin[a])
            if d:  # rmw: its own def joins the reaching ones
                ds.append(a)
            for x in ds[1:]:
                parent[f(x)] = f(ds[0])
            if ds:
                uses[f(ds[0])].add(a)
    groups = collections.defaultdict(lambda: [set(), set()])
    for d in defs:
        groups[f(d)][0].add(d)
    for r, us in uses.items():
        groups[f(r)][1] |= us
    return groups, rin


def main():
    a = sys.argv[1:]
    slots = []
    wslot = None
    if '--slots' in a:
        slots = [int(x, 0) for x in a[a.index('--slots') + 1].split(',')]
    if '--webs' in a:
        wslot = int(a[a.index('--webs') + 1], 0)
    if a[0] == 'image':
        lo, hi = int(a[1], 16), int(a[2], 16)
        ins, succ = image_insns(lo, hi)
    else:
        raise SystemExit('ours: use the image mode on a linked or disassembled copy (not implemented)')
    acc, live, pred = analyse(ins, succ, slots)
    for sl in slots:
        pts = [x for x, v in live[sl].items() if v]
        print('slot %d: %d live instructions, refs %d' % (sl, len(pts), sum(1 for x in acc if sl in acc[x])))
    if wslot is not None:
        g, rin = webs(ins, succ, acc, wslot)
        for r, (ds, us) in sorted(g.items()):
            print('web %#x defs %s uses %s' % (r, ' '.join('%x' % x for x in sorted(ds)), ' '.join('%x' % x for x in sorted(us))))
    return ins, succ, acc, live


if __name__ == '__main__':
    main()


def web_live(ins, succ, acc, live, sl):
    g, rin = webs(ins, succ, acc, sl)
    out = {}
    for r, (ds, us) in g.items():
        out[r] = {a for a, v in live[sl].items() if v and (rin[a] & ds or (acc.get(a, {}).get(sl, (0, 0))[0] and a in ds))}
    return g, out


def overlap(lo, hi, s1, s2):
    ins, succ = image_insns(lo, hi)
    acc, live, pred = analyse(ins, succ, [s1, s2])
    g1, w1 = web_live(ins, succ, acc, live, s1)
    g2, w2 = web_live(ins, succ, acc, live, s2)
    for r1, p1 in sorted(w1.items()):
        for r2, p2 in sorted(w2.items()):
            x = sorted(p1 & p2)
            if x:
                print('slot %d web %x  x  slot %d web %x : %d instructions, %x..%x  e.g. %s' % (
                    s1, r1, s2, r2, len(x), x[0], x[-1], ' '.join('%x' % v for v in x[:6])))
