#!/usr/bin/env python3
"""tailcopy.py: source copies of a tail before VC6's cross-jump, generated and measured (r83c, 2026-11-27).

  tailcopy.py --joins <unit> <addr>                 cross-jump joins of both sides with our source lines
  tailcopy.py --sites <unit> <addr>                 the rewrites of one function, ranked, no measurement
  tailcopy.py --fn <unit> <addr> [--steps N] [--show N] [--write]   greedy sweep of one function
  tailcopy.py --tree FEALL.json OUTDIR [--max-diff N] [--min-diff N] [--budget SEC] [--skip A,..] [--only A,..]
                                                    closest non-exact functions first, resumable OUTDIR/log.jsonl,
                                                    OUTDIR/<addr>.cpp = the unit with that function's kept steps

Why (MATCHING_GUIDE 2.7 "Tail-merged references count"): VC6 allocates registers before it cross-jumps
identical tails, so every source copy of a statement counts for its operands even when one machine copy is left.
polygon_gouraud (107838d76a), DDInit::init (4aaba861fd), ReportWin::draw_intel (3300386748) and write_pcx
(d83a232632) became exact only through the number of written copies. This tool enumerates the behaviour-preserving
copy-count rewrites of a function and measures them.

Detection (--joins, also the site priority): on each side, every join T entered by a `jmp` and by a fall-in host
(the instruction before T is not a jump or ret), and every target of 2+ unconditional jumps. Our side is named by
the /FAsc listing; image positions through the fe alignment (nearest aligned row). A join is `mid` when it lands
inside a source line (the instruction before it has the same line): that is a merged instruction suffix, the
mark of written-out copies (a statement written once is joined at its first instruction). A line whose join kind
differs between the sides (image-only, ours-only, mid on one side only) is a DISPUTED line.

Rewrites (armwo.py statement tree; strings, labels, case labels, declarations never copied; every name in a moved
statement must bind to the same declaration at each copy (joinout.same_bindings); break/continue only where they
bind the same loop or switch):

  sink:<line>:<k>     the k (1-3) statements after an if / else-if chain appended to every arm that falls through
                      (an else-less chain gains `else { S }`), the original removed.
  sinkd:<line>:<k>    the same, recursing into an arm that ends in another if-chain (append to its arms).
  hoist:<line>:<k>    the identical last k statements of every falling arm of a chain with a final else removed
                      from the arms and written once after it (arms that end in a jump are untouched).
  swsink:<line>:<k>   the k statements after a switch written before every `break` that binds it and at a
                      falling end of its body (only when the switch has a default).
  swhoist:<line>:<k>  the reverse: every switch break is preceded by the same k statements, the body end does not
                      fall out, a default exists: removed before each break, written once after the switch.
  gsink:<L>:<k>:<m>   the first k statements after label L copied before goto sites (`{ S goto L_tcN; }`, mask m
                      of the sites; L_tcN placed after the copied statements), the fallthrough copy kept.
  ghoist:<L>:<k>      every `goto L` preceded by the same k statements and the fall-in also ending in them (or
                      the label not fallen into): removed at each site, written once after `L:`.
  jin / jout          joinout.py's `in` / `out` (identical runs ending in a terminator joined at one label; a
                      label block written out at its goto sites).

Ranking before measurement: variants touching a DISPUTED line first, then those whose moved statements name a
unit of a vc6alloc dispute (apply.py --json, `TC_LEADS=<leads.json>`; HIDDEN-OURS/ORDER pairs), then the rest.
Measurement key = armswap.py's (EH, named calls, frame, unmatched blocks, branch counts, rows, hunks, `dir`
guard); greedy, `--steps` rounds of at most TC_MAX (default 160) variants. Lanes FE_PFX_BASE..+FE_JOBS-1.
Screen only: read the site with fe.py --all, confirm with `recover measure` (rebind-literals if the `$SG`
counter shifted), relchk / argchk."""
import sys, os, re, json, time, collections, itertools, io, contextlib
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S)
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, fnsweep
import armswap as AS
import tailscan as TS
import joinout as JO
from armwo import Parser, N, walk, terminates, locate, Ed, txt, reindent, norm, children_of, tokenize, arm_ends

