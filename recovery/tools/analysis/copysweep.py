#!/usr/bin/env python3
"""copysweep.py <unit> <0xADDR> [--list] [--dbl] [--write KEY] [--kinds F,N,B,C,X,S]
              | --from FEALL.json [--min-rows N] [--skip A,..] [--only-addr A,..] [--json OUT] [--list]

One value, one computation or two (MATCHING_GUIDE 4.0zr; draw_energy 0e973c274f). Source-level screen of
every repeated pure expression and every copy between destinations inside one function, each respelled alone
and ranked by sdeck's structural key (fnsweep.better):

  F:d2@Lnnn   `d1 = E; .. d2 = E;`  -> the second site reads the first destination  (`d2 = d1;`)
              (also any later use of E as a whole right-hand side, argument or parenthesised operand)
  N:d1@Lnnn   both sites read a new named local (`T copy_N = E; d1 = copy_N; .. d2 = copy_N;`; T from d1's
              declaration or a RECT member; refused when unknown)
  B:d2@Lnnn   adjacent `d1 = E; d2 = E;` -> `d2 = E; d1 = d2;` (the first site reads the second)
  C:d2@Lnnn   adjacent `d1 = E; d2 = E;` -> `d1 = d2 = E;` and `d2 = d1 = E;` (C1/C2)
  X:d2@Lnnn   the converse of F: `d1 = E; .. d2 = d1;` -> `d2 = E;` (recompute instead of copy)
  J:d2@Lnnn   adjacent `d1 = E; d2 = d1;` -> `d2 = d1 = E;` (J1), `d1 = d2 = E;` (J2), `d2 = E; d1 = d2;` (J3)
  S:a@Lnnn    an existing chain `a = b = E;` -> `b = E; a = b;` / `a = E; b = a;` / `b = E; a = E;` (S1..S3)

Sites: assignment statements `lvalue = E;`, declarations `T v = E;` and RECT aggregate initialisers
(`RECT r = {l, t, r, b};`, each element a destination r.left/top/right/bottom). E is pure: no call, no
++/--/assignment. Behaviour checks (syntactic, conservative): the first site dominates the second (its block
is still open, no label/case/goto/return/break/continue/loop keyword in between), and no statement in
between writes a root identifier of E or of d1; with memory operands (`->`, `[`, `*`, globals) any call or
store through a pointer in between refuses the site, a call is allowed only when every root is a local
whose address is never taken. Types are NOT checked (d1 narrower than E truncates): read a winner's
declarations before keeping it.

Image column: `dbl=I/O` counts, per side, a register stored unchanged into two different memory slots
(the image's trace of one computed value with two destinations; F/C/B candidates when I > O, X when I < O).

--from runs every non-exact function of a feall report (rows >= --min-rows, default 1) and prints the
BETTER sites per function. Lanes FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1. Screen only: check the image rows
(fe --win) and confirm with `recover measure`."""
import sys, os, re, json, collections
S_ = os.path.dirname(os.path.abspath(__file__)); T_ = os.path.dirname(S_)
sys.path.insert(0, T_); sys.path.insert(0, S_)
import fe, rules as RL, sdeck, fnsweep

KW = {'if', 'while', 'for', 'switch', 'return', 'sizeof', 'else', 'do', 'case', 'goto', 'break', 'continue',
      'default', 'new', 'delete', 'operator', 'this', 'const', 'unsigned', 'signed', 'int', 'char', 'short',
      'long', 'float', 'double', 'void', 'static', 'struct', 'class', 'volatile', 'register'}
LV = r'(?:\*\s*)?[A-Za-z_]\w*(?:\s*(?:\.|->)\s*[A-Za-z_]\w*|\s*\[[^\[\];=]*\])*'
RECTF = ('left', 'top', 'right', 'bottom')
CTRL = re.compile(r'\b(case|default|goto|return|break|continue|for|while|do)\b|^\s*[A-Za-z_]\w*\s*:(?!:)', re.M)
CALL = re.compile(r'([A-Za-z_]\w*)\s*\(')
TYPED = re.compile(r'^\s*((?:const\s+)?(?:unsigned\s+|signed\s+)?[A-Za-z_]\w*(?:\s*\*)*)\s+(\**[A-Za-z_]\w*)\s*$')


