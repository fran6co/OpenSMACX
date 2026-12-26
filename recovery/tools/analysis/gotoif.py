"""gotoif.py <unit.cpp> <0xADDR> [--src ALT.cpp] [--lines LO,HI] [--pairs] [--lanes 10-17] [--write KEY]

Screen of goto spellings against the image (BACKEND 9.5): for each `if (c) goto L;` in the function whose label `L:`
follows later at the same brace depth, it writes the structured form `if (!(c)) { ... } L:` (the if now closes at
L, so the flow-graph DFS reaches L first instead of last); with --pairs also every pair of such conversions. Each
variant is compiled on its own fe lane and scored with jseq's hunk count (control-flow tokens against the image) and
fe's diff rows. Prints the base and the best variants. Variants are kept in --out (default
.opensmacx/work/gotoif/<unit>-<addr>/). --write KEY copies variant KEY over the source.
Lanes: fe lanes only (never 21 or 26-33, which belong to recover's pool)."""
import argparse, itertools, os, re, subprocess, sys, shutil
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); TOOLS = os.path.dirname(HERE)
ROOT = os.path.dirname(os.path.dirname(TOOLS))
sys.path.insert(0, TOOLS)


def func_span(lines, addr):
    pat = '// ORIGINAL: 0x%08X' % addr
    s = next(i for i, l in enumerate(lines) if l.startswith(pat))
    e = next((i for i in range(s + 1, len(lines)) if lines[i].startswith('// ORIGINAL: 0x')), len(lines))
    return s, e


def depth_profile(lines, s, e):
    d, out = 0, []
    for i in range(s, e):
        out.append(d)
        code = re.sub(r'//.*', '', lines[i]); code = re.sub(r'"(\\.|[^"\\])*"', '""', code)
        code = re.sub(r"'(\\.|[^'\\])*'", "''", code)
        d += code.count('{') - code.count('}')
    return out


def sites(lines, s, e, lo, hi):
    """(if_line, goto_line, label_line, cond, label) for convertible `if (c) goto L;`."""
    dep = depth_profile(lines, s, e); D = lambda i: dep[i - s]
    labels = {m.group(1): i for i in range(s, e) for m in [re.match(r'^\s*(\w+):\s*(//.*)?$', lines[i])] if m}
    out = []
    for i in range(s, e - 1):
        if not (lo <= i + 1 <= hi): continue
        m1 = re.match(r'^(\s*)if \((.*)\)\s*$', lines[i]); m2 = re.match(r'^\s*goto (\w+);\s*(//.*)?$', lines[i + 1])
        single = re.match(r'^(\s*)if \((.*)\) goto (\w+);\s*(//.*)?$', lines[i])
        if m1 and m2: cond, lab, gl = m1.group(2), m2.group(1), i + 1
        elif single: cond, lab, gl = single.group(2), single.group(3), i
        else: continue
        if cond.count('(') != cond.count(')'): continue
        j = labels.get(lab)
        if j is None or j <= gl or D(j) != D(i): continue
        if min(D(k) for k in range(gl + 1, j + 1)) < D(i): continue
        # no label in between may be the target of a goto from outside the region
        inner = [n for n, k in labels.items() if gl < k < j]
        outside = [k for k in list(range(s, i)) + list(range(j, e))
                   for n in inner if re.search(r'\bgoto %s;' % n, lines[k])]
        if outside: continue
        out.append((i, gl, j, cond, lab))
    return out


def convert(lines, site):
    i, gl, j, cond, lab = site
    L = list(lines); ind = re.match(r'^(\s*)', L[i]).group(1)
    L[j] = ind + '} // gotoif: ' + lab + '\n' + L[j]
    L[i] = ind + 'if (!(' + cond + ')) { // gotoif'
    if gl != i: L[gl] = ''
    return L


def score(job):
    key, path, unit, addr, lane = job
    env = dict(os.environ, FE_PFX_BASE=str(lane))
    p = subprocess.run(['uv', 'run', 'python', HERE + '/jseq.py', unit, path, addr], capture_output=True, text=True, env=env, cwd=ROOT)
    m = re.search(r'hunks (\d+)', p.stdout)
    q = subprocess.run(['uv', 'run', 'python', TOOLS + '/fe.py', unit, addr, '--src', path], capture_output=True, text=True, env=env, cwd=ROOT)
    f = re.search(r'diff=(\d+)', q.stdout)
    return key, int(m.group(1)) if m else None, int(f.group(1)) if f else None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('--src'); ap.add_argument('--lines')
    ap.add_argument('--pairs', action='store_true'); ap.add_argument('--lanes', default='10-17')
    ap.add_argument('--out'); ap.add_argument('--write'); ap.add_argument('--top', type=int, default=15)
    a = ap.parse_args()
    unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    src = os.path.abspath(a.src) if a.src else ROOT + '/' + unit
    out = a.out or ROOT + '/.opensmacx/work/gotoif/%s-%s' % (os.path.basename(unit)[:-4], a.addr[2:].lower())
    if a.write:
        shutil.copy(out + '/' + a.write + '.cpp', src); print('wrote', a.write, 'over', src); return
    os.makedirs(out, exist_ok=True)
    lines = open(src, encoding='latin-1').read().split('\n')
    s, e = func_span(lines, int(a.addr, 16))
    lo, hi = map(int, a.lines.split(',')) if a.lines else (s, e)
    if a.lines: lo, hi = lo - 1, hi - 1
    S = sites(lines, s, e, lo, hi)
    print('%d convertible sites' % len(S))
    for x in S: print('  %d: if (%s) goto %s;  (label at %d)' % (x[0] + 1, x[3][:60], x[4], x[2] + 1))
    variants = [('base', lines)]
    for x in S: variants.append(('s%d' % (x[0] + 1), convert(lines, x)))
    if a.pairs:
        for x, y in itertools.combinations(S, 2):
            if x[0] < y[0] < y[2] < x[2] or y[0] < x[0] < x[2] < y[2] or x[2] < y[0] or y[2] < x[0]:
                # apply the later one first so line numbers of the earlier stay valid
                first, second = (y, x) if y[0] > x[0] else (x, y)
                L = convert(lines, first); L = '\n'.join(L).split('\n')
                s2 = sites(L, s, min(len(L), e + 2), 0, 10 ** 9)
                mt = [z for z in s2 if z[4] == second[4] and z[3] == second[3] and z[0] == second[0]]
                if mt: variants.append(('s%d+s%d' % (x[0] + 1, y[0] + 1), convert(L, mt[0])))
    lanes = list(range(*[int(v) + k for k, v in enumerate(a.lanes.split('-'))]))
    jobs = []
    for k, (key, L) in enumerate(variants):
        path = '%s/%s.cpp' % (out, key)
        open(path, 'w', encoding='latin-1').write('\n'.join(L))
        jobs.append([key, path, os.path.basename(unit), a.addr, None])
    res = []
    free = list(lanes)
    import queue
    q = queue.Queue(); [q.put(l) for l in lanes]
    def run(j):
        lane = q.get()
        try: return score(j[:4] + [lane])
        finally: q.put(lane)
    with ThreadPoolExecutor(len(lanes)) as ex:
        res = list(ex.map(run, jobs))
    base = res[0]
    print('base hunks %s rows %s' % (base[1], base[2]))
    for key, h, d in sorted(res[1:], key=lambda r: (r[1] if r[1] is not None else 999, r[2] or 10 ** 6))[:a.top]:
        print('  %-14s hunks %s rows %s' % (key, h, d))


if __name__ == '__main__':
    main()
