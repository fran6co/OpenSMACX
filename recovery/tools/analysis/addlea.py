#!/usr/bin/env python3
"""addlea.py scan --from FEALL.json [--all] [--json F] [--quiet] | scan <unit> <0xADDR[,..]> [--src ALT]
       addlea.py sweep <unit> <0xADDR> [--src ALT] [--steps N] [--write] [--show]
       addlea.py tree --from FEALL.json [--only A,..] [--skip A,..] [--max-rows N] [--steps N] [--json F] [--write]

Operand-order screen (MATCHING_GUIDE 2.7b, enemy_planet_buster / tech_achieved 52ca42f49c). VC6 adds in place
(`add r1,r2`) when the LEFT operand of a sum dies in r1 and forms a new register (`lea r3,[a+b]`) when it lives
on; equal-width two-memory compares fold the second-loaded operand. Both orders are set by the source symbol
(a named local vs the expression, which variable), not by the text order alone.

scan: per function, the fe alignment's differing hunks are searched for
  lea/add   one side `lea rX,[rA+rB(*k)(+d)]`, the other `add rA,rB` (either direction)
  leaswap   both sides `lea` over the same base/index pair in the other order (`[edi+edx]` vs `[edx+edi]`)
  fold      one side `cmp [m],r` / `cmp r,[m]`, the other `mov r2,[m]` + `cmp r2,r` (register-register compare)
  foldside  both fold, the memory operand on the other side of the compare (`cmp [F],r` vs `cmp r,[P]`)
Each site is mapped to our source line through the /FAsc listing; a site inside an expanded header inline
maps to the unit line that called it (`via file.h:L`).

sweep: rewrites at the site statements only, each changing the operand order as VC6 sees it without changing
the value, measured singly and kept greedily (re-scanned after each step):
  plusswap  `a + b` -> `b + a` (both operands side-effect free; not inside a longer +/- chain on the left)
  subsc     `X[i]` -> `*(X + i)` / `*(i + X)`, `X[i].f` -> `(X + i)->f` / `(i + X)->f`
  cmpswap   rules.py compare mirror
  dename_*  denamesweep.py use / before / reuse / name (a named local vs the read in place)
  localreuse / inlineidx   fnbeam.py: a loop or index variable replaced by an existing dead one / a named index
Ranking: EH distance, named-call distance, frame-size distance, then fnsweep.better on the rest (branch counts,
hunks, rows), so a kept step never breaks a higher rung. Lanes FE_PFX_BASE..+FE_JOBS-1. Screen only: confirm
with `recover measure`. Run under `uv run python`."""
import sys, os, re, json, argparse, collections
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S)
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, tailscan, fnsweep, rules as RL
import fnbeam as FB
import denamesweep as DN

REG = r'(?:e[abcd]x|esi|edi|ebp)'
LEA = re.compile(r'lea (%s), \[(%s) \+ (%s)(?:\*(\d))?(?: ([+-]) (0x[0-9a-f]+|\d+))?\]$' % (REG, REG, REG))
ADD = re.compile(r'add (%s), (%s)$' % (REG, REG))
CMPM1 = re.compile(r'cmp (byte|word|dword) ptr (\[[^\]]+\]), (\w+)$')
CMPM2 = re.compile(r'cmp (\w+), (byte|word|dword) ptr (\[[^\]]+\])$')
CMPRR = re.compile(r'cmp (%s|[abcd][lx]|si|di), (%s|[abcd][lx]|si|di)$' % (REG, REG))
MOVM = re.compile(r'mov(?:zx|sx)? (\w+), (byte|word|dword) ptr (\[[^\]]+\])$')


def nmem(m):
    return re.sub(r'\b(?:e[abcd]x|esi|edi|ebp|esp)\b', 'R', m)


def listing_lines(cod, sym, unitbase):
    """/FAsc listing -> {offset: (unit line, header tag or '')}; header lines keep the last unit line seen"""
    i = cod.find(sym + '\tPROC')
    if i < 0: i = cod.find(sym + ' PROC')
    e = cod.find(sym + '\tENDP', i)
    if e < 0: e = cod.find(sym + ' ENDP', i)
    if i < 0: return {}
    res, uline, line, fname = {}, 0, 0, unitbase
    for l in cod[i:e].split('\n'):
        l = l.rstrip('\r')
        m = re.match(r'; File (.*)$', l)
        if m:
            fname = re.split(r'[\\/]', m.group(1).strip())[-1].lower(); continue
        m = re.match(r'; (\d+)\s*:', l)
        if m:
            line = int(m.group(1))
            if fname == unitbase: uline = line
            continue
        m = re.match(r'  ([0-9a-f]{5})\t', l)
        if m:
            res[int(m.group(1), 16)] = (uline, '' if fname == unitbase else '%s:L%d' % (fname, line))
    return res