R = fe.R
MAXV = int(os.environ.get('TC_MAX', '160'))
MAXK = 3
MAXLEN = 400        # characters of moved code (whitespace removed)


# ---------------------------------------------------------------- detection
def side_joins(I, line_of):
    """[(off, line, mid, njumps, kind)] joins of one disassembly; line_of(off) -> line number or None"""
    idx = {x[0]: i for i, x in enumerate(I)}
    jumps = collections.Counter()
    for x in I:
        if x[1] == 'jmp L' and x[3] in idx:
            jumps[x[3]] += 1
    out = []
    for t, n in jumps.items():
        i = idx[t]
        host = i > 0 and not TS.is_cf(I[i - 1][1])
        if not host and n < 2:
            continue
        ln = line_of(t)
        pl = line_of(I[i - 1][0], True) if i > 0 else None
        mid = ln is not None and pl == ln and host and line_of(t, True) is not None
        out.append((t, ln, mid, n, 'host' if host else 'multi'))
    return sorted(out)


def joins(unit, addr, text, pfx):
    """-> dict(img=[..], ours=[..], disputed={line: why}, diff) or None"""
    c, cod = TS.compile_listing(unit, R + '/' + unit if text is None else _tmp(text, pfx), pfx)
    if c is None:
        return None
    text = text if text is not None else open(R + '/' + unit, encoding='latin-1').read()
    r = fe.evaluate(c, text, addr)
    if 'error' in r:
        return None
    sym = r['sym']
    _, lo, hi = fe.ident(text, addr)
    s = c.function(sym)
    sec = c.sections[s.section - 1]
    C = fe.dis(sec.data, 0, sec.relocations, selfsec=s.section, syms=c.symbols)
    O = fe.imgdis(lo, hi)
    src = TS.lines_of(cod, sym, os.path.basename(unit).lower())
    i2o = {}
    for k_, o, c_ in r['rows']:
        if k_ != '!!' and o and c_:
            i2o[o[0]] = c_[0]
    io_sorted = sorted(i2o)
    import bisect

    def lnum(s_):
        m = re.fullmatch(r'L(\d+)', s_ or '')
        return int(m.group(1)) if m else None

    def oline(off, strict=False):
        return lnum(src.get(off))

    def iline(off, strict=False):
        if strict:   # only an aligned image row names a line exactly
            return oline(i2o[off]) if off in i2o else None
        k = bisect.bisect_right(io_sorted, off) - 1
        return oline(i2o[io_sorted[k]]) if k >= 0 else None
    JI = side_joins(O, iline)
    JC = side_joins(C, oline)
    ki = {}
    for t, ln, mid, n, kind in JI:
        if ln is not None:
            ki.setdefault(ln, set()).add('mid' if mid else kind)
    kc = {}
    for t, ln, mid, n, kind in JC:
        if ln is not None:
            kc.setdefault(ln, set()).add('mid' if mid else kind)
    disp = {}
    for ln in set(ki) | set(kc):
        a, b = ki.get(ln, set()), kc.get(ln, set())
        if a != b:
            disp[ln] = 'img %s / ours %s' % ('+'.join(sorted(a)) or '-', '+'.join(sorted(b)) or '-')
    return dict(img=JI, ours=JC, disputed=disp, diff=r['diff'], lo=lo, sym=sym)


def _tmp(text, pfx):
    p = '%s/tcj%s.cpp' % (fe.SCR, pfx)
    open(p, 'w', encoding='latin-1').write(text)
    return p


# ---------------------------------------------------------------- rewrites
STR = re.compile(r'"')


