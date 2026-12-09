#!/usr/bin/env python3
"""dsdict.py: dslevers constructs keyed by the delta kinds of the measured transformation dictionary (dx r95, BACKEND
"(next) dx"; dictionary data in .opensmacx/work/dx/r1/dictionary.json, probes in .opensmacx/work/dx/probes/d).

Each generator has dslevers' signature gen(L, i, span) -> (label, new lines). The probes measured, with the traced
compiler, which IL fact each source transformation moves; these are the ones that move a fact the existing catalogue
does not reach:

  volatile   `T x = e;` / `T x;` -> `volatile T x ..` (WORKAROUND(volatile)): x loses every web (drop of all its
             pieces), every access is a load/store of its home, +1 slot that shares with nothing (t13 V1, t27 V8).
             The only code-local drop found: inline T&/T* helpers, (void)&x, dead pointers and local structs do not
             drop (the front end forwards the address; structs are scalar-replaced; t13, t16, t28, t29).
  tailmerge  the inverse of recipes.tailcopy: identical last statements of both arms of an if/else written once
             after the join. stack.c counts a reference per copy before cross-jumping, so this removes one counted,
             unlisted (phantom) reference of every memory symbol the tail names (t24 V3: _x counted 3, listed 2).
  hoistinv   a loop-invariant binary subexpression of two names written in the loop body moved into
             `const int dsl_inv = e;` before the loop: a new named candidate; under pressure +1 slot and a different
             packing walk (t27 V7).

  addrdead   `if (0) { memset(&x, 0, sizeof x); }` before a line reading x (WORKAROUND(volatile)): the address-taken flag
             survives the dead call. A local loses every web; a PARAMETER keeps short register pieces but every
             definition is stored to its home, the value reused after the store, reads after calls reload (tut_win's
             x/y, `drop _y#13`: 67 -> 60, slot refs 6 -> 2; probes t28 V3, t30, t31).

  respell    `v = E; G = v + w;` -> `v = E; G = E + w;` (E call-free): the use becomes a CSE temporary that dies there;
             v's piece at the use disappears and a two-address op can clobber the temporary (tut_win 57 -> 50, pr r96).

Kinds (dslevers PREF keys): drop -> addrdead, respell, volatile; count- / phantom- -> tailmerge; count+ / phantom+ -> tailcopy (recipes);
slot+1 -> hoistinv, volatile; slot-1 -> merge / inline (dslevers); idorder -> deadzero (recipes), move.
dslevers sets D (its own module) before calling these; nothing here edits src/."""
import re

D = None   # dslevers, injected


def code(l):
    return D.code(l)


def ind(l):
    return re.match(r'[ \t]*', l).group(0)


# ------------------------------------------------------------------------------------------------ volatile
def gen_volatile(L, i, span):
    """a local's declaration made volatile (drop: no web, memory home for every access)"""
    m = D.DECLX.match(L[i]) or D.DECL0.match(L[i])
    if not m or 'volatile' in L[i] or 'static' in L[i]:
        return
    ty, v = m.group(2), m.group(3)
    if '*' in ty or D.depth_at(L, i, span[0]) < 1:
        return
    if re.match(r'\s*for\s*\(', L[i]):
        return
    o = list(L)
    o[i] = re.sub(r'^(\s*)', r'\1volatile ', L[i], count=1).rstrip() + '   // WORKAROUND(volatile): dsdict drop of %s' % v
    yield 'volatile %s L%d' % (v, i + 1), o


# ------------------------------------------------------------------------------------------------ addrdead
def _params(L, span):
    bo = D.RC.body_open(L, span)
    if bo is None:
        return set(), None
    head = ' '.join(code(L[k]) for k in range(span[0], bo + 1))
    m = re.search(r'\((.*)\)', head)
    out = set()
    for p in (m.group(1).split(',') if m else ()):
        w = re.findall(r'([A-Za-z_]\w*)\s*(?:\[\s*\])?\s*$', p.split('=')[0].strip())
        if w and w[0] not in ('void',):
            out.add(w[0])
    return out, bo


