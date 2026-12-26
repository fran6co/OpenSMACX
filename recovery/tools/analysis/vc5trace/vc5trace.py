#!/usr/bin/env python3
"""vc5trace.py: dump the VC5 back end's (C2.EXE 11.00) own decisions for one function of a Caviar/VOX unit.

  uv run python vc5trace.py <scratch> <unit> <0xADDR | name-substring> [--src ALT.cpp] [--raw] [--only S,..]
  uv run python vc5trace.py <scratch> --file probe.cpp <name-substring>

<scratch> must hold the traced toolchain copy made by build.sh. The unit is compiled once (lane VC5TRACE_LANE,
default 9) with its compile_commands.json recipe through c5launch/c5trace; hooks are active only while the
back end compiles the function whose decorated name contains the given text (an address is resolved through
the unit's `// ORIGINAL:` marker). Sections (--only): canon (commutative operand sort), int (integer
register colouring: serving order and registers), fp (the x87 candidate pass), slots (frame offsets),
sched (list scheduler: ready and issue order). See README.md for the meaning of each column."""
import sys, os, re, argparse, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import run5

# RVAs relative to C2REAL.EXE's image base 0x00400000 (VC5 RTM C2.EXE, sha256 6d1406af..., ~/opt/vc5/PROVENANCE.md).
C = '[%s+c] [%s+3c] [%s+24] [%s+40] [%s+10] [[%s]+1c] [[%s]+4] [[[%s]]+18]:s [%s+1c]'
def cand(r): return r + ' ' + C.replace('%s', r)
def chain(r, n):
    out = []; p = r
    for _ in range(n): out.append(cand(p)); p = '[%s+14]' % p
    return ' '.join(out)
HOOKS = {
    'fn':   (0x47f4d, 'g', '[[eax]+18]:s'),            # main.c: function IL read (eax = function context)
    # optimize.c canonical form: per tree node a key (rank<<24 | size<<16 | hash16) at node+0xc; the operand list
    # of a commutative node is merge-sorted by the comparator 0x4046cc, descending key
    'key':  (0x9ea4, '-', 'ebp [ebp+4] esi'),           # interior node key stored (esi)
    'leaf':  (0x9e5a, '-', 'esi [esi+4] eax [esi+8] [[[esi+14]]+18]:s [[[esi+14]]+28] [esi+18]'),  # operand key; symbol leaf: IL id at entry+0x28
    'cmp':  (0x46cc, '-', 'ecx edx [ecx+c] [edx+c] [ecx+4] [edx+4]'),
    # integer colouring (color.c serving loop inside 0x42ad28)
    'pick':  (0x2b0bd, '-', cand('esi')),
    'chosen': (0x2b092, '-', 'esi [esi+10] [[esi+10]+1c] [[[esi]]+18]:s'),
    # x87 candidate pass 0x45d037 (pressure 0x45d44c, sort 0x45d9e4, drop benefit<=0 0x45dac9, split 0x4345f3)
    'fplist': (0x5dac9, '-', chain('edx', 16)),
    'fpsplit':(0x345f3, '-', 'edx'),
    'fpasg': (0x5d133, '-', cand('ebp')),
    # stack.c 0x436aae: a frame group member gets its offset (esi symbol, ebp offset)
    'slot':  (0x36c03, '-', 'ebp esi [esi+4] [[esi]+18]:s [esi+1c] [esi+20] [esi+34] [esp+28]'),
    # schedmd.c list scheduler: window driver 0x43c94d, ready insert 0x43ca68 (ecx node), issue 0x43cbcc (esi node, edi cycle)
    'swin':  (0x3c94d, '-', '[ecx] [ecx+4]'),
    'srdy':  (0x3ca68, '-', 'ecx [ecx+2c] [ecx+34] [ecx+30] [ecx+36] [[ecx+1c]+4]'),
    'sissue': (0x3cbcc, '-', 'esi [esi+2c] [esi+34] [esi+30] [esi+36] [[esi+1c]+4] edi'),
}
# The same hooks in the VC5 SP3 C2.EXE (the compiler of the Caviar units since 1aad04e6e0), mapped with
# ../vc6trace/c2match.py and checked live (BACKEND5.md section 11). A scratch toolchain built from SP3's BIN
# (build.sh with VC5_SRC=<dir whose BIN is ~/.cache/opensmacx/toolchain/vc5sp3/BIN>) is detected by its C2REAL.EXE size.
SP3 = {0x47f4d: 0x533cf, 0x9ea4: 0x7284, 0x9e5a: 0x723a, 0x46cc: 0x8d58, 0x2b0bd: 0x171ff, 0x2b092: 0x171d4,
       0x5dac9: 0x5ff49, 0x345f3: 0x37e67, 0x5d133: 0x5f5b3, 0x36c03: 0x3fa90, 0x3c94d: 0x315f1, 0x3ca68: 0x3170c,
       0x3cbcc: 0x31870}
