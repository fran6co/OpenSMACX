#!/usr/bin/env python3
"""relchk.py: wrong-reference screen. fe masks relocated fields, so a load of the wrong struct field
or global (PlayersData[f].ranking where the image reads .tech_ranking) reads as an equal row. Inside
equal fe rows this compares the image's absolute DIR32 operand with our relocation target.

  relchk.py UNIT ADDR[,ADDR] [--src ALT] [--near] [--shift]
                                               one unit, chosen markers (compiles the member-owner units too)
  relchk.py --tree [unit ...] [--json F] [--near] [--shift] [--lits] [--unknown]
                                               every marker of every unit (exact ones too), one compile
                                               per unit, FE_JOBS lanes from FE_PFX_BASE; 25 s tree-wide

Our target is resolved, per relocation symbol, from (in order):
  - ORIGINAL markers of the same unit (local `_$E` initializers, statics; the `// symbol` line replaces
    the historical marker name), then RECOVERY_OBJECT through the package parser (every version: v3/v5
    member parents are resolved against the owner unit's fresh CodeView, v6 per unit), generated
    tables, RECOVERY_SHARED, other units' ORIGINAL markers (function pointers), the image's import table
    through RECOVERY_IMPORT; VC5 `$S<n>` static suffixes are stripped;
  - literals ($SG, ??_C@, __real@) the object defines are compared by CONTENT (image bytes at the image
    operand against ours at symbol + addend, strings to the NUL): an unbound literal is checked this way,
    and one whose text matches while its RECOVERY_LITERAL names another address is LIT-AMBIG (--lits);
  - an unbound symbol's base is INFERRED from fe-exact functions (image operand - addend at each site; a
    unique value checks the symbol's sites elsewhere, disagreeing exact sites print as CONFLICT).
    Anonymous-namespace names drop their per-compile path hash. A tree run saves the inferred bases to
    build/recovery/fe/relchk_inferred.json; single-unit runs read them.
Classes of a mismatch:
  FIELD    same object (inside our symbol's extent, or within 0x4000 of an unbounded start): wrong member
  PERM     the image operand is a target we use elsewhere in the function: statement or operand order
  GLOBAL   another global or function
  LIT      a literal whose text differs from the image's
  INFER    a mismatch against an inferred base
  SHIFT    alignment, not a reference error (hidden unless --shift): fe paired equal-shaped blocks one
           off (the image operand is ours one or two checked rows away and not a swap), or a literal
           whose image text is another literal of the same function (swapped arms)
Rows within 3 rows of a `!!` hunk are alignment-prone; they are dropped unless --near. Same-section
targets (switch tables), `$L` labels and fs:[0] are skipped.
Screen only: read the image at each hit before editing (MATCHING_GUIDE 4.0zn)."""
import sys, os, re, glob, struct, argparse, json, bisect
from concurrent.futures import ProcessPoolExecutor
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
sys.path.insert(0, R + '/recovery/tools')
import fe

NEAR = 3

def _anon(name):
    """VC6 anonymous-namespace names carry the opening file's path and a per-compile hash
    (?X@?%/abs/src/caviar\\vox_engine.h2383620255@@...): drop both so runs and units agree"""
    return re.sub(r'\?%[^@]*@', '?%@', name)

def _strip(name):
    """VC5 (Caviar) decorates file statics with a per-object suffix: _name$S15344"""
    m = re.fullmatch(r'(.+)\$S\d+', name)
    return m.group(1) if m else name