def gen_addrdead(L, i, span):
    """a dead call taking the address of a local / parameter read on line i, inserted before it (WORKAROUND(volatile)):
    the front end's address-taken flag survives the dead branch, so a local loses its webs and a parameter is written
    through to its home at every definition (t30, t31: only an address passed to a CALL keeps the flag; memset is
    available in every unit). Single names and all names of the line together."""
    c = code(L[i])
    if not c.strip() or c.strip().startswith(('}', 'else', 'case', 'default', '{')) or D.unbraced_body(L, i, span[0]):
        return
    if i > 0 and re.search(r'\belse\s*$', code(L[i - 1])):
        return
    params, bo = _params(L, span)
    if bo is None or i <= bo or D.depth_at(L, i, span[0]) < 1:
        return
    if not re.search(r'[;{]\s*$', c.rstrip()) and not re.match(r'\s*(if|for|while|switch)\b', c):
        return   # inside a multi-line statement
    names = []
    for v in re.findall(r'(?<![\w.>])([A-Za-z_]\w*)\b', c):
        if v in names or v in D.KEYW:
            continue
        if v in params:
            names.append(v)
            continue
        dk = D.local_decl(L, v, span)
        # a local must be declared above i, in a block still open at i (else the insertion does not compile)
        if dk and dk[0] < i and D.depth_at(L, i, span[0]) >= D.depth_at(L, dk[0], span[0]) \
                and D.block_end(L, dk[0], span[1]) not in range(dk[0], i):
            names.append(v)
    if not names:
        return
    sets = [[v] for v in names] + ([names] if len(names) > 1 else [])
    for vs in sets:
        o = list(L)
        o.insert(i, ind(L[i]) + 'if (0) { %s }  // WORKAROUND(volatile): dsdict addrdead %s' % (
            ' '.join('memset(&%s, 0, sizeof %s);' % (v, v) for v in vs), ','.join(vs)))
        yield 'addrdead %s L%d' % (','.join(vs), i + 1), o


# ------------------------------------------------------------------------------------------------ respell
ASSIGN = re.compile(r'^(\s*)([A-Za-z_]\w*)\s*=\s*([^=;][^;]*);\s*(?://.*)?$')


def gen_respell(L, i, span):
    """`v = E; .. use(v) ..`  ->  `v = E; .. use((E)) ..` for the next statements of the block that read v (E has no
    call, no assignment, and nothing it reads is written in between). The use becomes a CSE of E: a temporary that
    dies in its last use, so the variable's piece there disappears (drop; t42 V1 cand- _y) and a two-address op may
    take the temporary as its destination (tut_win arm 2, pr r96: 57 -> 50)."""
    m = ASSIGN.match(code(L[i]))
    if not m:
        return
    v, e = m.group(2), m.group(3).strip()
    if v in D.KEYW or D.has_call(e) or re.search(r'(?<![=!<>])=(?!=)|\+\+|--', e) or re.search(r'\b%s\b' % re.escape(v), e):
        return
    roots = set(re.findall(r'(?<![\w.>])([A-Za-z_]\w*)', e))
    for k in range(i + 1, min(i + 4, span[1])):
        c = code(L[k])
        if not c.strip() or c.strip().startswith(('}', '{')) or re.match(r'\s*(if|for|while|switch|else|case)\b', c):
            return
        if any(D.writes(r, c) for r in roots | {v}):
            mm = ASSIGN.match(c)
            if not (mm and mm.group(2) != v and re.search(r'\b%s\b' % re.escape(v), mm.group(3))):
                return
        if re.search(r'(?<![\w.>])%s\b' % re.escape(v), c):
            mm = ASSIGN.match(c)
            if mm and mm.group(2) == v:
                return
            o = list(L)
            ex = e if re.fullmatch(r'[\w.>\-]+(\s*[*/]\s*[\w.]+)?', e) else '(%s)' % e
            if mm:
                o[k] = mm.group(1) + mm.group(2) + ' = ' + re.sub(r'(?<![\w.>])%s\b' % re.escape(v), ex, mm.group(3)) + ';' + L[k][len(code(L[k]).rstrip()):]
            else:
                o[k] = re.sub(r'(?<![\w.>])%s\b' % re.escape(v), ex, L[k])
            yield 'respell %s L%d' % (v, k + 1), o
            return


# ------------------------------------------------------------------------------------------------ tailmerge
def _stmt_text(L, s, e):
    return ' '.join(code(L[k]).strip() for k in range(s, e + 1))