def is_decl(body, x):
    return x.kind == 'simple' and x.sk == 'expr' and bool(JO.DECL.match(txt(body, x))) and \
        not txt(body, x).lstrip().startswith(('return', 'delete', 'goto'))


def movable(body, seg):
    """statements that may be copied or moved: no labels / cases / declarations / strings, bounded size"""
    if not seg:
        return False
    for x in seg:
        if x.kind not in ('simple', 'if', 'block', 'loop'):
            return False
        for y in walk(x):
            if y.kind in ('label', 'case'):
                return False
            if is_decl(body, y):
                return False
        if x.kind == 'loop' and x.lk == 'switch':
            return False
    code = ''.join(txt(body, x) for x in seg)
    if '"' in code or "'" in code and re.search(r"'[^']{2,}'", code):
        return False
    if len(norm(code)) > MAXLEN:
        return False
    if x.kind == 'simple' and x.sk == 'empty':
        return False
    return True


def lastnode(n):
    """the statement an append to arm n lands after (for binding checks)"""
    if n.kind == 'block' and n.ch:
        return lastnode(n.ch[-1]) if n.ch[-1].kind == 'block' else n.ch[-1]
    return n


def chain_ifs(n):
    out = [n]
    while n.el is not None and n.el.kind == 'if':
        n = n.el
        out.append(n)
    return out


def all_arms(n):
    """arms of an if-chain (th of each link, final else or None)"""
    links = chain_ifs(n)
    return [l.th for l in links], links[-1].el, links[-1]


def deep_ends(n):
    """like armwo.arm_ends, recursing into an arm whose last statement is an if-chain"""
    res = []
    for kind, a in arm_ends(n):
        if kind == 'arm':
            last = a.ch[-1] if a.kind == 'block' and a.ch else a
            if last.kind == 'if' and last is not a and not terminates(last):
                res += deep_ends(last)
                continue
            if last.kind == 'if' and last is a:
                res += deep_ends(last)
                continue
        res.append((kind, a))
    return res


def append_code(ed, body, kind, node, code):
    if kind == 'else':
        ed.rep(node.e, node.e, ' else {\n%s\n}' % code)
    elif node.kind == 'block':
        ed.rep(node.e - 1, node.e - 1, '%s\n' % code)
    else:
        ed.rep(node.s, node.e, '{\n%s\n%s\n}' % (txt(body, node), code))


class Ctx:
    def __init__(self, body, root):
        self.body, self.root = body, root
        self.par = JO.index(root)
        self.D = JO.decls(body, root, self.par)

    def same(self, code, sites):
        return JO.same_bindings(code, sites, self.D, self.par, self.body)

    def loopctx(self, n):
        return JO.ctx(n, self.par)


def ctx_ok(cx, seg, sites):
    ub, uc = JO.escapes(seg)
    if not (ub or uc):
        return True
    c0 = cx.loopctx(seg[0])
    for s in sites:
        c = cx.loopctx(s)
        if (ub and c[1] is not c0[1]) or (uc and c[0] is not c0[0]):
            return False
    return True


def gen_sink(cx, line):
    body = cx.body; out = []
    for blk in [n for n in walk(cx.root) if n.kind == 'block']:
        ch = blk.ch
        for i, n in enumerate(ch):
            if n.kind != 'if':
                continue
            for deep in (False, True):
                ends = deep_ends(n) if deep else arm_ends(n)
                if not ends:
                    continue
                if deep and ends == arm_ends(n):
                    continue
                for k in range(1, MAXK + 1):
                    seg = ch[i + 1:i + 1 + k]
                    if len(seg) < k or not movable(body, seg):
                        break
                    code = '\n'.join(txt(body, x) for x in seg)
                    sites = [lastnode(a) if kd == 'arm' else a for kd, a in ends]
                    if not cx.same(code, sites + [seg[0]]) or not ctx_ok(cx, seg, sites):
                        continue
                    ed = Ed(body)
                    for kd, a in ends:
                        append_code(ed, body, kd, a, code)
                    ed.rep(seg[0].s, seg[-1].e, '')
                    out.append(('%s:%d:%d' % ('sinkd' if deep else 'sink', line(n.s), k), ed.text(),
                                (line(n.s), line(seg[-1].e)), code))
                    if terminates(seg[-1]):
                        break
    return out


