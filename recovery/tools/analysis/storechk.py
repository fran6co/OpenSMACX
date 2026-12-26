#!/usr/bin/env python3
"""storechk.py: one-sided store / read screen. A store VC6 keeps in the image but drops in ours means the
variable is live in the original after that point (a read our source lacks, or another scope /
address-taken status): config_game 0x589D30 keeps `special_b = 0` at 0x58B375 that ours drops as dead.
A store only ours has can be an invented statement (communicate's `-1` store, 4.0zo). For every
marker this pairs the memory accesses of both sides along fe's alignment and lists the ones present
on one side only.

  storechk.py UNIT ADDR[,ADDR] [--src ALT] [--all] [--v]   one unit, chosen markers
  storechk.py --tree [unit ...] [--json F] [--all]           every marker of every unit (exact ones too)

Accesses come from argchk's forward pass (frame slots entry-relative, so esp and ebp frames compare;
stored value sources `#K`, `p<n>`, `G..`, `R(..)`; field bases through their sources; our globals
resolved as relchk does). Each memory operand is a read (R), a store (W) or both (RW: `add [m],r`).
Equal fe rows pair their accesses directly and vote the slot map (image slot -> our slot). Inside each
differing region (fe hunks joined across fewer than JOIN equal rows) the remaining accesses pair in
passes: same location (slots through the map) and value; same location; for slots the same strong
value at another slot (allocation: the variable lives elsewhere); for fields of an unknown base the
same displacement and width. What is left is reported:
  W-IMG   a store the image has and ours lacks: `live` = the image reads that slot later (before the
          next store of it), the evidence of a read our source lacks
  W-OURS  a store only ours has (an invented or doubled statement, or one the image proves dead)
  R-IMG   a frame-slot read the image has and ours lacks, where our mapped slot is never read in the
          whole function (or is unmapped): ours holds that variable nowhere it could be read
Filtered as VC6 idioms (counted, shown with --all): SPILL (every access of the slot on that side lies
within SPILLW instructions: a register piece stored and reloaded), PHOME (a store into a parameter
home: VC6 reuses dead parameter slots for locals), EH (the fs:[0] frame and its state slot), PUSHARG
(stores into the pushed-argument area), and reads of a slot ours stores somewhere as well (R-IMG needs
a slot dead in ours). Screen only: read the image and the source at each hit; most W rows in large
hunks are layout, the useful ones carry `live` or a constant value."""
import sys, os, re, json, argparse
from collections import Counter, defaultdict
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
sys.path.insert(0, R + '/recovery/tools'); sys.path.insert(0, R + '/recovery/tools/analysis')
import fe, relchk, argchk
from capstone import x86 as X

JOIN = int(os.environ.get('STORECHK_JOIN', '3'))
SPILLW = int(os.environ.get('STORECHK_SPILLW', '12'))
RMW = {'add', 'sub', 'and', 'or', 'xor', 'adc', 'sbb', 'inc', 'dec', 'neg', 'not', 'shl', 'shr', 'sar',
       'sal', 'rol', 'ror', 'rcl', 'rcr', 'xchg', 'cmpxchg', 'xadd', 'btr', 'bts', 'btc', 'shld', 'shrd'}
FSTORE = {'fstp', 'fst', 'fistp', 'fist', 'fnstcw', 'fnstsw', 'fstsw', 'fbstp', 'fnsave', 'fnstenv'}

_REC = None                     # side name -> {address: access}
_orig_step = argchk.step
def _hook(side, x, s, conv_of, nxt):
    if _REC is not None:
        # the frame pointer is set once in the prologue: a join with a not-yet-visited (first pass)
        # predecessor must not lose it
        if s.ebp is not None: side.fixed_ebp = s.ebp
        elif getattr(side, 'fixed_ebp', None) is not None: s.ebp = side.fixed_ebp
        a = access(side, x, s)
        if a is not None: _REC.setdefault(side.name, {})[x.address] = a
        before = dict(s.reg)
        r = _orig_step(side, x, s, conv_of, nxt)
        # register definitions (value tokens) for the held-in-a-register test
        d = [v for k, v in s.reg.items() if v != before.get(k) and v and not v.startswith('?')]
        if d: _REC.setdefault(side.name + '.def', {})[x.address] = d
        return r
    return _orig_step(side, x, s, conv_of, nxt)
argchk.step = _hook

