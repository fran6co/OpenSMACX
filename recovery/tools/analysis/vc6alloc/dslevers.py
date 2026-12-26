#!/usr/bin/env python3
"""dslevers.py: deltasearch / step-2 deltas turned into source spellings (dl r1, 2026-12-06; README "dslevers.py").

deltasearch.py (and step2.py solve) name the allocation decision that must change as a per-piece delta: prio +-N,
drop, pass, apart i j, block R, unfix R, unnote / unown, serve / order / lift.  rrinv.py does the source side for
round-robin pick events; this does it for those deltas:

  dslevers.py deltas UNIT 0xADDR --trace T --corpus C [--ds DS.json | --deltas 'prio tmpfb6#ef -37; apart a#1 b#2']
        each delta mapped to its piece, the source name behind it (a local, global or a temporary), the focus lines
        (the blocks the delta's reading acts on: prio -> its referenced blocks and range ends, apart -> the overlap,
        block / unfix -> the range, drop -> the blocks carrying its benefit, pass / order -> its own references)
  dslevers.py levers UNIT 0xADDR --trace T --corpus C --out DIR [--src ALT.cpp] [--ds ..|--deltas ..] [--cap N]
        constructs on the focus lines, from the catalogue of landed recipes (LEARNINGS B.5, MATCHING_GUIDE 3.9):
          inline    a named single-definition local written out at its uses (a CSE temporary; base_terraform value)
          dename    a single-use local folded into its use (rotsearch)
          merge     a copy / alias / result local removed: `r = v;` -> v throughout (can_terraform result)
          split     one local's later role given its own local from a reassignment (goody_box roles)
          name / nameall / nameplain / namesub   a named intermediate (a new candidate; rotsearch, rrinv)
          narrow    a named intermediate's type: int <-> unsigned char / short / unsigned (editor_edit_veh)
          shift     definition kind `*= 2^k` <-> `<<= k`, `* 2^k` <-> `<< k` (air_power, enemy_strategy)
          move      a statement moved past up to 3 neighbours, comments skipped (diplomacy_check fight)
          cf        a code-identical control-flow split (cfsplit.py operators at an `if` on the line)
          pad       a code-free named local (`int dsl_pad = v;`, WORKAROUND(decl) count fact)
        one variant per construct in DIR, DIR/levers.json.
  dslevers.py screen UNIT 0xADDR --out DIR [--lanes 10-14] [--trace-top N] [--only v001,..]
        fe rows (FE_SLIM=0) for every variant; a traced compile for the N best by rows (or --only): the served
        pieces aligned with the base trace (deltasearch.align) and, per delta, whether the targeted decision moved
        (prio / worklist / register / conflict / exclusion as measured), the image targets agreeing before -> after,
        and how many other pieces changed register.  First an equivalence guard (clang /Od + mem2reg canonical SSA
        against the base, analysis/ssaaudit.py; see "equivalence guard"): a NONEQUIV variant is listed and not
        screened; REORDER / EFFECTS / *_OPT / UNPROVED / NOCHECK variants are screened and marked.  --no-guard,
        --guard-only (verdicts only).
  dslevers.py equiv DIR v004 ..   the equivalence guard's verdict (see "equivalence guard") with the canonical-SSA
        blocks found on one side only
  dslevers.py combine DIR v004 v010 ...   several screened constructs together as a new variant
  dslevers.py greedy UNIT 0xADDR --out DIR [--lanes]   the best single per delta, combined best first while rows drop

Screens only: nothing here edits src/ or banks claims."""
import sys, os, re, json, argparse, collections, subprocess, pickle, difflib
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)))
sys.path.insert(0, os.path.dirname(H))
sys.path.insert(0, H)
if 'OPENSMACX_MAIN' not in os.environ:
    # the traced toolchains live under the main checkout's .opensmacx (a worktree has none)
    try:
        _g = subprocess.run(['git', 'rev-parse', '--git-common-dir'], capture_output=True, text=True, cwd=H).stdout.strip()
        os.environ['OPENSMACX_MAIN'] = os.path.dirname(os.path.abspath(os.path.join(H, _g)))
    except OSError:
        pass
import truth
import passmodel
import deltasearch as DS
import rrinv as RR
import rotsearch as RS

R = RR.R


# ------------------------------------------------------------------------------------------------ loading
def load(trace, corpus, addr):
    f = None
    for unit, ad, g in truth.corpus_iter(corpus, False):
        if ad == addr:
            f = g
            break
    if f is None:
        raise SystemExit('dslevers: 0x%X not in the corpus (exact, or not traced)' % addr)
    (unit, sym), tr = DS.load_fn(trace, f['sym'])
    F = passmodel.PFn(tr)
    off = DS.line_offset(f, tr)
    return unit, f, tr, F, off


def parse_deltas(F, text=None, ds=None):
    """-> [(kind, i, value)] on F's pieces. text: 'prio LABEL +-N; drop LABEL; apart LABEL LABEL; block LABEL REG;
    unfix LABEL REG; pass LABEL P; order LABEL; serve LABEL B; unown LABEL REG; unnote LABEL WHO'"""
    out = []
    items = []
    if ds:
        for d in json.load(open(ds))['deltas']:
            items.append((d['kind'], d['piece'], d.get('value')))
    for part in (text or '').split(';'):
        w = part.split()
        if not w:
            continue
        items.append((w[0], w[1], ' '.join(w[2:]) or None))
    for k, lab, v in items:
        i = F.lab2i.get(lab) if hasattr(F, 'lab2i') else None
        if i is None:
            i = next((n for n, s in enumerate(F.S) if s['label'] == lab), None)
        if i is None:
            print('  (delta %s %s: no served piece with that label; skipped)' % (k, lab))
            continue
        if k == 'apart':
            j = next((n for n, s in enumerate(F.S) if s['label'] == v), None)
            if j is None:
                print('  (apart %s %s: partner not served; skipped)' % (lab, v))
                continue
            v = j
        elif k == 'prio' and v is not None:
            v = int(str(v).split()[0])
        elif k == 'pass' and v is not None:
            v = int(str(v).split()[0].lstrip('->'))
        out.append((k, i, v))
    return out


def src_name(lab):
    """a piece label -> (kind, source name): _x#26 -> ('local', 'x'); ?Foo@@3HA#8f -> ('global', 'Foo');
    tmpXXX / symXXX / localXXX -> ('temp', None); const N -> ('const', N)"""
    nm = lab.split('#')[0]
    if nm.startswith('const'):
        return 'const', nm[6:]
    if nm.startswith('?'):
        return 'global', nm[1:].split('@')[0]
    if nm.startswith('_'):
        return 'local', nm[1:]
    return 'temp', None


def ref_lines(F, lab, q=None, off=0):
    out = set()
    for b in F.tr['blocks']:
        if q is not None and b['npass'] != q:
            continue
        for x in b['refs'].get(lab, ()):
            if len(x) > 3 and x[3] is not None and x[3] < 60000:
                out.add(x[3] + off)
    return out


def blines(bs, off):
    return {l + off for b in bs if b for l in b['lines'] if l < 60000}


def focus(F, kind, i, v, off):
    """(focus lines, own reference lines, reading) of one delta"""
    S = F.S
    lab = S[i]['label']
    q = F.q[i]
    own = ref_lines(F, lab, q, off) or ref_lines(F, lab, None, off)
    bl = [b for b in (F.passes.get(q, []) if q is not None else []) if b['num'] != 65535]
    if kind == 'prio':
        refd = [b for b in bl if lab in b['R']]
        rng = [b for b in bl if lab in b['R'] or lab in b['L']]
        ends = (rng[:1] + rng[-1:]) if rng else []
        fl = blines(refd + ends, off)
        reading = 'prio %+d: %s refs in %d blocks (lines %s), range %s' % (v, 'fewer' if v < 0 else 'more', len(refd),
                                                                           rng_txt(blines(refd, off)), rng_txt(blines(rng, off)))
    elif kind == 'apart':
        ov = sorted(F.mb[i] & F.mb[v])
        bs = [F.block_info(n) for n in ov]
        fl = blines(bs, off)
        o2 = ref_lines(F, S[v]['label'], F.q[v], off)
        # the ends of the overlap: the two pieces' own references next to it
        fl |= {l for l in own | o2 if fl and min(fl) - 6 <= l <= max(fl) + 6}
        reading = 'apart from %s over %d blocks (lines %s)' % (S[v]['label'], len(ov), rng_txt(blines(bs, off)))
    elif kind in ('block', 'unfix'):
        bs = [F.block_info(n) for n in sorted(DS.blocks_of(F, i))]
        fl = blines(bs, off)
        reading = '%s %s over its range (lines %s)' % (kind, v, rng_txt(fl))
    elif kind == 'unown':
        # cpprobe.py (ov r105): an own copy preference is a copy edge (an IL copy, or a two-address definition whose
        # canonical source operand is the partner: `t = a op b`, `%`, `&`, an index offset `a * size`) to a partner
        # COLOURED IN AN EARLIER SERVE. Operand order, declaration position and a via-temporary spelling of the same
        # definition fold to one edge in the front end, so the realisers act on the partner instead: its pieces over
        # the target's blocks (a later colouring or none: fewer references there, a split role, a memory read) or the
        # data dependence (the value read from memory / from another name rather than computed from the partner).
        reg = v.split()[0] if v else S[i]['reg']
        mine = DS.blocks_of(F, i)
        parts = [j for j, sj in enumerate(S) if j != i and sj.get('reg') == reg and F.q[j] is not None
                 and F.q[i] is not None and (F.q[j], j) < (F.q[i], i) and DS.blocks_of(F, j) & mine]
        fl = set(own)
        lo, hi = (min(own), max(own)) if own else (0, 0)
        for j in parts:
            pl = ref_lines(F, S[j]['label'], F.q[j], off)
            fl |= {l for l in pl if lo - 8 <= l <= hi + 8}
        reading = 'unown %s: copy partners coloured %s before it over its blocks: %s; focus lines %s' % (
            reg, reg, ', '.join(S[j]['label'] for j in parts) or 'none found', rng_txt(fl))
    elif kind == 'drop':
        bs = [b for b in bl if lab in b.get('ben', {})]
        fl = blines(bs, off)
        reading = 'drop (benefit %d): uses on lines %s' % (S[i]['benefit'], rng_txt(fl))
    else:
        fl = set(own)
        reading = '%s %s: own references (lines %s)' % (kind, v, rng_txt(own))
    return fl, own, reading


def rng_txt(ls):
    ls = sorted(ls)
    if not ls:
        return '-'
    return '%d-%d' % (ls[0], ls[-1]) if ls[0] != ls[-1] else str(ls[0])


# ------------------------------------------------------------------------------------------------ catalogue
TYPE = r'(?:const\s+)?(?:unsigned\s+(?:int|char|short)|signed\s+char|int|short|char|BOOL|uint8_t|uint16_t|uint32_t|int8_t|int16_t|int32_t|unsigned|bool|[A-Z]\w*\s*\*|char\s*\*)'
DECLX = re.compile(r'^(\s*)(%s)\s+(\w+)\s*=\s*(.+?);\s*(//.*)?$' % TYPE)
DECL0 = re.compile(r'^(\s*)(%s)\s+(\w+)\s*;\s*(//.*)?$' % TYPE)
ASSIGN = re.compile(r'^(\s*)(\w+)\s*=\s*(?!=)(.+?);\s*(//.*)?$')


