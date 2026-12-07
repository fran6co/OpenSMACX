#!/usr/bin/env python3
"""recipes.py: dslevers constructs for the recipes landed in the week of 2026-11-29 .. 2026-12-07 (lg r1).

Each generator has dslevers' signature gen(L, i, span) -> (label, new lines) and is behaviour-preserving by
construction (textual def-use, conservative; dslevers' SSA equivalence guard is the independent net):

  boundctr   `for (int c = A; c <= v; ++c)` with v dead after the loop -> `T dsl_last = v; for (v = A; v <= dsl_last;
             ++v)`: the counter reuses the variable whose old value becomes the bound (ReportWin::on_left_click,
             f8ce68518e, BACKEND 120)
  splitdecl  gen_split's role split, the new variable declared at function scope beside the old one instead of at
             the reassignment (boom's per-role variables, 69b019575c; VC6 packs them in declaration order)
  armsplit   a variable written first in one arm of an if-chain and dead after the chain: that arm's role gets its
             own function-scope variable (boom 69b019575c, the behaviour-preserving subset: the landed boom split
             also changed what a post-loop read sees, as the image does, so it is not a guard-passing construct)
  deadzero   a dead `T v = 0;` first definition placed before another variable's first definition (an inner-block
             `T v = E;` becomes `v = E;`): the commutative operand key follows the first definition
             (PrefWin::get_preferences, 69b019575c)
  tailcopy   the statements after a braced if-chain copied into the end of every arm that falls through (and into
             a new `else`), shallow or into the leaves of a nested complete chain (ReportWin::labs_line,
             4c8f5dcdbf: VC6 cross-jumps the copies after allocation)
  twinread   a second named read of the same member / global next to `T v = E;`, some uses switched to it
             (ListBox::on_key_down entry_top / old_top, 517f1990bb)
  rowctr     `acc = B; .. acc += P;` per iteration -> a drawn-row counter from 0 and `const T acc = base + row * P;`
             in the body (strength reduction's round-2 temporary; BaseWin::draw_commerce, fa60ac0904, BACKEND 108.1)
  scope      `for (v = A; ..)` of an outer v in a nested block -> `for (T v = A; ..)`, a loop-scoped counter
             shadowing the outer one, when the outer value is dead after the block (setup_player e0c85dbf67,
             spot_all / enemy_strategy bf65fb99f5)
  hoist1     `for (int v = A; ..)` -> one function-scope `T v;` for that loop only (setup_player offset2,
             bf65fb99f5)
  padsweep   N dead `int dsl_padK = 0;` locals (WORKAROUND(decl)) at the top of the body or after one of its first
             declarations; functions up to PAD_MAX_LINES lines (the user-approved dead-local policy for small
             functions; boom's 30 pads, 69b019575c)

dslevers sets D (its own module) before calling these; nothing here edits src/."""
import os
import re

D = None   # dslevers, injected
PAD_MAX_LINES = int(os.environ.get('DSL_PAD_MAX_LINES', '300'))
PAD_COUNTS = (1, 2, 3, 4, 5, 6, 7, 8, 16, 30)   # locpad's 1..7 (mod-8 periodic symbol counts) and boom's 30
JUMP = re.compile(r'^\s*(return|break|continue|goto|throw)\b')
LABEL = re.compile(r'^\s*(case\b.*|default\s*|[A-Za-z_]\w*\s*):(?!:)')


def code(l):
    return D.code(l)


def ind(l):
    return re.match(r'[ \t]*', l).group(0)


def fresh(L, span, nm):
    return not any(re.search(r'\b%s\b' % re.escape(nm), L[k]) for k in range(span[0], span[1]))


def body_open(L, span):
    """index of the line holding the function body's `{`"""
    for k in range(span[0], span[1]):
        if '{' in code(L[k]):
            return k
    return None


def refs(L, v, lo, hi):
    return [k for k in range(lo, hi) if D.reads(v, L[k])]


def is_plain_write(L, k, v):
    """line k starts with a write of v that does not read v (`v = E;`, `T v = E;`, `for (v = E; ..`)"""
    c = code(L[k])
    m = D.ASSIGN.match(c)
    if m and m.group(2) == v and not D.reads(v, m.group(3)):
        return True
    m = D.DECLX.match(L[k])
    if m and m.group(3) == v and not D.reads(v, m.group(4)):
        return True
    m = re.match(r'\s*for\s*\(\s*(?:%s\s+)?%s\s*=([^;,]*)[;,]' % (D.TYPE, re.escape(v)), c)
    if m and not D.reads(v, m.group(1)):
        return True
    return False


def enclosing_open(L, k, lo):
    """line of the `{` of the innermost block that contains the START of line k (a `} else {` line or a `for (..) {`
    header belongs to the block around its statement)"""
    d = 0
    c = code(L[k])
    lead = re.match(r'\s*\}*', c).group(0)
    for ch in reversed(lead):
        if ch == '}':
            d += 1
    for j in range(k - 1, lo - 1, -1):
        for ch in reversed(code(L[j])):
            if ch == '}':
                d += 1
            elif ch == '{':
                d -= 1
                if d < 0:
                    return j
    return lo