def line_at(lm, off):
    ks = [k for k in lm if k <= off]
    return lm[max(ks)] if ks else (0, '')


def hunks(rows):
    out, cur = [], []
    for r in rows:
        if r[0] == '  ':
            if cur: out.append(cur); cur = []
        else: cur.append(r)
    if cur: out.append(cur)
    return out


def sites_of(r, lm, lo):
    """-> list of dict(cls, img, ours, iaddr, ooff, line, via)"""
    out = []
    for h in hunks(r['rows']):
        I = [o for k, o, c in h if o is not None]
        C = [c for k, o, c in h if c is not None]
        if not C: continue
        hl = sorted({line_at(lm, c[0])[0] for c in C} - {0}) if len(C) <= 16 else []
        def add(cls, io, co):
            ln, via = line_at(lm, co[0])
            out.append(dict(hlines=hl, cls=cls, img=io[1] if io else '', ours=co[1], iaddr='%08X' % (lo + io[0]) if io else '',
                            ooff='%x' % co[0], line=ln, via=via))
        il = [o for o in I if LEA.match(o[1])]; ia = [o for o in I if ADD.match(o[1])]
        ol = [c for c in C if LEA.match(c[1])]; oa = [c for c in C if ADD.match(c[1])]
        used = set()
        if len(il) > len(ol) and len(oa) > len(ia):
            for io, co in zip(il, oa): add('img-lea/ours-add', io, co); used.add(id(co))
        if len(ia) > len(oa) and len(ol) > len(il):
            for io, co in zip(ia, ol): add('img-add/ours-lea', io, co); used.add(id(co))
        for io in il:
            mi = LEA.match(io[1])
            for co in ol:
                mo = LEA.match(co[1])
                if id(co) in used: continue
                if (mi.group(4), mi.group(5), mi.group(6)) == (mo.group(4), mo.group(5), mo.group(6)) and \
                        mi.group(2) != mi.group(3) and (mi.group(2), mi.group(3)) == (mo.group(3), mo.group(2)) and \
                        (mi.group(4) or '1') == '1':
                    add('leaswap', io, co); used.add(id(co)); break
        # compare folding
        ic1 = [o for o in I if CMPM1.match(o[1])]; ic2 = [o for o in I if CMPM2.match(o[1])]
        oc1 = [c for c in C if CMPM1.match(c[1])]; oc2 = [c for c in C if CMPM2.match(c[1])]
        irr = [o for o in I if CMPRR.match(o[1])]; orr = [c for c in C if CMPRR.match(c[1])]
        imov = {nmem(MOVM.match(o[1]).group(3)) for o in I if MOVM.match(o[1])}
        omov = {nmem(MOVM.match(c[1]).group(3)) for c in C if MOVM.match(c[1])}
        for io in ic1 + ic2:
            m = CMPM1.match(io[1]) or CMPM2.match(io[1]); mem = nmem(m.group(2) if CMPM1.match(io[1]) else m.group(3))
            if orr and mem in omov and len(oc1) + len(oc2) < len(ic1) + len(ic2):
                add('fold:img-mem/ours-rr', io, orr[0]); break
        for co in oc1 + oc2:
            m = CMPM1.match(co[1]) or CMPM2.match(co[1]); mem = nmem(m.group(2) if CMPM1.match(co[1]) else m.group(3))
            if irr and mem in imov and len(ic1) + len(ic2) < len(oc1) + len(oc2):
                add('fold:img-rr/ours-mem', irr[0], co); break
        if (ic1 and oc2 and not oc1) or (ic2 and oc1 and not ic1):
            add('foldside', (ic1 or ic2)[0], (oc2 or oc1)[0])
    return out


def compile_scan(unit, text_path, pfx):
    c, cod = tailscan.compile_listing(unit, text_path, pfx)
    return c, cod


def scan_fn(unit, addr, text, c, cod):
    r = fe.evaluate(c, text, addr)
    if 'error' in r: return dict(addr='%08X' % addr, unit=unit, error=r['error'])
    lm = listing_lines(cod or '', r['sym'], os.path.basename(unit).lower())
    ss = sites_of(r, lm, r['lo'])
    lines = text.split('\n')
    for s in ss:
        s['src'] = lines[s['line'] - 1].strip()[:110] if 0 < s['line'] <= len(lines) else ''
    return dict(addr='%08X' % addr, unit=unit, sym=r['sym'], diff=r['diff'], exact=r['exact'], sites=ss)


