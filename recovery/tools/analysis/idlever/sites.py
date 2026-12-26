#!/usr/bin/env python3
"""sites.py <unit> <0xADDR> [--src ALT.cpp] [--opord SCRATCH] [--pairs] [--json OUT] [--write-best OUT.cpp] [--list]

Targeted first-mention screen: instead of every candidate at every position (premention.py --mid), only the
symbols of the statements where the fe alignment differs, placed so that each flips its order against another
symbol of the same statements (the operand pairs a commutative key or a cache-web id could order differently).

  1. One /FAsc compile (lane FE_PFX_BASE) maps every differing fe hunk to our unit line (a header inline to the
     calling line); the enclosing statements are the "sites".
  2. Site symbols: every name chain of the site statements (globals, members, parameters, locals; all prefixes).
  3. For each ordered pair (X, Y) of site symbols with Y first mentioned before X: `(void)(X);` at the statement
     start just before Y's first mention (X now numbered before Y), plus `(void)(X);` just before the site
     statement and at the top of the body. A local is only placed after its declaration (else: compile failure,
     counted, harmless).
  4. --opord SCRATCH (tracer toolchain from vc6trace/build.sh; lane VC6TRACE_LANE): also every variable pair of
     a two-register address from opord.py (BACKEND 36): the base (higher number) before the index's first mention;
     pairs with a temporary are printed with their flip range (a count, not an order: not screened).
  5. --pairs: also two pre-mentions (the 10 best singles, both orders).
Every variant is measured with fe (perm.run_deck, lanes FE_PFX_BASE..+FE_JOBS-1). Run from the worktree root."""
import sys, os, re, json, argparse, bisect, subprocess
R = os.getcwd(); H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, R + '/recovery/tools'); sys.path.insert(0, R + '/recovery/tools/analysis'); sys.path.insert(0, H)
import fe, perm, premention as P
CHAIN = re.compile(r'(?<![\w.>])([A-Za-z_]\w*)((?:\s*(?:\.|->)\s*\w+|\[\s*(?:\d+|[A-Z_][A-Z0-9_]*)\s*\])*)')
NOTVAR = re.compile(r'\s*(?:\(|::|<(?!=|<)|\*+\s*[A-Za-z_]\w*\s*[=;,)\[]|[A-Za-z_])')


TYPE = re.compile(r'(?:const\s+|static\s+|register\s+)*(?:(?:unsigned|signed)\s+)?(?:int|char|short|long|BOOL|bool|unsigned|float|double|uint\d+_t|int\d+_t|size_t|[A-Z]\w*)\b[\s*&]*')
def is_decl(body, s, e):
    """the name at s..e is a declarator: `T x;`, `T a, x = ..;` (statement starts with a type, x at depth 0)"""
    st = max(body.rfind(';', 0, s), body.rfind('{', 0, s), body.rfind('}', 0, s), body.rfind('(', 0, s) if body.rfind('for', 0, s) > max(body.rfind(';', 0, s), body.rfind('{', 0, s)) else -1) + 1
    head = body[st:s]
    m = TYPE.match(head.lstrip())
    if not m or not re.match(r'\s*(?:[,;\[)]|$)', body[e:e + 2]): return False   # `T x = v` is a mention (the IL assigns)
    rest = head.lstrip()[m.end():]
    if rest.strip() == '': return True
    # T a = .., x: x after a depth-0 comma
    d = 0
    for ch in rest:
        d += ch in '([{'; d -= ch in ')]}'
    return d == 0 and rest.rstrip().endswith(',')
def mentions(body, base):
    """[(expr, offset)] of every variable-like name chain (all prefixes) in the blanked body, in text order"""
    out = []
    for m in CHAIN.finditer(body):
        root = m.group(1)
        if root in P.KW or NOTVAR.match(body[m.end():m.end() + 40]): continue
        if re.fullmatch(r'[A-Z][A-Z0-9_]+', root) and not m.group(2): continue
        if not m.group(2) and is_decl(body, m.start(), m.end()): continue   # a declarator is not a mention (BACKEND 36)
        parts = re.findall(r'(?:\.|->)\w+|\[[^\]]+\]', re.sub(r'\s+', '', m.group(2)))
        if body[m.end():m.end() + 3].lstrip().startswith('(') and parts: parts = parts[:-1]   # member call
        for k in range(len(parts) + 1):
            out.append((root + ''.join(parts[:k]), base + m.start()))
    return out


