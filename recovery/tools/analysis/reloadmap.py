#!/usr/bin/env python3
"""reloadmap.py <unit> <addr> [--src ALT.cpp] [--trace SCRATCH] [--all] [--json OUT]

Reload pieces of one function, image against ours (BACKEND 57), and the first piece that differs.

(a) From each side's code (the image span and our COMDAT, both through fe's disassembler) it lists every
    frame-slot reload group a split range leaves behind:
      E  an edge block: a block that holds only `mov r32,[ebp+-k]` loads (and maybe a closing `jmp`);
         its load set, in emission order (= ascending piece id), and the join it falls or jumps into;
      T  an arm-tail run: the loads that close a block ending in an unconditional `jmp` or falling into a
         label (end-of-predecessor reloads of a one-successor block);
      U  a first-use load whose register is read at least twice before it is redefined in its block
         (a piece that starts inside a block; single-use loads are ordinary memory reads and are skipped).
    Image slots are mapped to ours through the aligned rows (most frequent pairing, as slotmap.py).
(b) With --trace (vc6trace scratch dir, built with build.sh; lane VC6TRACE_LANE) it also traces our compile:
    our slot -> variable names from the /FAsc listing, the source line of each our group, the compiler's own
    edge-reload sets per join block, and for every variable in the first difference its candidates' serving
    rows (pass, priority, benefit, refs, register) and their per-block weights in the last weight pass that
    mentions them (n_b, depth factor, the operand weights of 3.2).
(c) The groups are aligned by the fe row alignment (an image group pairs with the our group whose first
    instruction aligns within --near rows) and the report lists, in image order, the FIRST structural
    difference (a group in one side only, an E against a T/U, a different slot set) and separately the first
    register difference of otherwise equal groups. --all prints every group pair.

Screen only (fe masks relocations; global reloads `mov r,[<r>]` are not slot-identified and are skipped).
"""
import sys, os, re, json, argparse, collections, subprocess, glob
H = os.path.dirname(os.path.abspath(__file__))
T = os.path.dirname(H)
sys.path.insert(0, T)
os.chdir(os.path.dirname(os.path.dirname(T)))
import fe

LOAD = re.compile(r'^mov (e(?:ax|bx|cx|dx|si|di)), dword ptr \[ebp ([-+]) (0x[0-9a-f]+|\d+)\]$')
SLOT = re.compile(r'ebp ([-+]) (0x[0-9a-f]+|\d+)\]')
REGS = {'eax': ('eax', 'ax', 'al', 'ah'), 'ebx': ('ebx', 'bx', 'bl', 'bh'), 'ecx': ('ecx', 'cx', 'cl', 'ch'),
        'edx': ('edx', 'dx', 'dl', 'dh'), 'esi': ('esi', 'si'), 'edi': ('edi', 'di')}

def slot_of(m): return int(m.group(3), 0) * (1 if m.group(2) == '+' else -1)

def blocks(rows):
    """rows: [(off, text, size, tgt)] -> list of (start index, end index exclusive)."""
    offs = {r[0]: i for i, r in enumerate(rows)}
    lead = {0}
    for i, r in enumerate(rows):
        t = r[1]
        if t.startswith('j') or t.startswith('ret'):
            if i + 1 < len(rows): lead.add(i + 1)
            if r[3] is not None and r[3] in offs: lead.add(offs[r[3]])
    ls = sorted(lead)
    return [(a, (ls[k + 1] if k + 1 < len(ls) else len(rows))) for k, a in enumerate(ls)], {offs[r[3]] for r in rows if r[3] is not None and r[3] in offs}