def jumps_escape(L, s, e, span):
    """a goto in lines s..e, or a break / continue there that no loop or switch inside s..e binds"""
    inner = None
    for k in range(s, e + 1):
        c = code(L[k])
        if re.search(r'\bgoto\b', c):
            return True
        if not re.search(r'\b(break|continue)\b', c):
            continue
        if inner is None:
            inner = [(a, b) for a, b in D.loop_ranges(L, span) if s <= a and b <= e]
            for j in range(s, e + 1):
                if re.match(r'\s*switch\b', code(L[j])):
                    se, _ = scan_stmt(L, j, e + 1)
                    if se is not None:
                        inner.append((j, se))
        brk = re.search(r'\bbreak\b', c)
        if not any(a < k <= b and (brk or re.match(r'\s*(\}\s*)?(for|while|do)\b', code(L[a]))) for a, b in inner):
            return True
    return False


def declared_in(L, v, bs, span):
    """v has a declaration whose innermost block opens on line bs"""
    be = D.block_end(L, bs + 1, span[1])
    for k in range(bs + 1, be):
        m = D.DECLX.match(L[k]) or D.DECL0.match(L[k])
        if m and m.group(3) == v and enclosing_open(L, k, span[0]) == bs:
            return True
    return False


def classify(L, s, e, v, span, depth=0, inloop=False):
    """what statement s..e does to v on its paths: 'none' (no reference), 'kill' (every path writes v plainly before
    any read, or leaves the function), 'read' (some path may read v first; the conservative answer)"""
    if not any(D.reads(v, L[x]) for x in range(s, e + 1)):
        return 'none'
    if depth > 8:
        return 'read'
    c = code(L[s]).strip()
    if s == e or not re.match(r'(if|for|while|do|switch|\{)\b|\{', c):
        if is_plain_write(L, s, v) and not any(D.reads(v, L[x]) for x in range(s + 1, e + 1)):
            return 'kill'
        return 'read'
    if re.match(r'switch\b', c):
        return 'read'
    op = next((k for k in range(s, e + 1) if code(L[k]).rstrip().endswith('{')), None)
    if op is None:
        return 'read'   # an unbraced body
    head = ' '.join(code(L[k]) for k in range(s, op + 1))
    if re.match(r'for\b', c):
        if is_plain_write(L, s, v):
            return 'kill'   # `for (v = E;` runs once before anything else of the loop
        if D.reads(v, head):
            return 'read'
        body = block_class(L, op + 1, e, v, span, depth, True)
        return 'read' if body == 'read' else 'none'   # zero iterations: the code after the loop decides
    if re.match(r'while\b', c):
        if D.reads(v, head):
            return 'read'
        body = block_class(L, op + 1, e, v, span, depth, True)
        return 'read' if body == 'read' else 'none'
    if re.match(r'do\b', c):
        body = block_class(L, op + 1, e, v, span, depth, True)
        if body != 'none':
            return body
        return 'read'   # the `while (..)` reads it
    if re.match(r'if\b', c):
        end, arms = scan_stmt(L, s, e + 1)
        if not arms:
            return 'read'
        if D.reads(v, arms[0][2]) or any(D.reads(v, h) for o, cl, h in arms[1:]):
            return 'read'   # a condition reads it
        res = [block_class(L, o + 1, cl, v, span, depth, inloop) for o, cl, h in arms]
        if 'read' in res:
            return 'read'
        if complete_chain(arms) and all(r == 'kill' for r in res):
            return 'kill'
        return 'none'
    if c.startswith('{'):
        return block_class(L, s + 1, e, v, span, depth, inloop)
    return 'read'


def block_class(L, lo, hi, v, span, depth=0, inloop=False):
    """classify over the statements of lines lo..hi-1 in order (one block level).  inloop: the block is (inside) a
    loop body, so a break / continue of that loop is no escape: its path reaches the next iteration (this same body
    again) or the code after the loop, which the loop's caller goes on to classify"""
    for s, e in stmts(L, lo, hi):
        c = code(L[s])
        r = classify(L, s, e, v, span, depth + 1, inloop)
        if r != 'none':
            return r
        if re.match(r'\s*return\b', c):
            return 'kill'   # the path leaves the function
        if jumps_escape(L, s, e, span):
            if inloop and not any(re.search(r'\bgoto\b', code(L[x])) for x in range(s, e + 1)):
                continue
            return 'read'   # a break / continue / goto carries the path elsewhere
    return 'none'