def access(side, x, s):
    m = x.mnemonic; ops = x.operands
    if m == 'lea' or m.startswith(('nop', 'rep', 'movs', 'stos', 'lods', 'cmps', 'scas')): return None
    mems = [(i, o) for i, o in enumerate(ops) if o.type == X.X86_OP_MEM]
    if not mems: return None
    i, o = mems[0]
    if o.mem.segment: return dict(kind='EH', loc=('EH',), size=o.size, val=None)
    if m == 'pop': kind = 'W'
    elif m == 'push' or m in ('call', 'jmp'): kind = 'R'
    elif i == 0 and m == 'mov': kind = 'W'
    elif i == 0 and m.startswith('set'): kind = 'W'
    elif i == 0 and m in RMW: kind = 'RW'
    elif m in FSTORE: kind = 'W'
    else: kind = 'R'
    so = argchk.slot_of(side, x, o, s)
    if so is not None: loc = ('S', so)
    else:
        t = argchk.memtok(side, x, o, s)
        if t is None: return None
        if re.fullmatch(r'G[0-9a-f]{8}', t): loc = ('G', t)
        elif t.startswith('?'): loc = ('?', t)
        else:
            c = argchk.canon(t)
            loc = ('F', c) if not argchk.weak(c) else ('F?', o.mem.disp)
    val = None
    if kind == 'W':
        if m == 'mov' and len(ops) == 2: val = argchk.srctok(side, x, ops[1], s)
        elif m.startswith('set'): val = '?set'
        elif m in FSTORE: val = '?fpu'
        else: val = '?pop'
    elif kind == 'RW': val = '?' + m
    # a store into the pushed-argument area (mov [esp+d],r below the pushes)
    pa = loc[0] == 'S' and s.delta is not None and not s.taint and 0 <= (s.delta + loc[1]) // 4 < min(s.since, len(s.stk)) and loc[1] < 0
    # EH state slot: mov dword ptr [ebp-4], K in a function with an fs:[0] frame (marked later)
    return dict(kind=kind, loc=loc, size=o.size, val=val, pa=pa, imm=(m == 'mov' and len(ops) == 2 and ops[1].type == X.X86_OP_IMM))

def strongv(v): return v is not None and argchk.strong(v)
def valued(v): return v is not None and not re.fullmatch(r'\?[a-z]*', v)

