#!/usr/bin/env python3
"""condshape.py <unit> <0xADDR> <outdir> [--kinds K,..] [--all-only]

Condition-shape variant generator (mt r70, after BACKEND §134): spellings that VC6 folds to the same test but that
reach the back end as different IL trees, so they can move the allocation. Per site and kind, one variant
(<outdir>/<kind>_<n>_L<line>.cpp), plus one variant per kind with every site of that kind rewritten
(<kind>_all.cpp); index in <outdir>/index.tsv.

  eq0    `(E & K) == 0`  <-> `!(E & K)`          (both directions; ne0: `(E & K) != 0` <-> `(E & K)` in a condition)
  dm     `!(A || B)` -> `!A && !B` and `!(A && B)` -> `!A || !B` (De Morgan, outermost operator only)
  dmr    `!A && !B` -> `!(A || B)` (two-operand chains only)

Screen with fe (FE_SLIM=0); run the *_all variants first: a kind whose all-variant compiles to the same rows
as the base never changes the IL in that function."""
import argparse, os, re, sys
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import macmaskscan as mm  # noqa: E402


def match_paren(t, i):
    """index after the ')' matching t[i] == '('"""
    d = 0
    for j in range(i, len(t)):
        if t[j] == '(':
            d += 1
        elif t[j] == ')':
            d -= 1
            if d == 0:
                return j + 1
    return -1


def split_top(s, op):
    """split s at top-level occurrences of op ('||' or '&&')"""
    parts, d, k = [], 0, 0
    i = 0
    while i < len(s):
        c = s[i]
        if c in '([':
            d += 1
        elif c in ')]':
            d -= 1
        elif d == 0 and s.startswith(op, i):
            parts.append(s[k:i])
            k = i + 2
            i += 2
            continue
        i += 1
    parts.append(s[k:])
    return [p.strip() for p in parts]


def cond_ctx(t, a, b):
    """t[a:b] is a condition operand (not an arithmetic value): preceded by ( && || ! ? or if/while,
    followed by ) && || or ?"""
    p, q = t[:a].rstrip(), t[b:].lstrip()
    if re.search(r'\b(if|while)\s*\($', p) or re.search(r'\b(if|while)$', p):
        return True
    if p.endswith('(') and re.search(r'[\w\]]\s*\($', p):
        return False      # a call argument
    return p.endswith(('(', '&&', '||', '!', '?')) and q[:2] in (')', '&&', '||') or q[:1] in (')', '?') and p.endswith(('&&', '||', '!', '?'))


def top_amps(s):
    """number of top-level binary `&` in s"""
    d, n = 0, 0
    for i, c in enumerate(s):
        if c in '([':
            d += 1
        elif c in ')]':
            d -= 1
        elif c == '&' and d == 0 and s[:i].strip() and s[:i].rstrip()[-1] not in '(,=!&|':
            n += 1
    return n


def neg(x):
    x = x.strip()
    if x.startswith('!') and not x.startswith('!='):
        inner = x[1:].strip()
        if inner.startswith('(') and match_paren(inner, 0) == len(inner):
            return inner[1:-1].strip() if not re.search(r'\|\||&&|\?', inner[1:-1]) else inner
        return inner
    if re.fullmatch(r'[\w.\[\]>-]+(\([^()]*\))?', x.replace('->', '>')) or (x.startswith('(') and match_paren(x, 0) == len(x)):
        return '!' + x
    return '!(' + x + ')'