def dead_after(L, pos, v, span, origin=None):
    """no path from the end of line pos (a statement's last line, or the line before a block's `}`) reads v before a
    plain write of it: the rest of pos's block statement by statement, then after the statement that owns the block
    (an if-chain's other arms are skipped), up to the function's end.  Conservative: a loop around the region with
    another reference of v, a switch around it, or a break / continue / goto on the way is a read"""
    lo = origin if origin is not None else pos
    bo = body_open(L, span)
    while True:
        bs = D.block_start(L, pos, span[0])
        be = D.block_end(L, pos + 1, span[1])
        for s, e in stmts(L, pos + 1, be):
            r = classify(L, s, e, v, span)
            if r != 'none':
                return r == 'kill'
            c = code(L[s])
            if re.match(r'\s*return\b', c):
                return True
            if jumps_escape(L, s, e, span):
                # the jump leaves this block at least: dead when the block declares v
                return declared_in(L, v, bs, span) and not re.search(r'\bgoto\b', '\n'.join(code(L[x]) for x in range(s, e + 1)))
        if bs <= bo or bs <= span[0]:
            return True   # the function's end
        if declared_in(L, v, bs, span):
            return True   # the block that declares v ends: v is out of scope
        # the statement owning the block that just ended
        outer = None
        for s, e in stmts(L, enclosing_open(L, bs, span[0]) + 1, span[1]):
            if s <= bs <= e:
                outer = (s, e)
                break
        if outer is None:
            return False
        s, e = outer
        hc = code(L[s])
        if re.match(r'\s*(for|while|do)\b', hc):
            # the back edge runs the whole loop again from its top: its header (condition, step) and its body as
            # classified from the first statement (a read before the region's own kill, as `if (--passes > 0)`)
            op = next((k for k in range(s, e + 1) if code(L[k]).rstrip().endswith('{')), None)
            if op is None or D.reads(v, ' '.join(code(L[k]) for k in range(s, op + 1))) or D.reads(v, code(L[e])):
                return False
            if block_class(L, op + 1, e, v, span, 0, True) == 'read':
                return False
        elif re.match(r'\s*switch\b', hc):
            if any(D.reads(v, L[x]) for x in range(s, e + 1) if not (lo <= x <= pos)):
                return False
        elif not re.match(r'\s*(if|else|\{)', hc) and not hc.strip().startswith('{'):
            return False   # something we do not model (a label, a try)
        lo, pos = min(lo, s), e


# ------------------------------------------------------------------------------------------------ statements
def scan_stmt(L, k, hi):
    """(last line index, arms) of the statement that starts on line k.  arms (if-chains only): [(open, close, head)]
    with open / close the lines of each arm's `{` / `}` and head the text before the `{`; None when any arm is not
    braced or the statement is not an if"""
    c0 = code(L[k]).strip()
    is_if = bool(re.match(r'if\b', c0))
    is_do = bool(re.match(r'do\b', c0))
    pd = bd = 0
    arms = [] if is_if else None
    head = ''
    op = None
    j = k
    while j < hi:
        c = code(L[j])
        p = 0
        while p < len(c):
            ch = c[p]
            if ch in '([':
                pd += 1
            elif ch in ')]':
                pd -= 1
            elif ch == '{' and pd == 0:
                bd += 1
                if bd == 1:
                    op = j
            elif ch == '}' and pd == 0:
                bd -= 1
                if bd < 0:
                    return None, None   # the enclosing block closed: not a statement start
                if bd == 0:
                    if arms is not None:
                        arms.append((op, j, head))
                        head = ''
                    rest = c[p + 1:].strip()
                    # what follows the block: `else` continues an if-chain, `while (..);` ends a do
                    nxt = rest
                    jj = j
                    while not nxt and jj + 1 < hi:
                        jj += 1
                        nxt = code(L[jj]).strip()
                    if is_if and re.match(r'else\b', nxt):
                        p += 1
                        if not rest:
                            j = jj - 1
                            break
                        continue
                    if is_do:
                        p += 1
                        continue
                    if rest.startswith(';'):
                        return j, arms
                    return j, arms
            elif ch == ';' and pd == 0 and bd == 0:
                if is_if:
                    arms = None   # an unbraced arm
                    rest = c[p + 1:].strip()
                    nxt, jj = rest, j
                    while not nxt and jj + 1 < hi:
                        jj += 1
                        nxt = code(L[jj]).strip()
                    if re.match(r'else\b', nxt):
                        is_if = True
                        p += 1
                        if not rest:
                            j = jj - 1
                            break
                        continue
                    return j, None
                return j, arms
            if bd == 0 and arms is not None:
                head += ch
            p += 1
        if bd == 0 and arms is not None:
            head += '\n'
        j += 1
    return None, None


def stmts(L, lo, hi):
    """[(first, last)] of the statements in lines lo..hi-1 (one block level; comments / blanks skipped)"""
    out = []
    k = lo
    while k < hi:
        c = code(L[k]).strip()
        if not c:
            k += 1
            continue
        if c.startswith('}'):
            break
        e, _ = scan_stmt(L, k, hi)
        if e is None:
            break
        out.append((k, e))
        k = e + 1
    return out


def complete_chain(arms):
    """an if-chain whose last arm is a plain `else`"""
    return bool(arms) and len(arms) >= 2 and re.search(r'\belse\s*$', arms[-1][2].strip()) is not None and \
        not re.search(r'\belse\s+if\b', arms[-1][2])


# ------------------------------------------------------------------------------------------------ boundctr
FORH = re.compile(r'^(\s*)for\s*\(\s*(?:(%s)\s+)?(\w+)\s*=\s*([^;]+);\s*(\w+)\s*(<=|<|!=)\s*(\w+)\s*;\s*(\+\+\s*(\w+)|(\w+)\s*\+\+)\s*\)\s*\{\s*$')