def reads(text, reg):
    """does an instruction read reg (or a sub-register)? (writes of a plain `mov reg, ..` are not reads)"""
    names = REGS[reg]
    mn, _, ops = text.partition(' ')
    parts = [p.strip() for p in ops.split(',')] if ops else []
    toks = lambda s: set(re.findall(r'[a-z]+', s))
    if not parts: return False
    dst, src = parts[0], parts[1:]
    if any(toks(s) & set(names) for s in src): return True
    if '[' in dst and toks(dst) & set(names): return True       # address register
    if toks(dst) & set(names) and mn not in ('mov', 'lea', 'movsx', 'movzx', 'pop', 'xor', 'sete', 'setne', 'sbb'):
        return True                                               # read-modify-write
    if mn in ('xor', 'sbb') and len(parts) == 2 and parts[0] != parts[1] and toks(dst) & set(names): return True
    if mn in ('push', 'test', 'cmp', 'inc', 'dec', 'neg', 'not') and toks(ops) & set(names): return True
    return False

def writes(text, reg):
    mn, _, ops = text.partition(' ')
    if not ops: return mn == 'call' and reg in ('eax', 'ecx', 'edx')
    if mn == 'call': return reg in ('eax', 'ecx', 'edx')
    d = ops.split(',')[0].strip()
    return '[' not in d and bool(set(re.findall(r'[a-z]+', d)) & set(REGS[reg])) and mn not in ('cmp', 'test', 'push')

def groups(rows):
    """-> list of dict(kind, i0, loads=[(reg, slot)], join)"""
    bl, targets = blocks(rows)
    out = []
    starts = {a for a, b in bl}
    for a, b in bl:
        ins = rows[a:b]
        lds = [LOAD.match(r[1]) for r in ins]
        body = [k for k, r in enumerate(ins) if not (lds[k] or (k == len(ins) - 1 and r[1].startswith('jmp')))]
        if not body and any(lds):
            last = ins[-1]
            join = last[3] if last[1].startswith('jmp') else (rows[b][0] if b < len(rows) else None)
            out.append(dict(kind='E', i0=a, loads=[(m.group(1), slot_of(m)) for m in lds if m], join=join))
            continue
        # arm tail: trailing loads before an unconditional jmp, or before a fall into a jump target
        end = b
        ends_jmp = ins[-1][1].startswith('jmp')
        if ends_jmp: end = b - 1
        falls = (not ends_jmp) and b < len(rows) and b in targets and not ins[-1][1].startswith(('j', 'ret'))
        tail = []
        if ends_jmp or falls:
            k = end - 1
            while k >= a and LOAD.match(rows[k][1]): tail.append(k); k -= 1
            if k < a: tail = []          # whole block (handled as E above)
        tail = sorted(tail)
        if tail:
            out.append(dict(kind='T', i0=tail[0], loads=[(LOAD.match(rows[k][1]).group(1), slot_of(LOAD.match(rows[k][1]))) for k in tail],
                            join=(ins[-1][3] if ends_jmp else rows[b][0])))
        for k in range(a, end):
            if k in tail: continue
            m = LOAD.match(rows[k][1])
            if not m: continue
            reg = m.group(1); n = 0
            for j in range(k + 1, b):
                t = rows[j][1]
                if reads(t, reg): n += 1
                if writes(t, reg): break
            if n >= 2:
                out.append(dict(kind='U', i0=k, loads=[(reg, slot_of(m))], join=None))
    out.sort(key=lambda g: g['i0'])
    # an edge block that falls into another edge block delivers both sets to the final join (BACKEND 57:
    # the cross-jumped shared tail); give each E its full delivered set
    byoff = {rows[g['i0']][0]: g for g in out if g['kind'] == 'E'}
    for g in out:
        if g['kind'] != 'E': continue
        full = list(g['loads']); j = g['join']; seen = set()
        while j in byoff and j not in seen:
            seen.add(j); h = byoff[j]; full += h['loads']; j = h['join']
        g['full'] = full; g['final'] = j
    return out

