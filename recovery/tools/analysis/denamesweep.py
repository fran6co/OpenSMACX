#!/usr/bin/env python3
"""denamesweep.py <unit> <addr> [--src ALT] [--rules use,before,reuse,name,move] [--steps N] [--pairs K] [--max-sites N] [--write] [--list] [--json OUT]
       denamesweep.py --tree FEALL.json [--only a,b] [--skip a,b] [--max-rows N] [--max-sites N] [--steps N]
                      [--json OUT] [--write]

Named-value sweep (base_hurry 0x004F3FE0, commit c87e3c949a; MATCHING_GUIDE 2.7 Z11): VC6 numbers and ranks
a value by the variable that carries it, so naming a load early (`int p = E; .. f(p < 0 ? ABS(p) : 0)`) or
reading it in place (`f(E < 0 ? ABS(E) : 0); int p = E;`) moves zero-web merges, register ranks and frame
slots. Definitions are `T v = E;` declarations and `v = E;` statements of an
address-untaken scalar/pointer local; a definition reaches the uses after it in its block up to v's next write.
Single rewrites of one function, ranked by the sdeck structural key and taken greedily as fnsweep does
(fnsweep.better: EH, named calls, branch counts / hunks, rows):

  use     `T v = E;` -> E in place of ONE use of v (v kept for the others)
  before  E in place of the first k uses of v and the declaration moved to just before the statement of use
          k+1 (k = n: every use, the declaration removed)
  reuse   a later read of E after `v = E;` (before v is written again, E unchanged) read through v
  name    a scalar/pointer lvalue chain read 2+ times (`B->f[i]`, `p->q->r`, `Glob[k].f`) -> `T nv = E;`
          before the statement of its first read (or at the top of that block), every read through nv;
          T from a unique header declaration of the last member/global (skipped when ambiguous)
  move    `T v [= E];` moved to just before the statement of its first use, or up to the top of its block
          (with an initializer: to the earliest safe point)

Behaviour preservation (syntactic, conservative; a site that cannot be shown safe is skipped): E is pure (no
call except header inlines that write nothing, transitively; no assignment, increment), v is never written or address-taken, E's identifiers are not written or shadowed
between the old and the new evaluation point (a loop holding a use but not the declaration extends that range to
the loop end; a label inside refuses). When E reads memory (anything but one local/parameter whose address is
never taken) the range may hold no call (function-like macros defined in the headers excepted), no
new/delete and no assignment or increment whose target is not a plain local. use/before also need the type of
E to convert to v's without a value change (int from signed or narrower types; unknown types are allowed and
labelled `?ty`: check them by hand before keeping).

--pairs K: when a round is flat, the children of up to K neutral parents (base key; `before`/`all`/`name`/`use`
first, same-code parents included) are tried as one two-site step (base_hurry: `before:production_id#2 +
hoist1:hurry`, 4 -> 0; neither half alone is better). DENAME_PAIR_MAX_SITES (80) caps the functions that get it.
--list prints the sites without compiling. --tree runs the greedy sweep over every non-exact function of an
feall.py json (smallest first unless --only gives an order). Lanes FE_PFX_BASE..+FE_JOBS-1.
Screens only; confirm with `recover measure`. Run under `uv run python`."""
import sys, os, re, json, glob, time
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S)
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, rules as RL, sdeck, fnsweep, fnbeam as FB

match, skipws, mask = RL.match, RL.skipws, RL.mask
occ, modified, addr_taken, rename = FB.occ, FB.modified, FB.addr_taken, FB.rename

ASSIGN = re.compile(r'(?<![=!<>+\-*/%&|^])(=(?!=)|\+=|-=|\*=|/=|%=|\|=|&=|\^=|<<=|>>=)|\+\+|--')
CALL = re.compile(r'([A-Za-z_]\w*)\s*\(')
NOTCALL = {'if', 'while', 'for', 'switch', 'return', 'sizeof', 'int', 'short', 'char', 'unsigned', 'signed', 'long',
           'float', 'double', 'bool', 'BOOL', 'DWORD', 'WORD', 'BYTE', 'UINT', 'uint8_t', 'uint16_t', 'uint32_t',
           'int8_t', 'int16_t', 'int32_t', 'catch', 'case'}
CHAIN = re.compile(r'(?<![\w\.>:])(?<!->)[A-Za-z_]\w*(?:\s*(?:->|\.)\s*[A-Za-z_]\w*|\s*\[[^\[\];{}]*(?:\[[^\[\];{}]*\][^\[\];{}]*)*\])+')
SIGNED = {'int', 'short', 'char', 'signed char', 'short int', 'long', 'BOOL', 'int8_t', 'int16_t', 'int32_t', 'bool',
          'unsigned char', 'unsigned short', 'uint8_t', 'uint16_t', 'BYTE', 'WORD', 'LONG'}
UNSIGNED = {'unsigned', 'unsigned int', 'unsigned long', 'DWORD', 'UINT', 'uint32_t', 'size_t', 'unsigned char',
            'unsigned short', 'uint8_t', 'uint16_t', 'BYTE', 'WORD'}