def code(l):
    return re.sub(r'//.*$', '', l)


def sub_code(rx, rep, line):
    """rename in the code part of a line only (comments keep their words)"""
    c = code(line)
    return rx.sub(rep, c) + line[len(c):]


def block_end(L, i, hi):
    """index of the line closing the brace block that contains line i (or hi)"""
    d = 0
    for k in range(i, hi):
        c = code(L[k])
        for ch in c:
            if ch == '{':
                d += 1
            elif ch == '}':
                d -= 1
                if d < 0:
                    return k
    return hi


def block_start(L, i, lo):
    d = 0
    for k in range(i, lo - 1, -1):
        c = code(L[k])
        for ch in reversed(c):
            if ch == '}':
                d += 1
            elif ch == '{':
                d -= 1
                if d < 0:
                    return k
    return lo


def unary_amp(c, name, parts=False):
    """`&name` as an address-of (unary: after an operator, `(`, `,` or the start), not `a & name` or `a && name`"""
    for m in re.finditer(r'&\s*%s\b' % re.escape(name), c):
        j = m.start() - 1
        while j >= 0 and c[j] in ' \t':
            j -= 1
        if j >= 0 and (c[j].isalnum() or c[j] in '_)]&'):
            continue   # binary & or &&
        if not parts and re.match(r'\s*(\[|\.|->|\()', c[m.end():]):
            continue   # &name[..], &name.f: the address of a part (writes() counts it: a write through it)
        return True
    return False


def writes(name, t):
    c = code(t)
    return re.search(r'(?<![\w.>])%s\s*(=(?!=)|\+\+|--|[-+*/|&^%%]=|<<=|>>=)|(\+\+|--)\s*%s\b' % ((re.escape(name),) * 2), c) \
        or unary_amp(c, name, True)


def reads(name, t):
    return re.search(r'(?<![\w.>])%s\b' % re.escape(name), code(t))


def addr_taken(name, L, span):
    return any(unary_amp(code(L[k]), name) for k in range(span[0], span[1]))


def unbraced_body(L, i, lo):
    """line i is the body of an unbraced `if (..)` / `else` / `for (..)` / `while (..)` on the line above: a statement
    inserted before it, or a declaration put on it, would change which statement the control owns"""
    k = i - 1
    while k >= lo and not code(L[k]).strip():
        k -= 1
    if k < lo:
        return False
    p = code(L[k]).strip()
    return bool(re.match(r'(\}\s*)?(if|for|while|else\s+if)\b.*\)$', p) or re.match(r'(\}\s*)?else$', p) or p == 'do')


def loop_ranges(L, span):
    """[(first, last)] line indices of every loop body in the function: braced and one-statement for / while / do,
    and a backward goto (label .. goto) as a loop"""
    out = []
    for k in range(span[0], span[1]):
        c = code(L[k])
        m = re.match(r'\s*(\}\s*)?(for|while|do)\b', c)
        if m and not (m.group(2) == 'while' and re.match(r'\s*\}\s*while\b.*\)\s*;', c)):
            if '{' in c[m.end():] or (k + 1 < span[1] and code(L[k + 1]).strip() == '{'):
                out.append((k, block_end(L, k + 1 if '{' in c[m.end():] else k + 2, span[1])))
            else:
                out.append((k, min(k + 1, span[1] - 1)))
        lm = re.match(r'\s*([A-Za-z_]\w*)\s*:(?!:)', c)
        if lm and lm.group(1) not in ('default', 'public', 'private', 'protected'):
            g = [j for j in range(k, span[1]) if re.search(r'\bgoto\s+%s\b' % lm.group(1), code(L[j]))]
            if g:
                out.append((k, max(g)))
    return out


def loops_of(loops, k):
    return [(a, b) for a, b in loops if a <= k <= b]


def depth_at(L, k, lo):
    """brace depth at the start of line k (from the function's first line)"""
    d = 0
    for j in range(lo, k):
        c = code(L[j])
        d += c.count('{') - c.count('}')
    return d


def match_back(c, j):
    """index of the bracket opening the one closing at c[j]"""
    pair = {')': '(', ']': '['}[c[j]]
    d = 0
    for k in range(j, -1, -1):
        if c[k] in ')]':
            d += 1
        elif c[k] in '([':
            d -= 1
            if d == 0:
                return k if c[k] == pair else -1
    return -1


def postfix_start(c, p):
    """start of the postfix-expression operand (name, number, call, subscript, member chain, parenthesised group)
    ending just before p; None when there is none"""
    j = p
    while j > 0 and c[j - 1] in ' \t':
        j -= 1
    end = j
    while j > 0:
        ch = c[j - 1]
        if ch in ')]':
            o = match_back(c, j - 1)
            if o < 0:
                return None
            j = o
            continue
        if ch.isalnum() or ch == '_':
            while j > 0 and (c[j - 1].isalnum() or c[j - 1] == '_'):
                j -= 1
            if c[max(0, j - 2):j] in ('->', '::'):
                j -= 2
                continue
            if j > 0 and c[j - 1] == '.':
                j -= 1
                continue
        break
    return j if j < end else None


def prev_tok(c, j):
    k = j
    while k > 0 and c[k - 1] in ' \t':
        k -= 1
    if k == 0:
        return ''
    w = re.search(r'[A-Za-z_]\w*$', c[:k])
    if w:
        return w.group(0)
    return c[k - 2:k] if k >= 2 and c[k - 2:k] in ('<<', '>>', '&&', '||', '->', '++', '--', '==', '!=', '<=', '>=') else c[k - 1]


SHIFT_BOUND = {'', '(', '[', ',', '=', ';', '{', '?', ':', '&&', '||', '==', '!=', '<=', '>=', '<', '>', '|', '^',
               'return', 'case'}


def shift_left_start(c, p):
    """start of the left operand of a shift operator at c[p] (everything back to an operator that binds looser than
    `<<`, at bracket depth 0); None on a chained shift or an ambiguous `&`"""
    j = p
    while j > 0:
        ch = c[j - 1]
        if ch in ')]':
            o = match_back(c, j - 1)
            if o < 0:
                return None
            j = o
            continue
        t = prev_tok(c, j)
        k = j
        while k > 0 and c[k - 1] in ' \t':
            k -= 1
        if t in ('<<', '>>'):
            return None
        if t in SHIFT_BOUND or (t == '&' and re.search(r'[\w)\]]\s*$', c[:k - 1])):
            if t in ('return', 'case'):
                return k
            return k
        j = k - len(t) if t else 0
        if j <= 0:
            return 0
    return 0


def gen_inline(L, i, span):
    """`T v = E;` at i, v never written again in the function: every use of v in its block -> (E) (a named local
    whose value the back end then shares as a CSE temporary: base_terraform's fungus `value`, BACKEND 107.11)"""
    m = DECLX.match(L[i])
    if not m:
        return
    v, E = m.group(3), m.group(4).strip()
    if '(' in E and re.search(r'\w\s*\(', E) and not re.match(r'^\(?\s*\w+\s*\)?$', E):
        calls = True
    else:
        calls = False
    end = block_end(L, i + 1, span[1])
    uses = [k for k in range(i + 1, end) if reads(v, L[k])]
    if not uses or any(writes(v, L[k]) for k in range(i + 1, end)):
        return
    if calls and sum(len(re.findall(r'(?<![\w.>])%s\b' % re.escape(v), code(L[k]))) for k in uses) > 1:
        return   # a call duplicated changes the call multiset
    # E's operands unchanged between the definition and the last use
    ids = set(re.findall(r'(?<![\w.>])([A-Za-z_]\w*)\b', E)) - {'sizeof', 'int', 'char', 'unsigned'}
    if any(writes(x, L[k]) for k in range(i + 1, uses[-1] + 1) for x in ids):
        return
    # a use inside a loop that does not contain the definition sees E re-evaluated every iteration
    for a, b in loop_ranges(L, span):
        if not (a <= i <= b) and any(a <= k <= b for k in uses) and any(writes(x, L[k]) for k in range(a, b + 1) for x in ids):
            return
    # E reads memory (a global, member, subscript or dereference): no call or store to memory before the last use
    mem = any(local_decl(L, x, span) is None for x in ids if not re.fullmatch(r'\d\w*', x)) or re.search(r'\[|->|\*\s*\w', E)
    if mem and any(has_call(L[k]) or re.search(r'(\]|->\w+|\.\w+|\*\w+)\s*(%s)' % ASSIGN_OP.pattern, code(L[k]))
                   for k in range(i + 1, uses[-1])):
        return
    ex = '(%s)' % E if re.search(r'[-+*/|&<>?^%]', E) else E
    out = L[:i] + L[i + 1:]
    for k in uses:
        out[k - 1] = re.sub(r'(?<![\w.>])%s\b' % re.escape(v), lambda _: ex, out[k - 1])
    yield 'inline L%d `%s` at %d use%s' % (i + 1, v, len(uses), '' if len(uses) == 1 else 's'), out


KEYW = {'if', 'while', 'for', 'switch', 'return', 'sizeof', 'case', 'else', 'do'}


def has_call(t):
    return any(m.group(1) not in KEYW for m in re.finditer(r'([A-Za-z_]\w*)\s*\(', code(t)))


def local_decl(L, v, span):
    """(line index, type) of v's declaration in the function"""
    for k in range(span[0], span[1]):
        m = DECLX.match(L[k]) or DECL0.match(L[k])
        if m and m.group(3) == v:
            return k, m.group(2)
        mm = re.search(r'\bfor\s*\(\s*(%s)\s+(\w+)\s*=' % TYPE, code(L[k]))
        if mm and mm.group(2) == v:
            return k, mm.group(1)
    return None