def slotpairs(rows):
    pairs = collections.defaultdict(collections.Counter)
    for k, o, c in rows:
        if o is None or c is None: continue
        ma = SLOT.findall(o[1]); mb = SLOT.findall(c[1])
        if len(ma) == 1 and len(mb) == 1:
            x = int(ma[0][1], 0) * (1 if ma[0][0] == '+' else -1); y = int(mb[0][1], 0) * (1 if mb[0][0] == '+' else -1)
            pairs[x][y] += 1
    out = {x: c.most_common(1)[0][0] for x, c in pairs.items()}
    for x in list(out):
        if x > 0: out[x] = x            # parameter homes are fixed
    return out

opsym = {}   # our offset -> the frame symbol the listing names in that instruction

def listing_info(asm, sym):
    """our offset -> source line, our slot -> names, from the traced /FAsc listing."""
    names = collections.defaultdict(list); line = {}; cur = None; inside = False; opsym.clear()
    for l in open(asm, errors='replace'):
        if not inside and ' ENDP' in l: names.clear(); continue
        m = re.match(r'^(_\w+?)\$\d* = (-?\d+)', l)
        if m and not inside:
            if m.group(1) not in names[int(m.group(2))]: names[int(m.group(2))].append(m.group(1))
            continue
        if l.startswith(sym + ' PROC'): inside = True; continue
        if inside and l.startswith(sym + ' ENDP'): break
        if not inside: continue
        m = re.match(r'^; (\d+)\s*:', l)
        if m: cur = int(m.group(1)); continue
        m = re.match(r'^  ([0-9a-f]{5})\t', l)
        if m:
            o = int(m.group(1), 16)
            if cur is not None: line[o] = cur
            ms = re.search(r'PTR (_\w+?)\$\d*\[ebp\]|PTR (-?\d+)\+\[ebp\]', l)
            if ms: opsym[o] = ms.group(1) or ('tmp%s' % ms.group(2))
    return names, line

def trace(scratch, unit, addr, src):
    cmd = ['uv', 'run', 'python', os.path.join(H, 'vc6trace', 'vc6trace.py'), scratch, unit, '0x%08X' % addr]
    if src: cmd += ['--src', src]
    before = set(glob.glob(scratch + '/trace/*.asm'))
    out = subprocess.run(cmd, capture_output=True, text=True, cwd=fe.R).stdout
    m = re.search(r'^listing: (\S+)', out, re.M)
    asm = m.group(1) if m else max(glob.glob(scratch + '/trace/*.asm'), key=os.path.getmtime)
    return out, asm

def cand_rows(dump, name):
    rows = []; sec = False
    for l in dump.splitlines():
        if l.startswith('== serving order'): sec = True; continue
        if sec and l.startswith('=='): sec = False
        if sec:
            m = re.match(r'^  (\d+)\s+(%s#[0-9a-f]+)\s+(-?\d+)\s+(-?\d+)\s+(\d+)\s+([0-9a-f]+)\s+(.*)$' % re.escape(name), l)
            if m: rows.append('pass %s %s priority %s benefit %s refs %s key %s -> %s' % (m.group(1), m.group(2), m.group(3), m.group(4), m.group(5), m.group(6), m.group(7).split('|')[0].strip()))
    return rows

def weights(dump, name):
    """last weight pass that mentions the name: per block, n_b, factor and operand weights."""
    passes = re.split(r'^== register class \d+: weight pass (\d+) ==$', dump, flags=re.M)
    best = None; pat = re.compile(r'^    %s#[0-9a-f]+\s+refs' % re.escape(name), re.M)
    for k in range(1, len(passes), 2):
        if pat.search(passes[k + 1]): best = (passes[k], passes[k + 1])
    if not best: return []
    out = ['weight pass %s:' % best[0]]; blk = None
    for l in best[1].splitlines():
        if l.startswith(' block '): blk = re.sub(r' \([0-9a-f]+\)', '', l.strip()); continue
        if l.startswith('=='): break
        if re.match(r'^    [+-]? ?%s#' % re.escape(name), l): out.append('  %-44s | %s' % (blk or '', l.strip()))
    return out