# ---------------------------------------------------------------- header facts
_HDR = None


def headers():
    """(macros, field/global name -> {(type, array dims)}) from every header and unit under src/"""
    global _HDR
    if _HDR is not None: return _HDR
    macros = set(); fields = {}
    rx = re.compile(r'^[ \t]*(?:extern\s+|static\s+|mutable\s+|volatile\s+)*(?:const\s+)?((?:unsigned\s+|signed\s+)?[A-Za-z_][\w:]*(?:\s+(?:int|long|char|short))?)((?:\s*\*+\s*|\s+)(?:const\s+)?)(\w+)((?:\s*\[[^\]]*\])*)\s*(?::\s*\d+\s*)?(?:=[^;]*)?;', re.M)
    for f in [q for d in ('/game/', '/libs/') for q in glob.glob(fe.R + d + '**/*.h', recursive=True)] + [q for d in ('/game/', '/libs/') for q in glob.glob(fe.R + d + '**/*.hpp', recursive=True)]:
        try: t = mask(open(f, encoding='latin-1').read())
        except Exception: continue
        macros.update(re.findall(r'#\s*define\s+(\w+)\(', t))
        for m in rx.finditer(t):
            ty = m.group(1).strip()
            if ty in FB.KW or ty in ('return', 'using', 'typedef', 'friend', 'goto'): continue
            stars = m.group(2).count('*')
            fields.setdefault(m.group(3), set()).add((FB.norm_type(ty + '*' * stars), m.group(4).count('[')))
    _HDR = (macros | purefns(), fields)
    return _HDR


_PURE = None


def purefns():
    """names of functions every definition of which is a header inline that writes nothing (no assignment,
    increment, new/delete, asm, static) and calls only such functions or macros; out-of-line definitions in
    a unit, or a name defined with an impure body anywhere, exclude the name"""
    global _PURE
    if _PURE is not None: return _PURE
    bodies = {}; bad = set(); macros = set()
    defrx = re.compile(r'(?<![\w:~])(?:(\w+)(?:\s*<[^<>;{}]*>)?\s*::\s*)?(~?\w+)\s*\(([^;{}()]*(?:\([^;{}()]*\)[^;{}()]*)*)\)\s*(?:const\s*)?\{')
    for f in [q for d in ('/game/', '/libs/') for q in glob.glob(fe.R + d + '**/*.h', recursive=True)] + [q for d in ('/game/', '/libs/') for q in glob.glob(fe.R + d + '**/*.cpp', recursive=True)]:
        try: t = mask(open(f, encoding='latin-1').read())
        except Exception: continue
        if f.endswith('.h'): macros.update(re.findall(r'#\s*define\s+(\w+)\(', t))
        for m in defrx.finditer(t):
            n = m.group(2)
            if n in FB.KW or n in NOTCALL: continue
            if f.endswith('.cpp') and not re.search(r'\binline\b[^;{}]*$', t[max(0, m.start() - 200):m.start()]):
                bad.add(n); continue
            b0 = m.end() - 1; b1 = match(t, b0, '{', '}')
            if b1 < 0: bad.add(n); continue
            bodies.setdefault(n, []).append(t[b0 + 1:b1])
    calls = {}
    for n, bs in bodies.items():
        if n in bad: continue
        cs = set()
        for b in bs:
            if ASSIGN.search(b) or re.search(r'\b(?:new|delete|__asm|static|throw)\b', b): bad.add(n); break
            cs |= {c for c in CALL.findall(b) if c not in NOTCALL and c not in FB.KW}
        calls[n] = cs
    pure_ = set()
    while True:
        add = {n for n, cs in calls.items() if n not in bad and n not in pure_ and all(c in pure_ or c in macros or c == n for c in cs)}
        if not add: break
        pure_ |= add
    _PURE = pure_
    return _PURE


def pure(s):
    """FB.pure with calls of pure header inlines allowed"""
    P = purefns()
    s2 = re.sub(r'\b(\w+)(\s*)\(', lambda m: ' (' if m.group(1) in P else m.group(0), mask(s))
    return FB.pure(s2)


def scalar_or_ptr(ty):
    return ty.endswith('*') or re.fullmatch(FB.SCALAR, ty) is not None or ty in SIGNED | UNSIGNED


def chain_type(E, F):
    """type of lvalue chain E, or None when unknown/ambiguous/not scalar-or-pointer"""
    E = re.sub(r'\s+', '', E)
    m = re.fullmatch(r'(.*?)(\w+)((?:\[[^\[\]]*(?:\[[^\[\]]*\][^\[\]]*)*\])*)', E)
    if not m: return None
    name, subs = m.group(2), m.group(3)
    nsub = 0; d = 0
    for ch in subs:
        if ch == '[':
            if d == 0: nsub += 1
            d += 1
        elif ch == ']': d -= 1
    cands = set()
    if not m.group(1) and name in F.decl_types():
        cands = {(F.decl_types()[name], 0)}
    else:
        cands = headers()[1].get(name, set())
    tys = set()
    for ty, dims in cands:
        if nsub == dims: tys.add(ty)
        elif nsub > dims and ty.endswith('*' * (nsub - dims)): tys.add(ty[:len(ty) - (nsub - dims)])
        else: tys.add(None)
    if len(tys) != 1: return None
    ty = tys.pop()
    return ty if ty and scalar_or_ptr(ty) else None


