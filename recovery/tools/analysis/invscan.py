#!/usr/bin/env python3
"""invscan.py [unit:addr ..] [--from FEALL.json] [--skip u1,u2] [--json OUT] [--list] [--write unit:addr:KEY]

Loop-invariant spelling screen (MATCHING_GUIDE 2.7 rule 8b, 3.7 "A loop-invariant: named local or inline
expression"). Two opposite rewrites, each site alone, ranked by the sdeck key (EH, named calls, jcc/jmp/call/ret
count distance, control-flow hunks, rows) against the base with fnsweep.better:

  inline : a named local assigned once from a loop-invariant expression (parameters, other unmodified locals,
           ALL_CAPS constants, literals; no calls, loads through pointers or globals) before a loop that reads it
           -> the expression written at every use, the declaration (or the single `v = E;` store) removed.
           A named local is its own web: VC6 keeps it in its own home and reloads it where it is read, while
           an expression written inside the loop becomes a compiler-hoisted temporary (world_rivers 0x005C3A3E:
           `int straight = river_dir ^ 2;` reloaded every iteration; `dir == (river_dir ^ 2)` gives the image's
           callee-saved temporary, frame home and loop-head reload).
  name   : an arithmetic subexpression inside a loop whose operands the loop never modifies -> `T inv_N = E;`
           before the innermost (and, when different, the outermost) loop it is invariant in, every equal
           occurrence in that loop renamed.

Default work list: the non-exact rows of --from (feall --all output). --list prints the sites without compiling.
--json writes one row per variant. --write applies one variant (KEY as printed) to the unit.
Lanes FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1. Screens only; check every winner by hand (the hoist must be real
invariance: no aliasing store through a pointer to the operand), then `recover measure`."""
import sys, os, re, json, threading
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S)
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, rules as RL, sdeck, fnsweep, fnbeam as FB

INTT = {'int', 'short', 'char', 'signed char', 'unsigned char', 'unsigned short', 'bool', 'BOOL', 'BYTE', 'WORD',
        'int8_t', 'int16_t', 'int32_t', 'uint8_t', 'uint16_t', 'long', 'unsigned', 'unsigned int', 'unsigned long',
        'DWORD', 'UINT', 'uint32_t', 'LONG', 'size_t'}
UNS = {'unsigned', 'unsigned int', 'unsigned long', 'DWORD', 'UINT', 'uint32_t', 'size_t'}
OPS = r'(?:<<|>>|[-+*/%&|^])'
ATOM = r'(?:(?<![\w.>])(?<!::)[A-Za-z_]\w*\b(?!\s*(?:\(|\[|\.|->|::))|\b(?:0x[0-9A-Fa-f]+|\d+)[uUlL]*\b)'
CHAIN = re.compile(ATOM + r'(?:\s*' + OPS + r'(?!=)\s*' + ATOM + r')+')
BITOP = re.compile(r'(?<![&|])[&|^](?![&|])')


def operand_ids(E):
    return [x for x in re.findall(r'(?<![\w])[A-Za-z_]\w*', E) if not re.fullmatch(r'0x[0-9A-Fa-f]+', x)]


def invariant(F, mt, E, types, s, e):
    """every identifier of E is an int-like local/parameter not modified or address-taken in [s, e), or a constant"""
    ids = operand_ids(E)
    for i in ids:
        if i in types:
            if types[i] not in INTT: return False
            if FB.modified(mt, i, s, e) or FB.addr_taken(mt, i, F.b0, F.b1): return False
        elif not re.fullmatch(r'[A-Z_][A-Z0-9_]*', i): return False
    return True


def stmt_start_ok(mt, p):
    """p is a statement start where a declaration may be inserted"""
    prev = mt[:p].rstrip()
    if not prev or prev[-1] not in ';{}': return False
    return not re.search(r'\belse\s*$', prev)


def var_ty(types, E):
    tys = [types[i] for i in operand_ids(E) if i in types]
    return 'unsigned' if any(t in UNS for t in tys) else 'int'