def gen_boundctr(L, i, span):
    """f8ce68518e / BACKEND 120"""
    m = re.match(FORH.pattern % D.TYPE, code(L[i]))
    if not m:
        return
    ty, c, A, c2, op, v = m.group(2), m.group(3), m.group(4).strip(), m.group(5), m.group(6), m.group(7)
    inc = m.group(9) or m.group(10)
    if c2 != c or inc != c or v == c:
        return
    dv = D.local_decl(L, v, span)
    if dv is None or D.addr_taken(v, L, span) or D.addr_taken(c, L, span):
        return
    cty = ty or (D.local_decl(L, c, span) or (None, None))[1]
    if cty is None or cty.replace('const ', '').strip() != dv[1].replace('const ', '').strip():
        return
    if D.unbraced_body(L, i, span[0]):
        return
    end = D.block_end(L, i + 1, span[1])
    # v not written in the loop (its old value is the bound), c not referenced after the loop (VC6's leaking for-init)
    if any(D.writes(v, L[k]) for k in range(i + 1, end)):
        return
    if ty:
        # the leaked for-init lives to the end of the enclosing block
        if any(D.reads(c, L[k]) for k in range(end + 1, D.block_end(L, enclosing_open(L, i, span[0]) + 1, span[1]) + 1)):
            return
    elif not dead_after(L, end, c, span, i):
        return
    # v dead after the loop on every path (an if-chain's other arms are not after it)
    if not dead_after(L, end, v, span, i):
        return
    if any(re.search(r'\bgoto\b', code(L[k])) for k in range(i, end)):
        return
    last = 'dsl_last'
    if not fresh(L, span, last):
        return
    rv = re.compile(r'(?<![\w.>])%s\b' % re.escape(v))
    rc = re.compile(r'(?<![\w.>])%s\b' % re.escape(c))
    out = list(L)
    hdr = '%sfor (%s = %s; %s %s %s; ++%s) {' % (m.group(1), v, rc.sub(v, rv.sub(last, A)), v, op, last, v)
    out[i] = hdr + L[i][len(code(L[i])):]
    for k in range(i + 1, end):
        out[k] = D.sub_code(rc, v, D.sub_code(rv, last, out[k]))
    T = dv[1].replace('const ', '').strip()
    out.insert(i, '%s%s %s = %s;' % (m.group(1), T, last, v))
    yield 'boundctr L%d `%s` counts (was `%s`), its old value the bound' % (i + 1, v, c), out


# ------------------------------------------------------------------------------------------------ splits
def decl_after(out, d0, ty, nv, before=False):
    """`T nv;` beside the declaration at d0 (same indent)"""
    line = '%s%s %s;' % (ind(out[d0]), ty, nv)
    out.insert(d0 if before else d0 + 1, line)
    return out


def gen_splitdecl(L, i, span):
    """69b019575c: gen_split, with the new variable at function scope beside the old declaration"""
    for lab, o in D.gen_split(L, i, span):
        c = code(L[i])
        m = D.ASSIGN.match(c)
        v = m.group(2)
        d = D.local_decl(L, v, span)
        if d is None or not (D.DECLX.match(L[d[0]]) or D.DECL0.match(L[d[0]])):
            continue
        nv = v + '_2'
        ty = d[1].replace('const ', '').strip()
        o = list(o)
        o[i] = '%s%s = %s;' % (m.group(1), nv, m.group(3).strip())
        for before in (False, True):
            yield 'splitdecl L%d `%s` -> `%s` (declared %s `%s`)' % (i + 1, v, nv, 'before' if before else 'after', v), \
                decl_after(list(o), d[0], ty, nv, before)


def gen_armsplit(L, i, span):
    """69b019575c (subset): one arm's role of v given its own function-scope variable"""
    if not re.match(r'\s*if\b', code(L[i])) or (i > 0 and re.match(r'.*\belse\s*$', code(L[i - 1]))):
        return
    if re.match(r'\s*\}?\s*else\b', code(L[i])):
        return
    e, arms = scan_stmt(L, i, span[1])
    if e is None or not arms or len(arms) < 2:
        return
    names = set()
    for o, c, h in arms:
        for k in range(o + 1, c):
            names |= set(re.findall(r'(?<![\w.>])([A-Za-z_]\w*)\b', code(L[k])))
    for v in sorted(names):
        d = D.local_decl(L, v, span)
        if d is None or d[0] >= i or not (D.DECLX.match(L[d[0]]) or D.DECL0.match(L[d[0]])) or D.addr_taken(v, L, span):
            continue
        # dead after the chain on every path
        if not dead_after(L, e, v, span, i):
            continue
        ty = d[1].replace('const ', '').strip()
        nv = v + '_2'
        if not fresh(L, span, nv):
            continue
        for n, (o, c, h) in enumerate(arms):
            rs = refs(L, v, o + 1, c)
            if not rs or D.reads(v, h):
                continue
            f = rs[0]
            dep = D.depth_at(L, o + 1, span[0])
            if not is_plain_write(L, f, v) or D.depth_at(L, f, span[0]) != dep or D.unbraced_body(L, f, span[0]):
                continue
            if any(re.search(r'\b(break|continue|goto)\b', code(L[k])) for k in range(o + 1, c)):
                continue   # a jump out of the arm carries the arm's value elsewhere
            # a write of v inside an inner loop of the arm before f cannot exist (f is the first reference)
            rx = re.compile(r'(?<![\w.>])%s\b' % re.escape(v))
            out = list(L)
            for k in range(o + 1, c):
                out[k] = D.sub_code(rx, nv, out[k])
            yield 'armsplit L%d arm %d `%s` -> `%s`' % (i + 1, n, v, nv), decl_after(out, d[0], ty, nv)


# ------------------------------------------------------------------------------------------------ deadzero
def top_decls(L, span, bo):
    """depth-1 declaration lines of the body (in order)"""
    out = []
    for k in range(bo + 1, span[1]):
        if D.depth_at(L, k, span[0]) != 1:
            continue
        if D.DECLX.match(L[k]) or D.DECL0.match(L[k]):
            out.append(k)
    return out


