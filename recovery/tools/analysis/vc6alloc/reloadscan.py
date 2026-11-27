#!/usr/bin/env python3
"""reloadscan.py CORPUS_DIR [--split train|test|all] [--dump CLASS] [--addr A,..]
Cached-load kill rules (v6, 2026-11-27, r93e; probes probes/s_cache*.spec) measured on the exact corpus.

Inside each straight-line block of our /FAsc listing (exact functions only, so ours = the image), every read of a
non-frame memory operand that an earlier access in the block already touched (same width, same address: same
symbol / displacement and the same register *versions*) is a reload.  Each reload is explained or not by the kill
rules below, applied to the instructions between the two accesses:

  FULL (probe-confirmed): a call kills everything.  An address is SYMBOL-based (`sym+K`, `sym[r*k]`) or
  POINTER-based (`[reg+K]` with no symbol).  A symbol-based address is killed by a store to a pointer-based
  address and by a store to the same symbol unless both are constant offsets that do not overlap; stores to other
  symbols do not kill it.  A pointer-based address is killed by every memory store (frame stores excluded).
  CALLS: only calls kill.  ANY: calls and every non-frame store kill.

The reverse error (a read the rule says is killed but the listing does not repeat) cannot be seen in a listing;
it is a named local in the source.  Reported per rule: reloads explained (a kill lies between), reloads after the
first value's register was overwritten (no register: an allocation question, not CSE), and unexplained ones.
Split: unit name crc32 % 5 == 0 is held-out, as in candform.py.
"""
import sys, os, re, pickle, glob, zlib, argparse, collections
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
sys.path.insert(0, os.path.dirname(H))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)))
import fe
import candset