def converts(vt, et):
    """v = E keeps E's value (so reading E in place of v is the same value)"""
    if et is None: return None   # unknown: allowed, labelled
    if vt == et: return True
    if vt.endswith('*') or et.endswith('*'): return False
    if vt in ('int', 'long', 'LONG', 'int32_t'): return et in SIGNED
    if vt in UNSIGNED and vt not in ('unsigned char', 'unsigned short', 'uint8_t', 'uint16_t', 'BYTE', 'WORD'):
        return et in UNSIGNED
    return False


# ---------------------------------------------------------------- range safety
def ids_of(E):
    """identifiers of E that name storage (not member names, not casts' type names)"""
    me = mask(E)
    out = set()
    for m in re.finditer(r'[A-Za-z_]\w*', me):
        p = m.start(); pre = me[:p].rstrip()
        if pre.endswith('.') or pre.endswith('->') or pre.endswith('::'): continue
        if m.group(0) in NOTCALL or m.group(0) in ('const', 'this'): continue
        if re.match(r'\s*\)', me[m.end():]) and re.search(r'\(\s*(?:const\s+)?(?:unsigned\s+|signed\s+)?$', me[:p]) and \
                re.match(r'\s*\)\s*[\w\(]', me[m.end():]): continue   # cast type
        if re.match(r'\s*::', me[m.end():]): continue
        out.add(m.group(0))
    if re.search(r'\bthis\b', me): out.add('this')
    return out


def local_only(E, F):
    """E is one local/parameter whose address is never taken"""
    e = E.strip()
    return re.fullmatch(r'\w+', e) is not None and e in F.decl_types() and not addr_taken(F.mt, e, F.b0, F.b1)


def lhs_before(mt, q, lo):
    """text of the expression that ends at q (an assignment's target)"""
    d = 0; i = q - 1
    while i >= lo:
        c = mt[i]
        if c in ')]': d += 1
        elif c in '([':
            if d == 0: break
            d -= 1
        elif d == 0 and c in ';{},?:': break
        i -= 1
    return mt[i + 1:q].strip()


def plain_local(lhs, F):
    m = re.fullmatch(r'(?:(?:const\s+)?(?:unsigned\s+|signed\s+)?[A-Za-z_][\w:]*\s*\**\s+\**\s*|\*+\s*)?(\w+)', lhs)
    if not m: return None
    n = m.group(1)
    if lhs.lstrip().startswith('*'): return None
    return n if n in F.decl_types() or re.match(r'.*\s\**\s*\w+$', lhs) else None


def range_ok(F, E, s, e, extra_ids=()):
    """nothing in mt[s:e] can change the value of E (or shadow its identifiers)"""
    mt = F.mt
    if s >= e: return True
    if any(s <= L < e for L in F.labels): return False
    ids = ids_of(E) | set(extra_ids)
    seg = mt[s:e]
    for i in ids:
        if i == 'this': continue
        if modified(mt, i, s, e) or addr_taken(mt, i, s, e): return False
        # shadowing declaration of an identifier of E
        if re.search(r'(?<![\w\.>])(?:[A-Za-z_][\w:]*\s*\**\s+|\*\s*)' + re.escape(i) + r'\s*(?:=(?!=)|;|,|\[|\))', seg):
            for m in re.finditer(r'(?<![\w\.>])([A-Za-z_][\w:]*)\s*\**\s+' + re.escape(i) + r'\s*(?:=(?!=)|;|,|\[|\))', seg):
                if m.group(1) not in ('return', 'else', 'case', 'goto', 'delete', 'new', 'sizeof'): return False
    if local_only(E, F): return True
    macros = headers()[0]
    for m in CALL.finditer(seg):
        n = m.group(1)
        if n in NOTCALL or n in macros: continue
        # a C-style cast like `(int)(x)` is matched as `int (`, already in NOTCALL; `type_name(` otherwise is a call
        return False
    if re.search(r'\b(?:new|delete)\b', seg): return False
    for m in ASSIGN.finditer(seg):
        q = s + m.start()
        if m.group(0) in ('++', '--'):
            # target: the identifier chain right after or right before
            a = re.match(r'\s*([\w\.\[\]>\-]+)', mt[q + 2:e]); b = re.search(r'([\w\.\[\]>\-]+)\s*$', mt[s:q])
            tgt = (b.group(1) if b and b.group(1).strip('-') else '') or (a.group(1) if a else '')
            tgt = tgt.strip()
            if not (re.fullmatch(r'\w+', tgt) and tgt in F.decl_types()): return False
            continue
        lhs = lhs_before(mt, q, s if s > F.b0 else F.b0)
        if not lhs: return False
        if plain_local(lhs, F) is None: return False
    return True