def gen_deadzero(L, i, span):
    """69b019575c get_preferences: a dead `T v = 0;` first definition before another variable's first definition"""
    if i != span[0]:
        return
    bo = body_open(L, span)
    if bo is None or D.depth_at(L, bo + 1, span[0]) != 1:
        return
    tops = top_decls(L, span, bo)
    if not tops:
        return
    cands = {}
    for k in range(bo + 1, span[1]):
        m = D.DECLX.match(L[k]) or D.DECL0.match(L[k])
        if not m or D.unbraced_body(L, k, span[0]):
            continue
        v, ty = m.group(3), m.group(2)
        cands.setdefault(v, []).append((k, ty, D.depth_at(L, k, span[0]), m))
    n = 0
    for v, ds in sorted(cands.items(), key=lambda t: t[1][0][0]):
        tys = {t.replace('const ', '').strip() for k, t, dep, m in ds}
        if len(tys) != 1 or '*' in next(iter(tys)) and False:
            continue
        ty = next(iter(tys))
        if D.addr_taken(v, L, span):
            continue
        inner = all(dep >= 2 for k, t, dep, m in ds)
        if not inner and len(ds) != 1:
            continue
        if inner:
            # no declaration of v inside another one's block (a shadowing pair would become one variable)
            if any(x[0] < y[0] <= D.block_end(L, x[0] + 1, span[1]) for x in ds for y in ds if x is not y):
                continue
            # every reference of v lies in a block that declares it, after the declaration
            ok = True
            for k in range(span[0], span[1]):
                if not D.reads(v, L[k]) or any(k == x[0] for x in ds):
                    continue
                if not any(x[0] < k <= D.block_end(L, x[0] + 1, span[1]) for x in ds):
                    ok = False
                    break
            if not ok:
                continue
        else:
            k0, t0, dep0, m0 = ds[0]
            if dep0 != 1 or m0.re is not D.DECL0:
                continue   # a top-level `T v;` gets its dead `= 0` earlier
            if not dead_after(L, k0, v, span):
                continue   # a path may read v before its first write: `= 0` would define that read
        first = ds[0][0]
        pos = [p for p in tops if p < first and p not in [x[0] for x in ds]]
        # the moved declaration must not capture an earlier reference to another v (a global of that name)
        pos = [p for p in pos if not any(D.reads(v, L[k]) for k in range(p, first))]
        if not pos:
            continue
        out0 = list(L)
        for k, t, dep, m in ds:
            if m.re is D.DECLX:
                out0[k] = '%s%s = %s;%s' % (m.group(1), v, m.group(4).strip(), (' ' + m.group(5)) if m.group(5) else '')
            else:
                out0[k] = None
        for p in pos[-6:]:
            out = list(out0)
            out.insert(p, '%s%s %s = 0;' % (ind(L[p]), ty, v))
            out = [x for x in out if x is not None]
            yield 'deadzero `%s` = 0 before L%d `%s`' % (v, p + 1, code(L[p]).strip()[:30]), out
            n += 1
        if n > 40:
            return
    # every inner-block candidate at once (get_preferences moved prefs and more together), at each position
    grp = []
    for v, ds in sorted(cands.items(), key=lambda t: t[1][0][0]):
        if all(dep >= 2 and x.re is D.DECLX for k, t, dep, x in ds) and len({t.replace('const ', '').strip() for k, t, dep, x in ds}) == 1 \
                and not D.addr_taken(v, L, span) \
                and not any(x[0] < y[0] <= D.block_end(L, x[0] + 1, span[1]) for x in ds for y in ds if x is not y) and all(any(x[0] < k <= D.block_end(L, x[0] + 1, span[1]) for x in ds)
                                                         for k in range(span[0], span[1]) if D.reads(v, L[k]) and not any(k == x[0] for x in ds)):
            grp.append((v, ds))
    if len(grp) >= 2:
        first = min(ds[0][0] for v, ds in grp)
        out0 = list(L)
        for v, ds in grp:
            for k, t, dep, m in ds:
                out0[k] = '%s%s = %s;%s' % (m.group(1), v, m.group(4).strip(), (' ' + m.group(5)) if m.group(5) else '')
        for p in [p for p in tops if p < first][-6:]:
            out = list(out0)
            for v, ds in reversed(grp):
                out.insert(p, '%s%s %s = 0;' % (ind(L[p]), ds[0][1].replace('const ', '').strip(), v))
            yield 'deadzero %s = 0 before L%d `%s`' % (','.join(v for v, _ in grp), p + 1, code(L[p]).strip()[:30]), out


