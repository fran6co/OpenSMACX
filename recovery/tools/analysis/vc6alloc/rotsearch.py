#!/usr/bin/env python3
"""rotsearch.py ROT.json OUTDIR [--only 0xADDR,..] [--skip 0xADDR,..] [--max-rows N] [--radius 2]
One-step source search for the rotation leads of `truth.py rot --json` (MATCHING_GUIDE 2.7b "Reading a rotation of
temporaries"): around the first shifted temporary and the round-robin picks before it, try the two rewrites that
change a value's class

  name     a call argument that is an expression gets a named local just before its statement
           (temporary -> candidate of the global allocator)
  dename   a single-use named local is written in place at its use (candidate -> temporary)

Each variant is one fe compile (lanes FE_PFX_BASE .. +FE_JOBS-1).  Prints per function the variants that cut the
rows, exact ones first; the alternative sources stay in OUTDIR.  A screen: read the variant, give the local a real
name and type, and confirm with `recover measure`.  Variables are named `rs_value` here on purpose."""
import sys, os, re, json, argparse, subprocess
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(H))))
FE = R + '/recovery/tools/fe.py'
ENDS = (';', '{', '}')


def code_of(l):
    return re.sub(r'//.*$', '', l).rstrip()


def stmt_span(L, i):
    """(first, last) line indices of the statement containing line i, or None"""
    a = i
    while a > 0:
        p = code_of(L[a - 1]).strip()
        if p == '' or p.endswith(ENDS) or p.endswith(':'):
            break
        a -= 1
    b = i
    depth = 0
    for k in range(a, min(len(L), a + 14)):
        c = code_of(L[k])
        depth += c.count('(') - c.count(')')
        b = k
        if depth <= 0 and c.strip().endswith((';', '{')):
            return a, b
    return None


def split_args(text, start):
    """text[start] is '(' -> [(arg_start, arg_end)] of the top-level arguments, end index of ')'"""
    depth = 0
    args = []
    s = start + 1
    instr = False
    for k in range(start, len(text)):
        ch = text[k]
        if ch == '"' and text[k - 1] != '\\':
            instr = not instr
        if instr:
            continue
        if ch in '([':
            depth += 1
        elif ch in ')]':
            depth -= 1
            if depth == 0:
                args.append((s, k))
                return args, k
        elif ch == ',' and depth == 1:
            args.append((s, k))
            s = k + 1
    return [], None


def gen_name(L, i, nm='rs_value'):
    sp = stmt_span(L, i)
    if not sp:
        return
    a, b = sp
    first = code_of(L[a]).strip()
    if re.match(r'(else|for|while|do|case|default|switch|\})', first):
        return
    text = '\n'.join(L[a:b + 1])
    indent = re.match(r'\s*', L[a]).group(0)
    for m in re.finditer(r'[\w\]>.]\(', text):
        callee = text[:m.start() + 1]
        if re.search(r'\b(if|while|for|switch|return|sizeof)\s*$', callee):
            continue
        args, end = split_args(text, m.end() - 1)
        for (s, e) in args:
            arg = text[s:e].strip()
            if len(arg) < 4 or '"' in arg or arg.startswith('&') or re.fullmatch(r'[\w:]+|-?\d+|0x[0-9A-Fa-f]+|nullptr|NULL', arg):
                continue
            if not re.search(r'[-+*/|&<>?\[.]', arg):
                continue
            if re.search(r'&&|\|\||\?', text[:s]):
                continue  # hoisting past a short circuit would change behaviour
            ty = 'char *' if re.search(r'name|label|text|str|caption|title', arg, re.I) and not re.search(r'[-+*/]', arg) else 'int '
            new = text[:s] + (' ' if text[s] == ' ' else '') + nm + text[e:]
            out = L[:a] + ['%s%s%s = %s;' % (indent, ty, nm, ' '.join(arg.split()))] + new.split('\n') + L[b + 1:]
            yield 'name L%d `%s`' % (a + 1, ' '.join(arg.split())[:60]), out


def complex_arg(arg):
    return not (len(arg) < 4 or '"' in arg or arg.startswith('&') or re.fullmatch(r'[\w:]+|-?\d+|0x[0-9A-Fa-f]+|nullptr|NULL', arg)
                or not re.search(r'[-+*/|&<>?\[.]', arg))


