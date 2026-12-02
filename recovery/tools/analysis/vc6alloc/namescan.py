"""namescan.py UNIT 0xADDR OUTDIR [--lanes 34,35,...]: the eligible() lever (w4 round 10/11) as a screen.

Naming a call's result adds a register candidate to the block that uses it. That raises the block's pressure
term, so every variable referenced there gains priority (BACKEND 3.2). In call_council this let `votes`
outrank `faction_count` for ebx. For one function this writes one variant per site:

  plain   a single-line statement without && || ?: whose call sits inside a larger expression:
          `int rs_v = f(..);` (or `char *`) just before it, and the call replaced by rs_v;
  nest    `if (A && ... && f(..) OP X) {` on one line with no else: `if (A && ...) { T rs_v = f(..);
          if (rs_v OP X) {` (short-circuit kept).

Each variant is one fe compile (a screen; variants that do not compile are counted and skipped).
It prints the best rows against the unchanged source. Read a winner, give the local a real name and type,
and confirm with `recover measure`. Validation: on eligible() at its pre-round-10 text the nest rewrite is the
lever that took call_council 97 -> 15 (it acts through the inline expansion, so screen the callee's unit)."""
import sys, os, re, subprocess, argparse
from concurrent.futures import ThreadPoolExecutor
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../../..'))
FE = ROOT + '/recovery/tools/fe.py'
CALL = re.compile(r'(?<![\w.>:])([A-Za-z_][\w:]*(?:(?:\.|->)[A-Za-z_]\w*)*)\s*\(')
KW = {'if', 'while', 'for', 'switch', 'return', 'sizeof', 'static_cast', 'reinterpret_cast', 'const_cast'}


def body(lines, addr):
    a = '// ORIGINAL: 0x%08X ' % int(addr, 16)
    i = next(k for k, l in enumerate(lines) if l.startswith(a))
    sym = lines[i].split()[3]
    m = re.match(r'\?([^@]+)@(?:([^@]+)@)?', sym)
    nm = m.group(1) if m else sym
    pat = re.compile(r'(^|[\s*&:])%s\s*\(' % re.escape(nm))
    j = i + 1
    while lines[j].lstrip().startswith('//') or not pat.search(lines[j]) or lines[j].rstrip().endswith(';'): j += 1
    while '{' not in lines[j].split('//')[0]: j += 1
    d = 0
    for k in range(j, len(lines)):
        c = re.sub(r"'(\\.|[^'])'|\"(\\.|[^\"])*\"", '', lines[k].split('//')[0])
        d += c.count('{') - c.count('}')
        if d == 0: return j + 1, k
    return j + 1, len(lines) - 1


def calls_in(s):
    """(start, end, text) of each call expression with balanced parentheses"""
    out = []
    for m in CALL.finditer(s):
        if m.group(1).split('.')[-1].split('->')[-1] in KW or m.group(1) in KW: continue
        d = 0; k = m.end() - 1
        for e in range(k, len(s)):
            if s[e] == '(': d += 1
            elif s[e] == ')':
                d -= 1
                if d == 0: out.append((m.start(), e + 1, s[m.start():e + 1])); break
    return out


def variants(lines, a, b):
    for i in range(a, b):
        l = lines[i]; code = l.split('//')[0]
        st = code.strip()
        if not st.endswith((';', '{')) or '&&' in st or '||' in st or '?' in st: continue
        if st.startswith(('for', 'while', 'switch', 'case', 'else', '}', 'return', 'do')) and not st.startswith('return '): continue
        ind = l[:len(l) - len(l.lstrip())]
        for s, e, t in calls_in(code):
            before = code[:s].rstrip(); after = code[e:].lstrip()
            # skip a call that IS the whole statement or the whole initializer / right side
            if re.fullmatch(r'\s*', before) and after.startswith(';'): continue
            if re.search(r'(=|return)\s*$', before) and after.startswith(';'): continue
            if 'rs_v' in code: continue
            for ty in ('int', 'char *'):
                new = ind + '%s rs_v = %s;\n' % (ty, t) + code[:s] + 'rs_v' + code[e:] + ('//' + l.split('//', 1)[1] if '//' in l else '\n' if not code.endswith('\n') else '')
                yield i, t, ty, lines[:i] + [new] + lines[i + 1:]


