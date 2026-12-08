#!/usr/bin/env python3
"""masksplit.py <unit> <0xADDR> <outdir> [--max-bits N] [--merge] [--lines LO-HI]

Variant generator for the bit-test shape lever (BACKEND §134 / mt r70): VC6 folds `(x & A) || (x & B)` into one
`test x,A|B`, but the IL shape before the fold is an allocation input. For every boolean-context test
`(E & K)` in the function body (E an lvalue chain, K a constant with 2..N set bits; contexts `!(E & K)`,
`(E & K) == 0`, `(E & K) != 0`, `if ((E & K))`, an `&&`/`||` operand) write one variant per site and bit order:

  split-lo / split-hi   the bits as separate tests, lowest / highest first
                        (`!(E & K)` -> `(!(E & b1) && !(E & b2))`, `(E & K)` -> `((E & b1) || (E & b2))`,
                        `== 0` / `!= 0` keep their comparison per bit)
With --merge also the inverse: `(E & A) || (E & B)` / `!(E & A) && !(E & B)` on the same E -> one combined test.
Writes <outdir>/<tag>.cpp per variant and <outdir>/index.tsv (tag, line, before, after). Screen with fe
(FE_SLIM=0), then rungs; relchk/argchk any landing."""
import argparse, os, re, sys
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import macmaskscan as mm  # noqa: E402

LV = r'[A-Za-z_]\w*(?:\s*(?:\.|->)\s*\w+|\s*\[(?:[^\[\]]|\[[^\[\]]*\])*\]|\s*\([^()]*\)(?=\s*(?:->|\.)))*'
SITE = re.compile(r'(?P<neg>!\s*)?\(\s*(?P<e>' + LV + r')\s*&\s*(?P<k>\((?:[^()]|\([^()]*\))*\)|[A-Za-z_0-9]\w*)\s*\)'
                  r'(?P<cmp>\s*[!=]=\s*0\b)?')
MERGE = re.compile(r'(?P<n1>!\s*)?\(\s*(?P<e1>' + LV + r')\s*&\s*(?P<k1>[A-Za-z_0-9]\w*)\s*\)\s*(?P<op>\|\||&&)\s*'
                   r'(?P<n2>!\s*)?\(\s*(?P<e2>' + LV + r')\s*&\s*(?P<k2>[A-Za-z_0-9]\w*)\s*\)')


def boolean_ctx(t, a, b):
    """the test is a condition: preceded by ( && || ! ? : (not a call/shift/arithmetic operand), followed by
    ) && || or ?"""
    p = t[:a].rstrip()
    q = t[b:].lstrip()
    before = p.endswith(('(', '&&', '||', '!', '?', ':')) or bool(re.search(r'\b(if|while)$', p))
    if p.endswith('(') and re.search(r'(<<|>>|[-+*/%^=,]|\w)\s*\($', p) and not re.search(r'\b(if|while)\s*\($', p):
        before = False
    if re.search(r'\b(if|while)$', p):
        return True
    return before and q[:1] in (')', '&', '|', '?') and not re.match(r'[&|](?![&|])', q)


def bits(v):
    return [1 << i for i in range(32) if v >> i & 1]


def hexs(b):
    return '0x%X' % b if b > 9 else str(b)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit')
    ap.add_argument('addr')
    ap.add_argument('out')
    ap.add_argument('--max-bits', type=int, default=4)
    ap.add_argument('--merge', action='store_true')
    ap.add_argument('--lines')
    a = ap.parse_args()
    path = os.path.join(mm.R, a.unit)
    text = open(path, encoding='latin-1').read()
    want = int(a.addr, 16)
    m = next(m for m in mm.MARK.finditer(text) if int(m.group(1), 16) == want)
    lo, hi = mm.body_of(text, m.end())
    consts = mm.load_consts()
    llo, lhi = (int(x) for x in a.lines.split('-')) if a.lines else (0, 1 << 30)
    os.makedirs(a.out, exist_ok=True)
    idx = []
    body = text[lo:hi]
    clean = re.sub(r'//[^\n]*', lambda q: ' ' * len(q.group(0)), body)
    n = 0
    for s in SITE.finditer(clean):
        k = s.group('k')
        v = mm.const_eval(k.strip('()') if k.startswith('(') else k, lambda q: consts.get(q))
        if v is None or not 2 <= len(bits(v)) <= a.max_bits:
            continue
        line = text.count('\n', 0, lo + s.start()) + 1
        if not llo <= line <= lhi or not boolean_ctx(clean, s.start(), s.end()):
            continue
        e = re.sub(r'\s+', ' ', s.group('e')).strip()
        neg, cmp = bool(s.group('neg')), (s.group('cmp') or '').strip()
        for order in ('lo', 'hi'):
            bs = bits(v) if order == 'lo' else bits(v)[::-1]
            if cmp.startswith('=='):
                new = '(' + ' && '.join('(%s & %s) == 0' % (e, hexs(b)) for b in bs) + ')'
                new = ('!' + new) if neg else new
            elif cmp.startswith('!='):
                new = '(' + ' || '.join('(%s & %s) != 0' % (e, hexs(b)) for b in bs) + ')'
                new = ('!' + new) if neg else new
            elif neg:
                new = '(' + ' && '.join('!(%s & %s)' % (e, hexs(b)) for b in bs) + ')'
            else:
                new = '(' + ' || '.join('(%s & %s)' % (e, hexs(b)) for b in bs) + ')'
            n += 1
            tag = 's%03d_L%d_%s' % (n, line, order)
            out = text[:lo + s.start()] + new + text[lo + s.end():]
            open(os.path.join(a.out, tag + '.cpp'), 'w', encoding='latin-1').write(out)
            idx.append((tag, line, text[lo + s.start():lo + s.end()].replace('\n', ' '), new))
    if a.merge:
        for s in MERGE.finditer(clean):
            e1, e2 = (re.sub(r'\s+', '', s.group(x)) for x in ('e1', 'e2'))
            n1, n2, op = bool(s.group('n1')), bool(s.group('n2')), s.group('op')
            if e1 != e2 or n1 != n2 or (op == '&&') != n1:
                continue
            k1 = mm.const_eval(s.group('k1'), lambda q: consts.get(q))
            k2 = mm.const_eval(s.group('k2'), lambda q: consts.get(q))
            if k1 is None or k2 is None:
                continue
            line = text.count('\n', 0, lo + s.start()) + 1
            if not llo <= line <= lhi:
                continue
            e = re.sub(r'\s+', ' ', s.group('e1')).strip()
            new = '%s(%s & (%s | %s))' % ('!' if n1 else '', e, s.group('k1'), s.group('k2'))
            n += 1
            tag = 'm%03d_L%d' % (n, line)
            out = text[:lo + s.start()] + new + text[lo + s.end():]
            open(os.path.join(a.out, tag + '.cpp'), 'w', encoding='latin-1').write(out)
            idx.append((tag, line, text[lo + s.start():lo + s.end()].replace('\n', ' '), new))
    with open(os.path.join(a.out, 'index.tsv'), 'w') as f:
        for r in idx:
            f.write('%s\t%d\t%s\t%s\n' % r)
    print('%d variants -> %s' % (len(idx), a.out))


if __name__ == '__main__':
    main()