def check(c, text, addr, S, unit, inferred, show_all=False, verbose=False):
    global _REC
    res = fe.evaluate(c, text, addr)
    if 'error' in res: return dict(addr=addr, error=res['error'])
    out = dict(addr=addr, sym=res['sym'], exact=res['exact'], diff=res['diff'], hits=[], filt=Counter(), acc=0)
    if res['exact']:
        # equal rows everywhere: nothing can be one-sided (the control); still counted
        out['acc'] = 0; return out
    try: s = c.function(res['sym'])
    except Exception: return dict(addr=addr, sym=res['sym'], error='fragment')
    sec = c.sections[s.section - 1]; lo = res['lo']; rows = res['rows']
    ooffs = {o[0] for k, o, cc in rows if o is not None}
    coffs = {cc[0] for k, o, cc in rows if cc is not None}
    if not ooffs or not coffs: return dict(addr=addr, sym=res['sym'], error='empty')
    I, O = argchk.build_sides(c, s, sec, coffs, lo, ooffs, S, unit, addr, inferred)
    names = set()
    for x in O.ins:
        if x.mnemonic == 'call':
            k, nm = O.callkey(x, None)
            if nm: names.add(nm)
    dem = argchk.demangle(names); keyconv = {}; atconv = {}
    def chk(a):
        b = fe.imgbytes(a, a + 6) if a else None
        return b == b'\x51\x3d\x00\x10\x00\x00'
    def conv_of(side, key, tgt, at):
        if side is O:
            ia = int(key[1:], 16) if key[0] == 'F' else None
            d = argchk.conv_from(dem.get(tgt) if tgt else None, argchk.img_retn(ia) if ia else None)
            if tgt in ('__chkstk', '__alloca_probe') or chk(ia): d['chkstk'] = True
            if d['conv'] is None and d['pop'] is None and key[0] in 'VRI': d['unknown_pop'] = True
            keyconv.setdefault(key, d); return d
        d = atconv.get(at) or keyconv.get(key)
        if d is None:
            d = argchk.conv_from(None, argchk.img_retn(tgt) if tgt else None)
            if chk(tgt): d['chkstk'] = True
            if key[0] in 'VRI' and d['pop'] is None: d['unknown_pop'] = True
        return d
    _REC = {}
    try:
        oc = argchk.simulate(O, conv_of); ic = argchk.simulate(I, conv_of)
        for i, j in argchk.pair_calls(ic, oc): atconv[ic[i]['off']] = oc[j]['conv']
        _REC['img'] = {}
        ic = argchk.simulate(I, conv_of)
        A = _REC.get('img', {}); B = _REC.get('ours', {})
        DI = _REC.get('img.def', {}); DO = _REC.get('ours.def', {})
    finally: _REC = None
    eh = any(a['kind'] == 'EH' for a in A.values())
    # row order: index of each side's instruction in fe's rows
    seq = []      # (row index, side, address)
    for n, (k, o, cc) in enumerate(rows):
        if o is not None: seq.append((n, 'img', lo + o[0], k))
        if cc is not None: seq.append((n, 'ours', cc[0], k))
    # instruction positions per side (for SPILL windows and liveness)
    ipos = {a: n for n, a in enumerate(sorted(A))}; opos = {a: n for n, a in enumerate(sorted(B))}
    iorder = [x.address for x in I.ins]; oorder = [x.address for x in O.ins]
    iidx = {a: n for n, a in enumerate(iorder)}; oidx = {a: n for n, a in enumerate(oorder)}
    # slot map votes from equal rows
    votes = defaultdict(Counter)
    for k, o, cc in rows:
        if k == '  ' and o is not None and cc is not None:
            a = A.get(lo + o[0]); b = B.get(cc[0])
            if a and b and a['loc'][0] == 'S' and b['loc'][0] == 'S': votes[a['loc'][1]][b['loc'][1]] += 1
    # regions: runs of differing rows joined across < JOIN equal rows
    regs = []; cur = None; gap = 0
    for n, (k, o, cc) in enumerate(rows):
        if k != '  ':
            if cur is not None and gap < JOIN: cur[1] = n
            else: cur = [n, n]; regs.append(cur)
            gap = 0
        else: gap += 1
    rid = {}
    for r_, (a0, a1) in enumerate(regs):
        for n in range(a0, a1 + 1): rid[n] = r_
    RI = defaultdict(list); RO = defaultdict(list); RI_all = defaultdict(list); RO_all = defaultdict(list)
    for n, (k, o, cc) in enumerate(rows):
        if n not in rid: continue
        if o is not None: RI_all[rid[n]].append(lo + o[0])
        if cc is not None: RO_all[rid[n]].append(cc[0])
        if o is not None and (lo + o[0]) in A: RI[rid[n]].append(lo + o[0])
        if cc is not None and cc[0] in B: RO[rid[n]].append(cc[0])
    # first matching pass with strong values votes more slots
    for r_ in RI:
        for a_ in RI[r_]:
            a = A[a_]
            if a['loc'][0] != 'S' or not strongv(a['val']): continue
            for b_ in RO.get(r_, []):
                b = B[b_]
                if b['loc'][0] == 'S' and b['kind'] == a['kind'] and b['val'] and argchk.canon(b['val']) == argchk.canon(a['val']):
                    votes[a['loc'][1]][b['loc'][1]] += 1
    # rows that differ only in a frame displacement (fe hunks re-aligned with the displacements masked)
    import difflib
    SL = re.compile(r'\[(ebp|esp) ([-+]) (0x[0-9a-f]+|\d+)\]')
    for a0, a1 in regs:
        oi = [lo + rows[n][1][0] for n in range(a0, a1 + 1) if rows[n][1] is not None]
        oo = [rows[n][2][0] for n in range(a0, a1 + 1) if rows[n][2] is not None]
        ti = {lo + o[0]: o[1] for k, o, cc in rows[a0:a1 + 1] if o is not None}
        to = {cc[0]: cc[1] for k, o, cc in rows[a0:a1 + 1] if cc is not None}
        na = [SL.sub(r'[\1 S]', ti[x]) for x in oi]; nb = [SL.sub(r'[\1 S]', to[y]) for y in oo]
        for tg, i1, i2, j1, j2 in difflib.SequenceMatcher(None, na, nb, autojunk=False).get_opcodes():
            if tg != 'equal': continue
            for k in range(i2 - i1):
                a = A.get(oi[i1 + k]); b = B.get(oo[j1 + k])
                if a and b and a['loc'][0] == 'S' and b['loc'][0] == 'S': votes[a['loc'][1]][b['loc'][1]] += 1
    M = {}
    for si, cn in votes.items():
        t, v = cn.most_common(1)[0]
        M[si] = t
    Mi = {v: k for k, v in M.items()}
    def lockey(a, side):
        l = a['loc']
        if l[0] == 'S' and side == 'img': return ('S', M.get(l[1], ('i', l[1])))
        return l
    # per side, all accesses of each slot (for SPILL / liveness)
    def slots_of(D, order_idx):
        sl = defaultdict(list)
        for ad, a in D.items():
            if a['loc'][0] == 'S': sl[a['loc'][1]].append((order_idx.get(ad, 0), a['kind'], ad))
        for v in sl.values(): v.sort()
        return sl
    SI = slots_of(A, iidx); SO = slots_of(B, oidx)
    def spill(sl, so):
        v = sl.get(so, [])
        return v and v[-1][0] - v[0][0] <= SPILLW
    def live_after(sl, so, pos):
        """next access of the slot after pos (address order): its address if it is a read"""
        for p, k, ad in sl.get(so, []):
            if p > pos:
                return ad if 'R' in k else None
        return None
    cv = lambda v: argchk.canon(v) if v else v
    def pairpass(ia, oa, pred):
        for x_ in list(ia):
            for y_ in oa:
                if pred(A[x_], B[y_]):
                    ia.remove(x_); oa.remove(y_); break
    left = []
    for r_ in sorted(set(RI) | set(RO)):
        ia = list(RI.get(r_, [])); oa = list(RO.get(r_, []))
        pp = lambda pred: pairpass(ia, oa, pred)
        pp(lambda a, b: a['kind'] == b['kind'] and lockey(a, 'img') == lockey(b, 'ours') and cv(a['val']) == cv(b['val']))
        pp(lambda a, b: a['kind'] == b['kind'] and a['loc'][0] == 'S' and b['loc'][0] == 'S' and valued(a['val']) and cv(a['val']) == cv(b['val']))
        pp(lambda a, b: a['kind'] == b['kind'] and lockey(a, 'img') == lockey(b, 'ours'))
        pp(lambda a, b: a['kind'] == b['kind'] and a['size'] == b['size'] and a['loc'][0] in ('F?', 'F', '?') and b['loc'][0] in ('F?', 'F', '?')
                 and (a['loc'][0] == b['loc'][0] == 'F?' and a['loc'][1] == b['loc'][1] or 'F?' in (a['loc'][0], b['loc'][0]) or '?' in (a['loc'][0], b['loc'][0])))
        # a W of one side against an RW of the other at the same place: one store each
        pp(lambda a, b: {a['kind'], b['kind']} == {'W', 'RW'} and lockey(a, 'img') == lockey(b, 'ours'))
        left.append((r_, ia, oa))
    # function-wide: a leftover that pairs with a leftover of another region is a moved statement
    # (alignment or statement order), not a one-sided access
    LI = [(r_, x) for r_, ia, oa in left for x in ia]; LO = [(r_, y) for r_, ia, oa in left for y in oa]
    gi = [x for _, x in LI]; go = [y for _, y in LO]
    n0 = len(gi)
    pairpass(gi, go, lambda a, b: a['kind'] == b['kind'] and lockey(a, 'img') == lockey(b, 'ours') and cv(a['val']) == cv(b['val']))
    pairpass(gi, go, lambda a, b: a['kind'] == b['kind'] and a['kind'] != 'R' and a['loc'][0] == 'S' and b['loc'][0] == 'S' and valued(a['val']) and cv(a['val']) == cv(b['val']))
    out['filt']['MOVED'] += n0 - len(gi)
    gi = set(gi); go = set(go)
    for r_, ia, oa in left:
        ia = [x for x in ia if x in gi]; oa = [y for y in oa if y in go]
        for side, lst, D, sl, oi in (('img', ia, A, SI, iidx), ('ours', oa, B, SO, oidx)):
            for ad in lst:
                a = D[ad]; l = a['loc']
                if a['kind'] == 'EH': out['filt']['EH'] += 1; continue
                if a.get('pa'): out['filt']['PUSHARG'] += 1; continue
                if l[0] == 'S' and eh and l[1] == -8 and a['kind'] == 'W' and a['imm']:   # [ebp-4] EH state (entry-relative -8)
                    out['filt']['EH'] += 1; continue
                if a['kind'] in ('W', 'RW'):
                    cls = 'W-IMG' if side == 'img' else 'W-OURS'
                    tag = ''
                    if not strongv(a['val']) and not show_all:      # a register temporary of unknown source
                        out['filt']['WEAKVAL'] += 1; continue
                    # the other side computes the same value into a register in this region: that
                    # variable lives in a register there (allocation, not a missing store)
                    if l[0] == 'S' and not show_all:
                        od, oregion = (DO, RO_all.get(r_, ())) if side == 'img' else (DI, RI_all.get(r_, ()))
                        if any(cv(v) == cv(a['val']) for ad2 in oregion for v in od.get(ad2, ())):
                            out['filt']['REGHOME'] += 1; continue
                    if l[0] == 'S':
                        if spill(sl, l[1]): out['filt']['SPILL'] += 1;
                        if spill(sl, l[1]) and not show_all: continue
                        if l[1] >= 4:
                            out['filt']['PHOME'] += 1
                            if not show_all: continue
                            tag = 'phome '
                        nr = live_after(sl, l[1], oi.get(ad, 0))
                        if nr is not None: tag += 'live@%x ' % nr
                        other = M.get(l[1]) if side == 'img' else Mi.get(l[1])
                        tag += 'map=%s' % (('%+d' % other) if other is not None else '-')
                    out['hits'].append(dict(cls=cls, side=side, at=ad, loc=fmtloc(l), size=a['size'], val=a['val'], tag=tag.strip(), region=r_))
                elif side == 'img' and l[0] == 'S':
                    if spill(sl, l[1]): out['filt']['SPILL'] += 1; continue
                    t = M.get(l[1])
                    if t is None and not show_all: out['filt']['READ-UNMAPPED'] += 1; continue
                    if t is not None and any('R' in k for p, k, a2 in SO.get(t, [])):
                        out['filt']['READ-HELD'] += 1; continue
                    if t is None and l[1] >= 4 and any('R' in k for p, k, a2 in SO.get(l[1], [])):
                        out['filt']['READ-HELD'] += 1; continue
                    out['hits'].append(dict(cls='R-IMG', side=side, at=ad, loc=fmtloc(l), size=a['size'], val=None, tag='map=%s' % (('%+d' % t) if t is not None else '-'), region=r_))
    out['acc'] = len(A) + len(B)
    return out

