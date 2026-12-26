"""regionreuse.py UNIT ADDR [--json OUT] [--only KEY,..] [--sdeck]: frame-local reuse screen over whole loops (MATCHING_GUIDE 4.0r).
For every `for`/`while` statement of the function and every int-like local L used in it, rewrite every L in that loop
(declarations included) to another same-type local M that the loop does not mention, then fe the deck. The original
often shares one frame local between unrelated loops (load_vehicles: the XI/XF loops step source_y, not y), which a
single-site reuse (fnbeam localreuse) cannot reach. Prints rows per candidate, best first. A syntactic liveness filter
keeps only L whose first mention in the loop is a store and L, M whose next mention after it is a store; still review
each hit (gotos, loops that wrap around the region, address-taken locals)."""
import sys, os, re, json
sys.path.insert(0, os.getcwd() + '/recovery/tools'); import perm

INT = r'(?:unsigned\s+|signed\s+)?(?:int|long|short|char|int32_t|uint32_t|int16_t|uint16_t|uint8_t|int8_t|BOOL|DWORD)'


def body_span(s, addr):
    m = re.search(r'// ORIGINAL: %s [^\n]*\n' % addr, s, re.I)
    i = m.end()
    while True:  # skip comment block / annotations to the signature line
        j = s.find('\n', i)
        line = s[i:j]
        if line.startswith('//') or line.strip() == '' or line.startswith('/*') or line.startswith(' *') or line.startswith('*/'):
            if line.startswith('/*'):
                j = s.find('*/', i) + 2; j = s.find('\n', j)
            i = j + 1; continue
        break
    b = s.find('{\n', i)
    e = s.find('\n}\n', b)
    return b, e + 2


def first_use(text, v):
    m = re.search(r'\b%s\b' % v, re.sub(r'//[^\n]*', '', text))
    return m, re.sub(r'//[^\n]*', '', text)


def starts_with_store(region, v):
    """v's first mention in the loop is a plain store or a declaration (its old value is not read)."""
    m, t = first_use(region, v)
    if not m: return False
    if re.match(r'\s*=[^=]', t[m.end():]): return True
    return bool(re.search(r'\b(?:int|long|short|char|BOOL|DWORD|u?int\d+_t)\s*$', t[:m.start()]))


def dead_after(rest, v):
    """after the loop, v is not mentioned or is next mentioned by a plain store (syntactic; no gotos)."""
    m, t = first_use(rest, v)
    return not m or bool(re.match(r'\s*=[^=]', t[m.end():]))


def match_brace(s, i):
    d = 0
    while i < len(s):
        c = s[i]
        if c == '{': d += 1
        elif c == '}':
            d -= 1
            if d == 0: return i + 1
        elif c == ';' and d == 0: return i + 1
        i += 1
    return len(s)


def main():
    unit, addr = sys.argv[1], sys.argv[2]
    s = open(unit, encoding='latin-1').read()
    b, e = body_span(s, addr)
    body = s[b:e]
    nobody = re.sub(r'//[^\n]*', lambda m: ' ' * len(m.group()), body)
    types = {}
    for m in re.finditer(r'(?m)^\s*(%s)\s+([^;()=]+?(?:=[^;,()]*)?(?:,\s*\w+(?:\s*=[^;,()]*)?)*);' % INT, nobody):
        t = ' '.join(m.group(1).split())
        for part in m.group(2).split(','):
            n = part.split('=')[0].strip()
            if re.fullmatch(r'\w+', n): types[n] = t
    for m in re.finditer(r'\b(%s)\s+(\w+)\s*=' % INT, nobody):
        types.setdefault(m.group(2), ' '.join(m.group(1).split()))
    deck = []
    seen = set()
    for m in re.finditer(r'\b(for|while)\s*\(', nobody):
        st = m.start()
        p = nobody.find(')', m.end()); d = 1; k = m.end()
        while d:
            if nobody[k] == '(': d += 1
            elif nobody[k] == ')': d -= 1
            k += 1
        k2 = k
        while nobody[k2] in ' \n': k2 += 1
        en = match_brace(nobody, k2)
        region = body[st:en]
        used = set(re.findall(r'\b\w+\b', re.sub(r'//[^\n]*', '', region)))
        for L, t in types.items():
            if L not in used: continue
            if not (starts_with_store(region, L) and dead_after(body[en:], L)): continue
            for M, t2 in types.items():
                if M == L or t2 != t or M in used or not dead_after(body[en:], M): continue
                r2 = re.sub(r'\b%s\s+%s\b' % (re.escape(t).replace(r'\ ', r'\s+'), L), M, region)
                r2 = re.sub(r'\b%s\b' % L, M, r2)
                text = s[:b] + body[:st] + r2 + body[en:] + s[e:]
                key = '%s->%s@%d' % (L, M, s[:b + st].count('\n') + 1)
                if text in seen: continue
                seen.add(text); deck.append((key, text))
    if '--only' in sys.argv:
        keep = sys.argv[sys.argv.index('--only') + 1].split(',')
        deck = [d for d in deck if d[0] in keep]
    print('candidates', len(deck), flush=True)
    if '--sdeck' in sys.argv:  # structural ranking (sdeck key) instead of fe rows
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import sdeck
        span = re.search(r'// ORIGINAL: %s \S+ 0x([0-9A-F]+)-0x([0-9A-F]+)' % addr, s, re.I)
        sdeck.run(unit[4:] if unit.startswith(('game/', 'libs/')) else unit, int(addr, 16), int(span.group(1), 16), int(span.group(2), 16),
                  [('base', s)] + deck)
        return
    res = perm.run_deck(unit, addr, [('base', s)] + deck)
    base = [dd for w, dd, ex, k in res if k == 'base'][0]
    print('BASE', base)
    out = []
    for w, dd, ex, k in sorted(res, key=lambda x: x[1]):
        if k == 'base': continue
        out.append(dict(key=k, diff=dd, exact=ex))
        if dd < base: print(dd, 'EXACT' if ex else '', k, flush=True)
    if '--json' in sys.argv:
        json.dump(dict(unit=unit, addr=addr, base=base, results=out), open(sys.argv[sys.argv.index('--json') + 1], 'w'))


main()