def block_lines(dump):
    bl = collections.defaultdict(set)
    for m in re.finditer(r'blk (\d+) @[0-9a-f]+ \(line (\d+)\)', dump): bl[int(m.group(1))].add(int(m.group(2)))
    return bl

def pieces_near(dump, name, ln, bl, span=12):
    """piece ids of name referenced (in any weight pass) in a block whose code is within span lines of ln."""
    out = collections.OrderedDict(); blk = None
    for l in dump.splitlines():
        if l.startswith(' block '): blk = int(l.split()[1]); continue
        m = re.match(r'^    (%s#[0-9a-f]+)\s+refs' % re.escape(name), l)
        if m and blk is not None and any(abs(x - ln) <= span for x in bl.get(blk, ())):
            out.setdefault(m.group(1), []).append('block %d (lines %s): %s' % (blk, ','.join(map(str, sorted(bl[blk]))), l.strip()))
    return out

def piece_weights(dump, pid):
    """the weight pass that served piece pid: its per-block operand weights and priority updates."""
    passes = re.split(r'^== register class \d+: weight pass (\d+) ==$', dump, flags=re.M)
    pat = re.compile(r'^    [+-]? ?%s\s' % re.escape(pid), re.M); best = None
    for k in range(1, len(passes), 2):
        if pat.search(passes[k + 1]): best = (passes[k], passes[k + 1])
    if not best: return []
    out = ['%s, weight pass %s:' % (pid, best[0])]; blk = None
    for l in best[1].splitlines():
        if l.startswith(' block '): blk = re.sub(r' \([0-9a-f]+\)', '', l.strip()); continue
        if pat.match(l): out.append('  %-40s | %s' % (blk or '', l.strip()))
    return out

def slot_members(dump):
    out = collections.defaultdict(list); sec = False
    for l in dump.splitlines():
        if l.startswith('== slot membership'): sec = True; continue
        if sec and (l.startswith('==') or not l.strip()): sec = False; continue
        if sec:
            m = re.match(r'^  slot \d+\s+offset (\d+)\s+(.*)$', l)
            if m:
                for t in m.group(2).split():
                    n = re.sub(r'\(\d+\)$', '', t.lstrip('*'))
                    out[-int(m.group(1))].append(re.sub(r'^sym', 'tmp', n))
    return out

def edge_sets(dump):
    m = re.search(r'edge reloads at joins[^\n]*\n((?:    block[^\n]*\n)*)', dump)
    return m.group(1).rstrip().splitlines() if m else []

def exact_syms(g, rows):
    out = []
    for idx in range(g['i0'], min(g['i0'] + 12, len(rows))):
        if LOAD.match(rows[idx][1]): out.append(opsym.get(rows[idx][0]))
        elif not rows[idx][1].startswith('jmp'): break
    return out

