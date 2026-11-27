#!/usr/bin/env python3
"""shapes.py: two measured shapes as search.py generators (r88e, 2026-11-27).

  swcase   a switch followed by statements S and a label L that its cases jump to (`goto L` skips S), or a
           switch followed by S alone: S written in every case that breaks out of the switch (and at a falling
           end, and in an added `default:` when the switch has none), each `goto L` becomes `break`, S and L go.
           A label M inside the switch whose statements end in `goto L` / `break` is first written out at its
           goto sites (M removed). Variants per site: `raw` (only the above), `st` (each case list's
           `if (C) { A break; } B break;` -> `if (C) { A } else { B } break;`), `stf` (st, with every flippable
           comparison negated and its arms swapped; `stfn` only the `!=` ones). Buffer::find_line_break_l 0x005DC410 (d83a232632): the Mac
           twin's per-case `next_slot = field_514_` form gives the image's `this` in edi and segment at [ebp-4].
  latch1   `if (C) <jump>;` as the last statement of a loop body -> `if ((C && 1) != 0) <jump>;` (and `|| 0`):
           VC6 evaluates the folded boolean and lays the test `test; je top; jmp exit` instead of
           `jne exit; jmp top` (Net::session_picker_dialog 0x00631050, 2c70224739). A stand-in: the rewrite
           carries its `// WORKAROUND(decl)` line.

Both are behaviour-preserving by construction (names in S must bind to the same declarations at every copy;
a `goto L` becomes `break` only when the switch is its innermost breakable statement)."""
import os, re, sys
H = os.path.dirname(os.path.abspath(__file__))
A_ = os.path.dirname(H)
sys.path.insert(0, A_)
from armwo import Parser, N, walk, terminates, locate, Ed, txt, reindent, norm, children_of, negate, tokenize
import joinout as JO
import tailcopy as TC


def _parse(body):
    return N('block', 0, len(body), ch=Parser(body).stmts(end='\x00'))


def _find_switch(root, s):
    for n in walk(root):
        if n.kind == 'loop' and n.lk == 'switch' and n.s == s:
            return n
    return None


def _brk_is(n, sw, par):
    return JO.ctx(n, par)[1] is sw


def _gotos(root, L):
    return [g for g in walk(root) if g.kind == 'simple' and g.sk == 'goto' and g.target == L]


def _inside(n, sw):
    return sw.body.s <= n.s and n.e <= sw.body.e


def _inline_labels(body, root, sw, L):
    """labels M in the switch whose run ends in `goto L` / `break`, written out at their (in-switch) goto sites"""
    par = JO.index(root)
    D = JO.decls(body, root, par)
    ed = Ed(body)
    done = False
    for blk in [n for n in walk(sw.body) if n.kind == 'block']:
        for q, lab in enumerate(blk.ch):
            if lab.kind != 'label' or lab.name == L:
                continue
            run = []
            ok = False
            for x in blk.ch[q + 1:]:
                if x.kind != 'simple' or x.sk in ('return', 'continue'):
                    break
                run.append(x)
                if x.sk == 'goto' and x.target == L or x.sk == 'break':
                    ok = True
                    break
                if x.sk == 'goto' or TC.is_decl(body, x) or '"' in txt(body, x):
                    break
            if not ok:
                continue
            sites = _gotos(root, lab.name)
            if not sites or not all(_inside(g, sw) and _brk_is(g, sw, par) for g in sites):
                continue
            code = '\n'.join(txt(body, x) for x in run)
            if not JO.same_bindings(code, sites + [run[0]], D, par, body):
                continue
            for g in sites:
                ed.rep(g.s, g.e, '{\n%s\n}' % code if par.get(id(g)) is None or par[id(g)].kind != 'block' else code)
            ed.rep(lab.s, lab.e, '')
            done = True
    return ed.text() if done else body