def gen_merge(L, i, span):
    """`r = v;` or `T r = v;` at i, r and v locals: r removed, v used in its place (a copy / alias / result local:
    can_terraform's `result = order`, BACKEND 107.21).  Also drops a now-empty `else { }`.
    Behaviour-preserving only when every read of r still sees the value v had at i (def-use, textual and
    conservative): same type, no address taken, r's other definitions come where v is dead, v is not redefined
    while r is still read, no loop carries a redefinition of v back to a read of r, and v's scope covers r's uses."""
    c = code(L[i])
    m = ASSIGN.match(c) or DECLX.match(c)
    if not m:
        return
    if m.re is ASSIGN:
        r, src = m.group(2), m.group(3).strip()
    else:
        r, src = m.group(3), m.group(4).strip()
    if not re.fullmatch(r'[A-Za-z_]\w*', src) or src == r:
        return
    dr, dv = local_decl(L, r, span), local_decl(L, src, span)
    if dr is None or dv is None:
        return
    if dr[1].replace('const ', '').strip() != dv[1].replace('const ', '').strip():
        return   # `char r = v;` truncates
    if addr_taken(r, L, span) or addr_taken(src, L, span):
        return
    loops = loop_ranges(L, span)
    lines = range(span[0], span[1])
    r_reads = [k for k in lines if k != i and reads(r, L[k]) and not (ASSIGN.match(code(L[k])) and ASSIGN.match(code(L[k])).group(2) == r
                                                                  and not reads(r, ASSIGN.match(code(L[k])).group(3)))
               and not (DECLX.match(L[k]) and DECLX.match(L[k]).group(3) == r and not reads(r, DECLX.match(L[k]).group(4)))
               and not (DECL0.match(L[k]) and DECL0.match(L[k]).group(3) == r)]
    r_defs = [k for k in lines if k != i and (writes(r, L[k]) or (DECLX.match(L[k]) and DECLX.match(L[k]).group(3) == r))]
    v_defs = [k for k in lines if k != i and (writes(src, L[k]) or (DECLX.match(L[k]) and DECLX.match(L[k]).group(3) == src))]
    v_reads = [k for k in lines if reads(src, L[k]) and not (DECL0.match(L[k]) and DECL0.match(L[k]).group(3) == src)]
    for w in r_defs:
        # w becomes a write of v: v must be dead from there on (no later read, no read in a loop around w)
        if any(k > w for k in v_reads) or any(any(a <= k <= b for k in v_reads) for a, b in loops_of(loops, w)):
            return
    for k in v_defs:
        if k > i and any(x > k for x in r_reads):
            return   # v redefined while r is still read
        for a, b in loops_of(loops, k):
            if a <= i <= b or any(a <= x <= b for x in r_reads):
                return   # a loop carries the new v back to r's value
    for x in r_reads:
        if x < i and not any(a <= x <= b and a <= i <= b for a, b in loops):
            return   # r read before the copy (an earlier value)
    # v's declaration scope must cover every reference of r
    if dv[0] >= span[0]:
        ve = block_end(L, dv[0] + 1, span[1])
        vs = block_start(L, dv[0], span[0])
        if any(not (vs <= k <= ve) for k in r_reads + r_defs + [i]):
            return
    out = list(L)
    rx = re.compile(r'(?<![\w.>])%s\b' % re.escape(r))
    for k in range(span[0], span[1]):
        if k == i:
            continue
        out[k] = sub_code(rx, src, out[k])
    out[i] = None
    k0 = dr[0]
    if k0 != i:
        dm = DECL0.match(out[k0])
        if dm and dm.group(3) == src:
            out[k0] = None   # `T r;` -> `T v;`: v is declared already
        else:
            dx = DECLX.match(out[k0])
            if dx and dx.group(3) == src:
                out[k0] = '%s%s = %s;' % (dx.group(1), src, dx.group(4))
    out = [x for x in out if x is not None]
    out = drop_empty_else(out)
    yield 'merge L%d `%s` into `%s`' % (i + 1, r, src), out


def drop_empty_else(L):
    out = []
    k = 0
    while k < len(L):
        if re.match(r'^\s*\}\s*else\s*\{\s*$', L[k]) and k + 1 < len(L) and re.match(r'^\s*\}\s*$', L[k + 1]):
            out.append(re.sub(r'else\s*\{\s*$', '', L[k]).rstrip())
            k += 2
            continue
        out.append(L[k])
        k += 1
    return out


def gen_split(L, i, span):
    """`v = E;` at i (a reassignment of a local declared earlier): v's role from here to the next write of v in the
    enclosing block becomes a new local `T v_2 = E;` (one long-lived variable split in two webs: goody_box,
    base_terraform altitude/temperature/elevation, draw_production column).
    The role must end where no read can still see the value: at a plain write of v in the same block and depth (not
    under an `if`), or at the end of the block when the first reference of v after it is such a write in the
    enclosing block; no break / continue / goto / label / case inside the role, no loop carrying the value back."""
    c = code(L[i])
    m = ASSIGN.match(c)
    if not m:
        return
    v = m.group(2)
    d = local_decl(L, v, span)
    if d is None or d[0] >= i:
        return
    if unbraced_body(L, i, span[0]) or addr_taken(v, L, span):
        return
    ty = d[1].replace('const ', '')
    if re.search(r'(?<![\w.>])%s\b' % re.escape(v), m.group(3)):
        return   # v = f(v): not a new role
    bs = block_start(L, i, span[0])
    end = block_end(L, i + 1, span[1])
    dep = depth_at(L, i, span[0])
    plain = lambda k: (ASSIGN.match(code(L[k])) and ASSIGN.match(code(L[k])).group(2) == v
                       and not reads(v, ASSIGN.match(code(L[k])).group(3)))
    stop = end
    for k in range(i + 1, end):
        if writes(v, L[k]):
            if plain(k) and block_start(L, k, span[0]) == bs and depth_at(L, k, span[0]) == dep and not unbraced_body(L, k, span[0]):
                stop = k
                break
            return   # a conditional rewrite (the value still flows past it) or `v += ..` inside the role
    region = range(i + 1, stop)
    if any(re.search(r'\b(break|continue|goto)\b', code(L[k])) or re.match(r'\s*(case\b.*|default\s*|[A-Za-z_]\w*\s*):(?!:)', code(L[k]))
           for k in region):
        return
    if stop == end:
        # the value can leave the block: the next reference after it must be a plain write in the enclosing block
        nxt = next((k for k in range(end + 1, span[1]) if reads(v, L[k]) or writes(v, L[k])), None)
        if nxt is not None:
            if not (plain(nxt) and depth_at(L, nxt, span[0]) == dep - 1 and block_start(L, nxt, span[0]) == block_start(L, bs, span[0])
                    and not unbraced_body(L, nxt, span[0])):
                return
            if any(re.search(r'\b(break|continue|goto)\b', code(L[k])) for k in range(end, nxt)):
                return
    for a, b in loop_ranges(L, span):
        if a <= i <= b and any(reads(v, L[k]) for k in range(a, i)):
            return   # loop-carried: a read before i in the loop sees the previous iteration's value
    nv = v + '_2'
    if any(re.search(r'\b%s\b' % nv, l) for l in L[span[0]:span[1]]):
        return
    if not any(reads(v, L[k]) for k in region):
        return   # nothing to rename: the split would only drop the assignment
    out = list(L)
    out[i] = '%s%s %s = %s;' % (m.group(1), ty, nv, m.group(3).strip())
    rx = re.compile(r'(?<![\w.>])%s\b' % re.escape(v))
    for k in region:
        out[k] = sub_code(rx, nv, out[k])
    yield 'split L%d `%s` -> `%s` to L%d' % (i + 1, v, nv, stop + 1), out


NARROW = ['unsigned char', 'short', 'unsigned', 'int', 'uint8_t']


def gen_narrow(L, i, span):
    m = DECLX.match(L[i])
    if not m:
        return
    ty = m.group(2)
    base = ty.replace('const ', '').strip()
    if '*' in base or base in ('BOOL', 'bool'):
        return
    if base in ('int', 'unsigned', 'unsigned int') and not re.search(r'&|>>|%', m.group(4)):
        return   # a narrow intermediate is a masked / shifted value (editor_edit_veh); a full-range int stays
    for t in NARROW:
        if t == base:
            continue
        new = L[i].replace(ty, ('const ' if ty.startswith('const ') else '') + t, 1)
        yield 'narrow L%d `%s` %s -> %s' % (i + 1, m.group(3), base, t), L[:i] + [new] + L[i + 1:]


def gen_shift(L, i, span):
    """`*= 2^k` <-> `<<= k`, `* 2^k` <-> `<< k`, parenthesised so the operand binds as before (`a + b * 2 - 2` ->
    `a + (b << 1) - 2`, never `a + b << 1 - 2`)"""
    c = code(L[i])
    rest = L[i][len(c):]
    tail_ok = lambda e: re.match(r'\s*[;),]', c[e:]) is not None   # the number is the whole right-hand side
    for mm in re.finditer(r'\*=\s*(\d+)\b', c):
        n = int(mm.group(1))
        if n >= 2 and n & (n - 1) == 0 and tail_ok(mm.end()):
            new = c[:mm.start()] + '<<= %d' % (n.bit_length() - 1) + c[mm.end():]
            yield 'shift L%d `*= %d` -> `<<=`' % (i + 1, n), L[:i] + [new + rest] + L[i + 1:]
    for mm in re.finditer(r'<<=\s*(\d+)\b', c):
        if tail_ok(mm.end()):
            new = c[:mm.start()] + '*= %d' % (1 << int(mm.group(1))) + c[mm.end():]
            yield 'shift L%d `<<= %s` -> `*=`' % (i + 1, mm.group(1)), L[:i] + [new + rest] + L[i + 1:]
    for mm in re.finditer(r'(?<![*<=/])\*\s*(\d+)\b(?![\w.]|\s*=)', c):
        n = int(mm.group(1))
        if n < 2 or n & (n - 1):
            continue
        s0 = postfix_start(c, mm.start())
        if s0 is None:
            continue
        t = prev_tok(c, s0)
        # the postfix operand must be the whole left operand of `*`: no unary / cast / multiplicative operator before it
        if t not in SHIFT_BOUND and t not in ('+', '-', '<<', '>>', '&', 'return'):
            continue
        if t == '&' and not re.search(r'[\w)\]]\s*&\s*$', c[:s0]):
            continue
        if t in ('+', '-') and re.search(r'(^|[^\w)\]\s])\s*[-+]\s*$', c[:s0]):
            continue   # a unary sign binds tighter than `*`
        new = c[:s0] + '(' + c[s0:mm.start()].rstrip() + ' << %d)' % (n.bit_length() - 1) + c[mm.end():]
        yield 'shift L%d `* %d` -> `<<`' % (i + 1, n), L[:i] + [new + rest] + L[i + 1:]
    for mm in re.finditer(r'(?<![<])<<\s*(\d+)\b(?!\s*=)', c):
        # the number must be the whole right operand: what follows binds looser than `<<` (not + - * / %)
        if not re.match(r'\s*($|[;),?:\]}=!<>&|^])', c[mm.end():]) or re.match(r'\s*(<<|>>)', c[mm.end():]):
            continue
        s0 = shift_left_start(c, mm.start())
        if s0 is None:
            continue
        seg = c[s0:mm.start()]
        left = seg.strip()
        if not left:
            continue
        lead = seg[:len(seg) - len(seg.lstrip())]
        lx = left if postfix_start(left, len(left)) == 0 else '(%s)' % left
        new = c[:s0] + lead + '(%s * %d)' % (lx, 1 << int(mm.group(1))) + c[mm.end():]
        yield 'shift L%d `<< %s` -> `*`' % (i + 1, mm.group(1)), L[:i] + [new + rest] + L[i + 1:]


STMT = re.compile(r'^(\s*)[^{}]*;\s*(//.*)?$')


def gen_move(L, i, span, reach=3):
    """a one-line statement moved up or down past up to `reach` one-line statements of the same indent (comment and
    blank lines carried past), when neither writes what the other reads (textual): diplomacy_check's fight read after
    the zero-store chain (8a69820782)"""
    if not STMT.match(L[i]) or re.match(r'\s*(if|for|while|return|case|break|continue|else|do|switch)\b', code(L[i])):
        return
    ind = STMT.match(L[i]).group(1)
    me = set(re.findall(r'[A-Za-z_]\w*', code(L[i])))
    lhs = set(re.findall(r'[A-Za-z_]\w*', code(L[i]).split('=')[0])) if '=' in code(L[i]) else me
    for d in (-1, +1):
        k = i
        n = 0
        while n < reach:
            k += d
            if not (span[0] <= k < span[1]):
                break
            if not code(L[k]).strip():
                continue   # comment / blank: carried past
            mk = STMT.match(L[k])
            if not mk or mk.group(1) != ind or re.match(r'\s*(return|case|break|continue|goto)\b', code(L[k])):
                break
            other = set(re.findall(r'[A-Za-z_]\w*', code(L[k])))
            olhs = set(re.findall(r'[A-Za-z_]\w*', code(L[k]).split('=')[0])) if '=' in code(L[k]) else other
            if (lhs & other) or (olhs & me):
                # a declaration's own type names are not values
                if (lhs & other) - {'int', 'unsigned', 'char', 'short', 'const'} or (olhs & me) - {'int', 'unsigned', 'char', 'short', 'const'}:
                    break
            # a call does not pass another call or a memory access (it may read or write it): only reorders of
            # local-only statements, or a call past statements on locals
            def memory(t):
                ids = set(re.findall(r'(?<![\w.>])([A-Za-z_]\w*)\b', code(t))) - KEYW - {'int', 'unsigned', 'char', 'short', 'const'}
                return any(local_decl(L, x, span) is None and not re.fullmatch(r'[A-Z_0-9]+', x) for x in ids) or re.search(r'\[|->|\*\s*\w', code(t))
            if (has_call(L[i]) and (has_call(L[k]) or memory(L[k]))) or (has_call(L[k]) and memory(L[i])):
                break
            n += 1
            out = list(L)
            line = out.pop(i)
            out.insert(k if d < 0 else k, line)
            yield 'move L%d %s%d `%s`' % (i + 1, '+' if d > 0 else '-', n, L[i].strip()[:50]), out


