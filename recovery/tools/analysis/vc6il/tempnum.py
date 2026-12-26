#!/usr/bin/env python3
"""tempnum.py: where C2's symbol numbers come from, for one function (r107b round 3, 2026-11-27).

  uv run python tempnum.py <scratch> <unit> <0xADDR> [--src ALT.cpp] [--pairs]

C2 numbers symbols by position in per-function pools of 32 records (MAPPING.md section 6): every pool takes
its next chunk of 32 numbers from one counter when it runs out. This traces one function (through
../vc6trace, lane VC6TRACE_LANE) and prints
  - the chunk timeline (pool, first number), condensed;
  - the value-number temporaries (pool 15, created by the expression hash table, hash.c): the range made
    by the pass over the whole function before loop optimisation, the range made after the loops, and per loop (inner loops
    first, as the loop optimiser visits them) its blocks, depth and the numbers it created;
  - with --pairs: every two-register address pair (opord.py's hook) whose order depends on a temporary,
    with the phase/loop that created each operand, and the reorderings that would flip it: how many
    temporaries must be created before / after which point, phase by phase.
Run from anywhere; needs the traced toolchain (../vc6trace/build.sh <scratch> <lane>).
"""
import sys, os, re, subprocess, argparse, collections
HERE = os.path.dirname(os.path.abspath(__file__))
TR = os.environ.get('VC6TRACE_HOME', os.path.abspath(HERE + '/../vc6trace'))
sys.path.insert(0, TR)

POOLS = {0x107026dc: 'tree temps (kind 3/6)', 0x10702747: 'locals/params (4/5)', 0x1070277e: 'globals/statics (7/8)',
         0x107027ab: 'value numbers (pool 15)', 0x1078661e: 'kind 9-11'}
HOOKS = [
    "chunk 72c6 - [esp] [1079bc4c]",
    "vn 2798 - eax [1079bc74] [[eax+4]+1c] [esp+28] [esp+34]",
    "loop 44858 - esi [[esi+14]+6c] [[esi+18]+6c]",
    "loopend 44910 - esi",
    "gopt 19ac1 -",
    "fpass 2796e - [ecx+24]",
    "tup 27bb0 - [esi+8] [esi+10]",
    "adr 1676 - [esp+8] [[esp+c]+8] [[[esp+c]+14]+1c] [[[esp+c]+14]+4] [[esp+c]+c] [[[[esp+c]+14]]+18]:s [[esp+10]+8] [[[esp+10]+14]+1c] [[[esp+10]+14]+4] [[esp+10]+c] [[[[esp+10]+14]]+18]:s [esp+4]",
]

def key_of(n, skind):
    if skind == 3: return (n << 6) & 0xffff
    h = (n >> 16) ^ (n & 0xffff)
    return (((h & 0x7ff) << 5) ^ ((h << 5) >> 16)) & 0xffff

def run(S, unit, func, src, tag):
    if unit.endswith('.cpp') and not unit.startswith(('game/', 'libs/')):        # a probe file: func is its decorated name
        cmd = ['uv', 'run', 'python', TR + '/vc6trace.py', S, '--file', os.path.abspath(unit), func, '--tag', tag]
    else:
        cmd = ['uv', 'run', 'python', TR + '/vc6trace.py', S, unit, func, '--tag', tag]
        if src: cmd += ['--src', src]
    for h in HOOKS: cmd += ['--hook', h]
    subprocess.run(cmd, capture_output=True, text=True, cwd=TR, env=dict(os.environ, VC6TRACE_LANE=os.environ.get('VC6TRACE_LANE', '25')))
    return os.path.join(S, 'trace', tag + '.log')

def vals(l):
    out = []; rest = l.split(' esp=', 1)[1].split(' ', 1) if ' esp=' in l else []
    for m in re.finditer(r' \S+?=([0-9a-f?]+)(?:"([^"]*)")?', ' ' + rest[1] if len(rest) > 1 else ''):
        out.append(m.group(2) if m.group(2) is not None else (None if m.group(1) == '?' else int(m.group(1), 16)))
    return out

def parse(log):
    chunks = []; vn = []; loops = []; adr = collections.OrderedDict(); stack = []; phase = 'early'; done = False
    base_line = [None]; cur_line = [None]; lines = {}
    for l in open(log, errors='replace'):
        if not l.startswith('B '): continue
        name = l.split()[1]; v = vals(l)
        if name == 'chunk':
            if chunks and v[1] is not None and v[1] < chunks[-1][0]: done = True     # the next function's pools
            if not done: chunks.append((v[1], POOLS.get(v[0], hex(v[0] or 0))))
        elif name == 'gopt': pass
        elif name == 'fpass': base_line[0] = v[0]
        elif name == 'tup':
            # a tuple of the first pass; byte +9 bit 0 marks a statement start whose source line is the
            # function's line (+0x24) plus the word at +0x10 (the /FAsc emitter's reading, 0x1078c216)
            if v[0] is not None and (v[0] >> 8) & 1 and v[1] is not None and base_line[0] is not None:
                cur_line[0] = base_line[0] + (v[1] & 0xffff)
        elif name == 'vn':
            if v[0] == v[1] and v[2] is not None:
                vn.append((v[2], phase if not stack else 'loop', stack[-1] if stack else None))
                if phase == 'early' and not stack: lines[v[2]] = cur_line[0]
        elif name == 'loop':
            phase = 'after the loops'
            L = dict(id=len(loops), blocks=((v[1] or 0) & 0xffff, (v[2] or 0) & 0xffff), depth=(v[1] or 0) >> 16, made=[])
            loops.append(L); stack.append(L['id'])
        elif name == 'loopend':
            if stack: stack.pop()
        elif name == 'adr' and len(v) >= 12 and v[2] is not None and v[7] is not None:
            A = (v[2], (v[3] or 0) & 0xff, v[5] or ''); B = (v[7], (v[8] or 0) & 0xff, v[10] or '')
            adr.setdefault((A, B), 0); adr[(A, B)] += 1
    for n, ph, lid in vn:
        if lid is not None: loops[lid]['made'].append(n)
    parse.lines = lines
    return chunks, vn, loops, adr