def diff_lines(unit, addr, path, pfx):
    import tailscan, addlea
    c, cod = tailscan.compile_listing(unit, path, pfx)
    if c is None: sys.exit('compile failed')
    text = open(path, encoding='latin-1').read()
    r = fe.evaluate(c, text, int(addr, 16))
    if 'error' in r: sys.exit(r['error'])
    lm = addlea.listing_lines(cod or '', r['sym'], os.path.basename(unit).lower())
    lines = []
    for h in addlea.hunks(r['rows']):
        C = [cc for k, o, cc in h if cc is not None]
        if not C:   # image-only rows: the line of our neighbouring instruction
            i = r['rows'].index(h[0])
            C = [x[2] for x in r['rows'][max(0, i - 2):i] if x[2] is not None]
        for cc in C:
            ln = addlea.line_at(lm, cc[0])[0]
            if ln and ln not in lines: lines.append(ln)
    return r, sorted(lines)


def opord_pairs(scratch, unit, addr, path):
    cmd = ['uv', 'run', 'python', R + '/recovery/tools/analysis/vc6trace/opord.py', scratch, unit, '0x' + addr, '--src', path]
    out = subprocess.run(cmd, capture_output=True, text=True, cwd=R + '/recovery/tools/analysis/vc6trace').stdout
    pairs, other = [], []
    for l in out.split('\n'):
        m = re.search(r'base \[(\w+) (\S*) n=(\w+) key=\w+\]\s+index \[(\w+) (\S*) n=(\w+)', l)
        if not m: continue
        if 'renumbering' in l:
            def nm(s): return re.match(r'\?(\w+)@@', s).group(1) if s.startswith('?') else s.lstrip('_')
            pairs.append((nm(m.group(2)), nm(m.group(5))))
        else: other.append(l.strip())
    return pairs, other


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('--src')
    ap.add_argument('--opord'); ap.add_argument('--pairs', action='store_true'); ap.add_argument('--json'); ap.add_argument('--write-best')
    ap.add_argument('--locals', action='store_true', help='also every local of the body (and its member chains), '
                    'placed between its declaration and its first mention (draw_ops: `(void)(icon.left);`)')
    ap.add_argument('--list', action='store_true'); ap.add_argument('--top', type=int, default=10); ap.add_argument('--ctx', type=int, default=0, help='also N statements before each site')
    a = ap.parse_args()
    unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    addr = a.addr.upper().replace('0X', '').zfill(8)
    path = a.src or (R + '/' + unit); pfx = int(os.environ.get('FE_PFX_BASE', '0'))
    text = open(path, encoding='latin-1').read()
    b, e = P.find_function(text, addr)
    r, dl = diff_lines(unit, addr, path, pfx)
    L = text.split('\n'); offs = []; off = 0
    for ln in L: offs.append(off); off += len(ln) + 1
    starts = P.statement_starts(text, b, e)
    snums = [s[0] for s in starts]
    body = P.blank(text[b + 1:e]); M = mentions(body, b + 1)
    first = {}
    for x, o in M: first.setdefault(x, o)
    # declarations of locals: offset after which a local may be mentioned
    decl = {}
    for m in re.finditer(r'\b(?:int|char|short|long|unsigned|BOOL|bool|uint32_t|uint8_t|int8_t|int16_t|uint16_t|float|double|[A-Z]\w*\s*\*|\w+\s*\*)\s+\**\s*(\w+)\s*(?:=|;|\[|,)', body):
        decl.setdefault(m.group(1), b + 1 + m.end())
    # site statements
    site_st = []
    for ln in dl:
        if not (offs[ln - 1] > b and offs[ln - 1] < e): continue
        k = bisect.bisect_right(snums, ln) - 1
        for j in range(max(0, k - a.ctx), k + 1):
            if j >= 0 and starts[j] not in site_st: site_st.append(starts[j])
    site_st.sort()
    S = []
    for st in site_st:
        j = starts.index(st); end = starts[j + 1][1] if j + 1 < len(starts) else e
        for x, o in mentions(P.blank(text[st[1]:end]), st[1]):
            if x not in S: S.append(x)
    if a.locals:
        for x, o in M:
            r0 = re.split(r'\.|->|\[', x)[0]
            if r0 in decl and x not in S: S.append(x)
    opairs, other = (opord_pairs(a.opord, unit, addr, path) if a.opord else ([], []))
    for x, y in opairs:
        for z in (x, y):
            if z not in S: S.append(z)
    print('fe rows %d; diff lines %s; %d site statements; %d site symbols' % (r['diff'], dl, len(site_st), len(S)))
    if opairs or other: print('opord: variable pairs %s; temporary pairs:\n  %s' % (opairs, '\n  '.join(other)))
    def st_before(o):
        k = bisect.bisect_right([s[1] for s in starts], o) - 1
        return starts[k] if k >= 0 else None
    places = {}   # (line, expr) -> (pos, indent)
    def add(x, st, why):
        if st is None: return
        n, pos, ind = st
        if pos > first.get(x, e + 1): return            # after its own first mention: no-op
        if x.split('.')[0].split('-')[0].split('[')[0] in decl and pos < decl[x.split('.')[0].split('-')[0].split('[')[0]]: return
        places.setdefault((n, x), (pos, ind, why))
    for x in S:
        add(x, (0, b + 2, '    '), 'top')
        for st in site_st: add(x, st, 'site')
        for y in S:
            if y == x or first.get(y, e + 1) >= first.get(x, e + 1): continue
            add(x, st_before(first[y]), 'before ' + y)
    for x, y in opairs:
        if y in first: add(x, st_before(first[y]), 'opord before ' + y)
    if a.locals:
        for x in S:
            r0 = re.split(r'\.|->|\[', x)[0]
            if r0 not in decl: continue
            for st in starts:
                if decl[r0] <= st[1] <= first.get(x, e + 1): add(x, st, 'after decl')
    def variant(items):
        t = text
        for (n, x), (pos, ind, why) in sorted(items, key=lambda it: -it[1][0]):
            if n == 0: t = t[:b + 1] + '\n    (void)(%s); // WORKAROUND(decl): first mention' % x + t[b + 1:]
            else: t = t[:pos] + ind + '(void)(%s); // WORKAROUND(decl): first mention\n' % x + t[pos:]
        return t
    items = sorted(places.items(), key=lambda it: (it[0][0], it[0][1]))
    if a.list:
        for (n, x), (pos, ind, why) in items: print('L%-6d %-40s %s' % (n, x, why))
        return
    deck = [((), text)] + [((('L%d' % n), x), variant([((n, x), v)])) for (n, x), v in items]
    res = perm.run_deck(unit, addr, deck, int(os.environ.get('FE_JOBS', '1')))
    base = [q for q in res if q[3] == ()][0][1]
    print('base rows %d; %d variants; compile failures %d' % (base, len(deck) - 1, sum(1 for q in res if q[1] >= 9999)))
    if a.pairs:
        good = [q[3] for q in sorted(res, key=lambda q: q[1]) if q[3] and q[1] < 9999][:10]
        pv = dict(((int(k[0][1:]), k[1]), places[(int(k[0][1:]), k[1])]) for k in good)
        deck2 = []
        for k1 in good:
            for k2 in good:
                if k1 == k2 or k1[1] == k2[1]: continue
                i1 = (int(k1[0][1:]), k1[1]); i2 = (int(k2[0][1:]), k2[1])
                deck2.append((k1 + k2, variant([(i1, pv[i1]), (i2, pv[i2])])))
        res += perm.run_deck(unit, addr, deck2, int(os.environ.get('FE_JOBS', '1')))
        res.sort(key=lambda q: (q[0], q[1]))
    for w, dd, ex, key in res[:a.top]: print('%5d %s %s' % (dd, 'EXACT' if ex else '     ', ' '.join(key) or '(base)'))
    if a.json: json.dump(dict(unit=unit, addr=addr, base=base, lines=dl, n=len(res) - 1,
                              res=[{'key': list(q[3]), 'rows': q[1], 'exact': q[2]} for q in res if q[1] < 9999]), open(a.json, 'w'), indent=0)
    if a.write_best:
        best = min(res, key=lambda q: q[1])
        if best[3] and best[1] < base:
            open(a.write_best, 'w', encoding='latin-1').write(dict(deck + (deck2 if a.pairs else []))[best[3]]); print('wrote', a.write_best, best[3], best[1])


if __name__ == '__main__': main()