# ------------------------------------------------------------------------------------------------ tailcopy
def gen_tailcopy(L, i, span):
    """4c8f5dcdbf labs_line: the join tail written in every arm"""
    c = code(L[i])
    if not re.match(r'\s*if\b', c) or D.unbraced_body(L, i, span[0]):
        return
    if i > 0 and re.search(r'\belse\s*$', code(L[i - 1])):
        return
    e, arms = scan_stmt(L, i, span[1])
    if e is None or not arms:
        return
    if re.search(r'\S', code(L[e]).split('}')[-1]):
        return   # something after the closing brace on its line
    blk_end = D.block_end(L, e + 1, span[1])
    tail = stmts(L, e + 1, blk_end)
    if not tail:
        return
    region_names = set()
    for k in range(i, e + 1):
        m = D.DECLX.match(L[k]) or D.DECL0.match(L[k])
        if m:
            region_names.add(m.group(3))
    for nt in range(1, min(len(tail), 4) + 1):
        t0, t1 = tail[0][0], tail[nt - 1][1]
        tl = L[t0:t1 + 1]
        tc = '\n'.join(code(x) for x in tl)
        if any(LABEL.match(code(x)) for x in tl) or re.search(r'\b(case|default)\b', tc):
            continue
        ids = set(re.findall(r'(?<![\w.>])([A-Za-z_]\w*)\b', tc))
        if ids & region_names:
            continue   # a name an arm declares would capture the tail's
        # declarations in the tail (one or several lines, any type): copied into the arms they end at the arm's `}`
        tdecl = set()
        for s_, e_ in tail[:nt]:
            st = ' '.join(code(L[x]) for x in range(s_, e_ + 1)).strip()
            dm = re.match(r'(?:static\s+|const\s+|unsigned\s+|signed\s+|struct\s+)*[A-Za-z_][\w:<>]*[\s*&]+(?:const\s+)?\**\s*([A-Za-z_]\w*)\s*(=|;|\[|\(|,)', st)
            if dm and not re.match(r'(return|delete|goto|case|else|throw)\b', st):
                tdecl.add(dm.group(1))
                if not (D.DECLX.match(L[s_]) or D.DECL0.match(L[s_])):
                    tdecl.add('\0object')   # a class object: its destructor would run at the arm's end
        if '\0object' in tdecl or any(D.reads(v, L[k]) for v in tdecl for k in range(t1 + 1, blk_end)):
            continue
        body = [x for x in tl if code(x).strip()]
        base_ind = ind(body[0])
        for deep in (False, True):
            ins = {}   # close line -> lines to insert before it
            els = [None]

            def place(arms_):
                for o, cl, h in arms_:
                    st = stmts(L, o + 1, cl)
                    if st and JUMP.match(code(L[st[-1][0]])) and st[-1][0] == st[-1][1]:
                        continue   # the arm leaves: the tail is not reached from it
                    if deep and st:
                        le, la = scan_stmt(L, st[-1][0], cl)
                        if la and complete_chain(la) and le == st[-1][1]:
                            place(la)
                            continue
                    ins[cl] = ind(L[cl]) + '    '
            place(arms)
            if not complete_chain(arms):
                els[0] = ind(L[e])
            if not ins and els[0] is None:
                continue
            out = []
            for k in range(len(L)):
                if t0 <= k <= t1:
                    continue
                if k in ins:
                    out += [ins[k] + x[len(base_ind):] if x.startswith(base_ind) else ins[k] + x.lstrip() for x in body]
                if k == e and els[0] is not None:
                    out.append(L[k].rstrip() + ' else {')
                    out += [els[0] + '    ' + (x[len(base_ind):] if x.startswith(base_ind) else x.lstrip()) for x in body]
                    out.append(els[0] + '}')
                    continue
                out.append(L[k])
            yield 'tailcopy L%d %d stmt%s%s' % (i + 1, nt, '' if nt == 1 else 's', ' (leaves)' if deep else ''), out
            if not any(complete_chain(scan_stmt(L, stmts(L, o + 1, cl)[-1][0], cl)[1] or [])
                       for o, cl, h in arms if stmts(L, o + 1, cl)):
                break   # no nested chain: the deep variant is the same


# ------------------------------------------------------------------------------------------------ twinread
MEMREAD = re.compile(r'^(?:this\s*->\s*)?[A-Za-z_]\w*(?:\s*(?:\.|->|::)\s*[A-Za-z_]\w*)*$')


def gen_twinread(L, i, span):
    """517f1990bb on_key_down: two named reads of one member instead of one local"""
    m = D.DECLX.match(L[i])
    if not m:
        return
    v, E = m.group(3), m.group(4).strip()
    if not MEMREAD.match(E) or D.local_decl(L, E, span) or '*' in m.group(2):
        return
    if D.unbraced_body(L, i, span[0]) or D.addr_taken(v, L, span):
        return
    end = D.block_end(L, i + 1, span[1])
    if any(D.writes(v, L[k]) for k in range(i + 1, end)):
        return
    uses = refs(L, v, i + 1, end)
    if len(uses) < 2:
        return
    nv = 'dsl_twin'
    if not fresh(L, span, nv):
        return
    rx = re.compile(r'(?<![\w.>])%s\b' % re.escape(v))
    picks = [('last use', [uses[-1]]), ('first use', [uses[0]]), ('all but the first', uses[1:])]
    picks += [('use L%d' % (k + 1), [k]) for k in uses[1:-1][:3]]
    for before in (False, True):
        for what, ks in picks:
            out = list(L)
            for k in ks:
                out[k] = D.sub_code(rx, nv, out[k])
            line = '%s%s %s = %s;' % (m.group(1), m.group(2), nv, E)
            out.insert(i if before else i + 1, line)
            yield 'twinread L%d `%s` second read (%s, %s)' % (i + 1, v, what, 'before' if before else 'after'), out