def gen_hoist(cx, line):
    body = cx.body; out = []
    for blk in [n for n in walk(cx.root) if n.kind == 'block']:
        for i, n in enumerate(blk.ch):
            if n.kind != 'if':
                continue
            if blk.ch and id(n) in cx.par and cx.par[id(n)].kind == 'if' and cx.par[id(n)].el is n:
                continue  # an else-if link, handled from its head
            ths, el, last = all_arms(n)
            if el is None:
                continue
            arms = [a for a in ths + [el] if not terminates(a)]
            if len(arms) < 2:
                continue
            lists_ = [a.ch if a.kind == 'block' else [a] for a in arms]
            k = 0
            while all(len(L) > k for L in lists_) and len({norm(txt(body, L[-1 - k])) for L in lists_}) == 1:
                k += 1
            for kk in range(1, min(k, MAXK) + 1):
                segs = [L[-kk:] for L in lists_]
                if not all(movable(body, s) for s in segs):
                    break
                code = '\n'.join(txt(body, x) for x in segs[0])
                if not cx.same(code, [s[0] for s in segs]):
                    continue
                if not ctx_ok(cx, segs[0], [s[0] for s in segs[1:]]):
                    continue
                # binding at the new site (after the chain) must equal the arms' (no arm-local declarations named)
                after = n
                if not cx.same(code, [segs[0][0], after]):
                    continue
                ed = Ed(body)
                for a, s in zip(arms, segs):
                    if a.kind == 'block':
                        ed.rep(s[0].s, s[-1].e, '')
                    else:
                        ed.rep(a.s, a.e, '{ }')
                ed.rep(n.e, n.e, '\n' + code)
                out.append(('hoist:%d:%d' % (line(n.s), kk), ed.text(), (line(n.s), line(n.e)), code))
    return out


def switch_breaks(sw):
    """break statements binding switch sw"""
    res = []

    def go(x):
        if x.kind == 'simple' and x.sk == 'break':
            res.append(x)
        if x.kind == 'loop':
            return
        for c in children_of(x):
            go(c)
    for c in children_of(sw.body):
        go(c)
    return res


def has_default(body, sw):
    return any(y.kind == 'case' and txt(body, y).lstrip().startswith('default') for y in walk(sw.body))