def norm(s):
    s = re.sub(r'\s+', ' ', s.strip())
    while s.startswith('(') and RL.match(s, 0, '(', ')') == len(s) - 1:
        s = s[1:-1].strip()
    return s


def has_call(s):
    return any(m.group(1) not in KW for m in CALL.finditer(s))


def pure(e):
    if has_call(e) or '++' in e or '--' in e: return False
    if re.search(r'(?<![=!<>])=(?!=)', e): return False
    return '?' not in e or True


def roots(e):
    out = set()
    for m in re.finditer(r'(?<![\w.>])([A-Za-z_]\w*)', e):
        w = m.group(1)
        if w in KW or w[0].isdigit(): continue
        j = m.start()
        if j >= 1 and e[j - 1] == '.': continue
        if j >= 2 and e[j - 2:j] == '->': continue
        out.add(w)
    return out


def is_mem(e, locals_):
    if '->' in e or re.search(r'(?<![\w)\]])\*\s*[A-Za-z_(]', e): return True
    for r in roots(e):
        if r not in locals_ and not r.isupper(): return True   # global or member
        if r in locals_ and '[' in e: return True
    return False


def split_stmts(mt, lo, hi):
    """[(start, end, depth, text)] statements of the masked body [lo, hi): `;`-terminated at paren depth 0,
    with `{`/`}` tracked (an aggregate initialiser's braces stay inside its statement)"""
    out = []; depth = 0; par = 0; st = None; i = lo; agg = 0
    while i < hi:
        c = mt[i]
        if st is None and c not in ' \t\r\n{};': st = i
        if c == '(': par += 1
        elif c == ')': par -= 1
        elif c == '{':
            if st is not None and re.search(r'=\s*$', mt[st:i]) or agg: agg += 1
            else:
                depth += 1; st = None
        elif c == '}':
            if agg: agg -= 1
            else:
                depth -= 1; st = None
        elif c == ';' and par == 0 and not agg and st is not None:
            out.append((st, i + 1, depth, mt[st:i + 1])); st = None
        i += 1
    return out


def body_span(t, mt, addr):
    lo, hi, ilo, ihi = fnsweep.span(t, addr)
    b = mt.find('{', mt.find(')', lo))
    while b >= 0 and b < hi:
        e = RL.match(mt, b, '{', '}')
        if e > 0: return b + 1, e, ilo, ihi
        break
    return None


def declared(mt, lo, hi):
    """locals declared in the body: name -> type text; and names whose address is taken"""
    loc = {}
    for m in re.finditer(r'(?:^|[;{(]\s*)((?:const\s+)?(?:unsigned\s+|signed\s+)?[A-Za-z_]\w*(?:\s*\*)*)\s+'
                         r'(\**)([A-Za-z_]\w*)\s*(?=[=;,\[)])', mt[lo:hi], re.M):
        ty = m.group(1).strip()
        if ty.split()[-1] in KW - {'int', 'char', 'short', 'long', 'unsigned', 'signed', 'float', 'double'}:
            continue
        if ty in ('return', 'else', 'goto', 'case', 'delete'): continue
        loc[m.group(3)] = ty + (' ' + m.group(2) if m.group(2) else '')
    addr = set(re.findall(r'&\s*([A-Za-z_]\w*)', mt[lo:hi]))
    return loc, addr


