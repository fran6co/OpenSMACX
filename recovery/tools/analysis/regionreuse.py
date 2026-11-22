"""regionreuse.py UNIT ADDR [--json OUT]: frame-local reuse screen over whole loops (MATCHING_GUIDE 4.0r).
For every `for`/`while` statement of the function and every int-like local L used in it, rewrite every L in that loop
(declarations included) to another same-type local M that the loop does not mention, then fe the deck. The original
often shares one frame local between unrelated loops (load_vehicles: the XI/XF loops step source_y, not y), which a
single-site reuse (fnbeam localreuse) cannot reach. Prints rows per candidate, best first. Screen only: a hit still
needs a liveness review (M must be dead across the loop and not read after it before its next store)."""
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
            for M, t2 in types.items():
                if M == L or t2 != t or M in used: continue
                r2 = re.sub(r'\b%s\s+%s\b' % (re.escape(t).replace(r'\ ', r'\s+'), L), M, region)
                r2 = re.sub(r'\b%s\b' % L, M, r2)
                text = s[:b] + body[:st] + r2 + body[en:] + s[e:]
                key = '%s->%s@%d' % (L, M, s[:b + st].count('\n') + 1)
                if text in seen: continue
                seen.add(text); deck.append((key, text))
    print('candidates', len(deck), flush=True)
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