def gen_switch(cx, line):
    body = cx.body; out = []
    for blk in [n for n in walk(cx.root) if n.kind == 'block']:
        ch = blk.ch
        for i, sw in enumerate(ch):
            if sw.kind != 'loop' or sw.lk != 'switch' or sw.body.kind != 'block':
                continue
            if not has_default(body, sw):
                continue
            brk = switch_breaks(sw)
            sb = sw.body.ch
            falls = bool(sb) and not terminates(sb[-1])
            # sink: the statements after the switch before every break
            for k in range(1, MAXK + 1):
                seg = ch[i + 1:i + 1 + k]
                if len(seg) < k or not movable(body, seg):
                    break
                ub, uc = JO.escapes(seg)
                if ub:
                    break  # a break would bind the switch
                code = '\n'.join(txt(body, x) for x in seg)
                if not brk or not cx.same(code, brk + [seg[0]]):
                    continue
                ed = Ed(body)
                for b in brk:
                    ed.rep(b.s, b.e, '{\n%s\nbreak;\n}' % code)
                if falls:
                    ed.rep(sw.body.e - 1, sw.body.e - 1, '%s\n' % code)
                ed.rep(seg[0].s, seg[-1].e, '')
                out.append(('swsink:%d:%d' % (line(sw.s), k), ed.text(), (line(sw.s), line(seg[-1].e)), code))
                if terminates(seg[-1]):
                    break
            # hoist: every break preceded by the same statements
            if falls or len(brk) < 2:
                continue
            pre = []
            for b in brk:
                p = cx.par.get(id(b))
                if p is None or p.kind != 'block':
                    pre = None; break
                j = next(q for q, y in enumerate(p.ch) if y is b)
                pre.append((p, j))
            if not pre:
                continue
            k = 0
            while all(j - 1 - k >= 0 for p, j in pre) and \
                    len({norm(txt(body, p.ch[j - 1 - k])) for p, j in pre}) == 1 and \
                    all(p.ch[j - 1 - k].kind not in ('label', 'case') for p, j in pre):
                k += 1
            for kk in range(1, min(k, MAXK) + 1):
                segs = [p.ch[j - kk:j] for p, j in pre]
                if not all(movable(body, s) for s in segs):
                    break
                if JO.escapes(segs[0])[0]:
                    break
                code = '\n'.join(txt(body, x) for x in segs[0])
                if not cx.same(code, [s[0] for s in segs] + [sw]):
                    continue
                ed = Ed(body)
                for s in segs:
                    ed.rep(s[0].s, s[-1].e, '')
                ed.rep(sw.e, sw.e, '\n' + code)
                out.append(('swhoist:%d:%d' % (line(sw.s), kk), ed.text(), (line(sw.s), line(sw.e)), code))
    return out


def gen_goto(cx, line):
    body = cx.body; out = []
    gotos = collections.defaultdict(list)
    for g in walk(cx.root):
        if g.kind == 'simple' and g.sk == 'goto':
            gotos[g.target].append(g)
    used = set(re.findall(r'\b(\w+_tc\d+)\b', body))
    for blk in [n for n in walk(cx.root) if n.kind == 'block']:
        ch = blk.ch
        for j, lab in enumerate(ch):
            if lab.kind != 'label' or not gotos.get(lab.name):
                continue
            L = lab.name; sites = gotos[L]
            # gsink
            for k in range(1, MAXK + 1):
                seg = ch[j + 1:j + 1 + k]
                if len(seg) < k or not movable(body, seg):
                    break
                if terminates(seg[-1]) and j + 1 + k == len(ch):
                    pass
                code = '\n'.join(txt(body, x) for x in seg)
                ok = [g for g in sites if cx.same(code, [g, seg[0]]) and ctx_ok(cx, seg, [g])
                      and not (g.s >= seg[0].s and g.e <= seg[-1].e)]
                if not ok:
                    continue
                nl = '%s_tc%d' % (L, k)
                while nl in used:
                    nl += 'x'
                tail_term = terminates(seg[-1])
                n = len(ok)
                masks = [c for c in itertools.product((0, 1), repeat=n) if any(c)] if n <= 3 else \
                    [tuple([1] * n)] + [tuple(1 if q == x else 0 for q in range(n)) for x in range(n)]
                for m in masks:
                    ed = Ed(body)
                    for g, c in zip(ok, m):
                        if c:
                            ed.rep(g.s, g.e, '{\n%s\n%s\n}' % (code, '' if tail_term else 'goto %s;' % nl))
                    if not tail_term:
                        ed.rep(seg[-1].e, seg[-1].e, '\n%s:%s' % (nl, ';' if j + 1 + k == len(ch) else ''))
                    out.append(('gsink:%s:%d:%s' % (L, k, ''.join(map(str, m))), ed.text(),
                                (line(lab.s), line(seg[-1].e)), code))
                if tail_term:
                    break
            # ghoist
            pre = []
            for g in sites:
                p = cx.par.get(id(g))
                if p is None or p.kind != 'block':
                    pre = None; break
                q = next(q for q, y in enumerate(p.ch) if y is g)
                pre.append((p, q))
            if not pre:
                continue
            fall = j > 0 and not terminates(ch[j - 1]) and ch[j - 1].kind not in ('label', 'case')
            if j == 0 and cx.par.get(id(blk)) is not None:
                fall = True   # a label opening a block is entered from above
            cand = list(pre) + ([(blk, j)] if fall else [])
            k = 0
            while all(q - 1 - k >= 0 for p, q in cand) and \
                    len({norm(txt(body, p.ch[q - 1 - k])) for p, q in cand}) == 1 and \
                    all(p.ch[q - 1 - k].kind not in ('label', 'case') for p, q in cand):
                k += 1
            for kk in range(1, min(k, MAXK) + 1):
                segs = [p.ch[q - kk:q] for p, q in cand]
                if not all(movable(body, s) for s in segs):
                    break
                code = '\n'.join(txt(body, x) for x in segs[0])
                if not cx.same(code, [s[0] for s in segs] + [lab]) or not ctx_ok(cx, segs[0], [lab]):
                    continue
                if any(terminates(x) for x in segs[0]):
                    break
                ed = Ed(body)
                for s in segs:
                    ed.rep(s[0].s, s[-1].e, '')
                ed.rep(lab.e, lab.e, '\n' + code)
                out.append(('ghoist:%s:%d' % (L, kk), ed.text(), (line(lab.s), line(lab.s)), code))
    return out