def loop_extend(F, decl_pos, u, end):
    for l0, l1 in F.loops:
        if l0 <= u < l1 and not (l0 <= decl_pos < l1): end = max(end, l1)
    return end


# ---------------------------------------------------------------- statement positions
def stmt_line(F, blk, p):
    """line start (the '\\n') of the statement of block blk that contains p, or None"""
    import bisect
    c = F.__dict__.setdefault('_stmts', {})
    if blk not in c:
        mt = F.mt; out = []; db = dp = 0; last = '{'
        for i in range(blk[0] + 1, blk[1]):
            ch = mt[i]
            if ch == '\n':
                line = mt[i + 1:mt.find('\n', i + 1)]
                if db == 0 and dp == 0 and last in (';', '{', '}') and line.strip() and \
                        not re.match(r'\s*(else\b|case\b|default\b|\}|\w+\s*:(?!:)|#)', line):
                    out.append(i)
            elif ch == '{': db += 1
            elif ch == '}': db -= 1
            elif ch == '(': dp += 1
            elif ch == ')': dp -= 1
            if not ch.isspace(): last = ch
        c[blk] = out
    L = c[blk]; k = bisect.bisect_left(L, p)
    return L[k - 1] if k else None


def first_line(F, blk):
    """position of the '\\n' that ends the block's opening line (insert after it)"""
    return F.mt.find('\n', blk[0])


def decl_line(F, d):
    """(start, end) of the declaration's whole line: from its preceding '\\n' to the end of its statement"""
    return F.t.rfind('\n', 0, d['s']), d['e']


def ind_at(t, nl):
    return re.match(r'[ \t]*', t[nl + 1:]).group(0)


def wrap(E):
    E = E.strip()
    return E if re.fullmatch(r'[\w\.\[\]\->\s]+', E) and E.count('(') == 0 else '(' + E + ')'


def move_text(t, ls, le, ins, newline_text):
    """remove t(ls, le] (a declaration line) and insert newline_text after position ins ('\\n' at ins)"""
    if ins < ls:
        return t[:ins] + newline_text + t[ins:ls] + t[le:]
    return t[:ls] + t[le:ins] + newline_text + t[ins:]


# ---------------------------------------------------------------- rules
_REGION = {}


def _fn(t, mt, pos):
    r = _REGION.get('r')
    if r and r[0] == pos:
        k = ('rg', len(t), hash(t), r)
        if k not in FB._FN:
            if len(FB._FN) > 64: FB._FN.clear()
            FB._FN[k] = FB.fn_of(t, mt, r[0], r[1])
        return FB._FN[k]
    return FB.fn_cached(t, mt, pos)


def region(t, mt, addr):
    """(lo, hi) of the function's source: its marker span, or for a FILE-style marker whose span holds no body,
    the definition found by the demangled name (`Cls::name(` / `name(` at a line start, then its braces)"""
    lo, hi, _, _ = fnsweep.span(t, addr)
    sym = fe.ident(t, addr)[0]
    m = re.match(r'\?(\w+)@(\w+)?@', sym) if sym.startswith('?') else re.match(r'[_@]?(\w+?)(?:@\d+)?$', sym)
    F = FB.fn_of(t, mt, lo, hi)
    if F is not None and re.search(r'\)\s*(?:const\s*)?$', mt[lo:F.b0].rstrip()) and \
            (not m or re.search(r'\b' + re.escape(m.group(1)) + r'\s*\(', mt[lo:F.b0])): return lo, hi
    if not m: return lo, hi
    name = m.group(1); cls = m.group(2) if sym.startswith('?') else None
    q = (re.escape(cls) + r'\s*::\s*' if cls else r'(?<![:\w])') + re.escape(name) + r'\s*\('
    for d in re.finditer(r'(?m)^[^\n;{}()]*?' + q, mt):
        p0 = d.end() - 1; p1 = match(mt, p0, '(', ')')
        if p1 < 0: continue
        b0 = skipws(mt, p1 + 1)
        if mt[b0:b0 + 5] == 'const': b0 = skipws(mt, b0 + 5)
        if mt[b0:b0 + 1] != '{': continue
        b1 = match(mt, b0, '{', '}')
        if b1 > 0: return d.start(), b1 + 1
    return lo, hi


def _decl_ok(F, d):
    v = d['name']
    if sum(1 for x in F.decls() if x['name'] == v) != 1 or v in F.params: return None
    blk = F.block_of(d['s'])
    if blk is None: return None
    uses = [p for p in occ(F.mt, v, d['e'], F.b1)]
    if any(p > blk[1] for p in uses): return None
    return blk, uses