def gen_cf(L, i, span):
    import cfsplit as CF
    t = '\n'.join(L)
    lo = sum(len(x) + 1 for x in L[:i])
    hi = lo + len(L[i])
    for s, e, rep, kind in CF.sites(t, lo, hi, None):
        if not (lo <= s <= hi):
            continue
        yield 'cf %s L%d' % (kind, i + 1), (t[:s] + rep + t[e:]).split('\n')


def gen_pad(L, i, span, names=()):
    """a code-free named local after the statement at i: `int dsl_pad = v;` (n_b +1 in the block; the WORKAROUND(decl)
    count facts of social_ai / tour / diplomacy_check)"""
    if not STMT.match(L[i]) or re.match(r'\s*(return|break|continue|goto|case)\b', code(L[i])):
        return
    ind = STMT.match(L[i]).group(1)
    for v in names:
        if v and reads(v, L[i]) and local_decl(L, v, span):
            yield 'pad L%d `%s`' % (i + 1, v), L[:i + 1] + ['%sint dsl_pad = %s; // WORKAROUND(decl): dslevers pad' % (ind, v)] + L[i + 1:]


def gen_unpad(L, i, span):
    """a one-line statement under a WORKAROUND(decl) comment (or a dsl pad) removed with its comment: a stand-in
    count fact retired (can_terraform's has_farm redefinition, 7ea24201ef)"""
    if not STMT.match(L[i]):
        return
    k = i
    while k > span[0] and L[k - 1].strip().startswith('//'):
        k -= 1
    blk = '\n'.join(L[k:i + 1])
    if 'WORKAROUND(decl)' not in blk:
        return
    yield 'unpad L%d `%s`' % (i + 1, L[i].strip()[:50]), L[:k] + L[i + 1:]


def gen_hoist(L, i, span):
    """`for (int v = ..` at i -> one function-scope `int v;` shared by every loop that declares v (later loops reuse the
    first loop's index: proposal_menu, SocialWin::init), or the reverse: a `for (v = ..` of a function-scope v gets its
    own `for (int v = ..`"""
    c = code(L[i])
    m = re.search(r'\bfor\s*\(\s*int\s+(\w+)\s*=', c)
    if m:
        v = m.group(1)
        body = next((k for k in range(span[0], span[1]) if code(L[k]).rstrip().endswith('{')), None)
        if body is None or local_decl(L, v, (span[0], i)) and not re.search(r'\bfor\b', code(L[local_decl(L, v, (span[0], i))[0]])):
            return
        out = list(L)
        for k in range(span[0], span[1]):
            out[k] = re.sub(r'\bfor\s*\(\s*int\s+%s\s*=' % re.escape(v), 'for (%s =' % v, out[k])
        out.insert(body + 1, '    int %s;' % v)
        yield 'hoist L%d `%s` (function scope, every loop)' % (i + 1, v), out
        return
    m = re.search(r'\bfor\s*\(\s*(\w+)\s*=', c)
    d = m and local_decl(L, m.group(1), span)
    if d:
        v = m.group(1)
        # the loop's own variable only when no reference outside the loop can see it: every other reference sits in
        # a loop that re-initialises v (`for (v = ..`); same declared type (an `unsigned` counter stays unsigned)
        loops = loop_ranges(L, span)
        mine = next(((a, b) for a, b in loops if a == i), None)
        if mine is None or addr_taken(v, L, span):
            return
        reinit = [(a, b) for a, b in loops if (a, b) != mine and re.search(r'\bfor\s*\(\s*%s\s*=' % re.escape(v), code(L[a]))]
        for k in range(span[0], span[1]):
            if k == d[0] or mine[0] <= k <= mine[1] or not reads(v, L[k]):
                continue
            if not any(a <= k <= b for a, b in reinit):
                return
        ty = d[1].replace('const ', '').strip()
        out = L[:i] + [L[i].replace(m.group(0), 'for (%s %s =' % (ty, v), 1)] + L[i + 1:]
        dm = DECL0.match(L[d[0]])
        if not reinit and dm and dm.group(3) == v:
            out[d[0]] = None   # `int v;` now unused (VC6's leaking for-init would redefine it)
        elif reinit:
            return   # the other loops still need the function-scope v, which the leaking for-init redefines
        yield 'own L%d `%s` (loop-scoped)' % (i + 1, v), [x for x in out if x is not None]


IDX = re.compile(r'(?<![\w.>])([A-Za-z_]\w*(?:(?:\.|->)\w+)*\[[^\[\]]+\](?:(?:\.|->)\w+(?:\[[^\[\]]+\])?)*)')


ASSIGN_OP = re.compile(r'(<<=|>>=|[-+*/%&|^]=|(?<![=!<>])=(?!=))')


def gen_nameidx(L, i, span):
    """an indexed read (`RadiusOffsetX[i]`, `Bases[id].x`) on a one-line statement named in a local just before it
    (a new candidate; the index's temporary loses references in the block).  Reads only: never an assignment target
    (`x[i] &= ..` keeps its store), an incremented or address-taken operand, a read behind && / || / ?:, or a
    statement owned by an unbraced control line."""
    c = code(L[i])
    if not STMT.match(L[i]) and not re.match(r'\s*if\s*\(', c):
        return
    if re.match(r'\s*(return|case|for|while|else|\})\b', c) or unbraced_body(L, i, span[0]):
        return
    ind = re.match(r'\s*', L[i]).group(0)
    eqs = list(ASSIGN_OP.finditer(c))
    start = eqs[-1].end() if eqs else 0
    seen = set()
    for m in IDX.finditer(c, start):
        e = m.group(1)
        if e in seen:
            continue
        seen.add(e)
        after, before = c[m.end(1):], c[:m.start(1)]
        if re.match(r'\s*(\+\+|--|\(|\[|\.|->)', after) or re.search(r'(\+\+|--|&)\s*$', before):
            continue   # a write, a call through it, a longer access, or its address
        if re.search(r'&&|\|\||\?', before):
            continue   # hoisting past a short circuit would change behaviour
        ty = RR.member_type(e.split('[')[0]) if '.' not in e and '->' not in e else RR.member_type(e)
        ty = 'int' if ty.endswith('[]') or '*' in ty else ty
        new = c[:m.start(1)] + 'dsl_idx' + c[m.end(1):] + L[i][len(c):]
        yield 'nameidx L%d `%s` (%s)' % (i + 1, e, ty), L[:i] + ['%s%s dsl_idx = %s;' % (ind, ty, e)] + [new] + L[i + 1:]


def g_rs(fn):
    def g(L, i, span):
        for lab, o in fn(L, i):
            yield lab, o
    return g


GENS = [
    ('inline', gen_inline), ('dename', lambda L, i, s: ((lab, o) for lab, o in RS.gen_dename(L, i, 0))),
    ('merge', gen_merge), ('split', gen_split), ('narrow', gen_narrow), ('shift', gen_shift), ('move', gen_move),
    ('cf', gen_cf), ('unpad', gen_unpad), ('nameidx', gen_nameidx), ('hoist', gen_hoist), ('name', g_rs(lambda L, i: RS.gen_name(L, i, 'dsl_value'))),
    ('nameall', g_rs(lambda L, i: RS.gen_nameall(L, i, 'dsl_all'))),
    ('nameplain', g_rs(lambda L, i: RR.gen_nameplain(L, i, 'dsl_plain'))),
    ('namesub', g_rs(lambda L, i: RR.gen_namesub(L, i, 'dsl_sub'))),
]

# this week's landed recipes (recipes.py; each names its commit / BACKEND section)
import recipes as RC
RC.D = sys.modules[__name__]
GENS += RC.GENS

# the measured transformation dictionary's constructs (dsdict.py, dx r95: delta kind -> source transformation)
import dsdict as DX
DX.D = sys.modules[__name__]
GENS += DX.GENS

# which constructs a delta kind asks for first (all are generated; this orders them and the cap)
PREF = {
    'prio-': ['inline', 'unpad', 'hoist', 'dename', 'merge', 'split', 'move', 'cf', 'shift', 'narrow', 'pad', 'name', 'nameidx', 'namesub', 'nameplain', 'nameall'],
    'prio+': ['hoist', 'unpad', 'name', 'nameidx', 'namesub', 'nameplain', 'nameall', 'narrow', 'pad', 'shift', 'split', 'move', 'cf', 'inline', 'dename', 'merge'],
    'apart': ['hoist', 'unpad', 'split', 'move', 'inline', 'merge', 'cf', 'dename', 'name', 'nameidx', 'namesub', 'narrow', 'pad', 'shift', 'nameplain', 'nameall'],
    'block': ['hoist', 'unpad', 'name', 'nameidx', 'namesub', 'nameplain', 'narrow', 'split', 'move', 'pad', 'nameall', 'cf', 'inline', 'dename', 'merge', 'shift'],
    'drop': ['inline', 'unpad', 'hoist', 'dename', 'merge', 'move', 'cf', 'split', 'shift', 'narrow', 'name', 'nameidx', 'namesub', 'pad', 'nameplain', 'nameall'],
    # unown (cpprobe.py): act on the partner's pieces and the dependence, not on the copy's spelling (which folds)
    'unown': ['split', 'move', 'dename', 'merge', 'inline', 'hoist', 'nameidx', 'cf', 'unpad', 'narrow', 'name', 'namesub', 'shift', 'pad', 'nameplain', 'nameall'],
}