def gen_joinout(cx, line, isvoid):
    out = []
    f = io.StringIO()
    with contextlib.redirect_stdout(f):
        try:
            vs = JO.gen_out(cx.body, cx.root, isvoid) + JO.gen_in(cx.body, cx.root, isvoid)
        except Exception:
            vs = []
    for k, b in vs:
        # the touched line range: first and last differing character
        a = next((q for q, (x, y) in enumerate(zip(cx.body, b)) if x != y), 0)
        e = len(cx.body) - next((q for q, (x, y) in enumerate(zip(cx.body[::-1], b[::-1])) if x != y), 0)
        out.append(('j' + k, b, (line(a), line(max(a, e))), cx.body[a:e]))
    return out


def variants(t, addr, leads=None, disputed=None):
    """[(key, whole-file text, (line lo, line hi), moved code, prio)] for the function at addr"""
    bs, be, isvoid = locate(t, '0x%08X' % addr)
    body = t[bs + 1:be - 1]
    try:
        root = N('block', 0, len(body), ch=Parser(body).stmts(end='\x00'))
    except Exception:
        return []
    base_line = t.count('\n', 0, bs + 1) + 1
    line = lambda off: base_line + body.count('\n', 0, off)
    cx = Ctx(body, root)
    vs = gen_sink(cx, line) + gen_hoist(cx, line) + gen_switch(cx, line) + gen_goto(cx, line) + \
        gen_joinout(cx, line, isvoid)
    seen = {norm(body)}; res = []
    names, llines = leads or (set(), set())
    for key, b, (l0, l1), code in vs:
        nb = norm(b)
        if nb in seen:
            continue
        seen.add(nb)
        hot = sum(1 for ln in (disputed or {}) if l0 - 1 <= ln <= l1 + 1)
        alloc = len(JO.idents(code) & names) + sum(1 for ln in llines if l0 <= ln <= l1)
        prio = (0 if hot else 1, 0 if alloc else 1, -hot, -alloc, len(norm(code)))
        try:
            nt = t[:bs + 1] + reindent(body, b) + t[be - 1:]
        except Exception:
            nt = t[:bs + 1] + b + t[be - 1:]
        res.append((key, nt, (l0, l1), code, prio))
    res.sort(key=lambda v: v[4])
    return res


# ---------------------------------------------------------------- allocator leads
_LEADS = {}