def sites(mt, stmts):
    """assignment-like sites: dict(si, kind, dest, ebeg, eend, decl)"""
    out = []
    for si, (s, e, d, tx) in enumerate(stmts):
        body = mt[s:e - 1]
        if re.match(r'\s*(if|while|for|switch|return|else|case|do)\b', body): continue
        m = re.match(r'\s*(' + LV + r')\s*=(?!=)\s*', body)
        dm = re.match(r'\s*((?:const\s+)?(?:unsigned\s+|signed\s+)?[A-Za-z_]\w*(?:\s*\*)*)\s+(\**[A-Za-z_]\w*)\s*=(?!=)\s*', body)
        if dm and dm.group(1).split()[-1] not in KW - {'int', 'char', 'short', 'long', 'unsigned', 'signed'}:
            name = dm.group(2).lstrip('*'); ty = dm.group(1).strip()
            rest = s + dm.end()
            if mt[rest] == '{' and ty == 'RECT':
                ee = RL.match(mt, rest, '{', '}')
                if ee < 0: continue
                parts = []; q = rest + 1; par = 0
                for k in range(rest + 1, ee + 1):
                    ch = mt[k]
                    if ch in '([{': par += 1
                    elif ch in ')]}' and k != ee: par -= 1
                    if (ch == ',' and par == 0) or k == ee:
                        parts.append((q, k)); q = k + 1
                for fi, (a, b) in enumerate(parts[:4]):
                    while a < b and mt[a] in ' \t\r\n': a += 1
                    while b > a and mt[b - 1] in ' \t\r\n': b -= 1
                    out.append(dict(si=si, kind='agg', dest='%s.%s' % (name, RECTF[fi]), ebeg=a, eend=b, decl='LONG'))
                continue
            if mt[rest] == '{': continue
            out.append(dict(si=si, kind='decl', dest=name, ebeg=rest, eend=e - 1, decl=ty))
            continue
        if m:
            rest = s + m.end()
            m2 = re.match(r'(' + LV + r')\s*=(?!=)\s*', mt[rest:e - 1])
            if m2:
                out.append(dict(si=si, kind='chain', dest=m.group(1).strip(), dest2=m2.group(1).strip(),
                                ebeg=rest + m2.end(), eend=e - 1, decl=None, lhs=s + m.start(1)))
                continue
            if mt[rest] == '{': continue
            out.append(dict(si=si, kind='asg', dest=m.group(1).strip(), ebeg=rest, eend=e - 1, decl=None))
    return out


def writes_in(text, names):
    """does text write a root in names (assignment, compound, ++/--)"""
    for m in re.finditer(r'(' + LV + r')\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)', text):
        if roots(m.group(1)) & names: return True
        # a store through a pointer or subscript of another root may alias memory
    for m in re.finditer(r'(?:\+\+|--)\s*(' + LV + r')|(' + LV + r')\s*(?:\+\+|--)', text):
        if roots(m.group(1) or m.group(2)) & names: return True
    return False


def ptr_store(text):
    for m in re.finditer(r'(' + LV + r')\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)', text):
        lv = m.group(1)
        if '->' in lv or '[' in lv or lv.startswith('*'): return True
    return bool(re.search(r'(?:\+\+|--)\s*\*|->\w+\s*(?:\+\+|--)|\]\s*(?:\+\+|--)', text))


def safe_between(mt, stmts, a, b, ops, loc, addr_taken, depth0):
    """statements strictly between site statement a (end) and position b keep ops unchanged and a dominates b"""
    s_end = stmts[a][1]
    text = mt[s_end:b]
    if CTRL.search(text): return False
    # dominance: brace depth never drops below the first site's depth
    d = 0
    for ch in text:
        if ch == '{': d += 1
        elif ch == '}':
            d -= 1
            if d < 0: return False
    # an else between means b is in an else of an if that started after a: still dominated (a before the if)
    if writes_in(text, ops): return False
    mem = any(r not in loc for r in ops) or any('*' in loc.get(r, '') for r in ops)
    if has_call(re.sub(r'\b(if|while|switch)\s*\(', '(', text)):
        if mem or ops & addr_taken: return False
    if mem and ptr_store(text): return False
    return True