def _scan():
    """Source bindings through the package's parsers (every RECOVERY_OBJECT version, literals keyed by
    owner function and file, generated tables, imports, function markers). Member parents (v3/v5)
    are resolved in phase 1 against each owner's fresh CodeView."""
    import hashlib
    from pathlib import Path
    sys.path.insert(0, R + '/packages/match-recovery/src')
    from match_recovery.object_source import read_objects
    from match_recovery.literal_source import read_literals
    from match_recovery.generated_source import read_generated
    from match_recovery.import_source import read_imports
    pin = hashlib.sha256(fe._img).hexdigest(); root = Path(R)
    ob = read_objects(root, pin)
    objs, local, members = {}, {}, {}
    for x in ob:
        e = (x.origin.address, x.span.end if x.span else None)
        if x.parent_symbol is not None: members.setdefault(x.unit, []).append(x)
        elif x.target_local: local[(x.unit, x.emitted_symbol)] = e
        else: objs.setdefault(x.emitted_symbol, e)
    lits = {}
    for x in read_literals(root, pin):
        e = (x.origin.address, x.span.end)
        lits[(x.evidence.address, x.symbol)] = e; lits.setdefault((x.unit, x.symbol), e)
        if not x.symbol.startswith('$SG'): objs.setdefault(x.symbol, e)
    for x in read_generated(root, pin):
        objs.setdefault(x.symbol, (x.origin.address, x.span.end if x.span else None))
    for x in read_imports(root):
        iat = _imports().get((x.module.lower(), x.name))
        if iat: objs.setdefault(x.symbol, (iat, iat + 4))
    funcs = {}
    for f in [q for d in ('/game/', '/libs/') for q in glob.glob(R + d + '**/*.*', recursive=True)]:
        if not f.endswith(('.cpp', '.h', '.c', '.inc', '.hpp')): continue
        t = open(f, encoding='latin-1').read(); rel = os.path.relpath(f, R)
        for m in re.finditer(r'// RECOVERY_SHARED: v1 0x([0-9A-Fa-f]{8}) 0x([0-9A-Fa-f]{8}) (\S+)', t):
            funcs.setdefault(m.group(3), int(m.group(1), 16))
        for m in re.finditer(r'// ORIGINAL: 0x([0-9A-F]{8}) (\S+) [^\n]*\n((?://(?! ORIGINAL:)[^\n]*\n)*)', t):
            sm = re.search(r'(?m)^// symbol\s+(\S+)\s*$', m.group(3))
            nm = [sm.group(1) if sm else m.group(2)]      # `// symbol` replaces the historical marker name
            for n in nm:
                funcs[(rel, n)] = int(m.group(1), 16)          # unit-local names (_$E12, statics) first
                if not n.startswith('_$E'): funcs.setdefault(n, int(m.group(1), 16))
    return dict(objs=objs, local=local, members=members, lits=lits, funcs=funcs)

_IMP = None
def _imports():
    """image import table: {(dll lower, name): IAT slot address}"""
    global _IMP
    if _IMP is not None: return _IMP
    _IMP = {}; img = fe._img; pe = struct.unpack_from('<I', img, 0x3c)[0]
    base = fe._base; opt = pe + 24
    rva, _ = struct.unpack_from('<II', img, opt + 96 + 8)
    def off(r):
        for va, vs, ro in fe._secs:
            if va <= base + r < va + vs: return ro + base + r - va
    d = off(rva)
    while d is not None:
        oft, _, _, name, ft = struct.unpack_from('<IIIII', img, d)
        if not ft: break
        dll = img[off(name):img.index(b'\0', off(name))].decode().lower()
        th = off(oft or ft); k = 0
        while True:
            v = struct.unpack_from('<I', img, th + 4 * k)[0]
            if not v: break
            if not v & 0x80000000:
                h = off(v) + 2; _IMP[(dll, img[h:img.index(b'\0', h)].decode())] = base + ft + 4 * k
            k += 1
        d += 20
    return _IMP

