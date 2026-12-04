"""lblpad.py UNIT ADDR [--k 1,2,62,63] [--jobs J] [--top N] [--json OUT]: positional label-counter pad screen
(BACKEND 104.38; diagnostic, never source). Run from the repo root under `uv run python` with FE_PFX_BASE set. Before each statement that precedes a string literal in the function, insert `{ if (0) {} }` k times; each
`if` consumes one front-end label number, so every later $SG symbol number moves by k (bucket = number mod 64, §21).
`$L` labels and `$SG` literals share C1's symbol counter, so k = 62/63 act as -2/-1 for buckets. Prints rows per
(line, k), best first; a hit points at one more or one fewer `if` (nested test against `&&`, empty arm, early return,
switch case) before the first shifted literal. Run with FE_SLIM=0: the reduced-unit compile in --batch moves the
counter (give_hints read 530 under slim, 534 in the full compile)."""
import sys, os, re, argparse, json
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.dirname(HERE)); sys.path.insert(0, HERE)
os.environ.setdefault('FE_SLIM', '0')  # slim batch compiles move the $L/$SG counter (BACKEND 104.38)
import perm, rules
ap = argparse.ArgumentParser(); ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('--k', default='1,2,62,63')
ap.add_argument('--jobs', type=int, default=5); ap.add_argument('--json'); ap.add_argument('--top', type=int, default=25)
a = ap.parse_args()
t = open(a.unit, encoding='latin-1').read()
lo = t.index('// ORIGINAL: 0x%s ' % a.addr[2:].upper().zfill(8))
hi = [h for l, h in rules.spans_nonexact(t) if l == lo]; hi = hi[0] if hi else t.find('\n// ORIGINAL: ', lo + 10)
L = t.split('\n'); l0 = t.count('\n', 0, lo); l1 = t.count('\n', 0, hi)
body = [i for i in range(l0, l1) if '{' in L[i]]; start = body[0] + 1 if body else l0
def stmt_start(i):
    j = i
    while j > start:
        p = L[j - 1].split('//')[0].rstrip(); c = L[j].lstrip()
        if (p.endswith((';', '{', '}')) or re.match(r'^\s*(case .*|default|L_\w+|\w+)\s*:\s*$', p)) and not c.startswith(('else', '&&', '||', ')', '?', ':', '<<', '+', '-', '*', '/')):
            return j
        j -= 1
    return None
pos = []
for i in range(start, l1):
    if re.search(r'"[^"]*"', L[i].split('//')[0]):
        s = stmt_start(i)
        if s is not None and s not in pos: pos.append(s)
ks = [int(x) for x in a.k.split(',')]
deck = [('base', t)]
for s in pos:
    for k in ks:
        M = L[:]; M.insert(s, ' ' * (len(L[s]) - len(L[s].lstrip())) + '{ ' + 'if (0) {} ' * k + '}')
        deck.append(('L%d+%d' % (s + 1, k), '\n'.join(M)))
print('positions', len(pos), 'variants', len(deck) - 1, file=sys.stderr)
res = perm.run_deck(a.unit, a.addr, deck, a.jobs)
base = [r for r in res if r[3] == 'base'][0][1]
print('base', base)
for w, d, ex, k in res[:a.top]: print(k, d, ex)
if a.json: json.dump(dict(base=base, all=[(k, d) for _, d, _, k in res]), open(a.json, 'w'))