def run_unit(unit, addrs, src, pfx):
    text = open(src, encoding='latin-1').read()
    c, cod = compile_scan(unit, src, pfx)
    if c is None: return [dict(addr='%08X' % a, unit=unit, error='COMPILE FAIL') for a in addrs]
    out = []
    for a in addrs:
        try: out.append(scan_fn(unit, a, text, c, cod))
        except Exception as e: out.append(dict(addr='%08X' % a, unit=unit, error=repr(e)))
    return out


def work_from(path, all_=False, exact_only=False):
    work = {}
    for r in json.load(open(path)):
        if exact_only and not r.get('exact'): continue
        if not exact_only and not all_ and r.get('exact'): continue
        u = r['unit'] if r['unit'].startswith(('game/', 'libs/')) else 'game/' + r['unit']
        work.setdefault(u, []).append(int(str(r['addr']), 16))
    return sorted(work.items())


def scan_tree(work, base, jobs):
    def lane(k):
        res = []
        for i in range(k, len(work), jobs):
            u, ad = work[i]
            res += run_unit(u, ad, fe.R + '/' + u, str(base + k))
        return res
    allr = []
    with ThreadPoolExecutor(jobs) as ex:
        for o in ex.map(lane, range(jobs)): allr += o
    return allr


# ---------------------------------------------------------------- rewrites
OPEND = set('abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_)]')
LBOUND = ('(', ',', '=', '<', '>', '&', '|', '?', ':', '[', '{', ';', '^', '!', 'n')  # 'n': `return`
IDC = set('abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_')


def _back_ws(mt, j):
    while j >= 0 and mt[j] in ' \t\r\n': j -= 1
    return j


def _fwd_ws(mt, j):
    while j < len(mt) and mt[j] in ' \t\r\n': j += 1
    return j


def _match_back(mt, j, op, cl):
    d = 0
    while j >= 0:
        if mt[j] == cl: d += 1
        elif mt[j] == op:
            d -= 1
            if d == 0: return j
        j -= 1
    return -1


def left_term(mt, i):
    """start of the multiplicative term ending before index i, or None when unsafe"""
    j = _back_ws(mt, i - 1)
    while True:
        if j < 0: return None
        c = mt[j]
        if c == ']':
            j = _match_back(mt, j, '[', ']')
            if j < 0: return None
            j = _back_ws(mt, j - 1)
            continue   # the subscript's base follows
        if c == ')':
            k = _match_back(mt, j, '(', ')')
            if k < 0: return None
            p = _back_ws(mt, k - 1)
            if p >= 0 and mt[p] in IDC:
                w = p
                while w >= 0 and mt[w] in IDC: w -= 1
                word = mt[w + 1:p + 1]
                if word not in ('return', 'if', 'while', 'switch'): return None   # a call
            start = k; j = p
        elif c in IDC:
            k = j
            while k >= 0 and mt[k] in IDC: k -= 1
            word = mt[k + 1:j + 1]
            if word in ('return', 'case'): return None
            start = k + 1; j = _back_ws(mt, k)
        else:
            return None
        # what precedes the primary
        if j >= 1 and mt[j - 1:j + 1] == '->':
            j = _back_ws(mt, j - 2); continue
        if j >= 0 and mt[j] == '.' :
            j = _back_ws(mt, j - 1); continue
        if j >= 1 and mt[j - 1:j + 1] == '::':
            j = _back_ws(mt, j - 2); continue
        if j >= 0 and mt[j] in '*/%':
            q = _back_ws(mt, j - 1)
            if q >= 0 and mt[q] in OPEND and not (mt[j] == '*' and mt[q - 1:q + 1] in ('++', '--')):
                if mt[j] in '/%' or True:
                    j = q; continue
            # unary deref: part of the term
            start = j; j = q
        if j >= 0 and mt[j] in '-+' and (j < 1 or mt[j - 1] not in OPEND or mt[j - 1:j + 1] in ('++', '--')):
            if mt[j - 1:j + 1] in ('++', '--') or (j >= 1 and mt[j - 1] == mt[j]): return None
            q = _back_ws(mt, j - 1)
            if q < 0 or mt[q] not in OPEND: return None   # unary minus/plus: refuse
        if j >= 0 and mt[j] in '!~&' and (j < 1 or _back_ws(mt, j - 1) < 0 or mt[_back_ws(mt, j - 1)] not in OPEND):
            if mt[j] == '&' and mt[j - 1:j + 1] == '&&': pass
            else: return None
        # boundary
        if j < 0: return None
        b = mt[j]
        if b in '+-': return None    # inside a +/- chain on the left
        if b == '=' and j >= 1 and mt[j - 1] in '+-*/%&|^<>!=' and mt[j - 1:j + 1] not in ('==', '!=', '<=', '>='):
            return None if mt[j - 1] in '+-' else start
        if b in LBOUND: return start
        return None


