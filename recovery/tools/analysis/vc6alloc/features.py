#!/usr/bin/env python3
"""features.py CORPUS_DIR --out FEATURES.pkl [--side image|ours] [--all]
Allocation units of every function in a corpus (corpus.py), register-abstracted, with what a priority model needs:

  per function: regs (esi, edi, ebx [, ebp under /Oy]), blocks (depth, case, n_b inputs), units
  per unit (a callee-saved web of the listing): reg (the answer), kind/role (this, #K, lea:this+K, lea:idx,
    [slot]{name} piece, wb[slot] write-back, ret@line, var), refs per block, live-through blocks, raw refs, live
    length, first reference (instruction, block), xcall (crosses a call), byte (bl/bh operand), excl (registers the
    unit cannot take: rep movs/stos in range, byte values), interference (indices of overlapping units)
  per function also the memory homes: frame slots read/written at least twice, with refs per block and whether a
    callee-saved register was free over their whole range in the listing (rule 7 check).
Exact functions only unless --all; --side picks which listing (for exact functions they are the same)."""
import sys, os, re, pickle, argparse, collections
from multiprocessing import Pool
H = os.path.dirname(os.path.abspath(__file__))
A = os.path.dirname(H)
sys.path.insert(0, os.path.dirname(A))
sys.path.insert(0, A)
import fe
import candset
import regmap


_rw0 = candset.reads_writes
STR = re.compile(r'^(rep[a-z]* )?(movs|stos|lods|scas|cmps)[bwd]?\b')


def reads_writes(t, r):
    """candset's reads/writes with the string instructions' implicit operands made exact (rep stos does not read
    esi; movs reads and steps esi and edi; lods esi; scas/stos edi)"""
    m = STR.match(t)
    if m:
        op = m.group(2)
        use = {'movs': ('esi', 'edi'), 'stos': ('edi',), 'lods': ('esi',), 'scas': ('edi',), 'cmps': ('esi', 'edi')}[op]
        rd = r in use or (m.group(1) and r == 'ecx') or (op in ('stos', 'scas') and r == 'eax')
        wr = r in use or (m.group(1) and r == 'ecx') or (op == 'lods' and r == 'eax')
        return bool(rd), bool(wr)
    return _rw0(t, r)


candset.reads_writes = reads_writes
SPLIT = os.environ.get('VA_SPLIT', '0') == '1'
KEEP_LIVE = os.environ.get('VA_LIVE', '0') == '1'  # unitset/candform: per-instruction blocks and live sets


def webs(self, r):
    """candset.Code.webs, except that a pure redefinition reading the old value (`mov r,[r+4]`, `lea r,[r+r*2]`,
    `movzx r, byte [r]`) starts a new unit: the result only inherits the dying operand's register (VC6 targets a
    result to its operand's register), it is not the same allocation unit"""
    n = len(self.ins)
    rw = []
    for i, (off, t, g) in enumerate(self.ins):
        rw.append((False, False) if i in self.skip else candset.reads_writes(t, r))
    defs = [i for i in range(n) if rw[i][1]]
    did = {d: k for k, d in enumerate(defs)}
    IN = [0] * n
    OUT = [0] * n
    work = list(range(n))
    inq = [True] * n
    while work:
        i = work.pop()
        inq[i] = False
        x = 0
        for p in self.ipred[i]:
            x |= OUT[p]
        IN[i] = x
        o = (1 << did[i]) if rw[i][1] else x
        if o != OUT[i]:
            OUT[i] = o
            for s in self.isucc[i]:
                if not inq[s]:
                    inq[s] = True
                    work.append(s)
    parent = list(range(len(defs)))

    def find(a):
        while parent[a] != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a
    usesof = collections.defaultdict(list)
    for i in range(n):
        if rw[i][0]:
            ds = [k for k in range(len(defs)) if IN[i] >> k & 1]
            pure = SPLIT and rw[i][1] and candset.mnem(self.ins[i][1]) in candset.PURE
            if rw[i][1] and not pure:
                ds.append(did[i])
            for k in ds[1:]:
                parent[find(k)] = find(ds[0])
            if ds:
                usesof[i] = ds
    LIN = [False] * n
    ch = True
    while ch:
        ch = False
        for i in range(n - 1, -1, -1):
            lo = any(LIN[s] for s in self.isucc[i])
            li = rw[i][0] or (lo and not rw[i][1])
            if li != LIN[i]:
                LIN[i] = li
                ch = True
    groups = collections.defaultdict(lambda: dict(reg=r, defs=[], uses=[], refs=set(), live=set()))
    for k, d in enumerate(defs):
        groups[find(k)]['defs'].append(d)
        groups[find(k)]['refs'].add(d)
    for i, ds in usesof.items():
        g = groups[find(ds[0])]
        g['uses'].append(i)
        g['refs'].add(i)
    for i in range(n):
        if LIN[i] and IN[i]:
            ks = [k for k in range(len(defs)) if IN[i] >> k & 1]
            groups[find(ks[0])]['live'].add(i)
    out = []
    for g in groups.values():
        if not g['uses']:
            continue
        g['live'] |= g['refs']
        out.append(g)
    return out