# the recipes by the direction they move a piece (fewer references / a shorter range first for prio- and drop; a new
# candidate, a second read, a function-scope home for prio+ and block; a range boundary for apart)
for _k, _r in {'prio-': ['twinread', 'scope', 'boundctr', 'deadzero', 'rowctr', 'tailcopy', 'splitdecl', 'armsplit', 'hoist1', 'padsweep'],
               'prio+': ['hoist1', 'twinread', 'deadzero', 'boundctr', 'rowctr', 'tailcopy', 'scope', 'splitdecl', 'armsplit', 'padsweep'],
               'apart': ['splitdecl', 'armsplit', 'scope', 'boundctr', 'twinread', 'rowctr', 'tailcopy', 'deadzero', 'hoist1', 'padsweep'],
               'block': ['twinread', 'boundctr', 'hoist1', 'scope', 'rowctr', 'tailcopy', 'splitdecl', 'armsplit', 'deadzero', 'padsweep'],
               'drop': ['scope', 'twinread', 'boundctr', 'tailcopy', 'rowctr', 'splitdecl', 'armsplit', 'deadzero', 'hoist1', 'padsweep'],
               'unown': ['splitdecl', 'armsplit', 'twinread', 'scope', 'boundctr', 'tailcopy', 'rowctr', 'hoist1', 'deadzero', 'padsweep'],
               'count-': ['merge', 'inline', 'dename', 'twinread', 'scope', 'splitdecl', 'armsplit', 'boundctr', 'rowctr', 'unpad', 'move'],
               'count+': ['twinread', 'name', 'nameidx', 'split', 'splitdecl', 'armsplit', 'hoist1', 'deadzero', 'move', 'pad'],
               'order': ['deadzero', 'move', 'hoist1', 'scope', 'splitdecl', 'armsplit', 'padsweep', 'pad', 'twinread'],
               'layout': ['tailcopy', 'cf', 'boundctr', 'rowctr', 'move'],
               'wide': [g for g, _ in RC.GENS]}.items():
    PREF[_k] = PREF.get(_k, []) + [g for g in _r if g not in PREF.get(_k, [])]


# dsdict's kinds: its first choices lead (drop -> volatile; count-/phantom- -> tailmerge; slot+1 -> hoistinv ..)
for _k, _r in DX.PREF.items():
    PREF[_k] = [g for g in _r if g in {gg for gg, _ in GENS}] + [g for g in PREF.get(_k, []) if g not in _r]


def kind_key(kind, v):
    if kind == 'prio':
        return 'prio-' if v < 0 else 'prio+'
    if kind in ('apart',):
        return 'apart'
    if kind in ('block', 'unfix'):
        return 'block'
    if kind == 'drop':
        return 'drop'
    if kind == 'unown':
        return 'unown'
    if kind in PREF:
        return kind   # a fact kind (--facts): count- / count+ / order / layout / wide / prio- ..
    return 'apart'


def constructs(L, i, span, gids=None, names=()):
    for gid, g in GENS:
        if gids and gid not in gids:
            continue
        try:
            for lab, o in g(L, i, span):
                yield gid, lab, o
        except (IndexError, ValueError, re.error):
            continue
    if not gids or 'pad' in gids:
        for lab, o in gen_pad(L, i, span, names):
            yield 'pad', lab, o


def strip_l(lab):
    return re.sub(r'\bL\d+\b', 'L', re.sub(r'to L\d+', 'to L', lab))


def replay(gid, label, text, i, span, names=()):
    for g, lab, o in constructs(text, i, span, [gid], names):
        if strip_l(lab) == strip_l(label):
            return o
    return None


# ------------------------------------------------------------------------------------------------ commands
def setup_facts(a):
    """no trace (lg r1): model facts from another source (autoloop's generators: slotpack keyfix / count facts, prinv
    block levers, census focus lines) or none (`--wide` only). Each fact: {kind: prio- | prio+ | apart | block | drop |
    count- | count+ | order | layout | wide, names: [locals], lines: [file lines], own: [lines], label, text}"""
    addr = int(a.addr, 16)
    unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    path = a.src or (R + '/' + unit)
    L = open(path, encoding='latin-1').read().split('\n')
    sp = RR.fn_span(L, addr)
    span = (sp[0] - 1, sp[1])
    mk = next((re.match(r'// ORIGINAL: 0x%08X (\S+)' % addr, l) for l in L if l.startswith('// ORIGINAL: 0x%08X ' % addr)), None)
    sym = mk.group(1) if mk else '?'
    rows_fe = RR.fe_rows(unit, addr, path, a.lane)
    facts = []
    if a.facts:
        facts = json.load(open(a.facts)) if os.path.exists(a.facts) else json.loads(a.facts)
    rows = []
    for n, x in enumerate(facts or [dict(kind='wide', label='wide')]):
        fl = sorted(l for l in x.get('lines', ()) if span[0] < l <= span[1])
        own = sorted(l for l in x.get('own', ()) if span[0] < l <= span[1])
        names = [nm for nm in x.get('names', ()) if nm and local_decl(L, nm, span)] or list(x.get('names', ()))
        for nm in names:   # a named fact with no lines: the name's references are its own lines
            if not own and not x.get('lines'):
                own = [k + 1 for k in range(span[0], span[1]) if reads(nm, L[k])][:40]
        rows.append(dict(kind=x['kind'], i=n, value=x.get('value', -1 if x['kind'].endswith('-') else 1), label=x.get('label', x['kind']),
                         src='fact', names=names, reg=None, npass=0, prio=0, focus=fl, own=own, reading=x.get('text', '')))
    return addr, unit, dict(sym=sym, diff=rows_fe), path, L, span, rows


def setup(a):
    addr = int(a.addr, 16)
    unit, f, tr, F, off = load(a.trace, a.corpus, addr)
    D = parse_deltas(F, a.deltas, a.ds)
    if not D:
        raise SystemExit('dslevers: no deltas (give --ds or --deltas)')
    path = a.src or (R + '/' + unit)
    L = open(path, encoding='latin-1').read().split('\n')
    span = RR.fn_span(L, addr)
    return addr, unit, f, tr, F, off, D, path, L, (span[0] - 1, span[1])


def describe(F, D, off, L, span):
    rows = []
    for k, i, v in D:
        s = F.S[i]
        fl, own, reading = focus(F, k, i, v, off)
        fl = {l for l in fl if span[0] < l <= span[1]}
        own = {l for l in own if span[0] < l <= span[1]}
        sk, nm = src_name(s['label'])
        names = [nm] if sk in ('local', 'global') and nm else []
        if k == 'apart':
            sk2, nm2 = src_name(F.S[v]['label'])
            if sk2 in ('local', 'global') and nm2:
                names.append(nm2)
        # names of the locals referenced on the piece's own lines (a temporary's operands)
        if sk == 'temp':
            for l in sorted(own)[:6]:
                for x in re.findall(r'(?<![\w.>])([a-z_]\w*)\b', code(L[l - 1])):
                    if x not in names and local_decl(L, x, span):
                        names.append(x)
        rows.append(dict(kind=k, i=i, value=(F.S[v]['label'] if k == 'apart' else v), label=s['label'], src=sk, names=names,
                         reg=s['reg'], npass=s['npass'], prio=s['prio'], focus=sorted(fl), own=sorted(own), reading=reading))
    return rows


def show(rows, L):
    for r in rows:
        print('DELTA %s %s %s  (%s %s; ours %s, worklist %d, prio %d)' % (r['kind'], r['label'], r['value'], r['src'],
                                                                           ','.join(r['names']) or '-', r['reg'], r['npass'], r['prio']))
        print('    %s' % r['reading'])
        print('    own lines %s; focus %d lines %s' % (rng_txt(r['own']), len(r['focus']), rng_txt(r['focus'])))
        for l in r['own'][:6]:
            print('      L%d  %s' % (l, L[l - 1].strip()[:100]))


def cmd_deltas(a):
    addr, unit, f, tr, F, off, D, path, L, span = setup(a)
    print('%s 0x%08X %s: fe rows %s, line offset %d' % (unit, addr, f['sym'][:60], f['diff'], off))
    show(describe(F, D, off, L, span), L)