def right_term(mt, i):
    """end (exclusive) of the multiplicative term starting after index i, or None"""
    n = len(mt)
    j = _fwd_ws(mt, i + 1)
    while True:
        while j < n and mt[j] in '*&' and False: j += 1
        if j >= n: return None
        if mt[j] in '-+!~&*': return None
        if mt[j] == '(':
            k = RL.match(mt, j, '(', ')')
            if k < 0: return None
            j = k + 1
            q = _fwd_ws(mt, j)
            if q < n and (mt[q] in IDC or mt[q] == '('): return None   # a cast
        elif mt[j] in IDC:
            k = j
            while k < n and mt[k] in IDC: k += 1
            word = mt[j:k]
            if word in ('sizeof', 'new', 'delete'): return None
            j = k
        else:
            return None
        while True:   # postfix
            q = _fwd_ws(mt, j)
            if q < n and mt[q] == '[':
                k = RL.match(mt, q, '[', ']')
                if k < 0: return None
                j = k + 1; continue
            if q < n and mt[q] == '(': return None   # a call
            if mt[q:q + 2] == '->' or (q < n and mt[q] == '.' and not mt[q + 1:q + 2].isdigit()):
                q = _fwd_ws(mt, q + (2 if mt[q] == '-' else 1))
                k = q
                while k < n and mt[k] in IDC: k += 1
                if k == q: return None
                j = k; continue
            if mt[q:q + 2] in ('++', '--'): return None
            break
        q = _fwd_ws(mt, j)
        if q < n and mt[q] in '*/%' and mt[q + 1:q + 2] != '=':
            j = _fwd_ws(mt, q + 1); continue
        b = mt[q:q + 2]
        if q < n and (mt[q] in '),;]?:+-|^' or mt[q] in '<>' or b in ('==', '!=', '&&') or (mt[q] == '&')):
            if b in ('+=', '-=', '|=', '^=', '<<=') or (mt[q] in '<>' and mt[q + 1:q + 2] == '='
                                                         and False): return None
            return j
        return None


BAD = re.compile(r'\+\+|--|(?<![=!<>])=(?!=)|\w\s*\(')


def rule_plusswap(t, mt, lo, hi):
    out = []
    for m in re.finditer(r'\+', mt[lo:hi]):
        i = lo + m.start()
        if mt[i - 1] in '+' or mt[i + 1] in '+=': continue
        p = _back_ws(mt, i - 1)
        if p < 0 or mt[p] not in OPEND: continue
        s = left_term(mt, i); e = right_term(mt, i)
        if s is None or e is None: continue
        A, B = t[s:i].strip(), t[i + 1:e].strip()
        if not A or not B or A == B: continue
        if BAD.search(re.sub(r'\b(?:int|unsigned|short|char|long)\s*\)', ')', mt[s:i])) or BAD.search(mt[i + 1:e]):
            continue
        if '\n' in t[s:e] and ('//' in t[s:e]): continue
        out.append((s, e, B + ' + ' + A, 'plusswap:%s+%s' % (A[:24], B[:24]), s))
    return out


SUB = re.compile(r'(?<![\w\.>\]])([A-Za-z_]\w*(?:\s*(?:\.|->)\s*[A-Za-z_]\w*|\[[^\[\]\n;]*\])*)\[([^\[\]\n;]+)\]')


def rule_subsc(t, mt, lo, hi):
    out = []
    for m in SUB.finditer(mt, lo, hi):
        X, i = m.group(1).strip(), m.group(2).strip()
        if BAD.search(X) or BAD.search(i) or not X: continue
        if re.fullmatch(r'\d+', i) or X in ('sizeof',): continue
        s, e = m.start(), m.end()
        pre = mt[_back_ws(mt, s - 1)] if s else ''
        if pre in '&' and mt[s - 2:s] != '&&': continue   # &X[i]: keep
        q = _fwd_ws(mt, e)
        ii = i if re.fullmatch(r'\w+', i) else '(' + i + ')'
        if mt[q:q + 1] == '.' and not mt[q + 1:q + 2].isdigit():
            out.append((s, q + 1, '(%s + %s)->' % (X, ii), 'subsc:ptr', s))
            out.append((s, q + 1, '(%s + %s)->' % (ii, X), 'subsc:ptr-idx', s))
        else:
            out.append((s, e, '*(%s + %s)' % (X, ii), 'subsc:deref', s))
            out.append((s, e, '*(%s + %s)' % (ii, X), 'subsc:deref-idx', s))
    return out