def lead_names(addr):
    """(names, lines) of vc6alloc apply.py's disputes for this function (TC_LEADS = apply.py --json output):
    the named lead/lag units of every dispute and the source lines of their levers / drops"""
    p = os.environ.get('TC_LEADS')
    if not p or not os.path.exists(p):
        return set(), set()
    if not _LEADS:
        for r in json.load(open(p)):
            _LEADS[int(r['addr'], 16)] = r
    r = _LEADS.get(addr)
    if not r:
        return set(), set()
    names, lines = set(), set()
    for d in r.get('disputes') or ():
        for u in (d.get('lead') or {}, d.get('lag') or {}):
            if u.get('name') and u['name'] != 'this':
                names.add(u['name'])
            if u.get('line'):
                lines.add(u['line'])
        for lv in (d.get('levers') or []) + (d.get('drops') or []):
            if lv and isinstance(lv[-1], list):
                lines.update(lv[-1])
    return names, lines


# ---------------------------------------------------------------- sweep
def sweep_fn(unit, addr, lanes, steps=3, show=0, deadline=None):
    a = int(addr, 16); path = R + '/' + unit
    t = open(path, encoding='latin-1').read()
    _, _, ilo, ihi = fnsweep.span(t, a)
    u = unit[4:]
    B = AS.evaluate(u, a, ilo, ihi, t, lanes[0])
    rec = dict(fn=[unit, addr], base=B, steps=[], tried=0)
    if B is None:
        return rec, t
    J = joins(unit, a, None, lanes[0])
    disputed = J['disputed'] if J else {}
    rec['disputed'] = len(disputed)
    names = lead_names(a)
    tried = 0
    for step in range(steps):
        vs = variants(t, a, names, disputed)
        if step == 0:
            rec['n1'] = len(vs)
            rec['kinds'] = dict(collections.Counter(v[0].split(':')[0] for v in vs))
        vs = vs[:MAXV]
        if not vs:
            break
        res = [None] * len(vs)

        def lane(j):
            for k in range(j, len(vs), len(lanes)):
                if deadline and time.time() > deadline:
                    return
                res[k] = AS.evaluate(u, a, ilo, ihi, vs[k][1], lanes[j])
        with ThreadPoolExecutor(len(lanes)) as ex:
            list(ex.map(lane, range(len(lanes))))
        tried += len(vs)
        if show:
            order = sorted(range(len(vs)), key=lambda k: (res[k] is None, tuple(-1 if x is None else x for x in res[k]) if res[k] else ()))
            print('step', step, 'base', B, 'variants', len(vs), flush=True)
            for k in order[:show]:
                print('  ', res[k], vs[k][0], 'L%d-%d' % vs[k][2], 'prio', vs[k][4][:2])
        rec.setdefault('exact', []).extend(vs[k][0] for k, r in enumerate(res) if r and r[6] == 0)
        best = None
        for k, r in enumerate(res):
            if AS.better(r, B) and (best is None or AS.better(r, res[best])):
                best = k
        if best is None:
            break
        rec['steps'].append(dict(label=vs[best][0], lines=vs[best][2], base=B, key=res[best],
                                 hot=vs[best][4][0] == 0, alloc=vs[best][4][1] == 0,
                                 wins=sorted([(vs[k][0], res[k]) for k in range(len(vs)) if AS.better(res[k], B)],
                                             key=lambda kv: tuple(-1 if x is None else x for x in kv[1]))[:6]))
        if show:
            print('STEP', step, vs[best][0], B, '->', res[best], flush=True)
        t = vs[best][1]; B = res[best]
        if B[6] == 0:
            break
    rec['tried'] = tried; rec['final'] = B
    return rec, t