def _content(c, sy, add, img_addr):
    """our bytes at sy+add vs the image at img_addr; None when not comparable"""
    sec = c.sections[sy.section - 1]
    if not sec.data or not (sec.flags & 0x40): return None   # BSS or not initialized data
    o = sy.value + add
    if not 0 <= o < len(sec.data): return None
    if sy.name.startswith(('$SG', '??_C@')):
        e = sec.data.find(b'\0', o); ours = sec.data[o:(e + 1 if e >= 0 else len(sec.data))]
    else:
        nxt = sorted(s.value for s in c.symbols.values() if s.section == sy.section and s.value > sy.value)
        ours = sec.data[o:min(o + 8, nxt[0] if nxt else len(sec.data))]
    ib = fe.imgbytes(img_addr, img_addr + len(ours))
    return ib == ours if ib is not None and len(ib) == len(ours) else False

def _resolve(S, unit, addr, name):
    """-> (kind, base, end) or None.  kind: func | obj | lit"""
    n2 = _strip(name)
    for n in (name, n2):
        if (unit, n) in S['funcs']: return 'func', S['funcs'][(unit, n)], None
    for n in (name, n2):
        if (unit, n) in S['local']: return ('obj',) + S['local'][(unit, n)]
        if n in S['parents']: return ('obj',) + S['parents'][n]
        if n in S['objs']: return ('obj',) + S['objs'][n]
    if name.startswith('$SG'):
        e = S['lits'].get((addr, name)) or S['lits'].get((unit, name))
        return ('lit',) + e if e else None
    if name in S['funcs'] and not name.startswith('_$E'): return 'func', S['funcs'][name], None
    return None

def check(c, text, addr, S, unit, near=False):
    res = fe.evaluate(c, text, addr)
    if 'error' in res: return dict(addr=addr, error=res['error'])
    try: s = c.function(res['sym'])
    except Exception: return dict(addr=addr, sym=res['sym'], error='fragment')
    sec = c.sections[s.section - 1]; rel = {r[0]: r for r in sec.relocations}
    lo = res['lo']; rows = res['rows']
    bad = [i for i, r in enumerate(rows) if r[0] != '  ']
    out = dict(addr=addr, sym=res['sym'], exact=res['exact'], diff=res['diff'], checked=0, hits=[], ambig=[], unknown=set(), uobs=[])
    pend = []; used = set(); seq = []; litc = set()
    for ri, (k, o, cc) in enumerate(rows):
        if cc is None: continue
        for ro in range(cc[0], cc[0] + cc[2]):
            r = rel.get(ro)
            if not r or r[2] != 6: continue
            sy = c.symbols.get(r[1]); name = sy.name if sy else '?'
            if sy and sy.section == s.section or name == '__except_list' or name.startswith('$L'): continue   # switch table, own label, fs:[0]
            add = struct.unpack_from('<I', sec.data, ro)[0]
            t = _resolve(S, unit, addr, name)
            if t: used.add((t[1] + add) & 0xffffffff)
            if name.startswith(('$SG', '??_C@')) and sy and sy.section > 0 and c.sections[sy.section - 1].data:
                d_ = c.sections[sy.section - 1].data; e_ = d_.find(b'\0', sy.value + add); litc.add(d_[sy.value + add:e_])
            if k == '!!' or o is None or o[2] != cc[2]: continue
            j = bisect.bisect_left(bad, ri - NEAR); isnear = j < len(bad) and bad[j] <= ri + NEAR
            iaddr = lo + o[0] + (ro - cc[0]); img = struct.unpack('<I', fe.imgbytes(iaddr, iaddr + 4))[0]
            row = dict(at=lo + o[0], ins=o[1][:48], img=img, sym=name, add=add, near=isnear)
            islit = name.startswith(('$SG', '??_C@', '__real@'))
            if islit and sy and sy.section > 0:
                ok = _content(c, sy, add, img)
                if ok is not None:
                    out['checked'] += 1
                    if ok:
                        if t and t[1] + add != img: out['ambig'].append(dict(row, bound=t[1]))
                        continue
                    if t is None or t[1] + add != img:
                        e_ = fe.imgbytes(img, img + 256); row['img_text'] = e_[:e_.find(b'\0')] if e_ and b'\0' in e_ else None
                        row['cls'] = 'LIT'; row['ours'] = t[1] + add if t else None; pend.append(row)
                    continue
            if t is None:
                out['unknown'].add(name)
                row['key'] = (unit, _anon(name)) if sy and sy.storage == 3 else _anon(name)
                out['uobs'].append(row); continue
            out['checked'] += 1; ours = (t[1] + add) & 0xffffffff
            seq.append((img, ours, row))
            if ours == img: continue
            row['ours'] = ours; base, end = t[1], t[2]
            inside = (end is not None and base <= img < end) or (end is None and t[0] == 'obj' and abs(img - base) < 0x4000)
            row['cls'] = 'FIELD' if inside else 'GLOBAL'; pend.append(row)
    for row in pend:
        if row['cls'] != 'LIT' and row['img'] in used: row['cls'] = 'PERM'
        # a literal whose image text is another literal of ours: arms or blocks paired across a shift
        if row['cls'] == 'LIT' and row.get('img_text') is not None and row['img_text'] in litc: row['cls'] = 'SHIFT'
    # A run of equal-shaped blocks (switch cases) that fe pairs one block off: each image operand is our
    # operand one or two checked rows away and the pair is not a swap.  Alignment, not a reference error.
    pos = {id(r): i for i, (_, _, r) in enumerate(seq)}
    for row in pend:
        i = pos.get(id(row))
        if i is None or row['cls'] != 'PERM': continue
        sh = [d for d in (-2, -1, 1, 2) if 0 <= i + d < len(seq) and seq[i + d][1] == row['img']]
        if sh and not any(seq[i + d][0] == seq[i][1] for d in sh):
            row['cls'] = 'SHIFT'
    if not near:
        pend = [r for r in pend if not r['near']]; out['uobs'] = [r for r in out['uobs'] if not r['near']]
        out['ambig'] = [r for r in out['ambig'] if not r['near']]
    out['shift'] = [r for r in pend if r['cls'] == 'SHIFT']; pend = [r for r in pend if r['cls'] != 'SHIFT']
    out['hits'] = pend; out['unknown'] = sorted(out['unknown'])
    return out