NARROW = {'char', 'signed char', 'unsigned char', 'short', 'unsigned short', 'short int', 'uint8_t', 'int8_t',
          'uint16_t', 'int16_t', 'BYTE', 'WORD', 'bool'}


def rule_stmtname(t, mt, lo, rngs):
    """a pure lvalue chain read in the site's statement -> `T named_K = E;` just before that statement, the
    reads of that statement only through it (enemy_planet_buster's hit_faction; later statements keep E)"""
    F = DN._fn(t, mt, lo); out = []
    if F is None: return out
    used = set(re.findall(r'\w+', mt)); P = DN.purefns(); macros = DN.headers()[0]
    for a, b in rngs:
        seen = {}
        for m in DN.CHAIN.finditer(mt, a, b):
            full = m.group(0)
            cuts = [len(full)] + [k for k in range(1, len(full)) if full[k:k + 2] == '->' or full[k] == '['
                                  and full[:k].count('[') == full[:k].count(']')]
            for k in cuts:
                E = re.sub(r'\s+', '', full[:k])
                if '->' not in E and '[' not in E and '.' not in E: continue
                seen.setdefault(E, []).append((m.start(), m.start() + k))
        for E, occs in seen.items():
            if not DN.pure(E): continue
            ty = DN.chain_type(E, F)
            if ty is None: continue
            bad = False
            for s0, s1 in occs:
                if re.match(r'\s*\.', mt[s1:s1 + 3]) or \
                        re.match(r'\s*(?:=(?!=)|\+=|-=|\*=|/=|%=|\|=|&=|\^=|<<=|>>=|\+\+|--)', mt[s1:s1 + 4]) or \
                        (re.search(r'(?:&|\+\+|--)\s*$', mt[max(0, s0 - 3):s0]) and not re.search(r'&&\s*$', mt[max(0, s0 - 3):s0])):
                    bad = True; break
            if bad: continue
            blks = [bb for bb in F.blocks if bb[0] < occs[0][0] and occs[-1][1] < bb[1]]
            if not blks: continue
            blk = max(blks, key=lambda bb: bb[0])
            ls = DN.stmt_line(F, blk, occs[0][0])
            if ls is None: continue
            head = mt[ls:occs[0][0]]
            if re.match(r'\s*(?:for|while|do|else|switch|case|default)\b', head) or re.search(r'&&|\|\||\?', head): continue
            end = occs[-1][1]
            if any(l0 <= occs[0][0] < l1 and not (l0 <= ls < l1) for l0, l1 in F.loops): continue
            if any(ls <= L < end for L in F.labels): continue
            ok = True
            for i in DN.ids_of(E):
                if i != 'this' and (FB.modified(mt, i, ls, end) or FB.addr_taken(mt, i, ls, end)): ok = False
            for cm in DN.CALL.finditer(mt, ls, end):
                n = cm.group(1)
                if n in DN.NOTCALL or n in macros or n in P: continue
                q = RL.match(mt, cm.end() - 1, '(', ')')
                if q < 0 or q < end: ok = False   # runs before the last read
            if re.search(r'\b(?:new|delete)\b', mt[ls:end]): ok = False
            for am in DN.ASSIGN.finditer(mt, ls, end):
                if am.group(0) in ('++', '--'): ok = False; break
                lhs = DN.lhs_before(mt, am.start(), ls)
                if not lhs or DN.plain_local(lhs, F) is None: ok = False; break
            if not ok: continue
            k = 1; nn = 'named_1'
            while nn in used: k += 1; nn = 'named_%d' % k
            parts = []; last = ls
            for s0, s1 in occs: parts.append(t[last:s0]); parts.append(nn); last = s1
            tys = [ty] + (['int'] if ty in NARROW else [])
            for ty2 in tys:
                decl = FB.type_text(ty2) + nn + ' = ' + t[occs[0][0]:occs[0][1]] + ';'
                out.append((ls, last, '\n' + DN.ind_at(t, ls) + decl + ''.join(parts),
                            'stmtname%s:%s' % ('' if ty2 == ty else '-int', E[:40]), ls))
    return out


