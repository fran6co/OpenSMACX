#!/usr/bin/env python3
"""stmtswap.py <apply.json> [--addr A,..] [--jobs N] [--out DIR]

Tests apply.py's position hypotheses as source edits: for `pos: X before/after Y` where X and Y come from different
source lines of the unit, each a single simple statement (one line ending in ';', no braces) in the same brace
block, the line of X is moved before/after the line of Y in a scratch copy and the function is measured with fe.
Prints baseline and variant fe rows; a variant that lowers the rows is a lead (confirm with recover measure).
Lanes FE_PFX_BASE..+FE_JOBS-1. Behaviour: only moves of independent statements are generated; the scheduler
hypothesis says the two instructions are independent, but check that the moved statement does not read or write
what the lines it crosses do before keeping it."""
import sys, os, re, json, argparse, subprocess, collections
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(HERE + '/../../../..')
HYP = re.compile(r'pos: \[(.*?) @(\w+) L(\d+)\] (before|after) \[(.*?) @(\w+) L(\d+)\]')


def simple(l):
    s = l.strip()
    return s.endswith(';') and '{' not in s and '}' not in s and not s.startswith(('return', 'goto', 'break', 'continue', 'case', 'default', '//', 'if', 'for', 'while')) and s.count(';') == 1


def same_block(lines, a, b):
    lo, hi = sorted((a, b)); depth = 0
    for k in range(lo, hi + 1):
        depth += lines[k].count('{') - lines[k].count('}')
        if depth < 0: return False
    return depth == 0


def variants(unit, hyps):
    lines = open(os.path.join(ROOT, unit), encoding='latin-1').read().split('\n'); out = {}
    for lx, side, ly in hyps:
        x, y = lx - 1, ly - 1
        if x == y or not (0 <= x < len(lines) and 0 <= y < len(lines)): continue
        if not simple(lines[x]) or not simple(lines[y]) or not same_block(lines, x, y): continue
        new = list(lines); s = new.pop(x); yy = y if y < x else y - 1
        new.insert(yy if side == 'before' else yy + 1, s)
        if new == lines: continue
        out[(lx, side, ly)] = '\n'.join(new)
    return out


def fe(unit, addr, src, pfx):
    cmd = ['uv', 'run', 'python', os.path.join(ROOT, 'recovery/tools/fe.py'), unit, '0x' + addr, '--quiet', '--pfx', str(pfx)]
    if src: cmd += ['--src', src]
    p = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    m = re.search(r'exact=(\w+) diff=(\d+)', p.stdout)
    return (int(m.group(2)), m.group(1) == 'True') if m else (None, False)


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('apply'); ap.add_argument('--addr'); ap.add_argument('--out', default='/tmp')
    ap.add_argument('--jobs', type=int, default=int(os.environ.get('FE_JOBS', '4')))
    a = ap.parse_args(); base = int(os.environ.get('FE_PFX_BASE', '32'))
    want = set(x.upper().replace('0X', '') for x in a.addr.split(',')) if a.addr else None
    jobs = []
    for f in json.load(open(a.apply)):
        if want and f['addr'] not in want: continue
        hy = []
        for w in f['windows']:
            for h in w['hyps']:
                m = HYP.search(h)
                if m and m.group(3) != m.group(7): hy.append((int(m.group(3)), m.group(4), int(m.group(7))))
        for k, text in variants(f['unit'], sorted(set(hy))).items():
            p = os.path.join(a.out, '%s_L%d_%s_L%d%s' % (f['addr'], k[0], k[1], k[2], os.path.splitext(f['unit'])[1]))
            open(p, 'w', encoding='latin-1').write(text); jobs.append((f, k, p))
    addrs = sorted(set((f['unit'], f['addr'], f['sym']) for f, k, p in jobs))
    print('%d variants over %d functions' % (len(jobs), len(addrs)))
    q = [(u, ad, None) for u, ad, s in addrs] + [(f['unit'], f['addr'], p) for f, k, p in jobs]
    def lane(i): return [(x, fe(x[0], x[1], x[2], base + i)) for x in q[i::a.jobs]]
    res = {}
    with ThreadPoolExecutor(a.jobs) as ex:
        for r in ex.map(lane, range(a.jobs)):
            for x, v in r: res[x] = v
    for f, k, p in jobs:
        b = res[(f['unit'], f['addr'], None)]; v = res[(f['unit'], f['addr'], p)]
        mark = 'EXACT' if v[1] else ('better' if v[0] is not None and b[0] is not None and v[0] < b[0] else 'worse' if v[0] is not None and b[0] is not None and v[0] > b[0] else 'same')
        print('%s %-36s L%d %s L%d: %s -> %s  %s  %s' % (f['addr'], f['sym'][:36], k[0], k[1], k[2], b[0], v[0], mark, p))


if __name__ == '__main__':
    main()