def _ctx(text, addr):
    m = re.search(r'// ORIGINAL: 0x%08X [^\n]*\n((?://(?! ORIGINAL)[^\n]*\n)*)' % addr, text)
    mc = m and re.search(r'// compile_context (\S+)', m.group(1))
    return mc.group(1) if mc else None

def _objpath(unit, pfx):
    import hashlib
    return '%s/%s.obj' % (fe.SCR, hashlib.md5((R + '/' + unit + str(pfx)).encode()).hexdigest()[:8])

def phase1(args):
    """compile one unit; resolve its member parents against fresh CodeView -> (unit, obj path|None, parents)"""
    unit, pfx, S = args
    c, err = fe.compile_unit(unit, R + '/' + unit, pfx)
    if c is None: return unit, None, {}
    parents = {}
    rows = S['members'].get(unit, [])
    if rows:
        from match_recovery.object_source import object_targets
        direct = [x for x in rows]
        try: tg, _ = object_targets(tuple(direct), {unit: c})
        except Exception: tg = {}
        for k, v in tg.items():
            from match_recovery.codeview_data import data_layout
            try: size = data_layout(c, k)['size']
            except Exception: size = None
            parents[k] = (v, v + size if size else None)
    return unit, _objpath(unit, pfx), parents

def run_unit(args):
    unit, objs, near, S = args
    from match_recovery.pe_coff import Coff
    text = open(R + '/' + unit, encoding='latin-1').read()
    if not objs.get(unit): return [dict(unit=unit, addr=0, error='COMPILE FAIL')]
    cache = {}
    def load(u):
        if u not in cache: cache[u] = Coff(open(objs[u], 'rb').read()) if objs.get(u) else None
        return cache[u]
    out = []
    for a in [int(x, 16) for x in re.findall(r'// ORIGINAL: 0x([0-9A-F]{8}) \S+ 0x[0-9A-Fa-f]+-0x', text)]:
        cc = load(_ctx(text, a) or unit) or load(unit)
        try: r = check(cc, text, a, S, unit, near)
        except Exception as e: r = dict(addr=a, error='EXC ' + repr(e)[:120])
        r['unit'] = unit; r['claimed'] = bool(re.search(r'// ORIGINAL: 0x%08X [^\n]*BYTE_EXACT' % a, text))
        out.append(r)
    return out