def _sink(body, root, sw, seg, L):
    """step B on the current body: S before every break of sw, goto L -> break, default added"""
    par = JO.index(root)
    D = JO.decls(body, root, par)
    code = '\n'.join(txt(body, x) for x in seg)
    brk = TC.switch_breaks(sw)
    gts = _gotos(root, L) if L else []
    if L and not all(_inside(g, sw) and _brk_is(g, sw, par) for g in gts):
        return None
    if not JO.same_bindings(code, brk + gts + [seg[0]], D, par, body):
        return None
    if not TC.ctx_ok(TC.Ctx(body, root), seg, brk + gts):
        return None
    ed = Ed(body)
    for b in brk:
        inl = par.get(id(b)) is not None and par[id(b)].kind == 'block'
        ed.rep(b.s, b.e, ('%s\nbreak;' if inl else '{\n%s\nbreak;\n}') % code)
    for g in gts:
        ed.rep(g.s, g.e, 'break;')
    sb = sw.body.ch
    falls = bool(sb) and not terminates(sb[-1])
    tail = ''
    if falls:
        tail += '%s\nbreak;\n' % code
    if not TC.has_default(body, sw):
        tail += 'default:\n%s\nbreak;\n' % code
    if tail:
        ed.rep(sw.body.e - 1, sw.body.e - 1, tail)
    lab_end = seg[-1].e
    ed.rep(seg[0].s, lab_end, '')
    return ed.text()


def _structure(body, root, sw, flip):
    """`if (C) { A break; } B break;` -> `if (C) { A } else { B } break;` in every case list of sw"""
    ed = Ed(body)
    ch = sw.body.ch
    n_ = 0
    for p, n in enumerate(ch):
        if n.kind != 'if' or n.el is not None or n.th.kind != 'block' or not n.th.ch:
            continue
        lb = n.th.ch[-1]
        if lb.kind != 'simple' or lb.sk != 'break':
            continue
        q = p + 1
        while q < len(ch) and ch[q].kind not in ('case', 'label') and not terminates(ch[q]):
            q += 1
        if q >= len(ch) or ch[q].kind != 'simple' or ch[q].sk != 'break':
            continue
        A = n.th.ch[:-1]
        B = ch[p + 1:q]
        atxt = '\n'.join(txt(body, x) for x in A)
        btxt = '\n'.join(txt(body, x) for x in B)
        c = body[n.cond[0]:n.cond[1]].strip()
        nc = negate(c)
        if flip and B and A and not nc.startswith('!') and (flip == 'all' or re.search(r'!=', c)):
            rep = 'if (%s) {\n%s\n} else {\n%s\n}' % (nc, btxt, atxt)
        elif B:
            rep = 'if (%s) {\n%s\n} else {\n%s\n}' % (c, atxt, btxt)
        else:
            rep = 'if (%s) {\n%s\n}' % (c, atxt)
        ed.rep(n.s, (B[-1].e if B else n.e), rep)
        n_ += 1
    return ed.text() if n_ else None


def swcase_bodies(body):
    """[(label, new body)]"""
    root = _parse(body)
    out = []
    for blk in [n for n in walk(root) if n.kind == 'block']:
        ch = blk.ch
        for i, sw in enumerate(ch):
            if sw.kind != 'loop' or sw.lk != 'switch' or sw.body.kind != 'block':
                continue
            opts = []
            # S then a label the switch jumps to
            j = i + 1
            while j < len(ch) and j - i <= 4 and ch[j].kind == 'simple' and ch[j].sk == 'expr':
                j += 1
            if i + 1 < j < len(ch) and ch[j].kind == 'label':
                L = ch[j].name
                gts = _gotos(root, L)
                if gts and all(_inside(g, sw) for g in gts):
                    opts.append((ch[i + 1:j], L, ch[j]))
            # S alone (k = 1..3)
            for k in (1, 2, 3):
                seg = ch[i + 1:i + 1 + k]
                if len(seg) < k or not all(x.kind == 'simple' and x.sk == 'expr' for x in seg):
                    break
                opts.append((seg, None, None))
            for seg, L, lab in opts:
                if not TC.movable(body, seg):
                    continue
                b1 = body
                if L:
                    b1 = _inline_labels(body, root, sw, L)
                r1 = _parse(b1) if b1 is not body else root
                sw1 = _find_switch(r1, sw.s)
                if sw1 is None:
                    continue
                # re-find seg / label in r1 (positions after the switch shifted by the inline edits)
                par1 = JO.index(r1)
                blk1 = par1.get(id(sw1))
                if blk1 is None or blk1.kind != 'block':
                    continue
                i1 = next(q for q, x in enumerate(blk1.ch) if x is sw1)
                seg1 = blk1.ch[i1 + 1:i1 + 1 + len(seg)]
                if [norm(txt(b1, x)) for x in seg1] != [norm(txt(body, x)) for x in seg]:
                    continue
                b2 = _sink_label(b1, r1, sw1, seg1, L) if L else _sink(b1, r1, sw1, seg1, None)
                if b2 is None:
                    continue
                tag = 'swcase:L%d:%s:k%d' % (body.count('\n', 0, sw.s) + 1, L or '-', len(seg))
                out.append((tag + ':raw', b2))
                r2 = _parse(b2)
                sw2 = _find_switch(r2, sw.s)
                for flip, suf in ((None, 'st'), ('all', 'stf'), ('ne', 'stfn')):
                    b3 = _structure(b2, r2, sw2, flip) if sw2 else None
                    if b3 and all(norm(b3) != norm(x) for _, x in out):
                        out.append((tag + ':' + suf, b3))
    return out