def occurrences(mt, e_norm, lo, hi):
    """positions where e_norm occurs as a whole RHS / argument / parenthesised operand / plain lvalue read"""
    out = []
    pat = r'\s*'.join(re.escape(tok) for tok in re.findall(r'\w+|->|<<|>>|[^\s\w]', e_norm))
    simple = re.fullmatch(LV, e_norm) is not None
    for m in re.finditer(pat, mt[lo:hi]):
        a, b = lo + m.start(), lo + m.end()
        pre = mt[a - 1] if a else ' '; pre2 = mt[a - 2:a]
        post = mt[b:b + 2].lstrip()[:2]
        if pre.isalnum() or pre in '_.' or pre2 == '->': continue
        nxt = mt[b:].lstrip()
        if nxt[:1] in ('[', '(', '.') or nxt[:2] == '->' or (nxt[:1].isalnum() or nxt[:1] == '_'): continue
        if re.match(r'(?:[-+*/%&|^]|<<|>>)?=(?!=)|\+\+|--', nxt): continue   # a write
        pb = mt[:a].rstrip()[-2:]
        if pb.endswith('++') or pb.endswith('--') or pb.endswith('&'):
            if not pb.endswith('&&'): continue
        if not simple:
            lb = mt[:a].rstrip()[-1:]; rb = nxt[:1]
            if not ((lb in '(,=' and rb in '),;') or (lb == '=' and rb == ';')):
                if not (lb == '{' or rb == '}'): continue
            if lb == '=' and mt[:a].rstrip()[-2:-1] in '=!<>': continue
        out.append((a, b))
    return out