def gen_nameall(L, i, nm='rs_value'):
    """a pure call statement with two or more expression arguments: every one in a named local, declared in
    evaluation order (rightmost first) inside a block (Console::upgrade's draw_tile coordinates)"""
    sp = stmt_span(L, i)
    if not sp:
        return
    a, b = sp
    text = '\n'.join(L[a:b + 1])
    # a pure call statement, or `lhs = call(..);` / `return call(..);` (the block does not hide a declaration)
    m = re.match(r'(\s*)(?:return\s+|[\w.>\[\]:-]+\s*[-+|&]?=\s*)?((?:::)?[\w.>\[\]:-]+)\(', text)
    if not m or re.match(r'\s*(if|while|for|switch|else|case|sizeof)\b', text) or not code_of(L[b]).strip().endswith(';'):
        return
    if re.match(r'\s*(const\s+)?(unsigned|int|char|BOOL|uint\w+|int\w+|LPSTR|Sprite|RECT|bool)\b', text):
        return
    indent = m.group(1)
    args, end = split_args(text, m.end() - 1)
    cx = [(s, e) for (s, e) in args if complex_arg(text[s:e].strip())]
    if len(cx) < 2:
        return
    for order in ('rl', 'lr'):
        decls = []
        new = text
        seq = list(enumerate(cx))
        for k, (s, e) in sorted(seq, key=lambda t: -t[1][0]):
            arg = text[s:e].strip()
            ty = 'char *' if re.search(r'name|label|text|str|caption|title', arg, re.I) and not re.search(r'[-+*/]', arg) else 'int '
            new = new[:s] + (' ' if new[s] == ' ' else '') + '%s_%d' % (nm, k) + new[e:]
            decls.append((k, '%s    %s%s_%d = %s;' % (indent, ty, nm, k, ' '.join(arg.split()))))
        decls.sort(key=lambda t: -t[0] if order == 'rl' else t[0])
        body = ['    ' + x for x in new.split('\n')]
        out = L[:a] + [indent + '{'] + [d for k, d in decls] + body + [indent + '}'] + L[b + 1:]
        yield 'nameall-%s L%d `%s`' % (order, a + 1, ' '.join(text.split())[:60]), out


DECL = re.compile(r'^(\s*)(?:const\s+)?(?:unsigned\s+int|int|uint32_t|int32_t|BOOL|char\s*\*|LPSTR|unsigned)\s*(?:const\s+)?\*?\s*(\w+)\s*=\s*(.+);\s*$')


def gen_dename(L, i, radius):
    for k in range(max(0, i - radius - 4), min(len(L), i + radius + 1)):
        m = DECL.match(code_of(L[k]))
        if not m:
            continue
        name, expr = m.group(2), m.group(3)
        pat = re.compile(r'\b%s\b' % re.escape(name))
        uses = []
        for j in range(k + 1, min(len(L), k + 300)):
            if L[j].startswith('}'):
                break
            n = len(pat.findall(code_of(L[j])))
            if n:
                uses.append((j, n))
        if len(uses) != 1 or uses[0][1] != 1 or uses[0][0] - k > 4:
            continue
        j = uses[0][0]
        if re.search(r'\b%s\s*(=|\+\+|--|[-+*/|&]=)' % re.escape(name), code_of(L[j])):
            continue
        out = L[:k] + L[k + 1:j] + [pat.sub('(' + expr + ')' if re.search(r'[-+*/|&<>?]', expr) else expr, L[j], 1)] + L[j + 1:]
        yield 'dename L%d `%s`' % (k + 1, name), out


PADS = 1