def _dead_after(mt, v, p, e):
    """after p (to the body end e), v is not mentioned or is next mentioned by a plain store / for-init store"""
    m = re.search(r'(?<![\w\.>])%s\b' % re.escape(v), mt[p:e])
    return not m or bool(re.match(r'\s*=[^=]', mt[p + m.end():]))


def rule_loopreuse(t, mt, lo, rngs):
    """`for (int L = ..)` around a site -> the whole loop written with an existing function-scope variable V of
    the same type that some other loop of the function also inits (`for (V = ..`): tech_achieved's donor -> j"""
    F = DN._fn(t, mt, lo); out = []
    if F is None: return out
    dt = F.decl_types()
    inits = set(re.findall(r'\bfor\s*\(\s*(\w+)\s*=', mt[F.b0:F.b1]))
    for m in re.finditer(r'\bfor\s*\(\s*((?:unsigned\s+)?[A-Za-z_]\w*)\s+(\w+)\s*=', mt[F.b0:F.b1]):
        s0 = F.b0 + m.start(); p0 = mt.find('(', s0); p1 = RL.match(mt, p0, '(', ')')
        if p1 < 0: continue
        e0 = RL._stmt_full_end(mt, RL.skipws(mt, p1 + 1))
        if e0 < 0 or not any(s0 < b and a < e0 for a, b in rngs): continue
        L, ty = m.group(2), FB.norm_type(m.group(1))
        if any(x > e0 for x in FB.occ(mt, L, s0, F.b1)): continue   # VC6 for-scope: used after the loop
        if FB.addr_taken(mt, L, s0, e0): continue
        for V in sorted(inits):
            if V == L or V not in dt or dt[V] != ty or FB.occ(mt, V, s0, e0): continue
            if FB.addr_taken(mt, V, F.b0, F.b1) or not _dead_after(mt, V, e0, F.b1): continue
            if any(l0 < s0 and e0 <= l1 and FB.occ(mt, V, l0, l1) for l0, l1 in F.loops): continue   # carried by an outer loop
            rep = t[s0:F.b0 + m.start(1)] + FB.rename(t, mt, L, V, F.b0 + m.end(2) - len(L), e0)
            out.append((s0, e0, rep, 'loopreuse:%s->%s' % (L, V), s0))
    return out


RULESET = ['cmpswap', 'dename_use', 'dename_before', 'dename_reuse', 'dename_name', 'localreuse', 'inlineidx']


def stmt_range(t, mt, ln):
    """char range of the statement holding unit line ln (whole lines)"""
    starts = [0] + [m.end() for m in re.finditer(r'\n', t)]
    if not (0 < ln <= len(starts)): return None
    a, b = ln - 1, ln - 1
    def end_of(k):
        s = starts[k]; e = starts[k + 1] - 1 if k + 1 < len(starts) else len(t)
        return mt[s:e].rstrip()
    while a > 0 and end_of(a - 1) and end_of(a - 1)[-1] not in ';{}:' and a > ln - 8: a -= 1
    while b + 1 < len(starts) and end_of(b) and end_of(b)[-1] not in ';{}' and b < ln + 8: b += 1
    return starts[a], (starts[b + 1] - 1 if b + 1 < len(starts) else len(t))


def candidates(t, addr, lines):
    mt = RL.mask(t)
    lo, hi = DN.region(t, mt, addr)
    DN._REGION['r'] = (lo, hi)
    rngs = [x for x in (stmt_range(t, mt, ln) for ln in sorted(set(lines))) if x and lo <= x[0] < hi]
    out, seen = [], set()
    def keep(c):
        s, e, rep, label = c[:4]
        if not (lo <= s and e <= hi): return
        if not any(s < b and a < e for a, b in rngs): return
        if FB.ORIG.findall(t[s:e]) != FB.ORIG.findall(rep) or ('BYTE_EXACT' in t[s:e]) != ('BYTE_EXACT' in rep): return
        nt = t[:s] + rep + t[e:]
        if nt == t or nt in seen: return
        seen.add(nt)
        out.append((nt, '%s@L%d' % (label, t.count('\n', 0, s) + 1)))
    for a, b in rngs:
        for c in rule_plusswap(t, mt, a, b) + rule_subsc(t, mt, a, b): keep(c)
    for c in rule_stmtname(t, mt, lo, rngs) + rule_loopreuse(t, mt, lo, rngs): keep(c)
    for r in RULESET:
        try: cs = list(RL.RULES[r](t, mt, lo))
        except Exception as e:
            print('RULE-ERROR', r, type(e).__name__, e, flush=True); continue
        for c in cs: keep(c)
    return out