def candidates(t, addr, kinds):
    mt = RL.mask(t)
    bs = body_span(t, mt, addr)
    if not bs: return [], None
    lo, hi, ilo, ihi = bs
    stmts = split_stmts(mt, lo, hi)
    loc, addr_taken = declared(mt, lo, hi)
    st = sites(mt, stmts)
    out = []; seen = set(); nnew = [0]
    ln = lambda p: t.count('\n', 0, p) + 1

    def add(label, edits):
        # edits: [(a, b, rep)] non-overlapping
        edits = sorted(edits)
        v = []; p = 0
        for a, b, rep in edits:
            v.append(t[p:a]); v.append(rep); p = b
        v.append(t[p:]); v = ''.join(v)
        if v == t or v in seen: return
        seen.add(v); out.append((label, v, edits[0][0]))

    def ops_of(x):
        e = mt[x['ebeg']:x['eend']]
        return roots(e) | roots(x['dest'].lstrip('*'))

    for i, x in enumerate(st):
        e1 = norm(mt[x['ebeg']:x['eend']])
        if not e1 or not pure(e1) or x['kind'] == 'chain': continue
        ops = roots(e1)
        if roots(x['dest'].lstrip('*')) & ops: continue      # d1 = f(d1): E changes at the store
        if not ops and not re.fullmatch(r'-?\w+', e1): continue
        d1 = x['dest']; s1 = stmts[x['si']]
        allops = ops | roots(d1.lstrip('*').split('.')[0])
        const = not ops
        # --- F / N / B / C: later sites with the same E
        for y in st[i + 1:]:
            if y['kind'] == 'chain': continue
            e2 = norm(mt[y['ebeg']:y['eend']])
            if e2 != e1: continue
            if y['dest'] == d1: continue
            if y['si'] == x['si']:
                if x['kind'] != 'agg': continue
            elif not safe_between(mt, stmts, x['si'], y['ebeg'], allops, loc, addr_taken, s1[2]):
                continue
            d2 = y['dest']; L = ln(y['ebeg'])
            if 'F' in kinds and not const:
                add('F:%s@L%d' % (d2, L), [(y['ebeg'], y['eend'], d1)])
            if 'F' in kinds and const and y['si'] == x['si'] + 1:
                add('F:%s@L%d' % (d2, L), [(y['ebeg'], y['eend'], d1)])
            adjacent = y['si'] == x['si'] + 1 and x['kind'] == 'asg' and y['kind'] == 'asg' and \
                not mt[stmts[x['si']][1]:stmts[y['si']][0]].strip()
            if adjacent and 'B' in kinds:
                s1a, s1b = stmts[x['si']][:2]; s2a, s2b = stmts[y['si']][:2]
                gap = t[s1b:s2a]
                add('B:%s@L%d' % (d2, L), [(s1a, s2b, t[s2a:s2b] + gap + '%s = %s;' % (d1, d2))])
            if adjacent and 'C' in kinds:
                s1a, s1b = stmts[x['si']][:2]; s2a, s2b = stmts[y['si']][:2]
                ee = t[x['ebeg']:x['eend']].strip()
                add('C1:%s@L%d' % (d2, L), [(s1a, s2b, '%s = %s = %s;' % (d1, d2, ee))])
                add('C2:%s@L%d' % (d2, L), [(s1a, s2b, '%s = %s = %s;' % (d2, d1, ee))])
            if 'N' in kinds and not const and x['kind'] in ('asg', 'agg', 'decl'):
                ty = x['decl'] if x['kind'] in ('agg', 'decl') else loc.get(d1)
                if ty is None:
                    base = re.match(r'[A-Za-z_]\w*', d1.lstrip('*'))
                    if base and loc.get(base.group(0)) == 'RECT' and re.fullmatch(r'\w+\.(left|top|right|bottom)', d1):
                        ty = 'LONG'
                if ty and ty != 'RECT' and '*' not in d1:
                    nnew[0] += 1; nm = 'copy_%d' % nnew[0]
                    ss = stmts[x['si']][0]; ind = t[t.rfind('\n', 0, ss) + 1:ss]
                    ee = t[x['ebeg']:x['eend']].strip()
                    add('N:%s@L%d' % (d1, L), [(ss, ss, '%s %s = %s;\n%s' % (ty.replace('const ', ''), nm, ee, ind)),
                                               (x['ebeg'], x['eend'], nm),
                                               (y['ebeg'], y['eend'], nm)])
        # --- F on other uses of E (arguments, parenthesised operands) after the site
        if 'F' in kinds and not const and len(e1) > 3:
            send = stmts[x['si']][1]
            for (a, b) in occurrences(mt, e1, send, hi):
                if any(y['ebeg'] <= a and b <= y['eend'] and norm(mt[y['ebeg']:y['eend']]) == e1 for y in st): continue
                sj = next((k for k, s in enumerate(stmts) if s[0] <= a < s[1]), None)
                if sj is None:
                    # a condition (if/while head) is not a statement: dominance through the text before it
                    pass
                if not safe_between(mt, stmts, x['si'], a, allops, loc, addr_taken, s1[2]): continue
                # the statement holding the use must not write an operand before the use
                st0 = mt.rfind(';', 0, a) + 1
                if writes_in(mt[st0:a], allops) or has_call(mt[st0:a]) and any(r not in loc for r in allops): continue
                add('F:use@L%d' % ln(a), [(a, b, d1)])
        # --- X: later `d2 = d1` reads -> recompute
        if 'X' in kinds or 'J' in kinds:
            for y in st[i + 1:]:
                e2 = norm(mt[y['ebeg']:y['eend']])
                if e2 != norm(d1) or y['kind'] == 'chain': continue
                if not safe_between(mt, stmts, x['si'], y['ebeg'], allops, loc, addr_taken, s1[2]): continue
                ee = t[x['ebeg']:x['eend']].strip()
                if 'X' in kinds: add('X:%s@L%d' % (y['dest'], ln(y['ebeg'])), [(y['ebeg'], y['eend'], ee)])
                if 'J' in kinds and y['si'] == x['si'] + 1 and x['kind'] == 'asg' and y['kind'] == 'asg' and \
                        not mt[stmts[x['si']][1]:stmts[y['si']][0]].strip():
                    s1a = stmts[x['si']][0]; s2b = stmts[y['si']][1]
                    d2 = y['dest']; L = ln(y['ebeg']); ind = t[s1a:stmts[y['si']][0]][len(t[s1a:stmts[x['si']][1]]):]
                    add('J1:%s@L%d' % (d2, L), [(s1a, s2b, '%s = %s = %s;' % (d2, d1, ee))])
                    add('J2:%s@L%d' % (d2, L), [(s1a, s2b, '%s = %s = %s;' % (d1, d2, ee))])
                    add('J3:%s@L%d' % (d2, L), [(s1a, s2b, '%s = %s;%s%s = %s;' % (d2, ee, ind, d1, d2))])
    # --- S: split existing chains
    if 'S' in kinds:
        for x in st:
            if x['kind'] != 'chain': continue
            a, b = x['dest'], x['dest2']; s0, s1e = stmts[x['si']][:2]
            ss = t[s0:s1e]; ind = '\n' + t[t.rfind('\n', 0, s0) + 1:s0]
            ee = t[x['ebeg']:x['eend']].strip(); L = ln(s0)
            if re.search(r'\w+\s*=(?!=)', mt[x['ebeg']:x['eend']]): continue  # three-way chain
            add('S1:%s@L%d' % (a, L), [(s0, s1e, '%s = %s;%s%s = %s;' % (b, ee, ind, a, b))])
            add('S2:%s@L%d' % (a, L), [(s0, s1e, '%s = %s;%s%s = %s;' % (a, ee, ind, b, a))])
            if pure(ee):
                add('S3:%s@L%d' % (a, L), [(s0, s1e, '%s = %s;%s%s = %s;' % (b, ee, ind, a, ee))])
                add('S4:%s@L%d' % (a, L), [(s0, s1e, '%s = %s;%s%s = %s;' % (a, ee, ind, b, ee))])
    return out, (ilo, ihi)