def where(n, vn, loops):
    for m, ph, lid in vn:
        if m == n:
            if lid is None: return ph + (' line %s' % parse.lines.get(n) if parse.lines.get(n) else '')
            L = loops[lid]; return 'loop %d (blocks %x-%x, depth %d)' % (lid, L['blocks'][0], L['blocks'][1], L['depth'])
    return 'not a value number (pool %s)' % ('locals' if n < 0x20 else '?')

def ildump_decorated(a):
    """the function's decorated name, from its ORIGINAL marker (unit) or the argument (probe)"""
    if not a.func.lower().startswith('0x'): return a.func
    sys.path.insert(0, os.path.abspath(HERE + '/../..')); import fe
    src = a.src or os.path.abspath(HERE + '/../../../../' + a.unit)
    r = fe.ident(open(src, errors='replace').read(), int(a.func, 16))
    return r[0] if r else None

def main():
    ap = argparse.ArgumentParser(); ap.add_argument('scratch'); ap.add_argument('unit'); ap.add_argument('func')
    ap.add_argument('--src'); ap.add_argument('--pairs', action='store_true'); ap.add_argument('--tag', default='tn')
    ap.add_argument('--lines', action='store_true', help='first-pass value numbers per source line')
    a = ap.parse_args(); S = os.path.abspath(a.scratch)
    chunks, vn, loops, adr = parse(run(S, a.unit, a.func, a.src, a.tag))
    print('chunk timeline (first number: pool), after the IL read:')
    row = []; prev = None
    for base, pool in chunks:
        if pool != prev: row.append('%x %s' % (base, pool)); prev = pool
        else: row[-1] = row[-1].split(' x')[0] + ' x%d' % (int(row[-1].split(' x')[1]) + 1 if ' x' in row[-1] else 2)
    print('  ' + '\n  '.join(row))
    for ph in ('early', 'after the loops'):
        ns = [n for n, p, lid in vn if p == ph and lid is None]
        if ns: print('value numbers, %s pass: %x..%x (%d)' % (ph, min(ns), max(ns), len(ns)))
    if a.lines:
        # the raw line is relative to a base that is not the source file's numbering; calibrate the first
        # statement line against the /FAsc listing (first source line with code after the signature)
        asm = os.path.join(S, 'trace', a.tag + '.asm'); first = None
        if os.path.exists(asm) and parse.lines:
            on = False; seen = []; sym = ildump_decorated(a); cur = None
            for l in open(asm, errors='replace'):
                if ' PROC NEAR' in l and (sym is None or l.startswith(sym + ' ')): on = True; continue
                if on and ' ENDP' in l: break
                if not on: continue
                m = re.match(r'; (\d+)\s+:', l)
                if m: cur = int(m.group(1)); continue
                if re.match(r'  [0-9a-f]{5}\t', l) and cur is not None and (not seen or seen[-1] != cur): seen.append(cur)
        raw = sorted(set(v for v in parse.lines.values() if v is not None))
        off = 0
        if raw and seen:
            # the offset that puts the most statement lines on listing lines that carry code
            L = set(seen); cands = collections.Counter(l - r for r in raw for l in seen)
            off = max(cands, key=lambda o: (sum((r + o) in L for r in raw), -abs(o - (seen[0] - raw[0]))))
        for k in parse.lines:
            if parse.lines[k] is not None: parse.lines[k] += off
        print('first-pass value numbers by source line (statement order; calibrated by %+d):' % off)
        prev = None; start = None; last = None
        for n in sorted(parse.lines):
            ln = parse.lines[n]
            if ln != prev:
                if prev is not None or start is not None: print('  line %-6s %x..%x' % (prev, start, last))
                prev = ln; start = n
            last = n
        if start is not None: print('  line %-6s %x..%x' % (prev, start, last))
    print('loops in the order the loop optimiser visits them (inner first):')
    for L in loops:
        m = L['made']
        print('  loop %-3d blocks %3x-%-3x depth %d  %s' % (L['id'], L['blocks'][0], L['blocks'][1], L['depth'],
              ('%x..%x (%d)' % (min(m), max(m), len(m))) if m else 'none'))
    if not a.pairs: return
    print('two-register address pairs with a temporary (base = larger key):')
    for (A, B), c in adr.items():
        if 3 not in (A[1], B[1]): continue
        hi, lo = (A, B) if key_of(A[0], A[1]) >= key_of(B[0], B[1]) else (B, A)
        print('  base %s n=%x [%s]   index %s n=%x [%s]' % ('tmp' if hi[1] == 3 else hi[2] or 'k%x' % hi[1], hi[0], where(hi[0], vn, loops) if hi[1] == 3 else 'variable',
              'tmp' if lo[1] == 3 else lo[2] or 'k%x' % lo[1], lo[0], where(lo[0], vn, loops) if lo[1] == 3 else 'variable'))

if __name__ == '__main__':
    main()