def frame_of(data):
    n = 0
    for k, ins in enumerate(fe.md.disasm(bytes(data[:64]), 0)):
        if ins.mnemonic == 'sub' and ins.op_str.startswith('esp, '): return int(ins.op_str[5:], 0)
        if k > 10: break
    return n


def evaluate(unit, addr, lo, hi, text, pfx):
    r = FB.evaluate(unit, addr, lo, hi, text, pfx)
    if r is None: return None
    key, ex, h = r
    if key[1] is None: key = key[:1] + (999,) + key[2:]
    return key, ex, h


_IFR = {}


def img_frame(lo, hi):
    if lo not in _IFR: _IFR[lo] = frame_of(fe.imgbytes(lo, min(hi, lo + 64)))
    return _IFR[lo]


_LASTC = {}
_cu = fe.compile_unit


def _compile_unit(unit, srcpath, pfx):
    c, err = _cu(unit, srcpath, pfx)
    _LASTC[str(pfx)] = c
    return c, err


fe.compile_unit = _compile_unit


def our_frame(unit, addr, text, pfx):
    c = _LASTC.get(str(pfx))   # the Coff of the evaluate() just run on this lane
    if c is None: return None
    sym = fe.ident(text, addr)[0]
    try: s = c.function(sym)
    except Exception: return None
    return frame_of(c.sections[s.section - 1].data)


def better(a, b):
    """a, b = (sdeck key, frame distance); EH, calls, frame, then fnsweep.better"""
    if a is None: return False
    if b is None: return True
    (ka, fa), (kb, fb) = a, b
    if ka[:2] != kb[:2]: return ka[:2] < kb[:2]
    if fa != fb: return fa < fb
    return fnsweep.better(ka, kb)


def eval_all(unit, addr, ilo, ihi, texts, base, jobs):
    res = [None] * len(texts)
    fr = img_frame(ilo, ihi)
    def lane(k):
        for i in range(k, len(texts), jobs):
            r = evaluate(unit, addr, ilo, ihi, texts[i], base + k)
            if r is None: continue
            of = our_frame(unit, addr, texts[i], base + k)
            res[i] = ((r[0], abs((of or 0) - fr)), r[1], r[2])
    with ThreadPoolExecutor(jobs) as ex: list(ex.map(lane, range(jobs)))
    return res


def site_lines(unit, addr, text, pfx):
    path = '%s/al_%s.cpp' % (fe.SCR, pfx)
    open(path, 'w', encoding='latin-1').write(text)
    c, cod = compile_scan(unit, path, pfx)
    if c is None: return None, []
    r = scan_fn(unit, addr, text, c, cod)
    return r, sorted({l for s in r.get('sites', []) for l in [s['line']] + s.get('hlines', []) if l})


def sweep(unit, addr, text, steps, base, jobs, show=False, log=print):
    u = unit[4:] if unit.startswith(('game/', 'libs/')) else unit
    _, _, ilo, ihi = fnsweep.span(text, addr)
    cur = text
    b = eval_all(u, addr, ilo, ihi, [cur], base, 1)[0]
    if b is None: log('  base FAIL'); return None
    log('  base key %s frame-dist %d exact %s' % (b[0][0], b[0][1], b[1]))
    hist = []
    for step in range(steps):
        r, lines = site_lines('src/' + u, addr, cur, base)
        if not lines: log('  no sites'); break
        if show:
            for s in r['sites']: log('    site %-20s %-28s | %-28s L%d %s %s' % (s['cls'], s['img'], s['ours'], s['line'], s['via'], s['src'][:60]))
        cands = candidates(cur, addr, lines)
        log('  step %d: %d sites, %d candidates' % (step + 1, len(r['sites']), len(cands)))
        if not cands: break
        res = eval_all(u, addr, ilo, ihi, [c[0] for c in cands], base, jobs)
        scored = [(res[i], cands[i][1], cands[i][0]) for i in range(len(cands)) if res[i] is not None and res[i][2] != b[2]]
        import functools
        same = collections.Counter(cands[i][1].split(':')[0].split('@')[0].split('?')[0] for i in range(len(cands))
                                   if res[i] is not None and res[i][2] == b[2])
        fail = sum(1 for x in res if x is None)
        if same or fail: log('    same code as base: %s; compile/eval fail %d' % (dict(same), fail))
        scored.sort(key=functools.cmp_to_key(lambda x, y: -1 if better(x[0][0], y[0][0]) else 1 if better(y[0][0], x[0][0]) else 0))
        for x in scored[:6]:
            log('    %-70s key %s fd %d%s' % (x[1][:70], x[0][0][0], x[0][0][1], ' EXACT' if x[0][1] else ''))
        if not scored or not better(scored[0][0][0], b[0]): log('  flat'); break
        b = scored[0][0]; cur = scored[0][2]; hist.append((scored[0][1], b[0]))
        log('  KEEP %s -> key %s fd %d%s' % (scored[0][1], b[0][0], b[0][1], ' EXACT' if b[1] else ''))
        if b[1]: break
    return dict(text=cur, hist=hist, key=b[0], exact=b[1])