def main():
    a = sys.argv[1:]
    opt = lambda k, d=None: a[a.index(k) + 1] if k in a else d
    normu = lambda u: u if u.startswith(('game/', 'libs/')) else 'game/' + u
    steps = int(opt('--steps', '3'))
    lanes = AS.CF.lanes_env()
    if '--joins' in a or '--sites' in a:
        i = a.index('--joins' if '--joins' in a else '--sites'); unit, addr = normu(a[i + 1]), int(a[i + 2], 16)
        J = joins(unit, addr, None, lanes[0])
        if J is None:
            print('no measurement'); return
        print('TC %08X %s diff=%d img-joins=%d ours-joins=%d disputed=%d' % (addr, J['sym'][:40], J['diff'], len(J['img']), len(J['ours']), len(J['disputed'])))
        if '--joins' in a:
            for side in ('img', 'ours'):
                for t_, ln, mid, n, kind in J[side]:
                    print('  %-4s %6x L%-5s %-5s jmps=%d' % (side, (J['lo'] if side == 'img' else 0) + t_, ln, 'mid' if mid else kind, n))
            for ln in sorted(J['disputed']):
                print('  DISPUTED L%d %s' % (ln, J['disputed'][ln]))
            return
        t = open(R + '/' + unit, encoding='latin-1').read()
        for key, _, (l0, l1), code, prio in variants(t, addr, lead_names(addr), J['disputed']):
            print('%-26s L%d-%d %s %s' % (key, l0, l1, 'HOT' if prio[0] == 0 else '   ', ' '.join(code.split())[:110]))
        return
    if '--fn' in a:
        i = a.index('--fn'); unit, addr = normu(a[i + 1]), a[i + 2]
        rec, text = sweep_fn(unit, addr, lanes, steps=steps, show=int(opt('--show', '8')))
        print(json.dumps({k: v for k, v in rec.items() if k != 'steps'}))
        for s in rec['steps']:
            print('KEPT', s['label'], s['base'], '->', s['key'])
        if '--write' in a and rec['steps']:
            open(R + '/' + unit, 'w', encoding='latin-1').write(text)
        if opt('--out') and rec['steps']:
            open(opt('--out'), 'w', encoding='latin-1').write(text)
        return
    if '--tree' in a:
        i = a.index('--tree'); fj, outd = a[i + 1], a[i + 2]
        maxd = int(opt('--max-diff', '100000')); mind = int(opt('--min-diff', '1'))
        budget = float(opt('--budget', '1e9')); t0 = time.time()
        skip = set(x.upper().replace('0X', '').zfill(8) for x in (opt('--skip', '') or '').split(',') if x)
        only = set(x.upper().replace('0X', '').zfill(8) for x in (opt('--only', '') or '').split(',') if x)
        work = sorted((r['diff'], r['unit'], '0x' + r['addr']) for r in json.load(open(fj))
                      if not r['exact'] and not r.get('claimed') and mind <= r['diff'] <= maxd and r['addr'] != '?')
        os.makedirs(outd, exist_ok=True)
        logp = outd + '/log.jsonl'; done = set()
        if os.path.exists(logp):
            for l in open(logp):
                done.add(tuple(json.loads(l)['fn']))
        for _, unit, addr in work:
            if time.time() - t0 > budget:
                print('BUDGET'); break
            ad = addr[2:].upper()
            if (unit, addr) in done or ad in skip or (only and ad not in only):
                continue
            try:
                rec, text = sweep_fn(unit, addr, lanes, steps=steps, deadline=t0 + budget)
            except Exception as e:
                import traceback; traceback.print_exc()
                rec, text = dict(fn=[unit, addr], error=repr(e)[:300]), None
            if rec.get('steps'):
                open('%s/%s.cpp' % (outd, addr), 'w', encoding='latin-1').write(text)
            print(unit, addr, 'variants', rec.get('n1'), 'tried', rec.get('tried'), 'disputed', rec.get('disputed'),
                  rec.get('base'), '->', rec.get('final'), [s['label'] for s in rec.get('steps', [])],
                  'EXACT' if rec.get('exact') else '', flush=True)
            open(logp, 'a').write(json.dumps(rec) + '\n')
        return
    print(__doc__)


if __name__ == '__main__':
    main()