def defs(F):
    """value definitions: `T v = E;` declarations and `v = E;` statements of a local scalar/pointer v whose
    address is never taken -> dicts(s, e, name, init, ty, kind, blk, uses, cut); uses are the occurrences this
    definition alone reaches (after it, in its block, before the next write of v, not in a later loop that
    writes v)"""
    if getattr(F, '_defs', None) is not None: return F._defs
    out = F._defs = []; mt = F.mt; types = F.decl_types()
    raw = []
    for d in F.decls():
        if d['init'] is None: continue
        if sum(1 for x in F.decls() if x['name'] == d['name']) != 1 or d['name'] in F.params: continue
        raw.append(dict(d, kind='decl'))
    for m in re.finditer(r'\n[ \t]*([A-Za-z_]\w*)\s*=(?!=)\s*([^;{}]+);', mt[F.b0:F.b1]):
        v = m.group(1)
        if v not in types or v in FB.KW: continue
        prev = mt[:F.b0 + m.start() + 1].rstrip()
        if prev[-1:] not in (';', '{', '}') or re.search(r'\belse\s*$', prev): continue   # unbraced if/else body
        if sum(1 for x in F.decls() if x['name'] == v) > 1: continue
        s0 = F.b0 + m.start(1)
        raw.append(dict(s=s0, e=F.b0 + m.end(), name=v, init=F.t[F.b0 + m.start(2):F.b0 + m.end(2)], ty=types[v], kind='assign',
                        init_s=F.b0 + m.start(2)))
    for d in raw:
        v = d['name']
        if addr_taken(mt, v, F.b0, F.b1): continue
        if not (d['ty'].endswith('*') or scalar_or_ptr(d['ty'])): continue
        blk = F.block_of(d['s'])
        if blk is None: continue
        cut = blk[1]
        for p in occ(mt, v, d['e'], blk[1]):
            if re.match(FB.MOD, mt[p + len(v):]) or re.search(r'(\+\+|--)\s*$', mt[max(0, p - 3):p]): cut = p; break
        uses = []
        for p in occ(mt, v, d['e'], cut):
            if any(l0 <= p < l1 and not (l0 <= d['s'] < l1) and l1 > cut for l0, l1 in F.loops): break
            uses.append(p)
        if d['kind'] == 'decl' and cut < blk[1]: continue
        if d['kind'] == 'decl' and any(p > blk[1] for p in occ(mt, v, d['e'], F.b1)): continue
        out.append(dict(d, blk=blk, uses=uses, cut=cut))
    return out


def _def_E(F, d):
    """(E, tag) when E may stand for v, else None"""
    v = d['name']; E = d['init'].strip(); me = mask(E)
    # a float/double local rounds E to its storage type; E in place keeps x87 precision (draw_pie)
    if re.search(r'\b(?:float|double)\b', d['ty']): return None
    if not pure(me) or re.search(r'\b' + re.escape(v) + r'\b', me): return None
    if re.fullmatch(r'-?\d+|0x[0-9a-fA-F]+|nullptr|NULL|true|false', E): return None   # a constant: not a load
    cv = converts(d['ty'], chain_type(E, F) if CHAIN.fullmatch(me.strip()) or re.fullmatch(r'\w+', me.strip()) else None)
    if cv is False: return None
    return E, ('' if cv else '?ty')


def rule_use(t, mt, pos, before=False):
    F = _fn(t, mt, pos); out = []
    if F is None: return out
    for d in defs(F):
        if d['s'] < pos: continue
        r = _def_E(F, d)
        if r is None or not d['uses']: continue
        E, tag = r; v = d['name']; uses = d['uses']; blk = d['blk']
        rep = wrap(E); kd = '' if d['kind'] == 'decl' else '=L%d' % (t.count('\n', 0, d['s']) + 1)
        if not before:
            for k, u in enumerate(uses):
                if not range_ok(F, E, d['e'], loop_extend(F, d['s'], u, u)): continue
                out.append((u, u + len(v), rep, 'dename-use%s:%s%s#%d' % (tag, v, kd, k + 1), u))
            continue
        if d['kind'] == 'decl':
            ls, le = decl_line(F, d)
        else:
            ls, le = t.rfind('\n', 0, d['s']), d['e']
        dtext = t[ls + 1:le].strip()
        for k in range(1, len(uses) + 1):
            if k == len(uses):
                if d['kind'] != 'decl': continue
                end = loop_extend(F, d['s'], uses[-1], uses[-1])
                if not range_ok(F, E, d['e'], end): continue
                new = rename(t, mt, v, rep, d['e'], uses[-1] + len(v))
                cand = t[:ls] + new + t[uses[-1] + len(v):]
                out.append((F.b0, F.b1 + 1, cand[F.b0:F.b1 + 1 + len(cand) - len(t)], 'dename-all%s:%s' % (tag, v), d['s']))
                continue
            nxt = stmt_line(F, blk, uses[k])
            if nxt is None or nxt < uses[k - 1] or nxt <= d['e'] or nxt > d['cut']: continue
            if not range_ok(F, E, d['e'], nxt): continue
            mid = rename(t, mt, v, rep, d['e'], nxt)
            ind = ind_at(t, nxt)
            cand = t[:ls] + mid + '\n' + ind + dtext + t[nxt:]
            out.append((F.b0, F.b1 + 1, cand[F.b0:F.b1 + 1 + len(cand) - len(t)], 'dename-before%s:%s%s#%d' % (tag, v, kd, k), d['s']))
    return out