# ------------------------------------------------------------------------------------------------ rowctr
def split_top(s, sep=','):
    out, d, cur = [], 0, ''
    for ch in s:
        if ch in '([':
            d += 1
        elif ch in ')]':
            d -= 1
        if ch == sep and d == 0:
            out.append(cur)
            cur = ''
            continue
        cur += ch
    out.append(cur)
    return out


def gen_rowctr(L, i, span):
    """fa60ac0904 draw_commerce: a drawn-row counter for a strength-reduced `base + row * pitch`"""
    m = re.match(r'^(\s*)(\w+)\s*\+=\s*(\w+)\s*;\s*$', code(L[i]))
    if not m:
        return
    acc, P = m.group(2), m.group(3)
    if D.unbraced_body(L, i, span[0]) or D.addr_taken(acc, L, span):
        return
    loops = [(a, b) for a, b in D.loop_ranges(L, span) if a < i <= b and re.match(r'\s*(for|while)\b', code(L[a]))
             and code(L[a]).rstrip().endswith('{')]
    if not loops:
        return
    a, b = max(loops)
    if D.depth_at(L, i, span[0]) != D.depth_at(L, a, span[0]) + 1:
        return
    hc = code(L[a])
    init_k, init_ty, base = None, None, None
    fm = re.match(r'^(\s*)for\s*\(\s*(%s)\s+([^;]*);' % D.TYPE, hc)
    if fm:
        for part in split_top(fm.group(3)):
            pm = re.match(r'\s*(\w+)\s*=\s*(.+?)\s*$', part)
            if pm and pm.group(1) == acc:
                init_k, init_ty, base = a, fm.group(2), pm.group(2)
    if init_k is None:
        k = a - 1
        while k > span[0] and not code(L[k]).strip():
            k -= 1
        dm = D.DECLX.match(L[k])
        am = D.ASSIGN.match(code(L[k]))
        if dm and dm.group(3) == acc:
            init_k, init_ty, base = k, dm.group(2), dm.group(4).strip()
        elif am and am.group(2) == acc and D.local_decl(L, acc, span):
            init_k, init_ty, base = k, D.local_decl(L, acc, span)[1], am.group(3).strip()
    if init_k is None or '*' in init_ty or D.reads(acc, base):
        return
    T = init_ty.replace('const ', '').strip()
    # acc written only at the init and on line i, read only in the body before line i, nowhere after the loop
    for k in range(span[0], span[1]):
        if k in (init_k, i):
            continue
        if D.writes(acc, L[k]):
            return
        if D.reads(acc, L[k]) and not (a < k < i) and not (D.DECL0.match(L[k]) and D.DECL0.match(L[k]).group(3) == acc):
            return
    if any(D.reads(acc, L[k]) for k in range(i + 1, b + 1)):
        return
    if not re.fullmatch(r'\d+', P):
        if not D.local_decl(L, P, span) or any(D.writes(P, L[k]) for k in range(a, b + 1)):
            return
    row, bn = 'dsl_row', 'dsl_base'
    if not fresh(L, span, row) or not fresh(L, span, bn):
        return
    bids = set(re.findall(r'(?<![\w.>])([A-Za-z_]\w*)\b', base))
    simple = re.fullmatch(r'[A-Za-z_]\w*', base) and D.local_decl(L, base, span) and not any(D.writes(base, L[k]) for k in range(a, b + 1))
    use = base if simple else bn
    if base.strip() == '0':
        expr = '%s * %s' % (row, P)
    else:
        expr = '%s + %s * %s' % (use, row, P)
    # where the base copy can go: before the loop header, before the depth-1 statement holding it, and back over
    # declaration lines whose code does not write the base's operands
    bpos = [a] if init_k == a else [init_k]
    if not simple:
        k = bpos[0] - 1
        while k > span[0] and len(bpos) < 5:
            ck = code(L[k]).strip()
            if not ck or ck.startswith('//'):
                k -= 1
                continue
            if D.depth_at(L, k, span[0]) < D.depth_at(L, bpos[0], span[0]) or ck.endswith('{') or ck.startswith('}'):
                break
            if any(D.writes(x, L[k]) for x in bids) or D.has_call(L[k]):
                break
            bpos.append(k)
            k -= 1
    st = stmts(L, a + 1, b)
    fu = next((s for s, e in st if any(D.reads(acc, L[x]) for x in range(s, e + 1))), None)
    dpos = [a + 1] + ([fu] if fu is not None and fu != a + 1 else [])
    bind = ind(L[a + 1]) if code(L[a + 1]).strip() else ind(L[a]) + '    '
    for bp in (bpos if not simple else [None]):
        for dp in dpos:
            out = list(L)
            out[i] = '%s++%s;' % (m.group(1), row)
            if init_k == a:
                out[a] = re.sub(r'(?<![\w.>])%s\s*=\s*%s' % (re.escape(acc), re.escape(base)), '%s = 0' % row, out[a], 1)
            else:
                out[init_k] = '%sint %s = 0;' % (ind(L[init_k]), row)
            ins = [(dp, '%sconst %s %s = %s;' % (bind, T, acc, expr))]
            if bp is not None:
                ins.append((bp, '%s%s %s = %s;' % (ind(L[bp]), T, bn, base)))
            for k, line in sorted(ins, reverse=True):
                out.insert(k, line)
            yield 'rowctr L%d `%s` from `%s`%s%s' % (i + 1, acc, row, ' (base before L%d)' % (bp + 1) if bp is not None else '',
                                                   ' (at first use)' if dp != a + 1 else ''), out