candset.Code.webs = webs


def names_from_cod(rows, cod, side):
    """slot -> our variable name (through the alignment for the image side)"""
    if not cod:
        return {}, {}
    ins, labels, tables = cod
    lst = {off: (ln, tx) for off, ln, tx in ins}
    ournames = {}
    for k, o, cc in rows:
        if cc is None or cc[0] not in lst:
            continue
        s = regmap.slot_of(cc[1])
        m = re.search(r'_(\w+)\$\d*\[ebp', lst[cc[0]][1])
        if s and m:
            ournames.setdefault(s, m.group(1))
    if side == 'ours':
        return ournames, lst
    return regmap.vote_slots(rows, ournames), lst


def side_code(f, side):
    rows = f['rows']
    if side == 'image':
        ins = [(x[0], x[1], x[3]) for k, x, cc in rows if x is not None]
        if not ins:
            return None
        tabs = candset.image_tables(f['lo'], f['lo'] + max(o[0] for o in ins) + 16, rows)
    else:
        ins = [(x[0], x[1], x[3]) for k, o, x in rows if x is not None]
        if not ins:
            return None
        tabs = {}
        if f['cod']:
            cins, labels, tables = f['cod']
            for off, ln, tx in cins:
                m = re.search(r'(\$L\d+)\[', tx)
                if tx.startswith('jmp') and m and m.group(1) in tables:
                    tabs[off] = [labels[x] for x in tables[m.group(1)] if x in labels]
    return candset.Code(ins, tabs)


def lines_of(rows, lst, side):
    """instruction offset (this side) -> our source line"""
    out = {}
    for k, o, cc in rows:
        if cc is None or cc[0] not in lst:
            continue
        x = o if side == 'image' else cc
        if x is not None:
            out[x[0]] = lst[cc[0]][0]
    return out