def rule_reuse(t, mt, pos):
    """an occurrence of E after `v = E;` (before v is written again, E unchanged) read through v"""
    F = _fn(t, mt, pos); out = []
    if F is None: return out
    for d in defs(F):
        if d['s'] < pos: continue
        r = _def_E(F, d)
        if r is None: continue
        E, tag = r; v = d['name']
        toks = re.findall(r'\w+|->|::|\S', mask(E).strip())
        rx = re.compile(r'(?<![\w\.>])' + r'\s*'.join(re.escape(x) for x in toks) + (r'(?!\w)' if re.match(r'\w', toks[-1]) else ''))
        k = 0
        for m in rx.finditer(mt, d['e'], d['cut']):
            s0, s1 = m.start(), m.end()
            if re.match(r'\s*(?:=(?!=)|\+=|-=|\*=|/=|%=|\|=|&=|\^=|<<=|>>=|\+\+|--|\(|\.)', mt[s1:s1 + 4]): continue
            pre = mt[max(0, s0 - 3):s0]
            if re.search(r'(?:&|\+\+|--)\s*$', pre) and not re.search(r'&&\s*$', pre): continue
            if re.search(r'(?:->|\.|::)\s*$', mt[max(0, s0 - 3):s0]): continue
            if any(l0 <= s0 < l1 and not (l0 <= d['s'] < l1) and l1 > d['cut'] for l0, l1 in F.loops): break
            if not range_ok(F, E, d['e'], loop_extend(F, d['s'], s0, s0), extra_ids=(v,)): continue
            k += 1
            out.append((s0, s1, v, 'dename-reuse%s:%s#%d' % (tag, v, k), s0))
    return out


def rule_before(t, mt, pos):
    return rule_use(t, mt, pos, before=True)


def rule_name(t, mt, pos):
    F = _fn(t, mt, pos); out = []
    if F is None: return out
    seen = {}
    body = mt[F.b0:F.b1]
    for m in CHAIN.finditer(body):
        full = m.group(0)
        # the chain and every prefix ending before `->` or `[`
        cuts = [len(full)] + [k for k in range(1, len(full)) if full[k:k + 2] == '->' or full[k] == '['
                              and full[:k].count('[') == full[:k].count(']')]
        for k in cuts:
            E = re.sub(r'\s+', '', full[:k])
            if '->' not in E and '[' not in E and '.' not in E: continue
            seen.setdefault(E, []).append((F.b0 + m.start(), F.b0 + m.start() + k, k == len(full)))
    used = set(re.findall(r'\w+', mt))
    for E, occs in seen.items():
        if len(occs) < 2 or occs[0][0] < pos: continue
        if not pure(E): continue
        ty = chain_type(E, F)
        if ty is None: continue
        bad = False
        for s0, s1, whole in occs:
            nx = mt[s1:s1 + 3]
            if re.match(r'\s*\.', nx): bad = True; break
            if whole:
                if re.match(r'\s*(?:=(?!=)|\+=|-=|\*=|/=|%=|\|=|&=|\^=|<<=|>>=|\+\+|--)', mt[s1:s1 + 4]): bad = True; break
                if re.search(r'(?:&|\+\+|--)\s*$', mt[max(0, s0 - 3):s0]) and not re.search(r'&&\s*$', mt[max(0, s0 - 3):s0]):
                    bad = True; break
        if bad: continue
        blks = [b for b in F.blocks if b[0] < occs[0][0] and occs[-1][1] < b[1]]
        if not blks: continue
        blk = max(blks, key=lambda b: b[0])
        ls = stmt_line(F, blk, occs[0][0])
        if ls is None: continue
        end = occs[-1][1]
        for s0, _, _ in occs: end = loop_extend(F, ls, s0, end)
        if not range_ok(F, E, ls, end): continue
        nn = 'named_%d' % 1
        k = 1
        while nn in used: k += 1; nn = 'named_%d' % k
        parts = []; last = ls
        for s0, s1, _ in occs:
            parts.append(t[last:s0]); parts.append(nn); last = s1
        decl = FB.type_text(ty) + nn + ' = ' + t[occs[0][0]:occs[0][1]] + ';'
        rep = '\n' + ind_at(t, ls) + decl + ''.join(parts)
        out.append((ls, last, rep, 'dename-name:%s' % E[:40], ls))
        top = first_line(F, blk)
        if top < ls and range_ok(F, E, top, end) and all(
                not occ(mt, i, top, ls) or True for i in ids_of(E)):
            # identifiers of E must be declared before the block top
            if all(not any(x['name'] == i and x['s'] > top for x in F.decls()) for i in ids_of(E)):
                rep2 = '\n' + ind_at(t, top) + decl + t[top:ls] + ''.join(parts)
                out.append((top, last, rep2, 'dename-nametop:%s' % E[:40], top))
    return out