def cmd_levers(a):
    if a.wide:
        a.wide = a.wide.replace('recipes', RC.ALL).replace('dsdict', DX.ALL)
    if a.facts or not a.trace:
        addr, unit, f, path, L, span, rows = setup_facts(a)
        off = 0
        print('%s 0x%08X %s: fe rows %s (no trace: %d fact%s)' % (unit, addr, f['sym'][:60], f['diff'], len(rows), '' if len(rows) == 1 else 's'))
    else:
        addr, unit, f, tr, F, off, D, path, L, span = setup(a)
        rows = describe(F, D, off, L, span)
    os.makedirs(a.out, exist_ok=True)
    show(rows, L)
    out, seen = [], {hash('\n'.join(L))}
    for di, r in enumerate(rows):
        pref = PREF[kind_key(r['kind'], r['value'] if r['kind'] == 'prio' else 0)]
        # own reference lines first (they carry the piece), then the rest of the focus, nearest the own lines first
        own = r['own']
        rest = [l for l in r['focus'] if l not in own]
        if own:
            rest.sort(key=lambda l: min(abs(l - o) for o in own))
        if a.radius and own:
            rest += [l for o in own for l in range(o - a.radius, o + a.radius + 1)
                     if span[0] < l <= span[1] and l not in own and l not in rest]
        lines = (own + rest)[:a.lines]
        got = []
        for ln in lines:
            for gid, lab, o in constructs(L, ln - 1, span, None, r['names']):
                got.append((pref.index(gid) if gid in pref else 99, ln, gid, lab, o))
        got.sort(key=lambda t: (t[0], lines.index(t[1])))
        n = 0
        for rank, ln, gid, lab, o in got:
            h = hash('\n'.join(o))
            if h in seen:
                continue
            seen.add(h)
            out.append(dict(delta=di, dkind=r['kind'], dlabel=r['label'], gid=gid, construct=lab, line=ln, src=o))
            n += 1
            if n >= a.cap:
                break
    if a.wide:
        # function-wide structural constructs, off the focus: a copy / result local or a stand-in elsewhere in the
        # function changes the live-through candidates of the piece's blocks (can_terraform's `result`: the delta
        # is `unfix _crop eax` at L2310-2318, the landed fix merges `result = order` at L2361-2387). Tagged to the
        # first delta; the screen's per-delta columns say which delta each one moves.
        per = collections.defaultdict(list)
        for ln in range(span[0] + 1, span[1] + 1):
            for gid, lab, o in constructs(L, ln - 1, span, a.wide.split(','), ()):
                h = hash('\n'.join(o))
                if h in seen:
                    continue
                seen.add(h)
                per[gid].append(dict(delta=0, dkind='wide', dlabel=rows[0]['label'], gid=gid, construct=lab, line=ln, src=o))
        for gid, vs in per.items():
            # more than --wide-cap of one kind: evenly over the function (the first N would leave its end out)
            if len(vs) > a.wide_cap:
                vs = [vs[k * len(vs) // a.wide_cap] for k in range(a.wide_cap)]
            out += vs
    meta = []
    for n, v in enumerate(out):
        p = '%s/v%03d.cpp' % (a.out, n)
        open(p, 'w', encoding='latin-1').write('\n'.join(v.pop('src')))
        v['path'] = p
        meta.append(v)
    base = '%s/base.cpp' % a.out
    open(base, 'w', encoding='latin-1').write('\n'.join(L))
    json.dump(dict(unit=unit, addr=addr, sym=f['sym'], rows=f['diff'], base=base, trace=a.trace and os.path.abspath(a.trace),
                   corpus=a.corpus and os.path.abspath(a.corpus), off=off, deltas=rows, variants=meta), open(a.out + '/levers.json', 'w'),
              indent=1, default=str)
    print('%d variants in %s' % (len(meta), a.out))
    c = collections.Counter((v['delta'], v['gid']) for v in meta)
    for di, r in enumerate(rows):
        print('  delta %d %s %s: %s' % (di, r['kind'], r['label'], ', '.join('%s %d' % (g, n) for (d, g), n in sorted(c.items()) if d == di)))


# ------------------------------------------------------------------------------------------------ equivalence guard
# Every variant must be the same program as the base.  The generators check def-use textually; the guard is the
# independent net (AP r1 found textual rewrites that changed behaviour: an unparenthesised shift, a merge onto a
# live local, a split that dropped an assignment, a hoisted compound-assignment target).  Both whole units are
# compiled with clang-cl at /Od + mem2reg (analysis/ssaaudit.py; every other marked body stubbed), and the
# function's SSA is compared in a canonical form with dead pure values removed:
#   SAME      per block, the same values (WL hashes) and the same order of memory operations / calls
#   REORDER   the same values, memory operations or calls in another order (equivalent unless they alias: a
#             `move` or a named read hoisted past a call; read the diff)
#   EFFECTS   the same memory operations, calls and branches (whole operand trees), pure values computed elsewhere
#             (an expression written at its use in a loop condition)
#   *_OPT     not equal at /Od but after a simplification pipeline (GOPT: a `cf` split, a load inlined at a use
#             with no call or store between)
#   UNPROVED  a `cf` variant that still differs (phi / join structure): screened, marked; read it
#   NONEQUIV  values differ: a dropped / added store or call, an operand that changed: not screened
#   NOCHECK   clang rejected one side (no verdict; screened, marked)
_SSA = None
# the simplification pipeline of the second chance: ssaaudit's --opt without inlining (the other bodies are stubbed,
# so an inlined empty callee would let gvn merge loads across a call that really writes memory)
GOPT = ('sroa,early-cse,instcombine<no-verify-fixpoint>,simplifycfg,loop-mssa(licm),gvn,instcombine<no-verify-fixpoint>,'
        'simplifycfg,early-cse,gvn,instcombine<no-verify-fixpoint>,instcombine<no-verify-fixpoint>,simplifycfg')

# the third chance, for constructs that duplicate or merge code (recipes tailcopy: a join tail copied into every arm):
# GOPT with simplifycfg sinking / hoisting identical instructions out of the arms, twice
# (sinking first, before CSE gives one arm's copy an operand computed earlier and the others their own)
GTAIL = 'simplifycfg<sink-common-insts>,simplifycfg<sink-common-insts>,simplifycfg<sink-common-insts>,' + GOPT + \
    ',simplifycfg<sink-common-insts>,simplifycfg<sink-common-insts>'
TAIL_GIDS = ('tailcopy', 'tailmerge', 'combo')
# a function with a C++ cleanup makes the copied calls `invoke`s, which simplifycfg does not sink: GTAIL after lowering
# every invoke to a call on both sides. Valid for tailcopy because the copies stay in the scope of the original tail
# (recipes.gen_tailcopy refuses a tail that declares an object, whose destructor would run at the arm's end instead)
GTAIL_NOEH = 'lower-invoke,simplifycfg,' + GTAIL
# for constructs that respell an induction variable (recipes rowctr: `acc += P` per iteration -> `base + row * P`):
# GOPT, then loop strength reduction rewrites both into one add recurrence (DSL_GIV overrides, for experiments)
GIV = os.environ.get('DSL_GIV') or (GOPT + ',loop-simplify,lcssa,loop-mssa(licm),indvars,loop-reduce,instcombine<no-verify-fixpoint>,'
                                     'early-cse,gvn,simplifycfg,instcombine<no-verify-fixpoint>')
IV_GIDS = ('rowctr', 'combo')


def ssa():
    global _SSA
    if _SSA is None:
        import ssaaudit as S
        if not os.path.isdir(S.TERRAIN) and os.environ.get('OPENSMACX_MAIN'):
            S.TERRAIN = os.path.join(os.environ['OPENSMACX_MAIN'], 'build', 'recovery', 'preparation', 'terrain-data')
        _SSA = S
    return _SSA


EFFECT = re.compile(r'(call|invoke|store|load|atomicrmw|cmpxchg|fence)\b')
DEFN = re.compile(r'^\s*%("[^"]+"|[-\w.$]+) = (.*)$')


def prune(fn):
    """drop SSA values nobody uses whose instruction has no effect (a dead read of a named stand-in, a pad's load)"""
    S = ssa()
    lines = fn.split('\n')
    while True:
        uses = collections.Counter()
        defs = {}
        for k, ln in enumerate(lines[1:], 1):
            m = DEFN.match(ln)
            body = m.group(2) if m else ln
            for x in S.REF.findall(body):
                uses[x] += 1
            if m:
                defs[m.group(1)] = (k, m.group(2))
        dead = {k for n, (k, t) in defs.items() if not uses[n] and not re.match(r'(call|invoke|store|atomicrmw|cmpxchg|fence|load volatile)\b', t)}
        if not dead:
            return '\n'.join(lines)
        lines = [l for k, l in enumerate(lines) if k not in dead]


INV = {'ne': 'eq', 'sge': 'slt', 'sle': 'sgt', 'uge': 'ult', 'ule': 'ugt'}
BR = re.compile(r'^(\s*)br i1 (%[-\w.$"]+), label (%[-\w.$"]+), label (%[-\w.$"]+)(.*)$')


def norm_branches(fn):
    """`br (a >= b) T F` -> `br (a < b) F T` (one predicate of each inverse pair), so an inverted condition with
    swapped arms (`cf nelse`) reads the same"""
    S = ssa()
    lines = fn.split('\n')
    uses = collections.Counter(x for ln in lines[1:] for x in S.REF.findall(DEFN.match(ln).group(2) if DEFN.match(ln) else ln))
    at = {DEFN.match(ln).group(1): k for k, ln in enumerate(lines) if DEFN.match(ln)}
    for k, ln in enumerate(lines):
        m = BR.match(ln)
        if not m:
            continue
        c = m.group(2)[1:]
        j = at.get(c)
        if j is None or uses[c] != 1:
            continue
        mc = re.match(r'^(\s*%\S+ = icmp )(\w+) (\w+) ([^,]+), (-?\d+|[^,\s]+)(.*)$', lines[j])
        if not mc:
            continue
        pred, ty, x, y, rest = mc.group(2), mc.group(3), mc.group(4), mc.group(5), mc.group(6)
        swap = False
        if re.fullmatch(r'-?\d+', y):
            C = int(y)
            # non-strict -> strict against the next constant (instcombine writes `x >= 0` as `x > -1`)
            pred, C = {'sge': ('sgt', C - 1), 'sle': ('slt', C + 1), 'uge': ('ugt', C - 1), 'ule': ('ult', C + 1)}.get(pred, (pred, C))
            if pred in ('ne', 'sgt', 'ugt'):
                pred, C, swap = {'ne': ('eq', C), 'sgt': ('slt', C + 1), 'ugt': ('ult', C + 1)}[pred] + (True,)
            y = str(C)
        elif pred in INV:
            pred, swap = INV[pred], True
        lines[j] = '%s%s %s %s, %s%s' % (mc.group(1), pred, ty, x, y, rest)
        if swap:
            lines[k] = '%sbr i1 %s, label %s, label %s%s' % (m.group(1), m.group(2), m.group(4), m.group(3), m.group(5))
    return '\n'.join(lines)


TERM = re.compile(r'(br|switch|ret|unreachable|resume|indirectbr|invoke)\b')


def ssa_shape(fn, rounds=10, texts=False, effects=False):
    """block-order-free canonical form: [(block hash, ordered effect hashes)] sorted; a block's hash covers its
    phis and values (as multisets) and, through branch operands, its successors.  effects: a block's hash covers
    only its memory operations, calls and terminator (with their whole operand trees), so a pure value computed in
    another block (an expression written at its use, LICM-able) reads the same"""
    S = ssa()
    fn = norm_branches(prune(fn))
    args, blocks = S.parse(fn)
    kind = {x: 'arg%d' % n for n, x in enumerate(args)}
    blab = {lab: n for n, (lab, _) in enumerate(blocks)}
    # poison flags carry no value (instcombine writes `x * 4` as `shl nsw x, 2`, a source `x << 2` as `shl x, 2`)
    def flags(t):
        t = re.sub(r'\b(nsw|nuw|exact|disjoint|samesign|nnan|ninf|nsz|arcp|contract|afn|reassoc|fast|inbounds) ', '', t)
        m = re.match(r'mul (i\d+) %_, (\d+)$', t)
        if m and int(m.group(2)) > 1 and int(m.group(2)) & (int(m.group(2)) - 1) == 0:
            t = 'shl %s %%_, %d' % (m.group(1), int(m.group(2)).bit_length() - 1)   # `x * 4` is `x << 2`
        return t
    insts = [(bi, name, flags(S.REF.sub('%_', text)), S.REF.findall(text)) for bi, (lab, ins) in enumerate(blocks) for name, text in ins]
    hb = ['E' if n == 0 else 'B' for n in range(len(blocks))]
    hv = {}
    for _ in range(rounds):
        def val(x):
            if x in kind:
                return kind[x]
            if x in blab:
                return 'L' if texts else 'L' + hb[blab[x]]   # texts: block-local hashes (a diff names the changed blocks only)
            return hv.get(x, '?')
        hi = [S._h(t, [val(x) for x in o]) for bi, n, t, o in insts]
        hv = {n: h for h, (bi, n, t, o) in zip(hi, insts) if n}
        per = collections.defaultdict(list)
        for h, (bi, n, t, o) in zip(hi, insts):
            if not effects or EFFECT.match(t) or TERM.match(t):
                per[bi].append(h)
        hb = [S._h('E' if n == 0 else 'B', sorted(per[n])) for n in range(len(blocks))]
    eff = collections.defaultdict(list)
    for h, (bi, n, t, o) in zip(hi, insts):
        if EFFECT.match(t):
            eff[bi].append(h)
    if texts:
        return {hb[n]: '\n'.join('  %s%s' % ('%' + nm + ' = ' if nm else '', tx) for nm, tx in blocks[n][1]) for n in range(len(blocks))}
    return sorted((hb[n], tuple(eff[n])) for n in range(len(blocks)))


VERDICTS = ['SAME', 'REORDER', 'EFFECTS', 'NONEQUIV']


ANON = re.compile(r'\?A0x[0-9A-Fa-f]+@')


def anon_norm(f):
    """clang names an anonymous namespace after the compiled file (`?A0x441ECFFD@`): base and variant compile from
    different files, so the same function would read as missing on one side"""
    return {ANON.sub('?A0x@', k): ANON.sub('?A0x@', v) for k, v in f.items()}


def ssa_verdict(fa, fb):
    """the worst of SAME / REORDER / EFFECTS / NONEQUIV over the functions of two compiles (+ that function)"""
    fa, fb = anon_norm(fa), anon_norm(fb)
    worst, where = 0, ''
    for k in sorted(set(fa) | set(fb)):
        a, b = fa.get(k), fb.get(k)
        if a == b:
            continue
        if a is None or b is None:
            return 'NONEQUIV', k
        r = 3
        for eff in (False, True):
            sa, sb = ssa_shape(a, effects=eff), ssa_shape(b, effects=eff)
            if sa == sb:
                r = 2 if eff else 0
                break
            if sorted(x[0] for x in sa) == sorted(x[0] for x in sb):
                r = 1
                break
        if r > worst:
            worst, where = r, k
        if r == 3:
            break
    return VERDICTS[worst], where


def guard(J, todo, jobs=8):
    """{variant path: (verdict, detail)} for the variants against J's base"""
    S = ssa()
    rel = J['unit'] if J['unit'].startswith(('game/', 'libs/')) else 'game/' + J['unit']
    root = S.export(None)
    mark = '0x%08X' % J['addr']

    stub = [True]

    def comp(path, tag, passes=None):
        t = open(path, encoding='latin-1').read()
        # a VC6 implicit-int definition at column 0 (`tut_check(int flag) {`): clang wants the `int`
        t = re.sub(r'(?m)^(?=[A-Za-z_]\w*\([^;{}]*\)\s*\{)(?!(?:if|for|while|switch|return)\b)', 'int ', t)
        b = S.bodies(t).get(mark)
        if b is None:
            return None, 'no marked body'
        return S.variant(root, rel, t, tag, stub_keep=b[0] if stub[0] else None, passes=passes)

    base, err = comp(J['base'], 'base')
    if base is None:
        # stubbing can expose a VC6 implicit-int definition (`tut_check(int flag) {}`): the whole unit instead
        stub[0] = False
        base, err = comp(J['base'], 'base')
    if base is None:
        print('  guard: clang rejects the base (%s); variants unchecked' % (err or '').strip().splitlines()[-1:])
        return {v['path']: ('NOCHECK', 'base') for v in todo}
    import threading
    lock, bopt, bcache = threading.Lock(), [], {}

    def one(v):
        dg = re.sub(r'\D', '', os.path.basename(v['path'])) or '0'
        tag = 'v' + dg   # ssaaudit strips `_ssa<letters><digits>_` from symbol names
        r, e = comp(v['path'], tag)
        if r is None:
            return v['path'], ('NOCHECK', ' '.join(re.findall(r'error: [^\n]*', e or ''))[:120])
        vd, where = ssa_verdict(base[0], r[0])
        if vd == 'NONEQUIV':
            with lock:
                if not bopt:
                    bopt.append(comp(J['base'], 'baseo', GOPT)[0])
            ro, _ = comp(v['path'], 'ov' + dg, GOPT)
            vo = ssa_verdict(bopt[0][0], ro[0])[0] if bopt[0] is not None and ro is not None else None
            if vo and vo != 'NONEQUIV':
                return v['path'], (vo + '_OPT', where)
            for gids, pipe, tag in ((TAIL_GIDS, GTAIL, 'TAIL'), (('tailcopy',), GTAIL_NOEH, 'TAILNOEH'), (IV_GIDS, GIV, 'IV')):
                if v.get('gid') not in gids:
                    continue
                with lock:
                    if tag not in bcache:
                        bcache[tag] = comp(J['base'], 'b' + tag.lower(), pipe)[0]
                rt, _ = comp(v['path'], tag.lower() + dg, pipe)
                vt = ssa_verdict(bcache[tag][0], rt[0])[0] if bcache[tag] is not None and rt is not None else None
                if vt and vt != 'NONEQUIV':
                    return v['path'], (vt + '_' + tag, where)
            if v.get('gid') == 'volatile':
                # dsdict volatile: the same values, every access of the variable a memory operation (the guard's
                # memory-op order differs by construction): screened, marked
                return v['path'], ('UNPROVED', where)
            if v.get('gid') in ('tailcopy', 'tailmerge', 'rowctr'):
                # tailcopy: a whole compound statement copied into the arms (a loop, an if-chain) does not sink in IR;
                # the copy is code-identical by construction (no capture, no jumps, checked textually).  rowctr: the
                # counter steps where the accumulator stepped, so `base + row * P` equals it at every use (checked
                # textually: one init, one step, invariant P and base); a conditional step is no SCEV recurrence, so
                # loop-reduce cannot show it.  Both as cf: screened, marked
                return v['path'], ('UNPROVED', where)
            if v.get('gid') == 'cf':
                # cfsplit's operators are code-identical by construction; their join / phi structure is beyond this
                # canonical form (a split `&&` gives a phi more edges): screened, marked
                return v['path'], ('UNPROVED', where)
        return v['path'], (vd, where)
    with ThreadPoolExecutor(jobs) as ex:
        return dict(ex.map(one, todo))


# ------------------------------------------------------------------------------------------------ screen
def measure(J, FA, tgt, path, lane, out):
    """traced compile of a variant -> per-delta measured movement and the image-target agreement"""
    T = RR.traced(J['unit'], path, lane, out)
    sym = J['sym']
    if not T or sym not in T:
        return None
    FB = passmodel.PFn(T[sym])
    lm = DS.line_map(J['base'], path)
    m = DS.align(FA.S, FB.S, lm)
    res = []
    for r in J['deltas']:
        i, k, v = r['i'], r['kind'], r['value']
        j = m.get(i)
        if j is None:
            # no aligned piece: the variable / temporary is gone (an inlined or merged local) or renumbered
            res.append(dict(kind=k, label=r['label'], moved=None, note='piece gone (not aligned)'))
            continue
        a, b = FA.S[i], FB.S[j]
        d = dict(kind=k, label=r['label'], dprio=b['prio'] - a['prio'], npass=(a['npass'], b['npass']), reg=(a['reg'], b['reg']),
                 benefit=(a['benefit'], b['benefit']))
        if k == 'prio':
            d['moved'] = (d['dprio'] < 0) == (v < 0) and d['dprio'] != 0
        elif k == 'apart':
            iv = next((n for n, s in enumerate(FA.S) if s['label'] == v), None)
            jv = m.get(iv)
            d['moved'] = jv is None or (jv not in FB.conf[j] and iv in FA.conf[i])
        elif k == 'block':
            d['moved'] = b['reg'] != a['reg'] and b['reg'] != v
        elif k == 'unfix':
            d['moved'] = FB.base[j] is not None and v in FB.base[j]
        elif k == 'drop':
            d['moved'] = b['reg'] is None and a['reg'] is not None
        elif k == 'pass':
            d['moved'] = b['npass'] != a['npass']
        else:
            d['moved'] = b['reg'] != a['reg']
        res.append(d)
    agree0 = sum(1 for i, r in tgt.items() if FA.S[i]['reg'] == r)
    agree = sum(1 for i, r in tgt.items() if m.get(i) is not None and FB.S[m[i]]['reg'] == r)
    changed = sum(1 for i, j in m.items() if FA.S[i]['reg'] != FB.S[j]['reg'])
    return dict(deltas=res, agree=(agree0, agree, len(tgt)), changed=changed, aligned=(len(m), len(FA.S), len(FB.S)))


def cmd_screen(a):
    J = json.load(open(a.out + '/levers.json'))
    unit, addr = J['unit'], J['addr']
    lo, hi = map(int, a.lanes.split('-'))
    import queue
    Q = queue.Queue()
    for l in range(lo, hi + 1):
        Q.put(l)
    todo = [v for v in J['variants'] if not a.only or os.path.basename(v['path'])[:-4] in a.only.split(',')]
    old = {}
    if os.path.exists(a.out + '/screen.json'):
        old = {r['variant']: r for r in json.load(open(a.out + '/screen.json'))}
    eq = {}
    if not a.no_guard:
        need = [v for v in todo if a.only or not (old.get(v['path'], {}).get('equiv'))]
        eq = {p: tuple(x) for p, x in ((v['path'], old[v['path']]['equiv']) for v in todo if v not in need)}
        eq.update(guard(J, need, a.guard_jobs))
        bad = [v for v in todo if eq.get(v['path'], ('',))[0] == 'NONEQUIV']
        cnt = collections.Counter(x[0] for x in eq.values())
        print('guard: %s' % ', '.join('%s %d' % kv for kv in sorted(cnt.items())))
        for v in bad:
            print('  NONEQUIV %-5s [%s] %s (%s)' % (os.path.basename(v['path'])[:-4], v['gid'], v['construct'][:70], eq[v['path']][1][:50]))
        todo = [v for v in todo if eq.get(v['path'], ('',))[0] != 'NONEQUIV']
        if a.guard_only:
            for v in todo:
                print('  %-8s %-5s [%s] %s' % (eq[v['path']][0], os.path.basename(v['path'])[:-4], v['gid'], v['construct'][:80]))
            return

    def rows_of(v):
        if v['path'] in old and old[v['path']].get('rows') is not None and not a.only:
            return v, old[v['path']]['rows']
        l = Q.get()
        try:
            return v, RR.fe_rows(unit, addr, v['path'], l)
        finally:
            Q.put(l)
    with ThreadPoolExecutor(hi - lo + 1) as ex:
        RS_ = list(ex.map(rows_of, todo))
    RS_.sort(key=lambda t: (t[1] if t[1] is not None else 1 << 20))
    meas = {}
    ntr = len(RS_) if a.only and not a.no_trace else a.trace_top
    if ntr and J.get('trace') and J.get('corpus'):
        f = None
        for u, ad, g in truth.corpus_iter(J['corpus'], False):
            if ad == addr:
                f = g
        (u_, s_), tr = DS.load_fn(J['trace'], J['sym'])
        FA = passmodel.PFn(tr)
        tt = __import__('inverse').targets(f, tr) if f else None
        tgt = {i: r for i, r in (tt[0] if tt else {}).items() if r and FA.S[i]['reg']}
        pick = [v for v, r in RS_ if r is not None][:ntr]

        def one(v):
            l = Q.get()
            try:
                return v['path'], measure(J, FA, tgt, v['path'], l, a.out + '/tr_' + os.path.basename(v['path'])[:-4])
            finally:
                Q.put(l)
        with ThreadPoolExecutor(hi - lo + 1) as ex:
            meas = dict(ex.map(one, pick))
    print('%08X %s base rows %s' % (addr, J['sym'][:60], J['rows']))
    res = []
    for v, rows in RS_:
        md = meas.get(v['path']) or (old.get(v['path'], {}).get('measured'))
        txt = ''
        if md:
            mv = md['deltas'][v['delta']] if v['delta'] < len(md['deltas']) else {}
            txt = 'targets %d->%d/%d, %d regs moved; delta%d %s %s' % (md['agree'][0], md['agree'][1], md['agree'][2], md['changed'], v['delta'],
                                                                     'MOVED' if mv.get('moved') else 'not moved',
                                                                     ('dprio %+d reg %s->%s wl %s->%s' % (mv['dprio'], mv['reg'][0], mv['reg'][1], mv['npass'][0], mv['npass'][1])) if 'dprio' in mv else mv.get('note', ''))
            others = [x for n, x in enumerate(md['deltas']) if n != v['delta'] and x.get('moved')]
            if others:
                txt += '; also moved: ' + ', '.join('%s %s' % (x['kind'], x['label']) for x in others)
        ev = eq.get(v['path'], ('',))[0]
        print('  %-5s rows %-5s [d%d %s %s] %-60s %s%s' % (os.path.basename(v['path'])[:-4], rows, v['delta'], v['dkind'], v['dlabel'][:14],
                                                         v['construct'][:60], txt, (' [%s]' % ev) if ev and ev != 'SAME' else ''))
        res.append(dict(variant=v['path'], rows=rows, measured=md, delta=v['delta'], gid=v['gid'], construct=v['construct'], line=v['line'],
                        equiv=eq.get(v['path'])))
    for p_, e_ in eq.items():
        if e_[0] == 'NONEQUIV':
            v = next(x for x in J['variants'] if x['path'] == p_)
            res.append(dict(variant=p_, rows=None, measured=None, delta=v['delta'], gid=v['gid'], construct=v['construct'], line=v['line'],
                            equiv=e_))
    old.update({r['variant']: r for r in res})
    json.dump(sorted(old.values(), key=lambda r: r['variant']), open(a.out + '/screen.json', 'w'), indent=1, default=str)


def cmd_equiv(a):
    """the guard's verdict for some variants, with the blocks found on one side only (canonical SSA)"""
    J = json.load(open(a.out + '/levers.json'))
    S = ssa()
    todo = [v for v in J['variants'] if os.path.basename(v['path'])[:-4] in a.names]
    res = guard(J, todo, a.guard_jobs)
    rel = J['unit'] if J['unit'].startswith(('game/', 'libs/')) else 'game/' + J['unit']
    root, mark = S.export(None), '0x%08X' % J['addr']
    for v in todo:
        vd = res[v['path']]
        print('%s %s %s [%s] %s' % (os.path.basename(v['path'])[:-4], vd[0], vd[1], v['gid'], v['construct']))
        if vd[0] in ('SAME', 'NOCHECK'):
            continue
        ps = GIV if vd[0].endswith('_IV') else GTAIL_NOEH if vd[0].endswith('_TAILNOEH') else GTAIL if vd[0].endswith('_TAIL') or a.tail else GOPT if vd[0].endswith('_OPT') or a.opt else None
        fs = []
        for path, tag in ((J['base'], 'eqb'), (v['path'], 'eqv')):
            t = open(path, encoding='latin-1').read()
            fs.append(S.variant(root, rel, t, tag, stub_keep=S.bodies(t)[mark][0], passes=ps)[0][0])
        fn = vd[1] if vd[1] in fs[0] else next(iter(fs[0]))
        A, B = ssa_shape(fs[0].get(fn, ''), texts=True), ssa_shape(fs[1].get(fn, ''), texts=True)
        n = 0
        for tag, X, Y in (('base only', A, B), ('variant only', B, A)):
            for h, tx in X.items():
                if h not in Y and n < a.max_blocks:
                    print('-- %s:\n%s' % (tag, tx))
                    n += 1


def cmd_agree(a):
    """image-target agreement of some variants (any lever dir with levers.json: dslevers, facts / no-trace, rrinv):
    traced compiles against the given census trace, aligned with the base trace (deltasearch.align).  Prints
    `AGREE {name: [before, after, targets]}` and records `agree` in screen.json"""
    J = json.load(open(a.out + '/levers.json'))
    addr = J['addr'] if isinstance(J['addr'], int) else int(str(J['addr']), 16)
    trace, corpus = a.trace or J.get('trace'), a.corpus or J.get('corpus')
    if not trace or not corpus:
        raise SystemExit('agree: no trace / corpus')
    f = next((g for u, ad, g in truth.corpus_iter(corpus, False) if ad == addr), None)
    if f is None:
        raise SystemExit('agree: 0x%X not in the corpus' % addr)
    (u_, s_), tr = DS.load_fn(trace, f['sym'])
    FA = passmodel.PFn(tr)
    tt = __import__('inverse').targets(f, tr)
    tgt = {i: r for i, r in (tt[0] if tt else {}).items() if r and FA.S[i]['reg']}
    J2 = dict(J, addr=addr, deltas=[], sym=f['sym'], base=J['base'] if os.path.exists(J.get('base') or '') else R + '/' + J['unit'])
    V = {os.path.basename(v['path'])[:-4]: v['path'] for v in J['variants']}
    lo, hi = map(int, a.lanes.split('-'))
    import queue
    Q = queue.Queue()
    for l in range(lo, hi + 1):
        if l != 21:
            Q.put(l)

    def one(nm):
        l = Q.get()
        try:
            m = measure(J2, FA, tgt, V[nm], l, a.out + '/tr_' + nm)
            return nm, (list(m['agree']) if m else None)
        finally:
            Q.put(l)
    with ThreadPoolExecutor(max(1, Q.qsize())) as ex:
        res = {k: v for k, v in ex.map(one, [n for n in a.names if n in V]) if v}
    if os.path.exists(a.out + '/screen.json'):
        S = json.load(open(a.out + '/screen.json'))
        for r in S:
            nm = os.path.basename(r['variant'])[:-4]
            if nm in res:
                r['agree'] = res[nm]
        json.dump(S, open(a.out + '/screen.json', 'w'), indent=1, default=str)
    print('AGREE %s' % json.dumps(res))


def cmd_combine(a):
    J = json.load(open(a.out + '/levers.json'))
    V = {os.path.basename(v['path'])[:-4]: v for v in J['variants']}
    base = open(J['base'], encoding='latin-1').read().split('\n')
    first = V[a.names[0]]
    if first['gid'] == 'combo':
        raise SystemExit('combine: name single constructs')
    text = open(first['path'], encoding='latin-1').read().split('\n')
    lab = [first['construct']]
    names = sorted({n for r in J['deltas'] for n in r['names']})
    for nm in a.names[1:]:
        v = V[nm]
        sm = difflib.SequenceMatcher(None, base, text, autojunk=False)
        mp = {}
        for op, i1, i2, j1, j2 in sm.get_opcodes():
            if op == 'equal':
                for k in range(i2 - i1):
                    mp[i1 + k] = j1 + k
        i = mp.get(v['line'] - 1)
        sp = RR.fn_span(text, J['addr'])
        o = replay(v['gid'], v['construct'], text, i, (sp[0] - 1, sp[1]), names) if i is not None else None
        if o is None:
            raise SystemExit('%s does not replay on the combination' % nm)
        text = o
        lab.append(v['construct'])
    n = len(J['variants'])
    p = '%s/v%03d.cpp' % (a.out, n)
    open(p, 'w', encoding='latin-1').write('\n'.join(text))
    J['variants'].append(dict(delta=first['delta'], dkind='combo', dlabel=first['dlabel'], gid='combo', construct=' & '.join(lab),
                              line=first['line'], parts=a.names, path=p))
    json.dump(J, open(a.out + '/levers.json', 'w'), indent=1, default=str)
    print(p)


def cmd_greedy(a):
    J = json.load(open(a.out + '/levers.json'))
    S = json.load(open(a.out + '/screen.json'))
    base = J['rows']
    by = {}
    wide = {v['path'] for v in J['variants'] if v.get('dkind') == 'wide'}
    for r in S:
        if r.get('rows') is None or r.get('gid') == 'combo' or r['rows'] >= base:
            continue
        # function-wide constructs (--wide) all carry delta 0: the best per construct kind instead
        by.setdefault(('wide', r['gid']) if r['variant'] in wide else r['delta'], []).append(r)
    picks = sorted((x for v in by.values() for x in sorted(v, key=lambda r: r['rows'])[:a.per_delta]), key=lambda r: r['rows'])
    if not picks:
        print('no single construct improves on %d rows' % base)
        return
    me = [sys.executable, os.path.abspath(__file__)]
    name = lambda r: os.path.basename(r['variant'])[:-4]
    cur, cur_rows = [name(picks[0])], picks[0]['rows']
    print('start %s %d rows (%s)' % (cur[0], cur_rows, picks[0]['construct'][:70]))
    for r in picks[1:]:
        trial = cur + [name(r)]
        o = subprocess.run(me + ['combine', a.out] + trial, capture_output=True, text=True)
        if o.returncode:
            print('  skip %s: %s' % (name(r), (o.stderr or o.stdout).strip().splitlines()[-1:]))
            continue
        vn = os.path.basename(o.stdout.strip().splitlines()[-1])[:-4]
        subprocess.run(me + ['screen', J['unit'], '0x%08X' % J['addr'], '--out', a.out, '--lanes', a.lanes, '--only', vn, '--trace-top', '0']
                       + ([] if a.trace else ['--no-trace']), capture_output=True, text=True)
        rr = next((x for x in json.load(open(a.out + '/screen.json')) if name(x) == vn), None)
        rows = rr['rows'] if rr else None
        keep = rows is not None and rows < cur_rows
        print('  %s + %s -> %s rows%s' % ('+'.join(cur), name(r), rows, '  KEEP' if keep else ''))
        if keep:
            cur, cur_rows = trial, rows
    print('best: %s, %d rows (base %d)' % (' + '.join(cur), cur_rows, base))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    for nm in ('deltas', 'levers'):
        p = sub.add_parser(nm)
        p.add_argument('unit')
        p.add_argument('addr')
        p.add_argument('--trace', help='tracecorpus dir (omit with --facts / for --wide only: no deltas)')
        p.add_argument('--corpus')
        p.add_argument('--facts', help='model facts without a trace: a JSON file or text (see setup_facts)')
        p.add_argument('--lane', type=int, default=int(os.environ.get('FE_PFX_BASE', '10')), help='fe lane for the base rows (no trace)')
        p.add_argument('--ds', help='a deltasearch --json result (census fn/<addr>/ds.json)')
        p.add_argument('--deltas', help="deltas by hand: 'prio tmpfb6#ef -37; apart a#1 b#2; block t#3 edi'")
        p.add_argument('--src', help='the source the trace was made from (default: the unit)')
        if nm == 'levers':
            p.add_argument('--out', required=True)
            p.add_argument('--cap', type=int, default=60, help='constructs per delta')
            p.add_argument('--lines', type=int, default=40, help='focus lines per delta (own references first)')
            p.add_argument('--radius', type=int, default=0, help='also lines within N of the own references')
            p.add_argument('--wide', default='', help='function-wide constructs too (e.g. merge,unpad,inline,hoist; `recipes` = '
                           'every recipes.py construct)')
            p.add_argument('--wide-cap', type=int, default=60, help='function-wide constructs per kind')
    sc = sub.add_parser('screen')
    sc.add_argument('unit')
    sc.add_argument('addr')
    sc.add_argument('--out', required=True)
    sc.add_argument('--lanes', default='10-14')
    sc.add_argument('--trace-top', type=int, default=8, help='traced compiles for the N best by rows')
    sc.add_argument('--only', default='')
    sc.add_argument('--no-trace', action='store_true', help='with --only: fe rows only (no traced compiles)')
    sc.add_argument('--no-guard', action='store_true', help='skip the clang SSA equivalence guard')
    sc.add_argument('--guard-jobs', type=int, default=8)
    sc.add_argument('--guard-only', action='store_true', help='equivalence verdicts only (no fe, nothing written)')
    eqp = sub.add_parser('equiv')
    eqp.add_argument('out')
    eqp.add_argument('names', nargs='+')
    eqp.add_argument('--guard-jobs', type=int, default=8)
    eqp.add_argument('--opt', action='store_true', help='show the blocks after the GOPT pipeline')
    eqp.add_argument('--tail', action='store_true', help='show the blocks after the GTAIL pipeline (tail merging)')
    eqp.add_argument('--max-blocks', type=int, default=6)
    ag = sub.add_parser('agree')
    ag.add_argument('out')
    ag.add_argument('names', nargs='+')
    ag.add_argument('--trace')
    ag.add_argument('--corpus')
    ag.add_argument('--lanes', default='10-14')
    cb = sub.add_parser('combine')
    cb.add_argument('out')
    cb.add_argument('names', nargs='+')
    gr = sub.add_parser('greedy')
    gr.add_argument('unit')
    gr.add_argument('addr')
    gr.add_argument('--out', required=True)
    gr.add_argument('--lanes', default='10-14')
    gr.add_argument('--per-delta', type=int, default=2)
    gr.add_argument('--trace', action='store_true', help='traced compiles of the combinations (default: fe rows only)')
    a = ap.parse_args(argv)
    dict(deltas=cmd_deltas, levers=cmd_levers, screen=cmd_screen, equiv=cmd_equiv, combine=cmd_combine, greedy=cmd_greedy,
         agree=cmd_agree)[a.cmd](a)


if __name__ == '__main__':
    main()