def fe(unit, addr, src, pfx):
    r = subprocess.run(['uv', 'run', 'python', FE, unit, addr, '--quiet', '--src', src], capture_output=True, text=True, cwd=ROOT,
                       env=dict(os.environ, FE_PFX_BASE=str(pfx)))
    m = re.search(r'^FE \S+ \S+ exact=(\S+) diff=(\d+) img=\d+ ours=(\d+)', r.stdout, re.M)
    return (int(m.group(2)), m.group(1)) if m else (None, (r.stdout + r.stderr)[-200:])


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('out')
    ap.add_argument('--lanes', default='34,35,36,37,38'); a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    lines = open(os.path.join(ROOT, a.unit), errors='replace').readlines()
    lo, hi = body(lines, a.addr)
    vs = list(variants(lines, lo, hi))
    lanes = [int(x) for x in a.lanes.split(',')]
    base = fe(a.unit, a.addr, os.path.join(ROOT, a.unit), lanes[0])
    print('%s %s base rows %s; %d variants' % (a.unit, a.addr, base[0], len(vs)), flush=True)
    paths = []
    for n, (i, t, ty, L) in enumerate(vs):
        p = os.path.join(a.out, 'h%03d.cpp' % n); open(p, 'w').writelines(L); paths.append((p, i, t, ty))
    with ThreadPoolExecutor(len(lanes)) as ex:
        res = list(ex.map(lambda x: fe(a.unit, a.addr, x[1][0], lanes[x[0] % len(lanes)]), enumerate(paths)))
    rows = sorted(((r[0], p, i, t, ty) for r, (p, i, t, ty) in zip(res, paths) if r[0] is not None), key=lambda x: x[0])
    for d, p, i, t, ty in rows[:8]:
        print('  %4d (%+d) L%d %s %s  %s' % (d, d - base[0], i + 1, ty, t[:60], os.path.basename(p)))
    print('  compiled %d of %d' % (len(rows), len(vs)))


if __name__ == '__main__':
    main()


def nested(lines, a, b):
    """`if (A && ... && f(..) OP X) {` on one line, no else: -> `if (A && ...) { T rs_v = f(..); if (rs_v OP X) {`"""
    for i in range(a, b):
        l = lines[i]; code = l.split('//')[0].rstrip()
        m = re.match(r'(\s*)if \((.*)\) \{$', code)
        if not m or '||' in m.group(2) or '?' in m.group(2): continue
        parts = m.group(2).split(' && ')
        if len(parts) < 2: continue
        last = parts[-1]; cs = calls_in(last)
        if not cs: continue
        d = 0; end = None
        for k in range(i, b + 1):
            c = lines[k].split('//')[0]; d += c.count('{') - c.count('}')
            if d == 0: end = k; break
        if end is None: continue
        nxt = next((lines[k].strip() for k in range(end + 1, b + 1) if lines[k].strip()), '')
        if lines[end].split('//')[0].strip() != '}' or nxt.startswith('else'): continue
        ind = m.group(1)
        for s, e, t in cs[:1]:
            for ty in ('int', 'char *'):
                cond = ' && '.join(parts[:-1])
                new = ['%sif (%s) {\n' % (ind, cond), '%s    %s rs_v = %s;\n' % (ind, ty, t), '%s    if (%s) {\n' % (ind, last[:s] + 'rs_v' + last[e:])]
                L = lines[:i] + new + lines[i + 1:end + 1] + ['%s}\n' % ind] + lines[end + 1:]
                yield i, 'nest ' + t, ty, L


_v = variants
def variants(lines, a, b):
    yield from _v(lines, a, b)
    yield from nested(lines, a, b)