def _lanes(fn, work, jobs):
    lanes = [[w for i, w in enumerate(work) if i % jobs == k] for k in range(jobs)]
    with ProcessPoolExecutor(jobs) as ex:
        return [y for o in ex.map(_lane, [(fn, l) for l in lanes]) for y in o]

def _lane(arg):
    fn, ws = arg; o = []
    for w in ws:
        r = fn(w); o += r if isinstance(r, list) else [r]
    return o

def describe(x, objs):
    inv = sorted((v[0], k) for k, v in objs.items())
    i = bisect.bisect_right(inv, (x, '\xff')) - 1
    return '%s+%x' % (inv[i][1][:34], x - inv[i][0]) if i >= 0 and x - inv[i][0] < 0x100000 else '?'

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit', nargs='?'); ap.add_argument('addrs', nargs='?'); ap.add_argument('--src')
    ap.add_argument('--tree', nargs='*'); ap.add_argument('--json'); ap.add_argument('--near', action='store_true')
    ap.add_argument('--lits', action='store_true'); ap.add_argument('--unknown', action='store_true')
    ap.add_argument('--shift', action='store_true')
    a = ap.parse_args(); S = _scan(); objs = S['objs']
    jobs = int(os.environ.get('FE_JOBS', '8')); base = int(fe.PFX)
    if a.tree is None:
        unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
        src = os.path.abspath(a.src) if a.src else R + '/' + unit
        units = sorted({unit} | {u for u in S['members']})
    else:
        cc = json.load(open(fe.MAIN + '/build/compile_commands.json'))
        units = [e['file'][len(fe.MAIN) + 1:] for e in cc if e['file'].startswith((fe.MAIN + '/game/', fe.MAIN + '/libs/')) and e['file'].endswith(('.cpp', '.c'))]
    # phase 1: every unit (member parents need their owner's CodeView); single-unit mode compiles the member owners only
    p1 = _lanes(phase1, [(u, str(base + i % jobs), S) for i, u in enumerate(units)], jobs)
    S['parents'] = {}
    for u, path, par in p1: S['parents'].update(par)
    paths = {u: p for u, p, _ in p1}
    if a.tree is None:
        from match_recovery.pe_coff import Coff
        if a.src:
            c, err = fe.compile_unit(unit, src, fe.PFX)
            if c is None: sys.exit('COMPILE FAIL ' + str(err))
        else: c = Coff(open(paths[unit], 'rb').read())
        text = open(src, encoding='latin-1').read(); res = []
        for x in a.addrs.split(','):
            r = check(c, text, int(x, 16), S, unit, a.near); r['unit'] = unit; r['claimed'] = None; res.append(r)
    else:
        sel = [u for u in units if not a.tree or u in a.tree or os.path.basename(u) in a.tree]
        res = _lanes(run_unit, [(u, paths, a.near, S) for u in sel], jobs)
    # Unbound symbols: infer the base from fe-exact functions (image operand - addend at every site); a
    # unique base checks the symbol's sites in the other functions (class suffix ~inf). Disagreeing
    # exact sites are binding or tool problems (CONFLICT).
    obs = {}
    for r in res:
        if 'error' in r or not r['exact']: continue
        for u in r['uobs']: obs.setdefault(tuple(u['key']) if isinstance(u['key'], list) else u['key'], set()).add((u['img'] - u['add']) & 0xffffffff)
    inferred = {k: next(iter(v)) for k, v in obs.items() if len(v) == 1}
    conflicts = {k: v for k, v in obs.items() if len(v) > 1}
    cache = fe.SCR + '/relchk_inferred.json'      # a tree run's inferred bases serve single-unit runs
    if a.tree is not None and not a.tree:
        json.dump([[list(k) if isinstance(k, tuple) else k, v] for k, v in inferred.items()], open(cache, 'w'))
    elif a.tree is None and os.path.exists(cache):
        for k, v in json.load(open(cache)): inferred.setdefault(tuple(k) if isinstance(k, list) else k, v)
    for r in res:
        if 'error' in r: continue
        for u in r['uobs']:
            b = inferred.get(u['key'])
            if b is None or (u['near'] and not a.near): continue
            r['checked'] += 1; ours = (b + u['add']) & 0xffffffff
            if ours != u['img']:
                r['hits'].append(dict(u, cls='INFER', ours=ours))
    nh = 0
    for r in sorted(res, key=lambda r: (r.get('unit', ''), r.get('addr', 0))):
        if 'error' in r:
            if r['error'] not in ('fragment',) and not r['error'].startswith('nosymbol'): print('%08X %s ERROR %s' % (r['addr'], r.get('unit', ''), r['error']))
            continue
        if a.shift: r['hits'] = r['hits'] + r['shift']
        if r['hits'] or a.tree is None:
            tag = 'EXACT' if r['exact'] else 'diff=%d' % r['diff']
            print('%08X %-26s %-36s %s%s checked=%d hits=%d%s' % (r['addr'], r['unit'][4:30], r['sym'][:36], tag, ' CLAIMED' if r['claimed'] else '', r['checked'], len(r['hits']), ' unknown=' + ','.join(r['unknown'])[:120] if (a.unknown or a.tree is None) and r['unknown'] else ''))
            for h in r['hits']:
                nh += 1
                print('    %-6s %x %-44s img=%08x (%s) ours=%s+%x=%s%s' % (h['cls'], h['at'], h['ins'], h['img'], describe(h['img'], dict(objs, **S['parents'], **{('~' + (k if isinstance(k, str) else k[1])): (v, None) for k, v in inferred.items()})), h['sym'][:40], h['add'], '%08x' % h['ours'] if h.get('ours') is not None else '?', ' near' if h['near'] else ''))
        if a.lits:
            for h in r['ambig']: print('    LIT-AMBIG %08X %x %s bound=%08x img=%08x' % (r['addr'], h['at'], h['sym'], h['bound'] + h['add'], h['img']))
    if a.tree is not None:
        ok = [r for r in res if 'error' not in r]
        unk = {}
        for r in ok:
            for u in r['unknown']: unk[u] = unk.get(u, 0) + 1
        print('functions %d checked-operands %d hits %d (in %d functions; %d exact-by-fe, %d claimed) lit-ambig %d shift %d unknown-symbols %d errors %d' % (
            len(ok), sum(r['checked'] for r in ok), nh, sum(1 for r in ok if r['hits']), sum(1 for r in ok if r['hits'] and r['exact']),
            sum(1 for r in ok if r['hits'] and r['claimed']), sum(len(r['ambig']) for r in ok), sum(len(r['shift']) for r in ok), len(unk), len(res) - len(ok)))
        print('inferred bases %d, unbound symbols never seen in an exact function %d, conflicts %d' % (len(inferred), len({u['key'] if not isinstance(u['key'], list) else tuple(u['key']) for r in ok for u in r['uobs']} - set(inferred) - set(conflicts)), len(conflicts)))
        for k, v in conflicts.items(): print('  CONFLICT %s %s' % (k, ' '.join('%08x' % x for x in sorted(v))))
        if a.unknown: print('unknown:', ' '.join('%s(%d)' % kv for kv in sorted(unk.items(), key=lambda kv: -kv[1])[:80]))
    if a.json:
        json.dump([dict(r, unknown=list(r.get('unknown', []))) for r in res], open(a.json, 'w'), indent=0, default=str)

if __name__ == '__main__': main()