# ------------------------------------------------------------------------------------------------ scope / hoist1
def gen_scope(L, i, span):
    """e0c85dbf67 setup_player, bf65fb99f5 spot_all / enemy_strategy: a loop-scoped counter shadowing the outer"""
    c = code(L[i])
    m = re.match(r'^(\s*)for\s*\(\s*(\w+)\s*=([^;]*);', c)
    if not m:
        return
    v = m.group(2)
    if D.reads(v, m.group(3)):
        return   # `for (T v = f(v);` would read the new, uninitialised v
    d = D.local_decl(L, v, span)
    if d is None or D.addr_taken(v, L, span) or not (D.DECLX.match(L[d[0]]) or D.DECL0.match(L[d[0]])):
        return
    dep_d = D.depth_at(L, d[0], span[0])
    dep = D.depth_at(L, i, span[0])
    if dep <= dep_d:
        return   # the same scope: VC6 would see a redefinition
    bs = enclosing_open(L, i, span[0])
    be = D.block_end(L, bs + 1, span[1])
    loops = D.loop_ranges(L, span)
    mine = next(((a, b) for a, b in loops if a == i), None)
    if mine is None:
        return
    # inside the enclosing block: references before the loop see the outer v, after it the shadow (the same values
    # the outer had); no jumps out of the block other than the loop's own break / continue
    if jumps_escape(L, bs + 1, be - 1, span):
        return
    if not dead_after(L, be - 1, v, span, bs):
        return
    ty = d[1].replace('const ', '').strip()
    out = list(L)
    out[i] = L[i].replace(m.group(0), '%sfor (%s %s =%s;' % (m.group(1), ty, v, m.group(3)), 1)
    yield 'scope L%d `%s` loop-scoped' % (i + 1, v), out


def gen_hoist1(L, i, span):
    """bf65fb99f5 setup_player offset2: one loop's `int v` at function scope"""
    c = code(L[i])
    m = re.search(r'\bfor\s*\(\s*(%s)\s+(\w+)\s*=' % D.TYPE, c)
    if not m:
        return
    ty, v = m.group(1), m.group(2)
    be = D.block_end(L, enclosing_open(L, i, span[0]) + 1, span[1])
    if any(D.reads(v, L[k]) for k in range(span[0], span[1]) if not (i <= k < be)):
        return   # v is used (or declared) outside the leaked for-init's scope
    bo = body_open(L, span)
    if bo is None:
        return
    new = L[i].replace(m.group(0), m.group(0).replace(m.group(1) + ' ', '', 1).replace(m.group(1) + '\t', '', 1), 1)
    if new == L[i]:
        return
    tops = top_decls(L, span, bo)
    prev = [t for t in tops if t < i][-1:]
    for where, p in [('top', bo + 1)] + [('before L%d' % (t + 1), t) for t in prev if t > bo + 1]:
        if p > i:
            continue
        out = list(L)
        out[i] = new
        pi = ind(L[p]) if code(L[p]).strip() else ind(L[bo]) + '    '
        out.insert(p, '%s%s %s;' % (pi, ty, v))
        yield 'hoist1 L%d `%s` function scope (%s)' % (i + 1, v, where), out


# ------------------------------------------------------------------------------------------------ padsweep
def gen_padsweep(L, i, span):
    """69b019575c boom: WORKAROUND(decl) dead locals, swept by count and position"""
    if i != span[0] or span[1] - span[0] > PAD_MAX_LINES:
        return
    bo = body_open(L, span)
    if bo is None:
        return
    if not fresh(L, span, 'dsl_pad0'):
        return
    tops = top_decls(L, span, bo)
    first = next((k for k in range(bo + 1, span[1]) if code(L[k]).strip()), bo + 1)
    pi = ind(L[first])
    for where, p in [('top', bo + 1)] + [('after L%d' % (t + 1), t + 1) for t in tops[:2]]:
        for n in PAD_COUNTS:
            pads = ['int dsl_pad%d = 0;' % k for k in range(n)]
            lines = ['%s// WORKAROUND(decl): %d dead locals (dslevers padsweep)' % (pi, n)]
            lines += [pi + ' '.join(pads[k:k + 4]) for k in range(0, n, 4)]
            yield 'padsweep %d %s' % (n, where), L[:p] + lines + L[p:]


GENS = [('boundctr', gen_boundctr), ('splitdecl', gen_splitdecl), ('armsplit', gen_armsplit), ('deadzero', gen_deadzero),
        ('tailcopy', gen_tailcopy), ('twinread', gen_twinread), ('rowctr', gen_rowctr), ('scope', gen_scope),
        ('hoist1', gen_hoist1), ('padsweep', gen_padsweep)]
WHO = {'boundctr': 'f8ce68518e (BACKEND 120)', 'splitdecl': '69b019575c', 'armsplit': '69b019575c', 'deadzero': '69b019575c',
       'tailcopy': '4c8f5dcdbf', 'twinread': '517f1990bb', 'rowctr': 'fa60ac0904 (BACKEND 108.1)',
       'scope': 'e0c85dbf67 (BACKEND 118), bf65fb99f5 (BACKEND 119)', 'hoist1': 'bf65fb99f5 (BACKEND 119)',
       'padsweep': '69b019575c (WORKAROUND(decl) policy)'}
ALL = ','.join(g for g, _ in GENS)