REGS32 = ['eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp', 'esp']
SUB = {'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'cl': 'ecx', 'ch': 'ecx', 'cx': 'ecx', 'dl': 'edx', 'dh': 'edx',
       'dx': 'edx', 'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'si': 'esi', 'di': 'edi'}
for r in REGS32:
    SUB[r] = r
MEM = re.compile(r'(BYTE|WORD|DWORD|QWORD|TBYTE) PTR (\S*?)(\[[^\]]*\])?(?=,|$|\s)')
NOWRITE = {'cmp', 'test', 'push', 'bt', 'fld', 'fild', 'fcom', 'fcomp', 'fadd', 'fsub', 'fmul', 'fdiv', 'fsubr',
           'fdivr', 'ficom', 'fiadd', 'fimul', 'fisub', 'fidiv'}
STOREONLY = {'mov', 'fstp', 'fst', 'fistp', 'fist', 'movsx', 'movzx', 'lea', 'pop'} | {
    'set' + c for c in ('e', 'ne', 'l', 'le', 'g', 'ge', 'b', 'be', 'a', 'ae', 's', 'ns', 'z', 'nz')}
JUMP = re.compile(r'^(j\w+|ret|jmp)\b')


def regs_in(s):
    return [SUB[x] for x in re.findall(r'\b(e?[a-d]x|[a-d][lh]|e?si|e?di|ebp|esp)\b', s) if x in SUB]


def parse_ins(t):
    m = re.match(r'(\w+)\s*(.*)$', t)
    if not m:
        return None, []
    return m.group(1), [o.strip() for o in re.split(r',\s*(?![^\[]*\])', m.group(2))] if m.group(2) else []


def mem_of(op):
    m = MEM.search(op)
    if not m:
        return None
    width, sym, br = m.group(1), m.group(2), m.group(3) or ''
    if sym.startswith('_') and sym.endswith('$') or '$[' in op or 'ebp' in br or 'esp' in br:
        return ('frame',)
    if sym.startswith('FLAT:') or sym.startswith('OFFSET'):
        return None
    disp = 0
    m2 = re.match(r'(.*?)\+(\d+)$', sym)
    if m2:
        sym, disp = m2.group(1), int(m2.group(2))
    rs = regs_in(br)
    m3 = re.search(r'([+-])(\d+)\]', br)
    if m3:
        disp += int(m3.group(2)) * (1 if m3.group(1) == '+' else -1)
    idx = re.search(r'\*\d', br) is not None
    w = {'BYTE': 1, 'WORD': 2, 'DWORD': 4, 'QWORD': 8, 'TBYTE': 10}[width]
    return (sym or None, tuple(rs), disp, w, idx, br)


def blocks(items, labels=()):
    starts = set(labels)
    cur = []
    for off, line, t in items:
        if off in starts and cur:
            yield cur
            cur = []
        cur.append((off, line, t))
        if JUMP.match(t):
            yield cur
            cur = []
    if cur:
        yield cur


def kills(rule, a, store):
    """does a store to address `store` kill address `a`?"""
    if rule == 'CALLS':
        return False
    if rule == 'ANY':
        return True
    asym, ssym = a[0], store[0]
    if asym is None:          # pointer-based: every store kills
        return True
    if ssym is None:          # store through a pointer kills symbol-based reads
        return True
    if asym != ssym:
        return False
    if a[1] or store[1]:      # same symbol, a register in either address
        return True
    return not (a[2] + a[3] <= store[2] or store[2] + store[3] <= a[2])


def scan(items, rule, out, fname, labels=()):
    for blk in blocks(items, labels):
        ver = collections.Counter()
        seen = {}   # key -> (index, reg holding the value or None, value version, killed_by)
        for i, (off, line, t) in enumerate(blk):
            op, ops = parse_ins(t)
            if op is None:
                continue
            if op == 'call':
                for k in list(seen):
                    seen[k][3] = seen[k][3] or 'call'
                for r in ('eax', 'ecx', 'edx'):
                    ver[r] += 1
                continue
            mems = [(j, mem_of(o)) for j, o in enumerate(ops)]
            mems = [(j, m) for j, m in mems if m and m[0] != 'frame']
            if op == 'lea' or (op.startswith('f') and not op.startswith(('fst', 'fist'))):
                mems = []      # x87 reads are not register CSEs
            writes_mem = bool(mems) and mems[0][0] == 0 and op not in NOWRITE
            for j, m in mems:
                key = (m[0], tuple((r, ver[r]) for r in m[1]), m[2], m[3])
                is_read = j > 0 or op not in STOREONLY or op in ('movsx', 'movzx')
                if not is_read:
                    continue
                if key in seen:
                    _, reg, rv, kb = seen[key]
                    lost = reg is not None and ver[reg] != rv
                    cls = ('explained:' + kb) if kb else ('lost' if lost else 'unexplained')
                    out[cls].append((fname, off, line, t))
                dst = SUB.get(ops[0]) if j > 0 and op in ('mov', 'movsx', 'movzx') else None
                seen[key] = [i, dst, ver[dst] + 1 if dst else 0, None]
            if writes_mem:
                j, m = mems[0]
                skey = (m[0], tuple((r, ver[r]) for r in m[1]), m[2], m[3])
                for k in list(seen):
                    if k == skey:
                        continue
                    if kills(rule, (k[0], k[1], k[2], k[3]), (m[0], m[1], m[2], m[3])):
                        seen[k][3] = seen[k][3] or ('store-ptr' if m[0] is None else 'store-sym')
                src = SUB.get(ops[1]) if len(ops) > 1 and op == 'mov' else None
                seen[skey] = [i, src, ver[src] if src else 0, None]
            # register definitions
            if ops and op not in ('cmp', 'test', 'push') and not (ops[0].startswith(('BYTE', 'WORD', 'DWORD'))):
                r = SUB.get(ops[0])
                if r:
                    ver[r] += 1
            if op in ('cdq', 'idiv', 'div', 'mul') or (op == 'imul' and len(ops) == 1):
                ver['edx'] += 1
                ver['eax'] += 1
            if op.startswith('rep') or op in ('stosd', 'movsd', 'stosb', 'movsb'):
                for k in list(seen):
                    seen[k][3] = seen[k][3] or 'string'
                for r in ('ecx', 'edi', 'esi'):
                    ver[r] += 1


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('corpus')
    ap.add_argument('--split', default='all')
    ap.add_argument('--dump')
    ap.add_argument('--addr')
    ap.add_argument('--rules', default='FULL,CALLS,ANY')
    a = ap.parse_args()
    addrs = set(int(x, 16) for x in a.addr.split(',')) if a.addr else None
    funcs = []
    for p in sorted(glob.glob(os.path.join(a.corpus, '*.pkl'))):
        d = pickle.load(open(p, 'rb'))
        unit = os.path.basename(p)[:-4].replace('__', '/')
        if '/caviar/' in unit or '/vox' in unit:      # MSVC 5 units
            continue
        text = open(fe.R + '/' + unit, encoding='latin-1').read() if os.path.exists(fe.R + '/' + unit) else ''
        asm = candset.asm_markers(text) if text else set()
        for addr, v in d.items():
            if addrs is not None:
                if addr not in addrs:
                    continue
            elif not v.get('exact') or not v.get('cod'):
                continue
            items = v['cod'][0]
            if addr in asm:
                continue
            held = zlib.crc32(v['sym'].encode()) % 5 == 0
            if a.split == 'train' and held or a.split == 'test' and not held:
                continue
            funcs.append((v['sym'], items, set(v['cod'][1].values())))
    print('functions', len(funcs))
    for rule in a.rules.split(','):
        out = collections.defaultdict(list)
        for sym, items, labs in funcs:
            scan(items, rule, out, sym, labs)
        tot = sum(len(v) for v in out.values())
        expl = sum(len(v) for k, v in out.items() if k.startswith('explained'))
        print('%-6s reloads %5d  explained %5d (%.1f%%)  lost-register %4d  unexplained %4d' % (
            rule, tot, expl, 100.0 * expl / max(tot, 1), len(out['lost']), len(out['unexplained'])),
            ' '.join('%s=%d' % (k, len(v)) for k, v in sorted(out.items()) if k.startswith('explained')))
        if a.dump and rule == a.rules.split(',')[0]:
            for x in out[a.dump][:60]:
                print('   ', x)


if __name__ == '__main__':
    main()