def rule_move(t, mt, pos):
    F = _fn(t, mt, pos); out = []
    if F is None: return out
    for d in F.decls():
        if d['s'] < pos: continue
        r = _decl_ok(F, d)
        if r is None: continue
        blk, uses = r
        v = d['name']
        if not (d['ty'].endswith('*') or scalar_or_ptr(d['ty'])): continue
        E = (d['init'] or '').strip(); me = mask(E)
        if E and not pure(me): continue
        ls, le = decl_line(F, d)
        dtext = t[d['s']:d['e']].strip()
        # sink: before the statement of the first use
        if uses:
            nxt = stmt_line(F, blk, uses[0])
            nl_after = t.find('\n', d['e'])
            if nxt is not None and nxt > nl_after and (not E or range_ok(F, E, d['e'], nxt)) and \
                    not any(x['name'] in ids_of(E) and d['e'] < x['s'] < nxt for x in F.decls()):
                cand = move_text(t, ls, le, nxt, '\n' + ind_at(t, nxt) + dtext)
                out.append((F.b0, F.b1 + 1, cand[F.b0:F.b1 + 1 + len(cand) - len(t)], 'dename-sink:%s' % v, d['s']))
        # hoist: the earliest line start of the block where E's identifiers are declared and the range is safe
        top = first_line(F, blk)
        if top >= ls: continue
        lines = [top] + [i for i in range(top + 1, ls) if mt[i] == '\n' and stmt_line(F, blk, i + 1) == i]
        ids = ids_of(E)
        ok = [L for L in lines if L < ls and not any(x['name'] in ids and x['s'] > L for x in F.decls())
              and (not E or range_ok(F, E, L, ls))]
        # every legal earlier statement boundary: the HOIST_NEAR nearest and the earliest
        pick = sorted(set(ok[-HOIST_NEAR:] + ok[:1]))
        for L in pick:
            cand = move_text(t, ls, le, L, '\n' + ind_at(t, L) + dtext)
            n = sum(1 for x in ok if x >= L)
            out.append((F.b0, F.b1 + 1, cand[F.b0:F.b1 + 1 + len(cand) - len(t)], 'dename-hoist%d:%s' % (n, v), d['s']))
    return out


PAIR_MAX_SITES = int(os.environ.get('DENAME_PAIR_MAX_SITES', '80'))   # no pair phase above this
HOIST_NEAR = int(os.environ.get('DENAME_HOIST_NEAR', '4'))
RULES = {'use': rule_use, 'before': rule_before, 'reuse': rule_reuse, 'name': rule_name, 'move': rule_move}
for _k, _v in RULES.items(): RL.RULES.setdefault('dename_' + _k, _v)


def sites(t, addr, names):
    mt = mask(t); lo, hi = region(t, mt, addr); out = []
    _REGION['r'] = (lo, hi)
    for n in names:
        for c in RULES[n](t, mt, lo):
            s, e = c[0], c[1]
            if not (lo <= s and e <= hi): continue
            rep = c[2]
            if FB.ORIG.findall(t[s:e]) != FB.ORIG.findall(rep): continue
            out.append(c)
    return out


def _key(r):
    """fnbeam.evaluate result -> sdeck-style key (a None named-call distance ranks last)"""
    if r is None: return None
    k = r[0]
    return k[:1] + (999,) + k[2:] if k[1] is None else k


def _eval_all(unit, addr, ilo, ihi, texts, base, jobs):
    from concurrent.futures import ThreadPoolExecutor
    res = [None] * len(texts)

    def lane(k):
        for i in range(k, len(texts), jobs):
            res[i] = FB.evaluate(unit, addr, ilo, ihi, texts[i], base + k)
    with ThreadPoolExecutor(jobs) as ex: list(ex.map(lane, range(jobs)))
    return res