def unitname(u):
    u = u if u.startswith(('game/', 'libs/')) else 'game/' + u
    return u if re.search(r'\.(?:cpp|c)$', u) else u + '.cpp'


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('mode', choices=['scan', 'sweep', 'tree'])
    ap.add_argument('unit', nargs='?'); ap.add_argument('addr', nargs='?')
    ap.add_argument('--src'); ap.add_argument('--from', dest='frm'); ap.add_argument('--all', action='store_true')
    ap.add_argument('--exact', action='store_true', help='scan: only the fe-exact functions (control)')
    ap.add_argument('--json'); ap.add_argument('--quiet', action='store_true')
    ap.add_argument('--steps', type=int, default=3); ap.add_argument('--write', action='store_true')
    ap.add_argument('--show', action='store_true')
    ap.add_argument('--only'); ap.add_argument('--skip', default=''); ap.add_argument('--max-rows', type=int, default=100000)
    a = ap.parse_args()
    base = int(os.environ.get('FE_PFX_BASE', '21')); jobs = int(os.environ.get('FE_JOBS', '5'))
    if a.mode == 'scan':
        if a.frm: work = work_from(a.frm, a.all, a.exact)
        else:
            u = unitname(a.unit)
            work = [(u, [int(v, 16) for v in a.addr.split(',')])]
        if a.src: allr = run_unit(work[0][0], work[0][1], a.src, str(base))
        else: allr = scan_tree(work, base, jobs)
        cls = collections.Counter(); nf = 0
        for x in sorted(allr, key=lambda x: x.get('diff', 0)):
            if not x.get('sites'): continue
            nf += 1
            for s in x['sites']: cls[s['cls']] += 1
            if a.quiet: continue
            print('%s %-40s %-20s diff %4d' % (x['addr'], x['sym'][:40], x['unit'][4:], x['diff']))
            for s in x['sites']:
                print('    %-20s %-30s| %-30s %s L%d%s  %s' % (s['cls'], s['img'][:30], s['ours'][:30], s['iaddr'], s['line'],
                                                          (' via ' + s['via']) if s['via'] else '', s['src'][:70]))
        print('functions %d, with sites %d, sites %d, errors %d' % (len(allr), nf, sum(cls.values()), sum('error' in x for x in allr)))
        print('classes', dict(cls))
        if a.json: json.dump(allr, open(a.json, 'w'), indent=0)
        return
    if a.mode == 'sweep':
        u = unitname(a.unit)
        path = a.src or fe.R + '/' + u
        text = open(path, encoding='latin-1').read()
        r = sweep(u, int(a.addr, 16), text, a.steps, base, jobs, a.show)
        if r and r['hist'] and a.write:
            open(path, 'w', encoding='latin-1').write(r['text']); print('written', path)
        return
    # tree
    scan = json.load(open(a.frm))
    fns = [x for x in scan if x.get('sites') and x.get('diff', 0) <= a.max_rows]
    if a.only: fns = [x for x in fns if x['addr'] in a.only.split(',')]
    fns = [x for x in fns if x['addr'] not in a.skip.split(',')]
    fns.sort(key=lambda x: x['diff'])
    out = []
    for x in fns:
        u = x['unit']; addr = int(x['addr'], 16)
        print('== %s %s %s diff %d' % (x['addr'], x['sym'][:40], u, x['diff']), flush=True)
        text = open(fe.R + '/' + u, encoding='latin-1').read()
        try: r = sweep(u, addr, text, a.steps, base, jobs, a.show)
        except Exception as e:
            print('  ERROR', repr(e)); continue
        if r is None: continue
        out.append(dict(addr=x['addr'], unit=u, hist=[h[0] for h in r['hist']], key=r['key'], exact=r['exact']))
        if r['hist'] and a.write:
            open(fe.R + '/' + u, 'w', encoding='latin-1').write(r['text'])
        if a.json: json.dump(out, open(a.json, 'w'), indent=0)


if __name__ == '__main__':
    main()