def fmtloc(l):
    if l[0] == 'S': return argchk.slotname(l[1]) if l[1] >= 4 else 'l%+d' % l[1]
    return '%s' % (l[1],) if l[0] != 'F?' else '[?+%#x]' % l[1]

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
        except Exception:
            import traceback; r = dict(addr=a, error='EXC ' + traceback.format_exc()[-300:])
        r['unit'] = unit; r['claimed'] = bool(re.search(r'// ORIGINAL: 0x%08X [^\n]*BYTE_EXACT' % a, text))
        out.append(r)
    return out

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit', nargs='?'); ap.add_argument('addrs', nargs='?'); ap.add_argument('--src')
    ap.add_argument('--tree', nargs='*'); ap.add_argument('--json'); ap.add_argument('--all', action='store_true')
    ap.add_argument('--v', action='store_true')
    a = ap.parse_args(); S = relchk._scan(); inferred = argchk.load_inferred()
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
    cls = Counter(); filt = Counter(); nex = 0; nexh = 0
    for r in sorted(res, key=lambda r: (r.get('unit', ''), r.get('addr', 0))):
        if 'error' in r:
            if r['error'] not in ('fragment', 'empty') and not r['error'].startswith('nosymbol'): print('%08X %s ERROR %s' % (r['addr'], r.get('unit', ''), r['error']))
            continue
        filt.update(r['filt'])
        if r['exact']: nex += 1; nexh += bool(r['hits'])
        if r['hits'] or a.tree is None:
            tag = 'EXACT' if r['exact'] else 'diff=%d' % r['diff']
            print('%08X %-26s %-36s %s%s hits=%d' % (r['addr'], r['unit'][4:30], r['sym'][:36], tag, ' CLAIMED' if r['claimed'] else '', len(r['hits'])))
            for h in r['hits']:
                cls[h['cls']] += 1
                print('    %-6s %-4s %8x %-34s w%d val=%-24s %s' % (h['cls'], h['side'], h['at'], str(h['loc'])[:34], h['size'], str(h['val'])[:24], h['tag']))
    ok = [r for r in res if 'error' not in r]
    print('functions %d (exact %d, with hits %d) non-exact with hits %d; hits %s; filtered %s; errors %d' % (
        len(ok), nex, nexh, sum(1 for r in ok if r['hits'] and not r['exact']),
        ' '.join('%s=%d' % kv for kv in sorted(cls.items())), ' '.join('%s=%d' % kv for kv in sorted(filt.items())), len(res) - len(ok)))
    if a.json: json.dump(res, open(a.json, 'w'), indent=0, default=str)

if __name__ == '__main__': main()