SP3_C2_SIZE = 660240


def is_sp3(scratch):
    p = os.path.join(scratch, 'vc5t', 'BIN', 'C2REAL.EXE')
    return os.path.exists(p) and os.path.getsize(p) == SP3_C2_SIZE


SECTIONS = {'canon': ('key', 'leaf', 'cmp'), 'int': ('pick', 'chosen'), 'fp': ('fplist', 'fpsplit', 'fpasg'),
            'slots': ('slot',), 'sched': ('swin', 'srdy', 'sissue')}
REGS = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 5: 'esp', 6: 'ebp', 7: 'esi', 8: 'edi'}


def cfg_text(fn, only, sp3=False):
    names = ['fn'] + [h for s in only for h in SECTIONS[s]]
    lines = ['fn %s' % fn]
    for n in names:
        rva, fl, ex = HOOKS[n]; lines.append('b %x %s %s %s' % (SP3[rva] if sp3 else rva, n, fl, ex))
    return '\n'.join(lines) + '\n'


def parse(path):
    ev = []
    for l in open(path, errors='replace'):
        if not l.startswith('B '): continue
        name = l.split()[1]; rest = l.split(' esp=', 1)[1].split(' ', 1)
        vals = []
        for m in re.finditer(r' (\S+?)=([0-9a-f?]+)(?:"([^"]*)"|\{([^}]*)\})?', ' ' + (rest[1] if len(rest) > 1 else '')):
            if m.group(3) is not None: vals.append(m.group(3))
            elif m.group(4) is not None:
                h = m.group(4).replace(' ', ''); vals.append(int(''.join(reversed([h[i:i + 2] for i in range(0, len(h), 2)])) or '0', 16))
            else: vals.append(None if m.group(2) == '?' else int(m.group(2), 16))
        ev.append((name, vals))
    return ev


def s32(v): return v - (1 << 32) if v is not None and v & 0x80000000 else v


def cname(v):
    # v = ptr prio benefit refs key reg symno kind name num
    ptr, prio, ben, refs, key, reg, symno, kind, name, num = (list(v) + [None] * 10)[:10]
    n = name or ('tmp%x' % symno if (kind or 0) & 0xff == 3 else 'const' if (kind or 0) & 0xff == 0xd else 'sym%s' % (symno if symno is None else '%x' % symno))
    return '%s#%x' % (n, num or 0), s32(prio), s32(ben), refs, key