def sites(t, addr):
    lo, hi, _, _ = fnsweep.span(t, addr); mt = RL.mask(t)
    F = FB.fn_of(t, mt, lo, hi)
    if F is None: return []
    types = F.decl_types(); out = []
    loops = [l for l in F.loops if not re.match(r'while', mt[l[0]:]) or not mt[:l[0]].rstrip().endswith('}')
             or mt[l[1] - 1] != ';']
    # ---- inline: `T v = E;` or `v = E;` (the only write of v) before a loop that reads v
    decls = F.decls()
    names = {}
    for d in decls: names.setdefault(d['name'], []).append(d)
    for v, ds in names.items():
        if len(ds) != 1 or v in F.params: continue
        d = ds[0]
        if d['ty'] not in INTT: continue
        o = FB.occ(mt, v, F.b0, F.b1)
        if d['init'] is not None:
            E = d['init'].strip(); ws, we = d['s'], d['e']; rm = (t.rfind('\n', 0, d['s']), d['e'])
            after = [p for p in o if p >= we]
            if len(o) - len(after) != 1: continue        # only the declaration itself before
        else:
            dn = d['s'] + mt[d['s']:d['e']].find(v)
            st = [p for p in o if re.match(FB.MOD, mt[p + len(v):]) or re.search(r'(\+\+|--)\s*$', mt[max(0, p - 3):p])]
            if len(st) != 1 or not re.match(r'\s*=(?!=)', mt[st[0] + len(v):]): continue
            p = st[0]
            if not stmt_start_ok(mt, p): continue
            sc = mt.find(';', p)
            E = t[mt.find('=', p) + 1:sc].strip(); ws, we = p, sc + 1
            if any(q < ws and q != dn for q in o): continue
            after = [q for q in o if q >= we]
            rm = (t.rfind('\n', 0, p), sc + 1)
        if not after or not FB.pure(E) or '(' in RL.mask(E).replace('(int)', '').replace('(unsigned)', ''): continue
        if not operand_ids(E) and not re.search(OPS, E): continue
        if re.search(r'[\[\]]|->|\.', E): continue
        if FB.modified(mt, v, we, F.b1) or FB.addr_taken(mt, v, F.b0, F.b1): continue
        blk = F.block_of(ws)
        if blk is None or any(q > blk[1] for q in after): continue
        inl = [l for l in loops if l[0] >= we and any(l[0] <= q < l[1] for q in after)]
        if not inl: continue
        # operands unchanged from the store to the last read (and through every loop holding a read)
        reg = max([after[-1] + 1] + [l[1] for l in loops if l[0] > ws and any(l[0] <= q < l[1] for q in after)])
        if not invariant(F, mt, E, types, ws, reg): continue
        if FB.back_goto(F, ws): continue
        rep = E if re.fullmatch(r'\w+', E) else '(' + E + ')'
        body = FB.rename(t, mt, v, rep, we, blk[1])  # v is never written again
        new = t[:rm[0]] + body + t[blk[1]:]
        out.append(('inline:%s@L%d' % (v, t.count('\n', 0, ws) + 1), new))
    # ---- name: an invariant arithmetic chain inside a loop
    seen = set()
    for m in CHAIN.finditer(mt, F.b0, F.b1):
        E = re.sub(r'\s+', ' ', m.group(0)).strip()
        p, q = m.start(), m.end()
        if not any(i in types for i in operand_ids(E)): continue   # all-constant chains fold
        # bounded by tokens of lower precedence than every operator of the chain
        pre = mt[:p].rstrip(); post = mt[q:].lstrip()
        if pre.endswith(('.', '->', '::', '&', '*', '!', '~', '-', '+')) and not pre.endswith(('&&', '||')): continue
        if re.search(r'\b(return|case)$', pre): continue
        hard = pre[-1:] in '([,=;?:' or pre.endswith(('&&', '||'))
        hardpost = post[:1] in ')],;?:' or post.startswith(('&&', '||'))
        if not (hard and hardpost):
            if BITOP.search(E): continue
            if not (re.search(r'(==|!=|<=|>=|<|>)$', pre) or hard) or not (re.match(r'(==|!=|<=|>=|<(?!<)|>(?!>))', post) or hardpost):
                continue
        if pre.endswith('=') and re.search(r'[-+*/%&|^<>]=$', pre): continue
        lps = [l for l in loops if l[0] < p < l[1]]
        if not lps: continue
        lps.sort(key=lambda l: l[0])
        inv = [l for l in lps if invariant(F, mt, E, types, l[0], l[1])]
        if not inv: continue
        # for-loop init clause runs once: skip an occurrence there
        cands = {inv[-1], inv[0]}
        for L in sorted(cands):
            if (E, L) in seen: continue
            seen.add((E, L))
            hm = re.match(r'for\s*\(', mt[L[0]:])
            if hm:
                p0 = L[0] + hm.end() - 1; s1 = mt.find(';', p0)
                if p < s1: continue
            if not stmt_start_ok(mt, L[0]): continue
            pat = re.compile(r'(?<![\w.>])' + r'\s*'.join(re.escape(x) for x in re.findall(r'\w+|<<|>>|\S', E)) + r'(?!\w)')
            occs = [x for x in pat.finditer(mt, L[0], L[1])]
            if hm:
                occs = [x for x in occs if x.start() > mt.find(';', L[0] + hm.end() - 1)]
            occs = [x for x in occs if any(x.start() == y.start() and x.end() == y.end() for y in CHAIN.finditer(mt, x.start() - 1 if x.start() else 0, x.end()))] or [m]
            nm = FB.unique_name(mt, 'inv')
            ls = t.rfind('\n', 0, L[0]); ind = re.match(r'[ \t]*', t[ls + 1:]).group(0)
            parts = []; last = L[0]
            for x in occs:
                parts.append(t[last:x.start()]); parts.append(nm); last = x.end()
            new = t[:ls + 1] + ind + '%s %s = %s;\n' % (var_ty(types, E), nm, E) + ind + ''.join(parts) + t[last:]
            out.append(('name:%s@L%d%s' % (E.replace(' ', ''), t.count('\n', 0, p) + 1,
                        '/outer' if L == inv[0] and len(inv) > 1 else ''), new))
    return out