def analyse(f, side='image'):
    code = side_code(f, side)
    if code is None or len(code.ins) < 3:
        return None
    rows = f['rows']
    oy = not any((x[1] if side == 'image' else x[2]) and (x[1] if side == 'image' else x[2])[1] == 'mov ebp, esp'
                 for x in rows[:3])
    regs = ['esi', 'edi', 'ebx'] + (['ebp'] if oy else [])
    names, lst = names_from_cod(rows, f['cod'], side)
    webs = candset.side_analysis(code, regs, names, lst if side == 'ours' else None, None)
    lines = lines_of(rows, lst, side) if lst else {}
    nb = len(code.starts)
    # n_b inputs: candidates referenced per block (webs, slots with >= 2 refs)
    slotc = collections.Counter()
    slotref = collections.defaultdict(list)
    for i, (off, t, g) in enumerate(code.ins):
        if i in code.skip:
            continue
        for o in candset.ops(t):
            s = candset.slot_name(o)
            if s and not t.startswith('lea'):
                slotc[s] += 1
                slotref[s].append(i)
    calls = [i for i, (off, t, g) in enumerate(code.ins) if t.startswith('call')]
    units = []
    for w in webs:
        rb = collections.Counter(code.bof[i] for i in w['refs'])
        lb = {code.bof[i] for i in w['live']} - set(rb)
        units.append(dict(reg=w['reg'], kind=w['kind'], role=w['role'], score=w['score'], refb=dict(rb), liveb=sorted(lb),
                          nrefs=len(w['refs']), nlive=len(w['live']), first=w['first'], firstb=w['firstb'],
                          lo=min(w['live']), hi=max(w['live']), xcall=w['xcall'], byte=w['byte'], excl=sorted(w['excl']),
                          bytel=w.get('bytel', False), ndefs=len(w['defs']),
                          firstuse=min(w['uses']), firstuseb=code.bof[min(w['uses'])],
                          ncalls=sum(1 for i in w['live'] if code.ins[i][1].startswith('call') and (i + 1) in w['live']),
                          fixed=any(STR.match(code.ins[i][1]) for i in w['refs']),
                          line=lines.get(code.ins[w['first']][0]),
                          live=w['live'], refs=sorted(w['refs'])))
    n = len(units)
    inter = [[] for _ in range(n)]
    for a in range(n):
        for b in range(a + 1, n):
            if webs[a]['live'] & webs[b]['live']:
                inter[a].append(b)
                inter[b].append(a)
    # memory homes: slots referenced >= 2 times; live range = first..last reference (linear, approximate)
    homes = []
    for s, refs in slotref.items():
        if len(refs) < 2:
            continue
        rb = collections.Counter(code.bof[i] for i in refs)
        lo, hi = min(refs), max(refs)
        busy = {r: False for r in regs}
        for u, w in zip(units, webs):
            if any(lo <= i <= hi for i in w['live']):
                busy[w['reg']] = True
        homes.append(dict(slot=s, name=names.get(s), refb=dict(rb), nrefs=len(refs), lo=lo, hi=hi,
                          free=[r for r in regs if not busy[r]], param=not s.startswith('-')))
    blines = collections.defaultdict(set)
    for i, (off, t, g) in enumerate(code.ins):
        if off in lines:
            blines[code.bof[i]].add(lines[off])
    blocks = [dict(depth=code.depth[b], case=code.case[b], lines=sorted(blines.get(b, ()))) for b in range(nb)]
    for u in units:
        lv = u.pop('live')
        if KEEP_LIVE:
            u['livei'] = sorted(lv)
    return dict(bof=list(code.bof) if KEEP_LIVE else None, regs=regs, oy=oy, blocks=blocks, units=units, inter=inter, homes=homes, ninsn=len(code.ins),
                calls=len(calls), offs=[x[0] for x in code.ins], texts=[x[1] for x in code.ins])


def do_file(args):
    path, side, all_ = args
    d = pickle.load(open(path, 'rb'))
    unit = os.path.basename(path)[:-4].replace('__', '/')
    text = open(fe.R + '/' + unit, encoding='latin-1').read() if os.path.exists(fe.R + '/' + unit) else ''
    asm = candset.asm_markers(text) if text else set()
    out = {}
    for addr, f in d.items():
        if not all_ and not f['exact']:
            continue
        try:
            r = analyse(f, side)
        except Exception as e:
            continue
        if r is None:
            continue
        r.update(sym=f['sym'], unit=unit, exact=f['exact'], diff=f['diff'], asm=addr in asm)
        out[addr] = r
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('corpus')
    ap.add_argument('--out', required=True)
    ap.add_argument('--side', default='image')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--jobs', type=int, default=12)
    a = ap.parse_args()
    files = sorted(os.path.join(a.corpus, x) for x in os.listdir(a.corpus) if x.endswith('.pkl'))
    res = {}
    with Pool(a.jobs) as p:
        for o in p.imap_unordered(do_file, [(f, a.side, a.all) for f in files]):
            res.update(o)
    pickle.dump(res, open(a.out, 'wb'))
    print('functions', len(res), 'units', sum(len(r['units']) for r in res.values()))


if __name__ == '__main__':
    main()