def report(ev):
    out = []; leafname = {}
    for name, v in ev:
        if name == 'fn': out.append('FUNCTION %s' % v[0])
        elif name == 'leaf':
            node, op, key, kind, sname, ilid, val = v[:7]
            if (kind or 0) & 0xff == 2: leafname[node] = '%s(id %x)' % (sname, ilid or 0)
            elif (kind or 0) & 0xff == 7: leafname[node] = 'const %d' % s32(val or 0)
            else: leafname[node] = 'op%x/%x' % (op or 0, node)
            out.append(' key %08x operand %s' % (key or 0, leafname[node]))
        elif name == 'key':
            out.append(' key %08x node %x op %x' % (v[2] or 0, v[0], v[1] or 0))
        elif name == 'cmp':
            a, b, ka, kb = v[:4]
            out.append('  sort: %s %08x vs %s %08x -> %s first' % (leafname.get(a, '%x' % a), ka, leafname.get(b, '%x' % b), kb,
                                                                        leafname.get(a, 'A') if (ka or 0) >= (kb or 0) else leafname.get(b, 'B')))
        elif name == 'pick':
            n, p, b, r, k = cname(v); out.append(' int serve %-16s priority %s benefit %s refs %s key %s' % (n, p, b, r, '%x' % (k or 0)))
        elif name == 'chosen':
            out.append('   -> %s' % REGS.get(v[2], 'memory' if not v[1] else 'reg%s' % v[2]))
        elif name == 'fplist':
            out.append(' x87 candidate list (served in this order: key descending):')
            for i in range(0, len(v) - 9, 10):
                g = v[i:i + 10]
                if not g[0]: break
                n, p, b, r, k = cname(g); out.append('   %-16s priority %s benefit %s key %x%s' % (n, p, b, k or 0, '' if (b or 0) > 0 else ' (benefit <= 0: dropped, lives in memory)'))
        elif name == 'fpsplit': out.append(' x87 pressure split (ranges cut, weights recomputed)')
        elif name == 'fpasg':
            n, p, b, r, k = cname(v); out.append(' x87 register given to %s' % n)
        elif name == 'slot':
            off, sym, kind, sname, num, size, cnt, grp = v[:8]
            out.append(' slot %4d group %d %-10s kind %d #%x size %d count %d' % (s32(off), grp or 0, sname or 'tmp%x' % (num or 0), (kind or 0) & 0xff, num or 0, size or 0, cnt or 0))
        elif name == 'swin': out.append(' scheduler window %x..%x' % (v[0] or 0, v[1] or 0))
        elif name == 'srdy': out.append('  ready node %x prio %d height %d earliest %d orig %d op %x' % (v[0], v[1] or 0, (v[2] or 0) & 0xffff, v[3] or 0, (v[4] or 0) & 0xffff, v[5] or 0))
        elif name == 'sissue': out.append('  ISSUE node %x prio %d height %d earliest %d orig %d op %x cycle %d' % (v[0], v[1] or 0, (v[2] or 0) & 0xffff, v[3] or 0, (v[4] or 0) & 0xffff, v[5] or 0, v[6] or 0))
    return out


def resolve(unit_text, addr):
    m = re.search(r'// ORIGINAL: 0x%08X (\S+)' % addr, unit_text)
    if not m: return None
    # a `// symbol` line in the marker block names the compiled symbol when the binding name differs
    for l in unit_text[m.end():m.end() + 6000].split('\n')[1:40]:
        if not l.startswith('//'): break
        ms = re.match(r'// symbol +(\S+)', l)
        if ms: return ms.group(1)
    return m.group(1)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('scratch'); ap.add_argument('unit', nargs='?'); ap.add_argument('func')
    ap.add_argument('--src'); ap.add_argument('--file'); ap.add_argument('--raw', action='store_true')
    ap.add_argument('--only', default='canon,int,fp,slots,sched')
    a = ap.parse_args()
    if a.file: src = os.path.abspath(a.file); unit = None
    else: unit = a.unit; src = os.path.abspath(a.src) if a.src else run5.R + '/' + unit
    fn = a.func
    if re.fullmatch(r'0x[0-9a-fA-F]+', fn):
        fn = resolve(open(src, errors='replace').read(), int(fn, 16))
        if not fn: raise SystemExit('no ORIGINAL marker for ' + a.func)
    only = a.only.split(',')
    log, obj, asm = run5.compile(a.scratch, cfg_text(fn, only, is_sp3(a.scratch)), src, unit=unit, tag='v5', fa=True)
    if a.raw: print(open(log).read()); return
    print('\n'.join(report(parse(log))))
    print('(log %s, listing %s)' % (log, asm))


if __name__ == '__main__':
    main()