def sites(clean, lo):
    out = []
    # eq0 / ne0
    for m in re.finditer(r'\((\s*[^()]*?&\s*[^()&|]+?)\)\s*(==|!=)\s*0\b', clean):
        if ',' in m.group(1) or top_amps(m.group(1)) != 1 or not cond_ctx(clean, m.start(), m.end()):
            continue
        out.append(('eq0' if m.group(2) == '==' else 'ne0', m.start(), m.end(),
                    ('!(%s)' if m.group(2) == '==' else '(%s)') % m.group(1).strip()))
    for m in re.finditer(r'!\s*\(', clean):
        i = clean.index('(', m.start())
        j = match_paren(clean, i)
        if j < 0 or re.match(r'\s*[=!<>]', clean[j:]):
            continue
        inner = clean[i + 1:j - 1]
        if re.search(r'&&|\|\||\?', inner) or top_amps(inner) != 1:
            continue
        out.append(('eq0', m.start(), j, '((%s) == 0)' % inner.strip()))
    # De Morgan on !( ... )
    for m in re.finditer(r'!\s*\(', clean):
        i = clean.index('(', m.start())
        j = match_paren(clean, i)
        if j < 0:
            continue
        inner = clean[i + 1:j - 1]
        for op, nop in (('||', '&&'), ('&&', '||')):
            ps = split_top(inner, op)
            if len(ps) >= 2 and '\n' not in inner[:0]:
                out.append(('dm', m.start(), j, '(' + (' %s ' % nop).join(neg(p) for p in ps) + ')'))
                break
    # reverse De Morgan: `!X && !Y` two simple operands
    OP = r'(\([^()]*(?:\([^()]*\)[^()]*)*\)|[A-Za-z_]\w*(?:(?:\.|->)\w+|\[[^\[\]]*\])*(?:\([^()]*\))?)(?![\w(\[.]|->)'
    for m in re.finditer(r'(?<![\w)\]])!\s*' + OP + r'\s*&&\s*!\s*' + OP, clean):
        a, b = m.group(1), m.group(2)
        out.append(('dmr', m.start(), m.end(), '!(%s || %s)' % (a, b)))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit')
    ap.add_argument('addr')
    ap.add_argument('out')
    ap.add_argument('--kinds', default='eq0,ne0,dm,dmr')
    ap.add_argument('--all-only', action='store_true')
    a = ap.parse_args()
    kinds = set(a.kinds.split(','))
    path = os.path.join(mm.R, a.unit)
    text = open(path, encoding='latin-1').read()
    want = int(a.addr, 16)
    m = next(m for m in mm.MARK.finditer(text) if int(m.group(1), 16) == want)
    lo, hi = mm.body_of(text, m.end())
    body = text[lo:hi]
    clean = re.sub(r'//[^\n]*', lambda q: ' ' * len(q.group(0)), body)
    clean = re.sub(r'/\*.*?\*/', lambda q: re.sub(r'[^\n]', ' ', q.group(0)), clean, flags=re.S)
    clean = re.sub(r'"(?:\\.|[^"\\])*"', lambda q: '"' + ' ' * (len(q.group(0)) - 2) + '"', clean)
    os.makedirs(a.out, exist_ok=True)
    # a site whose text holds a string literal or comment (blanked in `clean`) is skipped: the rewrite is built
    # from the blanked text
    ss = [s for s in sites(clean, lo) if s[0] in kinds and body[s[1]:s[2]] == clean[s[1]:s[2]]]
    idx = []

    def apply(sel):
        t = body
        for k, s, e, new in sorted(sel, key=lambda x: -x[1]):
            t = t[:s] + new + t[e:]
        return text[:lo] + t + text[hi:]
    for kind in sorted(kinds):
        sel = [s for s in ss if s[0] == kind]
        # drop overlapping sites (keep the first)
        keep, last = [], -1
        for s in sorted(sel, key=lambda x: x[1]):
            if s[1] >= last:
                keep.append(s)
                last = s[2]
        if keep:
            open(os.path.join(a.out, '%s_all.cpp' % kind), 'w', encoding='latin-1').write(apply(keep))
            idx.append(('%s_all' % kind, 0, '%d sites' % len(keep), ''))
        if a.all_only:
            continue
        for n, s in enumerate(keep):
            line = text.count('\n', 0, lo + s[1]) + 1
            tag = '%s_%03d_L%d' % (kind, n, line)
            open(os.path.join(a.out, tag + '.cpp'), 'w', encoding='latin-1').write(apply([s]))
            idx.append((tag, line, re.sub(r'\s+', ' ', body[s[1]:s[2]]), s[3]))
    with open(os.path.join(a.out, 'index.tsv'), 'w') as f:
        for r in idx:
            f.write('%s\t%s\t%s\t%s\n' % r)
    print('%d variants -> %s' % (len(idx), a.out))


if __name__ == '__main__':
    main()