def greedy(unit, addr, names, steps, base, jobs, write=False, max_sites=None, verbose=True, src=None, pairs=6):
    """greedy single rewrites; when a round is flat, children of up to `pairs` neutral parents (same key,
    different emitted code) are tried as one two-site step (base_hurry needs `before` then `hoist`)"""
    path = fe.R + '/src/' + unit; t = open(src or path, encoding='latin-1').read()
    _, _, ilo, ihi = fnsweep.span(t, addr)
    log = dict(unit=unit, addr='0x%08X' % addr, steps=[])
    for step in range(steps):
        R0 = FB.evaluate(unit, addr, ilo, ihi, t, base)
        if R0 is None: log['error'] = 'base does not compile'; break
        B = _key(R0); log.setdefault('base', B)
        if R0[1]: log['final'] = B; log['exact'] = True; break
        cands = [(c[0], c[1], c[2], c[3], c[4]) for c in sites(t, addr, names)]
        if max_sites and len(cands) > max_sites: cands = cands[:max_sites]
        if verbose: print('BASE', '0x%08X' % addr, B, 'sites', len(cands), flush=True)
        texts = [t[:s] + rep + t[e:] for s, e, rep, _, _ in cands]
        res = _eval_all(unit, addr, ilo, ihi, texts, base, jobs)
        keys = [_key(r) for r in res]
        win = [i for i, k in enumerate(keys) if fnsweep.better(k, B)]
        best = None
        for i in win:
            if best is None or fnsweep.better(keys[i], keys[best]): best = i
        if verbose:
            for i in sorted(win, key=lambda i: keys[i][4]):
                print('  BETTER', keys[i], cands[i][3], 'L%d' % (t.count('\n', 0, cands[i][4]) + 1), flush=True)
        label = None
        if best is not None:
            s, e, rep, label, at = cands[best]; nt = texts[best]; key = keys[best]; exact = res[best][1]
        elif pairs:
            # neutral parents: new emitted code first, then same code (a source change that only enables
            # the second site, as base_hurry's `before`); one parent per emitted code among the first group
            seen = {R0[2]}; parents = []; same = []
            for i, r in enumerate(res):
                if r is None or keys[i] != B: continue
                if r[2] == R0[2]: same.append(i)
                elif r[2] not in seen: seen.add(r[2]); parents.append(i)
            fam = lambda i: next((k for k, f in enumerate(('dename-before', 'dename-all', 'dename-name', 'dename-use'))
                                  if cands[i][3].startswith(f)), 9)
            parents = sorted(parents + same, key=lambda i: (fam(i), i in same))[:pairs if len(cands) <= PAIR_MAX_SITES else 0]
            bt = None
            for pi in parents:
                pt = texts[pi]
                ch = [(c, pt[:c[0]] + c[2] + pt[c[1]:]) for c in sites(pt, addr, names)]
                if max_sites and len(ch) > max_sites: ch = ch[:max_sites]
                rr = _eval_all(unit, addr, ilo, ihi, [x[1] for x in ch], base, jobs)
                for (c, ct), r in zip(ch, rr):
                    k = _key(r)
                    if fnsweep.better(k, B) and (bt is None or fnsweep.better(k, bt[0])):
                        bt = (k, cands[pi][3] + ' + ' + c[3], ct, r[1], cands[pi][4])
                if verbose and bt: print('  PAIR', bt[0], bt[1], flush=True)
                if bt and bt[3]: break
            if bt: key, label, nt, exact, at = bt
        if label is None:
            if verbose: print('FLAT', B, 'neutral', sum(1 for k in keys if k == B), 'failed', sum(1 for r in res if r is None), flush=True)
            log['final'] = B; log['sites'] = len(cands); break
        line = t.count('\n', 0, at) + 1
        print('STEP', step, '0x%08X' % addr, label, 'L%d' % line, B, '->', key, 'EXACT' if exact else '', flush=True)
        log['steps'].append(dict(label=label, line=line, key=key, exact=exact))
        t = nt; log['final'] = key; log['exact'] = exact
        if write: open(path, 'w', encoding='latin-1').write(t)
        if exact: break
    return log, t


def main():
    a = sys.argv[1:]
    opt = lambda k, d=None: a[a.index(k) + 1] if k in a else d
    names = opt('--rules', 'use,before,reuse,name,move').split(',')
    steps = int(opt('--steps', '3')); out = opt('--json')
    base = int(os.environ.get('FE_PFX_BASE', '8')); jobs = int(os.environ.get('FE_JOBS', '5'))
    ms = int(opt('--max-sites', '0')) or None; pairs = int(opt('--pairs', '6'))
    if '--tree' in a:
        rows = [r for r in json.load(open(opt('--tree'))) if not r['exact'] and r['diff'] > 0]
        mr = int(opt('--max-rows', '100000')); rows = [r for r in rows if r['diff'] <= mr]
        skip = set((opt('--skip') or '').lower().split(','))
        only = [x.lower() for x in (opt('--only') or '').split(',') if x]
        if only:
            rows = sorted([r for r in rows if r['addr'].lower() in only or '0x' + r['addr'].lower() in only],
                          key=lambda r: next(i for i, x in enumerate(only) if x.replace('0x', '') == r['addr'].lower()))
        else: rows.sort(key=lambda r: r['diff'])
        logs = []
        for r in rows:
            if r['addr'].lower() in skip or '0x' + r['addr'].lower() in skip: continue
            u = r['unit'][4:] if r['unit'].startswith(('game/', 'libs/')) else r['unit']
            t0 = time.time()
            try: lg, _ = greedy(u, int(r['addr'], 16), names, steps, base, jobs, write='--write' in a, max_sites=ms, pairs=pairs)
            except Exception as ex:
                print('ERROR', r['addr'], type(ex).__name__, ex, flush=True); continue
            lg['secs'] = round(time.time() - t0, 1); logs.append(lg)
            if out: json.dump(logs, open(out, 'w'), indent=1)
        return
    unit = a[0]; unit = unit[4:] if unit.startswith(('game/', 'libs/')) else unit; addr = int(a[1], 16)
    if '--list' in a:
        t = open(opt('--src') or fe.R + '/src/' + unit, encoding='latin-1').read()
        for c in sites(t, addr, names):
            print('L%d' % (t.count('\n', 0, c[4]) + 1), c[3])
        return
    lg, _ = greedy(unit, addr, names, steps, base, jobs, write='--write' in a, max_sites=ms, src=opt('--src'), pairs=pairs)
    if out: json.dump(lg, open(out, 'w'), indent=1)


if __name__ == '__main__':
    main()