def main():
    a = sys.argv[1:]
    opt = lambda k, d=None: a[a.index(k) + 1] if k in a else d
    skip = set((opt('--skip') or '').split(',')) - {''}
    work = []
    pos = [x for i, x in enumerate(a) if ':' in x and not x.startswith('-') and (i == 0 or a[i - 1] not in ('--from', '--json', '--skip', '--write'))]
    for x in pos:
        u, ad = x.split(':')[:2]; work.append((u if u.endswith('.cpp') else u + '.cpp', int(ad, 16), ''))
    if opt('--from'):
        for r in json.load(open(opt('--from'))):
            if r.get('exact') or r.get('diff') is None: continue
            u = r['unit'][4:]
            if os.path.basename(u) in skip or u in skip: continue
            work.append((u, int(r['addr'], 16), r['sym']))
    if opt('--write'):
        u, ad, key = opt('--write').split(':', 2)
        path = fe.R + '/src/' + u; t = open(path, encoding='latin-1').read()
        v = dict(sites(t, int(ad, 16)))
        open(path, 'w', encoding='latin-1').write(v[key]); print('wrote', key); return
    base = int(os.environ.get('FE_PFX_BASE', '8')); jobs = int(os.environ.get('FE_JOBS', '5'))
    lock = threading.Lock(); free = list(range(base, base + jobs))
    outf = open(opt('--json'), 'w') if opt('--json') else None

    def ev(job):
        u, ad, lo, hi, text = job
        with lock: lane = free.pop()
        try: return sdeck.evaluate(u, ad, lo, hi, text, lane)
        except Exception: return None
        finally:
            with lock: free.append(lane)
    with ThreadPoolExecutor(jobs) as ex:
        for u, ad, sym in work:
            t = open(fe.R + '/src/' + u, encoding='latin-1').read()
            try:
                vs = sites(t, ad); _, _, lo, hi = fnsweep.span(t, ad)
            except Exception as e:
                print('SKIP %08X %s %s' % (ad, u, e), flush=True); continue
            if not vs: continue
            if '--list' in a:
                for k, _ in vs: print('%08X %-24s %s' % (ad, u, k))
                continue
            B = ev((u, ad, lo, hi, t))
            res = list(ex.map(ev, [(u, ad, lo, hi, v) for _, v in vs]))
            for (k, _), r in zip(vs, res):
                tag = 'WIN' if fnsweep.better(r, B) else ('FAIL' if r is None else '   ')
                print('%s %08X %-22s %-30s %s -> %s %s' % (tag, ad, u[:22], sym[:30], B, r, k), flush=True)
                if outf: outf.write(json.dumps(dict(unit=u, addr='%08X' % ad, sym=sym, key=k, base=B, res=r,
                                                    win=fnsweep.better(r, B))) + '\n'); outf.flush()


if __name__ == '__main__':
    main()