def fmt(g, rows, names=None, line=None, smap=None):
    if g is None: return '-'
    off = rows[g['i0']][0]
    ls = []
    exact = []
    if names is not None and smap is None:      # our side: the listing's own symbol of each load
        k = g['i0']; seen = 0
        for idx in range(k, min(k + 12, len(rows))):
            if LOAD.match(rows[idx][1]) and rows[idx][0] in opsym: exact.append(opsym[rows[idx][0]])
            elif not LOAD.match(rows[idx][1]) and not rows[idx][1].startswith('jmp'): break
    for i_, (r, s) in enumerate(g.get('full', g['loads'])):
        n = ''
        if i_ < len(exact): n = exact[i_]
        elif names is not None:
            ys = smap.get(s, s) if smap is not None else s
            n = '/'.join(names.get(ys, [])) or ''
        ls.append('%s<-[%s%s]%s' % (r, 'ebp-0x%x' % -s if s < 0 else 'ebp+0x%x' % s, '', (' ' + n) if n else ''))
    j = (' join +0x%x' % g.get('final', g['join'])) if g['join'] is not None else ''
    if len(g.get('full', ())) > len(g['loads']): j += ' (chained)'
    ln = (' L%d' % line[off]) if line and off in line else ''
    return '%s +0x%x%s {%s}%s' % (g['kind'], off, ln, ', '.join(ls), j)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('--src'); ap.add_argument('--trace')
    ap.add_argument('--all', action='store_true'); ap.add_argument('--near', type=int, default=6); ap.add_argument('--json'); ap.add_argument('--edges', action='store_true', help="print the tracer's edge-reload sets")
    ap.add_argument('--win', help='image address windows lo-hi[,lo-hi] (hex): report the first difference per window')
    ap.add_argument('--line', help='our source line windows lo-hi[,lo-hi] (needs --trace)')
    ap.add_argument('--pfx', default=fe.PFX)
    a = ap.parse_args()
    unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    addr = int(a.addr, 16)
    srcpath = os.path.abspath(a.src) if a.src else fe.R + '/' + unit
    text = open(srcpath, encoding='latin-1').read()
    m = re.search(r'// ORIGINAL: 0x%08X [^\n]*\n((?://(?! ORIGINAL)[^\n]*\n)*)' % addr, text)
    cu = unit
    if m:
        mc = re.search(r'// compile_context (\S+)', m.group(1))
        if mc and not a.src: cu = mc.group(1)
    c, err = fe.compile_unit(cu, fe.R + '/' + cu if cu != unit else srcpath, a.pfx)
    if c is None: print('COMPILE FAIL'); print(err); raise SystemExit(2)
    r = fe.evaluate(c, text, addr)
    if 'error' in r: print(r['error']); raise SystemExit(2)
    rows = r['rows']
    O = [x[1] for x in rows if x[1] is not None]; C = [x[2] for x in rows if x[2] is not None]
    gi = groups(O); go = groups(C)
    smap = slotpairs(rows)
    # aligned position of each image / our instruction index
    oi = {x[0]: k for k, x in enumerate(O)}; ci = {x[0]: k for k, x in enumerate(C)}
    a2b = {}; pos_o = {}; pos_c = {}
    for p, (k, o, c_) in enumerate(rows):
        if o is not None: pos_o[oi[o[0]]] = p
        if c_ is not None: pos_c[ci[c_[0]]] = p
    names = line = None; dump = ''
    if a.trace:
        dump, asm = trace(a.trace, unit, addr, a.src)
        names, line = listing_info(asm, r['sym'])
    # pair groups by aligned row position
    used = set(); pairs = []
    for g in gi:
        p = pos_o[g['i0']]; best = None
        gs = {smap.get(x, x) for _, x in g.get('full', g['loads'])}
        for k, h in enumerate(go):
            if k in used: continue
            d = abs(pos_c[h['i0']] - p)
            if d > a.near or h['kind'] != g['kind'] and (h['kind'] == 'U') != (g['kind'] == 'U'): continue
            ov = len(gs & {x for _, x in h.get('full', h['loads'])})
            if best is None or (-ov, d) < best[0]: best = ((-ov, d), k)
        if best: used.add(best[1]); pairs.append((p, g, go[best[1]]))
        else: pairs.append((p, g, None))
    for k, h in enumerate(go):
        if k not in used: pairs.append((pos_c[h['i0']], None, h))
    pairs.sort(key=lambda x: x[0])
    nxt = [None] * (len(rows) + 1)
    for p_ in range(len(rows) - 1, -1, -1):
        nxt[p_] = rows[p_][1][0] if rows[p_][1] is not None else nxt[p_ + 1]
    def ln_(x):
        if x[2] is not None: return line.get(C[x[2]['i0']][0])
        for q in range(x[0], len(rows)):
            if rows[q][2] is not None and rows[q][2][0] in line: return line[rows[q][2][0]]
    wins = [('win', w) for w in (a.win.split(',') if a.win else [])] + [('line', w) for w in (a.line.split(',') if a.line else [])]
    print('reloadmap %s %s: image groups %d (E %d T %d U %d), ours %d (E %d T %d U %d); fe diff %d'
          % (r['sym'], a.addr, len(gi), *[sum(1 for g in gi if g['kind'] == k) for k in 'ETU'],
             len(go), *[sum(1 for g in go if g['kind'] == k) for k in 'ETU'], r['diff']))
    for wk, w in (wins or [(None, None)]):
        sel = pairs
        if wk == 'win':
            lo_, hi_ = [int(x, 16) - r['lo'] for x in w.split('-')]
            sel = [x for x in pairs if nxt[x[0]] is not None and lo_ <= nxt[x[0]] <= hi_]
        elif wk == 'line':
            if line is None: print('--line needs --trace'); continue
            l0, l1 = [int(x) for x in w.split('-')]
            sel = [x for x in pairs if l0 <= (ln_(x) or -1) <= l1]
        if wk: print('== window %s %s: %d group pairs' % (wk, w, len(sel)))
        first_s = first_r = None; lines = []
        for p, g, h in sel:
            what = ''
            if g is None: what = 'ours only'
            elif h is None: what = 'image only'
            elif g['kind'] != h['kind']: what = 'kind %s -> %s' % (g['kind'], h['kind'])
            elif [smap.get(s, s) for _, s in g.get('full', g['loads'])] != [s for _, s in h.get('full', h['loads'])]: what = 'slot set'
            elif [x for x, _ in g.get('full', g['loads'])] != [x for x, _ in h.get('full', h['loads'])]: what = 'register'
            tag = '  ' if not what else ('R ' if what == 'register' else '!!')
            lines.append('%s %-12s img %-60s | ours %s' % (tag, what, fmt(g, O, names, None, smap), fmt(h, C, names, line)))
            if what and what != 'register' and first_s is None: first_s = (what, g, h)
            if what == 'register' and first_r is None: first_r = (what, g, h)
        if a.all:
            for l in lines: print(l)
        for title, f in (('FIRST STRUCTURAL difference', first_s), ('first register difference', first_r)):
            if not f: print('%s: none' % title); continue
            what, g, h = f
            print('%s (%s):\n  image %s\n  ours  %s' % (title, what, fmt(g, O, names, None, smap), fmt(h, C, names, line)))
            if names is not None:
                vs = []
                regs = collections.defaultdict(set)
                if h is not None:
                    ex = exact_syms(h, C)
                    sm = slot_members(dump)
                    for (rg, sl), n in zip(h.get('full', h['loads']), ex):
                        if n and not n.startswith('tmp'): vs.append(n); regs[n].add(rg)
                        elif n:
                            for m_ in sm.get(sl, []):
                                if m_.startswith('tmp'): vs.append(m_); regs[m_].add(rg)
                if g is not None and h is None:
                    for _, sl in g.get('full', g['loads']):
                        vs += names.get(smap.get(sl, sl), [])
                for n in dict.fromkeys(vs):
                    cr = cand_rows(dump, n)
                    if not cr: continue
                    sel_ = [l for l in cr if regs.get(n) and l.split('->')[1].split()[0] in regs[n]]
                    print('  candidate %s%s:' % (n, (' (pieces that got %s, the register of our reload)' % '/'.join(sorted(regs[n]))) if sel_ else ' (all pieces)'))
                    for l in (sel_ or cr): print('    ' + l)
                    for l in sel_[:3]:
                        pid = l.split()[2]
                        for w_ in piece_weights(dump, pid)[:24]: print('      ' + w_)
    if names is not None and a.edges:
        es = edge_sets(dump)
        if es: print('compiler edge-reload sets (ours, ascending piece id):'); [print('  ' + l.strip()) for l in es[:30]]
    if a.json:
        json.dump(dict(sym=r['sym'], image=[dict(g, off=O[g['i0']][0]) for g in gi], ours=[dict(h, off=C[h['i0']][0]) for h in go],
                       slotmap=smap), open(a.json, 'w'), indent=1)

if __name__ == '__main__':
    main()