def fe_rows(unit, addr, path, lane):
    """fe rows of a variant; with PADS > 1 the best over that many positions of the unit's front-end symbol counter
    (dummy declarations before the function: candidate numbers decide equal-priority, equal-key ties, so one
    structural change can read worse at the current counter; MATCHING_GUIDE 2.7b)"""
    best = None
    text = open(path, encoding='latin-1').read() if PADS > 1 else None
    for k in range(PADS):
        q = path
        if k:
            mark = '// ORIGINAL: 0x%08X ' % addr
            q = path[:-4] + '.pad%d.cpp' % k
            open(q, 'w', encoding='latin-1').write(text.replace(mark, ''.join('void rs_pad%d();\n' % j for j in range(k)) + mark, 1))
        r = subprocess.run(['uv', 'run', 'python', FE, unit, '0x%08X' % addr, '--src', q, '--quiet'], capture_output=True, text=True,
                           env=dict(os.environ, FE_PFX_BASE=str(lane)), cwd=R)
        m = re.search(r'exact=(\w+) diff=(\d+) img=(\d+) ours=(\d+)', r.stdout)
        if k:
            os.remove(q)
        if m and (best is None or int(m.group(2)) < best[1]):
            best = (m.group(1) == 'True', int(m.group(2)), k)
    return best


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('rot')
    ap.add_argument('out')
    ap.add_argument('--only', default='')
    ap.add_argument('--skip', default='')
    ap.add_argument('--max-rows', type=int, default=200)
    ap.add_argument('--radius', type=int, default=2)
    ap.add_argument('--depth', type=int, default=3)
    ap.add_argument('--gens', default='name,nameall,dename')
    ap.add_argument('--pads', type=int, default=1, help='score each variant at this many symbol-counter positions, keep the best')
    ap.add_argument('--whole', action='store_true', help='every statement of the function, not only around the lead')
    ap.add_argument('--src', action='append', default=[], help='UNIT=PATH: search this text of the unit (validation)')
    a = ap.parse_args()
    a.gens = set(a.gens.split(','))
    global PADS
    PADS = a.pads
    os.makedirs(a.out, exist_ok=True)
    only = {int(x, 16) for x in a.only.split(',') if x}
    skip = {int(x, 16) for x in a.skip.split(',') if x}
    base = int(os.environ.get('FE_PFX_BASE', '10'))
    jobs = int(os.environ.get('FE_JOBS', '8'))
    free = list(range(base, base + jobs))
    rows = [r for r in json.load(open(a.rot)) if r['diff'] <= a.max_rows and r['addr'] not in skip and (not only or r['addr'] in only)]
    alt = dict(x.split('=', 1) for x in a.src)
    def span(L, addr):
        k = next((i for i, l in enumerate(L) if l.startswith('// ORIGINAL: 0x%08X ' % addr)), None)
        if k is None:
            return []
        e = next((i for i in range(k + 1, len(L)) if L[i].startswith('}')), len(L) - 1)
        return list(range(k + 1, e + 1))

    def run(t):
        r, label, p = t
        lane = free.pop()
        try:
            return t, fe_rows(r['unit'], r['addr'], p, lane)
        finally:
            free.append(lane)
    state = {r['addr']: dict(r=r, L=open(alt.get(r['unit'], R + '/' + r['unit']), encoding='latin-1').read().split('\n'), diff=r['diff'], chain=[], path=None)
             for r in rows}
    active = set(state)
    for depth in range(a.depth):
        tasks = []
        for addr in sorted(active):
            st = state[addr]
            r, L = st['r'], st['L']
            seen = set()
            if a.whole or 'line' not in r:
                targets = [x + 1 for x in span(L, addr)]
            else:
                targets = sorted({x + d for x in r['prev'][-3:] + [r['line']] for d in range(-a.radius, a.radius + 1) if 0 < x < len(L)})
            n = 0
            for ln in targets:
                gens = []
                if 'name' in a.gens:
                    gens += list(gen_name(L, ln - 1, 'rs_value%d' % depth))
                if 'nameall' in a.gens:
                    gens += list(gen_nameall(L, ln - 1, 'rs_all%d' % depth))
                if 'dename' in a.gens:
                    gens += list(gen_dename(L, ln - 1, 0))
                for label, out in gens:
                    text = '\n'.join(out)
                    if text in seen:
                        continue
                    seen.add(text)
                    p = '%s/%08X_d%d_%d.cpp' % (a.out, addr, depth, n)
                    open(p, 'w', encoding='latin-1').write(text)
                    tasks.append((r, label, p))
                    n += 1
        res = {}
        with ThreadPoolExecutor(jobs) as ex:
            for (r, label, p), v in ex.map(run, tasks):
                res.setdefault(r['addr'], []).append((v, label, p))
        nxt = set()
        for addr in sorted(active):
            st = state[addr]
            vs = res.get(addr, [])
            ok = [x for x in vs if x[0]]
            better = sorted([x for x in ok if x[0][1] < st['diff']], key=lambda x: x[0][1])
            print('d%d %08X %-36s rows %d: %d variants, %d compiled, %d better%s' % (depth, addr, st['r']['sym'][:36], st['diff'], len(vs), len(ok), len(better),
                                                                                     ''.join('  [%d%s %s]' % (x[0][1], ('@pad%d' % x[0][2]) if len(x[0]) > 2 and x[0][2] else '', x[1][:50]) for x in better[:3])), flush=True)
            if better:
                (ex_, d), label, p = better[0][0][:2], better[0][1], better[0][2]
                st['chain'].append((d, label))
                st['diff'] = d
                st['L'] = open(p, encoding='latin-1').read().split('\n')
                st['path'] = p
                if d:
                    nxt.add(addr)
        active = nxt
        if not active:
            break
    print('\n== results')
    for addr, st in sorted(state.items(), key=lambda kv: kv[1]['diff']):
        if st['chain']:
            print('%08X %-40s %d -> %d%s  %s' % (addr, st['r']['sym'][:40], st['r']['diff'], st['diff'], ' EXACT' if st['diff'] == 0 else '', st['path']))
            for d, label in st['chain']:
                print('      %3d %s' % (d, label))


if __name__ == '__main__':
    main()