def dbl(stream, pairs=None):
    """register stored unchanged into two different memory slots (same block); pairs collects (offset, text)"""
    labels = {x[3] for x in stream if x[3] is not None}
    st = {}; n = 0
    for o, tx, _, lab in stream:
        if o in labels: st = {}
        mn = tx.split(' ', 1)[0]
        m = re.fullmatch(r'mov (?:dword ptr |word ptr |byte ptr )?(\[[^\]]+\]), (e[a-z]{2}|[a-d][xlh]|[sd]i)', tx)
        if m:
            mem, r = m.groups(); r = {'ax': 'eax', 'al': 'eax', 'bx': 'ebx', 'bl': 'ebx', 'cx': 'ecx', 'cl': 'ecx',
                                      'dx': 'edx', 'dl': 'edx', 'si': 'esi', 'di': 'edi'}.get(r, r)
            if r in st and mem not in st[r]:
                n += 1
                if pairs is not None: pairs.append((o, '%s -> %s also %s' % (r, ','.join(sorted(st[r])), mem)))
            st.setdefault(r, set()).add(mem)
            continue
        if mn.startswith('j') or mn.startswith('ret') or mn == 'call': st = {}; continue
        for r_ in list(st):
            if fe_writes(tx, r_): del st[r_]
    return n


def fe_writes(tx, r):
    from constfold import writes
    return writes(tx, r)


def dbl_show(unit, addr, pfx):
    """print each side's double stores (--dbl)"""
    t = open(fe.R + '/src/' + unit, encoding='latin-1').read()
    c, err = fe.compile_unit('src/' + unit, fe.R + '/src/' + unit, str(pfx))
    r = fe.evaluate(c, t, addr)
    for side, k in (('img', 1), ('ours', 2)):
        P = []; dbl([x[k] for x in r['rows'] if x[k] is not None], P)
        for o, s in P: print('  %-4s %6X %s' % (side, (r['lo'] + o) if k == 1 else o, s))


def dbl_counts(unit, t, addr, pfx):
    c, err = fe.compile_unit('src/' + unit, fe.R + '/src/' + unit, str(pfx))
    if c is None: return None
    r = fe.evaluate(c, t, addr)
    if 'error' in r: return None
    O = [x[1] for x in r['rows'] if x[1] is not None]; C = [x[2] for x in r['rows'] if x[2] is not None]
    return dbl(O), dbl(C)


