#!/usr/bin/env python3
"""cfsplit.py UNIT ADDR [--grep RE] [--max N] [--jobs J] [--json OUT]: single-site code-identical control-flow
respellings inside one function, measured with fe through perm.run_deck (W7p's lever, batch 222: a guard spelled
differently changes how a long-lived variable's web is split; BACKEND 104.36). Run from the repo root under
`uv run python`, with FE_PFX_BASE/FE_JOBS set to your lanes. A screen: confirm with `recover measure`.
Rewrites, each at one `if` site:
  and   `if (A && B) S`            -> `if (A) { if (B) S }`          (no else)
  and2  `if (A && B && C) S`       -> `if (A && B) { if (C) S }`     (split at the last top-level &&)
  nott  `if (!X) S` (no else)      -> `if (X) { } else S`
  orr   `if (A || B) { continue; }` / return / break -> two ifs with the same jump
  mv    `[T ]X = E; if (A && B) S`, A without X -> `[T X;] if (A) { X = E; if (B) S } else { X = E; }`
Sites with an else are skipped. The span is the ORIGINAL marker up to the next one.
--grep keeps sites whose condition matches RE. Prints rows per variant, best first."""
import sys, os, re, argparse
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.dirname(HERE))
os.environ.setdefault('FE_SLIM', '0')  # slim batch compiles move the $L/$SG counter (BACKEND 104.38)
import rules, perm, json

def top_split(c, op):
    d = 0; out = []; last = 0; i = 0
    while i < len(c):
        ch = c[i]
        if ch in '([': d += 1
        elif ch in ')]': d -= 1
        elif d == 0 and c.startswith(op, i):
            out.append(c[last:i]); last = i + len(op); i += len(op); continue
        elif d == 0 and ch == '?': return None
        i += 1
    out.append(c[last:]); return out if len(out) > 1 else None

def body_end(t, mt, i):
    """i at the first char of the statement after `if (...)`; returns end index (exclusive)"""
    i = rules.skipws(mt, i)
    if mt[i] == '{': return rules.match(mt, i, '{', '}') + 1
    if mt.startswith('if', i): return None
    j = mt.find(';', i); return j + 1

def sites(t, lo, hi, grep):
    mt = rules.mask(t)
    for m in re.finditer(r'\bif\s*\(', mt[lo:hi]):
        s = lo + m.start(); p = lo + m.end() - 1
        q = rules.match(mt, p, '(', ')')
        if q < 0: continue
        cond = t[p + 1:q]
        if '\n' in mt[s - 200 if s > 200 else 0:s].rsplit('\n', 1)[-1].replace(' ', '').replace('\t', '').replace('else', ''): continue
        e = body_end(t, mt, q + 1)
        if not e: continue
        k = rules.skipws(mt, e)
        if mt.startswith('else', k): continue
        if grep and not re.search(grep, cond): continue
        body = t[rules.skipws(mt, q + 1):e]
        ind = t[t.rfind('\n', 0, s) + 1:s]
        a = top_split(cond, '&&'); o = top_split(cond, '||')
        if a:
            yield s, e, 'if (%s) {\n%s    if (%s) %s\n%s}' % (a[0].strip(), ind, ' && '.join(x.strip() for x in a[1:]), body, ind), 'and'
            if len(a) > 2:
                yield s, e, 'if (%s) {\n%s    if (%s) %s\n%s}' % (' && '.join(x.strip() for x in a[:-1]), ind, a[-1].strip(), body, ind), 'and2'
        if o and re.match(r'\{\s*(continue|break|return[^;]*);\s*\}$', body.strip()):
            yield s, e, '\n'.join(('%sif (%s) %s' % ('' if i == 0 else ind, x.strip(), body)) for i, x in enumerate(o)), 'orr'
        # mv: `[T ]X = E;` right before `if (A && B) S`, A without X -> `[T X;] if (A) { X = E; if (B) S } else X = E;`
        ls = t.rfind('\n', 0, s); ps = t.rfind('\n', 0, ls)
        prev = t[ps + 1:ls]
        mm = re.match(r'^(\s*)((?:const\s+)?[\w:<>\s\*&]+?\s+)?(\w+)\s*=\s*([^;=][^;]*);\s*$', prev)
        if a and mm and not re.search(r'\b%s\b' % mm.group(3), a[0]) and '(' not in (mm.group(2) or ''):
            T_, X, E = (mm.group(2) or '').strip(), mm.group(3), mm.group(4).strip()
            T_ = T_.replace('const ', '').strip()
            decl = ('%s %s;\n%s' % (T_, X, ind)) if T_ else ''
            rep = '%sif (%s) {\n%s    %s = %s;\n%s    if (%s) %s\n%s} else {\n%s    %s = %s;\n%s}' % (
                decl, a[0].strip(), ind, X, E, ind, ' && '.join(x.strip() for x in a[1:]), body, ind, ind, X, E, ind)
            yield ps + 1 + len(mm.group(1)), e, rep, 'mv'
        c = cond.strip()
        if c.startswith('!') and not top_split(c, '&&') and not top_split(c, '||'):
            yield s, e, 'if (%s) {\n%s} else %s' % (c[1:].strip(), ind, body), 'nott'

def main():
    ap = argparse.ArgumentParser(); ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('--grep')
    ap.add_argument('--max', type=int, default=400); ap.add_argument('--jobs', type=int, default=int(os.environ.get('FE_JOBS', '5')))
    ap.add_argument('--top', type=int, default=15); ap.add_argument('--json')
    a = ap.parse_args()
    t = open(a.unit, encoding='latin-1').read()
    lo = t.index('// ORIGINAL: 0x%s ' % a.addr[2:].upper().zfill(8))
    hi = [h for l, h in rules.spans_nonexact(t) if l == lo]
    hi = hi[0] if hi else t.find('\n// ORIGINAL: ', lo + 10)
    deck = [('base', t)]
    for s, e, rep, kind in sites(t, lo, hi, a.grep):
        line = t.count('\n', 0, s) + 1
        deck.append(('%s@L%d' % (kind, line), t[:s] + rep + t[e:]))
        if len(deck) > a.max: break
    print('variants', len(deck) - 1, file=sys.stderr)
    res = perm.run_deck(a.unit, a.addr, deck, a.jobs)
    base = [r for r in res if r[3] == 'base'][0][1]
    print('base', base)
    for w, dd, ex, key in res[:a.top]: print(key, dd, ex)
    below = [(k, d, ex) for _, d, ex, k in res if d < base]
    print('below base:', below)
    if a.json:
        json.dump(dict(unit=a.unit, addr=a.addr, base=base, n=len(deck) - 1, below=below,
                       all=[(k, d) for _, d, _, k in res]), open(a.json, 'w'))
if __name__ == '__main__':
    main()