def _sink_label(body, root, sw, seg, L):
    b = _sink(body, root, sw, seg, L)
    if b is None:
        return None
    # remove the label (the seg removal in _sink ended at seg[-1].e; the label follows)
    r = _parse(b)
    for n in walk(r):
        if n.kind == 'label' and n.name == L:
            if _gotos(r, L):
                return None
            return b[:n.s] + b[n.e:]
    return None


def latch_bodies(body):
    root = _parse(body)
    out = []
    for lp in walk(root):
        if lp.kind != 'loop' or lp.lk == 'switch' or lp.body.kind != 'block' or not lp.body.ch:
            continue
        n = lp.body.ch[-1]
        if n.kind != 'if' or n.el is not None:
            continue
        th = n.th
        if th.kind == 'block' and len(th.ch) == 1:
            th = th.ch[0]
        if th.kind != 'simple' or th.sk not in ('goto', 'break', 'return', 'continue'):
            continue
        c = body[n.cond[0]:n.cond[1]].strip()
        if re.search(r'&&\s*1\b|\|\|\s*0\b', c):
            continue
        low = bool(re.search(r'\|\||\?|[^=!<>]=[^=]', c))
        cc = '(%s)' % c if low else c
        ln = body.count('\n', 0, n.s) + 1
        ls = body.rfind('\n', 0, n.s) + 1
        ind = body[ls:n.s] if not body[ls:n.s].strip() else ''
        for op in ('&& 1', '|| 0'):
            note = ('// WORKAROUND(decl): folded constant-operand latch test (`%s`); VC6 lays the folded boolean '
                    '`test; je top; jmp exit` (search.py latch1, as session_picker_dialog 0x00631050)\n%s' % (op, ind))
            nb = body[:n.s] + note + 'if ((%s %s) != 0)' % (cc, op) + body[n.cond[1] + 1:]
            out.append(('latch1:%s@L%d' % (op.replace(' ', ''), ln), nb))
    return out


def variants(t, addr, which=('swcase', 'latch1')):
    """[(gen, label, whole-file text)]"""
    bs, be, isvoid = locate(t, '0x%08X' % addr)
    body = t[bs + 1:be - 1]
    out = []
    for g, f in (('swcase', swcase_bodies), ('latch1', latch_bodies)):
        if g not in which:
            continue
        try:
            vs = f(body)
        except Exception:
            vs = []
        for lab, nb in vs:
            if norm(nb) == norm(body):
                continue
            try:
                nt = t[:bs + 1] + reindent(body, nb) + t[be - 1:]
            except Exception:
                nt = t[:bs + 1] + nb + t[be - 1:]
            out.append((g, lab, nt))
    return out


if __name__ == '__main__':
    import difflib
    t = open(sys.argv[1], encoding='latin-1').read()
    for g, lab, nt in variants(t, int(sys.argv[2], 16)):
        print('=====', g, lab)
        if '-v' in sys.argv:
            print(''.join(difflib.unified_diff(t.splitlines(True), nt.splitlines(True), n=1)))
