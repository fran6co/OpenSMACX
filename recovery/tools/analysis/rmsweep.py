#!/usr/bin/env python3
"""rmsweep.py <unit> <0xADDR> --win LO-HI[,LO-HI..] [--lanes 22-25,34-38] [--max N] [--json OUT]

Diagnostic removal sweep (so r92, BACKEND "(next) so"): every simple statement of one function (an expression
statement ending in `;` outside a declaration, not a return/break/continue, not the lone body of an unbraced
if/else/for/while) is deleted alone, and fe.py --batch measures each variant's rows inside the image windows
(--win, image addresses) and in total. The removals are not candidates: they change behaviour. They locate the
statements whose existence decides a residual site, which a vc6trace dump of the hit then explains (base_terraform:
removing the solar `value += farm ? -1 : 1` drops `_food_want`'s priority 6 -> 2 through one const -2 candidate;
on_left_click: removing the case-4 `report_selection_ = selected` lifts `_id` 24 -> 25 into `_selected`'s pass).

Output: base first, then every variant whose window rows differ from the base, sorted by the window total, as
`W <win rows..> <total> <exact> | L<fn line> <statement>` (fn line = 0 at the function header). FE_SLIM is
forced to 0 (whole-unit context). Lanes are fe compiler prefixes; keep them to your own lanes."""
import sys, os, re, json, argparse, subprocess
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
FE = os.path.join(ROOT, 'recovery', 'tools', 'fe.py')
SKIP_START = ('//', 'return', 'break', 'continue', 'case ', 'default')
DECL = re.compile(r'^(const\s+)?(unsigned\s+|signed\s+)?(int|char|short|long|bool|float|double|uint\d+_t|int\d+_t|'
                  r'DWORD|BOOL|RECT|[A-Z]\w*\s*\*|\w+\s+\*?\w+\s*(=|;|\[))')


def lanes(spec):
    out = []
    for part in spec.split(','):
        a, _, b = part.partition('-')
        out += list(range(int(a), int(b or a) + 1))
    return out


def function_span(src, addr):
    m = re.search(r'// ORIGINAL: 0x%08X ' % addr, src, re.I)
    if not m:
        raise SystemExit('no ORIGINAL marker for 0x%08X' % addr)
    # the header: the first column-0 line after the marker that is not a comment (it may wrap); the body
    # starts at the first `{` after it and ends at the first column-0 `}`
    h = re.search(r'^[^\s/#}\n]', src[m.end():], re.M)
    a = m.end() + h.start()
    b = src.index('\n}\n', src.index('{', a))
    return a, b


def candidates(lines):
    out = []
    for i, l in enumerate(lines):
        t = l.strip()
        if not t.endswith(';') or t.startswith(SKIP_START) or t.count('(') != t.count(')'):
            continue
        if re.match(r'^(if|else|for|while|switch|do)\b', t) or DECL.match(t):
            continue
        p = lines[i - 1].strip() if i else ''
        if p.startswith(('if', 'else', 'for', 'while', '} else')) and not p.endswith(('{', ';', '}')):
            continue
        if p.endswith((',', '(', '&&', '||', '?', ':', '+', '-', '=', '|', '&')):
            continue
        out.append(i)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit'); ap.add_argument('addr')
    ap.add_argument('--win', required=True, help='image windows LO-HI[,LO-HI..] (hex)')
    ap.add_argument('--lanes', default='22-25,34-38')
    ap.add_argument('--max', type=int, default=0, help='at most N statements (0 = all)')
    ap.add_argument('--json')
    a = ap.parse_args()
    addr = int(a.addr, 16)
    path = os.path.join(ROOT, a.unit)
    src = open(path, encoding='latin-1').read()
    s0, s1 = function_span(src, addr)
    pre, fn, post = src[:s0], src[s0:s1], src[s1:]
    lines = fn.split('\n')
    cand = candidates(lines)[:a.max or None]
    items = [('base', src)] + [('L%d %s' % (i, lines[i].strip()[:70]),
                                pre + '\n'.join(lines[:i] + [''] + lines[i + 1:]) + post) for i in cand]
    print('%d statements' % len(cand), file=sys.stderr)
    scratch = os.path.join(ROOT, 'build', 'rmsweep'); os.makedirs(scratch, exist_ok=True)
    ext = os.path.splitext(a.unit)[1]
    L = lanes(a.lanes)
    env = dict(os.environ, FE_SLIM='0')

    def lane(k):
        p = subprocess.Popen([sys.executable, FE, a.unit, a.addr, '--batch', '--pfx', str(L[k]), '--win', a.win],
                             cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
        res = []
        for j in range(k, len(items), len(L)):
            key, text = items[j]
            f = os.path.join(scratch, 'v%d_%d%s' % (os.getpid(), L[k], ext))
            open(f, 'w', encoding='latin-1').write(text)
            p.stdin.write(f + '\n'); p.stdin.flush()
            o = p.stdout.readline().split()
            res.append((key, None if len(o) < 3 or o[1] == 'FAIL' else ([int(x) for x in o[1:-2]], int(o[-2]), o[-1] == 'True')))
        p.stdin.close(); p.wait()
        return res
    out = []
    with ThreadPoolExecutor(len(L)) as ex:
        for r in ex.map(lane, range(len(L))):
            out += r
    base = next(r for k, r in out if k == 'base')
    if base is None:
        raise SystemExit('base does not compile')
    print('W %s %d %s | base' % (' '.join(map(str, base[0])), base[1], base[2]))
    hits = sorted((r for r in out if r[0] != 'base' and r[1] and r[1][0] != base[0]), key=lambda r: (sum(r[1][0]), r[1][1]))
    for k, r in hits:
        print('W %s %d %s | %s' % (' '.join(map(str, r[0])), r[1], r[2], k))
    print('%d of %d variants move the windows; %d fail to compile' % (len(hits), len(out) - 1,
                                                                       sum(1 for _, r in out if r is None)), file=sys.stderr)
    if a.json:
        json.dump({'base': base, 'hits': [[k] + list(r) for k, r in hits]}, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