def run_fn(unit, addr, kinds, listonly=False, verbose=True):
    t = open(fe.R + '/src/' + unit, encoding='latin-1').read()
    cands, sp = candidates(t, addr, kinds)
    base = int(os.environ.get('FE_PFX_BASE', '21')); jobs = int(os.environ.get('FE_JOBS', '5'))
    if not sp: return None
    ilo, ihi = sp
    if not cands and '--keep-empty' not in sys.argv: return None
    dc = None
    try: dc = dbl_counts(unit, t, addr, base)
    except Exception: pass
    if listonly:
        print('%s %08X sites %d dbl=%s' % (unit, addr, len(cands), '%d/%d' % dc if dc else '?'))
        for k, v, at in cands: print('  ', k)
        return dict(unit=unit, addr='%08X' % addr, sites=[k for k, _, _ in cands], dbl=dc)
    B = sdeck.evaluate(unit, addr, ilo, ihi, t, base)
    res = {}
    if cands:
        from concurrent.futures import ThreadPoolExecutor
        def lane(k):
            for i in range(k, len(cands), jobs):
                res[i] = sdeck.evaluate(unit, addr, ilo, ihi, cands[i][1], base + k)
        with ThreadPoolExecutor(jobs) as ex: list(ex.map(lane, range(jobs)))
    rows = []
    for i, (k, v, at) in enumerate(cands):
        r = res.get(i)
        tag = 'BETTER' if fnsweep.better(r, B) else ('SAME' if r == B else ('ERR' if r is None else 'worse'))
        rows.append(dict(key=k, res=r, tag=tag))
    if verbose:
        print('%s %08X BASE %s sites %d dbl=%s' % (unit, addr, B, len(cands), '%d/%d' % dc if dc else '?'), flush=True)
        for x in rows:
            if x['tag'] == 'BETTER': print('   BETTER', x['res'], x['key'], flush=True)
    return dict(unit=unit, addr='%08X' % addr, base=B, dbl=dc, rows=rows), cands


def main():
    a = sys.argv[1:]
    opt = lambda k, d=None: a[a.index(k) + 1] if k in a else d
    kinds = set(opt('--kinds', 'F,N,B,C,X,S,J').split(','))
    kinds |= {k[0] for k in kinds}
    if '--from' in a:
        rep = json.load(open(opt('--from')))
        mn = int(opt('--min-rows', '1')); skip = set(x.upper().zfill(8) for x in opt('--skip', '').split(',') if x)
        only = set(x.upper().replace('0X', '').zfill(8) for x in opt('--only-addr', '').split(',') if x)
        todo = [r for r in rep if not r.get('exact') and r.get('diff', 0) >= mn and 'vendor' not in r['unit']
                and r['addr'] not in skip and (not only or r['addr'] in only)]
        allres = []
        for r in todo:
            unit = r['unit'][4:]
            try:
                o = run_fn(unit, int(r['addr'], 16), kinds, listonly='--list' in a)
            except Exception as ex:
                print('ERROR', unit, r['addr'], repr(ex)[:200], flush=True); continue
            if o is None: continue
            allres.append(o if '--list' in a else o[0])
            if opt('--json'): json.dump(allres, open(opt('--json'), 'w'), indent=0, default=str)
        return
    unit = a[0][4:] if a[0].startswith(('game/', 'libs/')) else a[0]; addr = int(a[1], 16)
    if '--dbl' in a:
        dbl_show(unit, addr, int(os.environ.get('FE_PFX_BASE', '21'))); return
    o = run_fn(unit, addr, kinds, listonly='--list' in a)
    if o is None or '--list' in a: return
    res, cands = o
    for x in sorted(res['rows'], key=lambda x: (x['res'] is None, x['res'] or ())):
        print('  %-7s %s %s' % (x['tag'], x['res'], x['key']))
    w = opt('--write')
    if w:
        v = next(v for k, v, at in cands if k == w)
        open(fe.R + '/src/' + unit, 'w', encoding='latin-1').write(v); print('wrote', w)
    if opt('--json'): json.dump(res, open(opt('--json'), 'w'), indent=0, default=str)


if __name__ == '__main__':
    main()