def gen_tailmerge(L, i, span):
    """if (c) { .. S } else { .. S }  ->  if (c) { .. } else { .. } S   (phantom-: one counted reference fewer)"""
    RC = D.RC
    c = code(L[i])
    if not re.match(r'\s*if\b', c) or D.unbraced_body(L, i, span[0]):
        return
    if i > 0 and re.search(r'\belse\s*$', code(L[i - 1])):
        return
    e, arms = RC.scan_stmt(L, i, span[1])
    if e is None or not arms or len(arms) != 2 or not RC.complete_chain(arms):
        return
    if re.search(r'\S', code(L[e]).split('}')[-1]):
        return
    lasts = []
    for o, cl, h in arms:
        st = RC.stmts(L, o + 1, cl)
        if len(st) < 2:
            return   # an arm left empty changes the branch structure; keep at least one statement
        s0, s1 = st[-1]
        t = _stmt_text(L, s0, s1)
        if RC.JUMP.match(t) or RC.LABEL.match(t) or D.DECLX.match(L[s0]) or D.DECL0.match(L[s0]):
            return
        lasts.append((s0, s1, t))
    if len({t for _, _, t in lasts}) != 1:
        return
    # the merged statement must not read a name the other arm statements declare
    names = set(re.findall(r'(?<![\w.>])([A-Za-z_]\w*)\b', lasts[0][2]))
    for o, cl, h in arms:
        for k in range(o + 1, cl):
            m = D.DECLX.match(L[k]) or D.DECL0.match(L[k])
            if m and m.group(3) in names:
                return
    out = list(L)
    drop = set()
    for s0, s1, t in lasts:
        drop.update(range(s0, s1 + 1))
    tail = [ind(L[i]) + code(L[k]).strip() for k in range(lasts[0][0], lasts[0][1] + 1)]
    new = []
    for k, l in enumerate(out):
        if k in drop:
            continue
        new.append(l)
        if k == e:
            new += tail
    yield 'tailmerge L%d' % (i + 1), new


# ------------------------------------------------------------------------------------------------ hoistinv
BIN = re.compile(r'(?<![\w.>\]\)])([A-Za-z_]\w*(?:(?:\.|->)\w+)*)\s*([*+])\s*([A-Za-z_]\w*(?:(?:\.|->)\w+)*|\d+)(?![\w(\[.])')


def gen_hoistinv(L, i, span):
    """a loop-invariant `a * b` / `a + b` (names not written in the loop, no call between) -> const local before the loop"""
    if not re.match(r'\s*(for|while)\s*\(', code(L[i])) or not code(L[i]).rstrip().endswith('{'):
        return
    lo, hi = i, D.block_end(L, i + 1, span[1])
    if hi is None or hi - lo > 80:
        return
    body = [code(L[k]) for k in range(lo, hi + 1)]
    seen = set()
    for k in range(lo + 1, hi):
        c = code(L[k])
        for m in BIN.finditer(c):
            a, op, b = m.group(1), m.group(2), m.group(3)
            ex = '%s %s %s' % (a, op, b)
            if ex in seen or a in D.KEYW or b in D.KEYW:
                continue
            seen.add(ex)
            roots = {re.split(r'\.|->', x)[0] for x in (a, b) if not x.isdigit()}
            if any(D.writes(r, t) for r in roots for t in body):
                continue
            if any(D.has_call(t) for t in body) and any('.' in x or '->' in x for x in (a, b)):
                continue   # a member read could change across a call
            # an operand must be a local or parameter (a global could change through a call)
            if not all(D.local_decl(L, r, span) or re.search(r'\b%s\b' % re.escape(r), L[span[0]]) or re.search(r'\b%s\b' % re.escape(r), L[span[0] + 1]) for r in roots):
                continue
            # the textual context must be a full operand (not part of a higher-precedence expression on its left)
            pre = c[:m.start()].rstrip()
            if op == '+' and pre.endswith(('*', '/', '%', '<<', '>>', '-')):
                continue
            post = c[m.end():].lstrip()
            if op == '+' and post[:1] in ('*', '/', '%'):
                continue
            nm = 'dsl_inv'
            o = list(L)
            o[k] = L[k][:m.start()] + nm + L[k][m.end():]
            o.insert(lo, ind(L[lo]) + 'const int %s = %s;   // dsdict hoistinv' % (nm, ex))
            yield 'hoistinv %s L%d' % (ex, k + 1), o


GENS = [('addrdead', gen_addrdead), ('respell', gen_respell), ('volatile', gen_volatile), ('tailmerge', gen_tailmerge), ('hoistinv', gen_hoistinv)]
ALL = ','.join(g for g, _ in GENS)
# delta kind -> generators of this module, first choice first (dslevers merges these into PREF)
PREF = {
    'drop': ['addrdead', 'respell', 'volatile'],
    'count-': ['tailmerge'],
    'phantom-': ['tailmerge'],
    'count+': ['hoistinv'],
    'phantom+': ['tailcopy'],
    'slot+1': ['hoistinv', 'addrdead', 'volatile', 'splitdecl', 'hoist1'],
    'slot-1': ['merge', 'inline', 'dename', 'tailmerge'],
    'idorder': ['deadzero', 'move', 'name'],
    'order': ['deadzero'],
    'wide': [g for g, _ in GENS],
}
