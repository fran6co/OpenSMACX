#!/usr/bin/env python3
"""premention.py <unit> <0xADDR> [--at top|decl] [--max N] [--only RE] [--write-best OUT.cpp] [--json OUT]

Screens "first-mention" edits: a dead read `(void)(EXPR);` inserted at the top of the function, one per candidate
expression of the body (parameters, globals, `this` members, member chains and constant subscripts). Such a statement
emits no code but renumbers the front end's symbols and the back end's memory-cache symbols (README.md here):
  - the per-function symbol number of a variable/global (BACKEND 36): the commutative operand key;
  - the creation order of the memory-cache symbol of a global field (kind 7), hence the order in which the
    allocator creates its web and the candidate id it pops (BACKEND 21): dropped-web load order, edge-reload order,
    serving ties.
Every variant is measured with fe (perm.run_deck, lanes FE_PFX_BASE..+FE_JOBS-1); output: rows per variant, best first.
Run from the worktree root."""
import sys, os, re, json, argparse
R = os.getcwd(); sys.path.insert(0, R + '/recovery/tools')
import perm
KW = set('if else for while do return break continue switch case default goto sizeof int char short long unsigned signed '
         'void const static struct class union enum typedef float double bool true false new delete this operator '
         'inline register volatile extern BOOL TRUE FALSE NULL nullptr uint32_t int32_t uint16_t int16_t uint8_t int8_t size_t'.split())
def find_function(text, addr):
    m = re.search(r'ORIGINAL:\s*0x%s\s+(\S+)' % addr.upper().replace('0X', ''), text, re.I)
    if not m: sys.exit('no ORIGINAL marker for %s' % addr)
    dec = m.group(1)
    if dec.startswith('?'):
        parts = dec[1:].split('@@')[0].split('@')
        name = '::'.join(reversed(parts[1:])) + ('::' if len(parts) > 1 else '') + parts[0]
    else: name = dec.lstrip('_')
    # the definition: a line at column 0 naming the function, followed by its body
    for d in re.finditer(r'(?m)^(?![ \t/*])[^\n;]*\b%s\s*\(' % re.escape(name), text, re.I):
        b = text.find('{', d.end())
        if text.find(';', d.end(), b) >= 0 and text[d.end():b].count(')') and ';' in text[d.end():b].split(')')[-1]: continue
        e = text.find('\n}', b)
        return b, e
    # fallback (marker names that are not the source name): the first column-0 definition after the marker
    for d in re.finditer(r'(?m)^(?![ \t/*#])[^\n;]*\w\s*\([^;{]*\)\s*(?:const\s*)?\{', text[m.end():]):
        b = m.end() + d.end() - 1
        return b, text.find('\n}', b)
    sys.exit('no definition of %s' % name)
def candidates(body, sig):
    toks = []
    sig_params = re.findall(r'(\w+)\s*(?:,|\))', sig)
    body_ = re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', ' ', body, flags=re.S)
    decl = set(re.findall(r'\b(?:int|char|short|long|unsigned|BOOL|bool|uint32_t|uint8_t|int8_t|int16_t|uint16_t|float|double|\w+\s*\*)\s+\**\s*(\w+)\s*(?:=|;|\[|,)', body_))
    decl |= set(re.findall(r'\b\w+\s*\*\s*(\w+)\s*=', body_))
    seen = []
    for m in re.finditer(r'(?<![\w.>])([A-Za-z_]\w*)((?:\s*(?:\.|->)\s*\w+|\[\s*(?:\d+|[A-Z_][A-Z0-9_]*)\s*\])*)', body_):
        root, chain = m.group(1), m.group(2)
        nxt = body_[m.end():m.end() + 3].lstrip()
        if root in KW or root in decl and root not in sig_params: continue
        if nxt.startswith('(') : # a call: keep the object part of a member call only
            parts = re.split(r'(?=\.|->|\[)', chain.replace(' ', ''))
            chain = ''.join(parts[:-1]) if parts and parts[-1] else ''
            if not chain and not parts: continue
            if not chain: continue
        if re.fullmatch(r'[A-Z][A-Z0-9_]+', root) and not chain: continue      # macro constants
        chain = re.sub(r'\s+', '', chain)
        # every prefix of the chain is a candidate
        parts = re.findall(r'(?:\.|->)\w+|\[[^\]]+\]', chain)
        for k in range(0, len(parts) + 1):
            e = root + ''.join(parts[:k])
            if e not in seen: seen.append(e)
    return seen
def object_globals(unit, addr, path):
    """Names of the data globals the compiled function references (relocations of its COMDAT), so that globals read
    only inside inline helpers (MapLongitude through wrap_map_x, MapStorage through map_loc) are candidates too."""
    import fe
    c, err = fe.compile_unit(unit, path, int(os.environ.get('FE_PFX_BASE', '0')), int(addr, 16))
    if c is None: return []
    idn = fe.ident(open(path, encoding='latin-1').read(), int(addr, 16))
    try: f = c.function(idn[0])
    except Exception: return []
    out = []
    for off, si, ty in c.sections[f.section - 1].relocations:
        n = c.symbols[si].name
        m = re.match(r'\?(\w+)@@3', n)
        if m and m.group(1) not in out: out.append(m.group(1))
    return out
def blank(s):
    """comments and literals replaced by spaces (offsets preserved)"""
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', lambda m: re.sub(r'[^\n]', ' ', m.group(0)), s, flags=re.S)
def statement_starts(text, b, e, lines=None):
    L = text.split('\n'); offs = []; off = 0
    for ln in L: offs.append(off); off += len(ln) + 1
    out = []
    for n in range(1, len(L) + 1):
        if offs[n - 1] <= b or offs[n - 1] > e: continue
        cur = L[n - 1].strip(); k = n - 2
        while k >= 0 and not L[k].strip(): k -= 1
        prev = re.sub(r'\s*//.*$', '', L[k]).rstrip() if k >= 0 else '{'
        if not cur or cur.startswith(('else', '}', 'case', 'default', '//', '/*', '#', '&&', '||', ')', '{')) or not prev.endswith((';', '{', '}', ':')): continue
        if re.match(r'\w+\s*:(?!:)', cur): continue   # a label
        out.append((n, offs[n - 1], re.match(r'\s*', L[n - 1]).group(0)))
    return out
def mid_deck(text, b, e, cands, at=(), cap=0):
    """(key, text) variants: candidate c at statement start p, for p before c's first mention, one p per class of
    equal 'symbols already mentioned' (the event index), excluding the top class (already swept by the top mode)."""
    body = blank(text[b + 1:e]); base = b + 1
    first = {}
    for m in re.finditer(r'(?<![\w.>])([A-Za-z_]\w*)((?:\s*(?:\.|->)\s*\w+|\[\s*(?:\d+|[A-Z_][A-Z0-9_]*)\s*\])*)', body):
        root = m.group(1)
        if root in KW: continue
        nxt = body[m.end():m.end() + 40]
        if re.match(r'\s*(?:\(|::|<|\*+\s*[A-Za-z_]|&\s*[A-Za-z_]\w*\s*[=;,)]|[A-Za-z_])', nxt): continue   # calls, types, scopes
        parts = re.findall(r'(?:\.|->)\w+|\[[^\]]+\]', re.sub(r'\s+', '', m.group(2)))
        for k in range(len(parts) + 1):
            first.setdefault(root + ''.join(parts[:k]), base + m.start())
    events = sorted(set(first.values()))
    import bisect
    starts = statement_starts(text, b, e)
    if at:
        L = text.split('\n'); offs = []; off = 0
        for ln in L: offs.append(off); off += len(ln) + 1
        for n in at:
            if not any(s[0] == n for s in starts): starts.append((n, offs[n - 1], re.match(r'\s*', L[n - 1]).group(0)))
        starts.sort()
    deck = []
    for c in cands:
        F = first.get(c, e + 1)
        seen = {}; forced = []
        for n, pos, ind in starts:
            if pos > F: break
            cls = bisect.bisect_left(events, pos)
            if n in at: forced.append((n, pos, ind)); continue
            if cls == 0: continue
            seen.setdefault(cls, (n, pos, ind))
        keep = [seen[k] for k in sorted(seen)]
        if cap: keep = keep[-cap:]          # the classes nearest to the first mention: the smallest moves
        for n, pos, ind in sorted(set(keep + forced)):
            deck.append((('L%d' % n, c), text[:pos] + ind + '(void)(%s); // WORKAROUND(decl): first mention\n' % c + text[pos:]))
    return deck
def main():
    ap = argparse.ArgumentParser(); ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('--max', type=int, default=400)
    ap.add_argument('--only'); ap.add_argument('--json'); ap.add_argument('--write-best'); ap.add_argument('--top', type=int, default=15)
    ap.add_argument('--list', action='store_true'); ap.add_argument('--pairs', action='store_true', help='also two pre-mentions (of the 12 best singles), both orders')
    ap.add_argument('--src', help='start from this text of the unit (e.g. a previous --write-best) instead of the worktree file')
    ap.add_argument('--extra', default='', help='comma-separated extra expressions (globals read only inside inline helpers)')
    ap.add_argument('--trace', help='an idsim/vc6trace log: its named globals (?Name@@3...) are added as candidates')
    ap.add_argument('--lines', help='A-B: try every candidate at every statement start of these unit lines')
    ap.add_argument('--greedy', type=int, default=0, help='up to N rounds: keep the best variant, then add one more pre-mention (before or after the kept ones)')
    ap.add_argument('--after', action='store_true', help='insert after the existing leading (void) lines instead of before them')
    ap.add_argument('--mid', action='store_true', help='one pre-mention per candidate at each statement start of the body '
                    'that is before its first mention and that differs from the top (and from the other kept positions) '
                    'in which symbols are already mentioned (first-mention equivalence classes)')
    ap.add_argument('--cap', type=int, default=0, help='with --mid: at most N position classes per candidate, nearest its first mention')
    ap.add_argument('--at', type=int, action='append', default=[], help='with --mid: also every candidate at this unit line (e.g. the first divergent statement)')
    a = ap.parse_args()
    unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    addr = a.addr.upper().replace('0X', '')
    text = open(a.src or (R + '/' + unit), encoding='latin-1').read()
    b, e = find_function(text, addr)
    if a.after:
        while True:
            m = re.match(r'\n    \(void\)\([^\n]*', text[b + 1:])
            if not m: break
            b += m.end()
    sig = text[text.rfind('\n', 0, text.rfind(')', 0, b)) - 400 if False else max(0, b - 600):b]
    sig = sig[sig.rfind('\n\n') + 1:] if '\n\n' in sig else sig
    cands = candidates(text[b + 1:e], sig)
    cands += [x for x in a.extra.split(',') if x and x not in cands]
    cands += [g for g in object_globals(unit, addr, a.src or (R + '/' + unit)) if g not in cands]
    if a.trace:
        for g in re.findall(r'\?(\w+)@@3', open(a.trace, errors='replace').read()):
            if g not in cands: cands.append(g)
    if a.only: cands = [c for c in cands if re.search(a.only, c)]
    cands = cands[:a.max]
    if a.list: print('\n'.join(cands)); return
    def variant(exprs, text=text, b=b):
        ins = ''.join('\n    (void)(%s); // WORKAROUND(decl): first mention' % x for x in exprs)
        return text[:b + 1] + ins + text[b + 1:]
    if a.lines:
        # one pre-mention at each statement start of a line range (absolute line numbers of the unit file)
        A, B_ = [int(x) for x in a.lines.split('-')]
        L = text.split('\n'); starts = []; off = 0; offs = []
        for ln in L: offs.append(off); off += len(ln) + 1
        # clip the range to the function body (b..e) and the file
        A = max(A, text.count('\n', 0, b) + 2, 1); B_ = min(B_, text.count('\n', 0, e) + 1, len(L))
        for n in range(A, B_ + 1):
            cur = L[n - 1].strip(); k = n - 2
            while k >= 0 and not L[k].strip(): k -= 1
            prev = L[k].rstrip() if k >= 0 else '{'
            if not cur or cur.startswith(('else', '}', 'case', 'default', '//', '#', '&&', '||', ')')) or not prev.endswith((';', '{', '}')): continue
            if offs[n - 1] <= b or offs[n - 1] > e: continue
            starts.append(n)
        deck = [((), text)]
        for n in starts:
            for c in cands:
                pos = offs[n - 1]; ind = re.match(r'\s*', L[n - 1]).group(0)
                deck.append((('L%d' % n, c), text[:pos] + ind + '(void)(%s); // WORKAROUND(decl): first mention\n' % c + text[pos:]))
        res = perm.run_deck(unit, addr, deck, int(os.environ.get('FE_JOBS', '5')))
        print('base rows %d; %d positions x %d candidates' % ([r for r in res if r[3] == ()][0][1], len(starts), len(cands)))
        for w, dd, ex, key in res[:a.top]: print('%5d %s %s' % (dd, 'EXACT' if ex else '     ', ' '.join(key) or '(base)'))
        if a.write_best:
            best = min(res, key=lambda r: r[1]); open(a.write_best, 'w', encoding='latin-1').write(dict(deck)[best[3]]); print('wrote', a.write_best, best[3], best[1])
        return
    if a.mid:
        deck = [((), text)] + mid_deck(text, b, e, cands, a.at, a.cap)
        print('mid: %d variants' % (len(deck) - 1), flush=True)
        res = perm.run_deck(unit, addr, deck, int(os.environ.get('FE_JOBS', '5')))
        base = [r for r in res if r[3] == ()][0][1]
        print('base rows %d' % base)
        for w, dd, ex, key in res[:a.top]: print('%5d %s %s' % (dd, 'EXACT' if ex else '     ', ' '.join(key) or '(base)'))
        print('compile failures: %d' % sum(1 for r in res if r[1] >= 9999))
        if a.json: json.dump(dict(unit=unit, addr=addr, base=base, n=len(deck) - 1,
                                  res=[{'key': list(r[3]), 'rows': r[1], 'exact': r[2]} for r in res if r[1] < 9999]), open(a.json, 'w'), indent=0)
        if a.write_best:
            best = min(res, key=lambda r: r[1])
            if best[3]: open(a.write_best, 'w', encoding='latin-1').write(dict(deck)[best[3]]); print('wrote', a.write_best, best[3], best[1])
        return
    if a.greedy:
        jobs = int(os.environ.get('FE_JOBS', '5')); kept = []; log = []
        res = perm.run_deck(unit, addr, [((), text)], 1); cur = res[0][1]; base = cur
        print('base rows %d; %d candidates' % (cur, len(cands)))
        for rnd in range(a.greedy):
            deck = []
            for c in cands:
                if c in kept: continue
                for k in sorted(set([0, len(kept)])):
                    deck.append((tuple(kept[:k] + [c] + kept[k:]), variant(kept[:k] + [c] + kept[k:])))
            res = perm.run_deck(unit, addr, deck, jobs)
            best = min(res, key=lambda r: (r[1], len(r[3])))
            print('round %d: best %d %s (%d variants, %d below %d)' % (rnd + 1, best[1], ' ; '.join(best[3]), len(deck), sum(1 for r in res if r[1] < cur), cur))
            log.append(dict(round=rnd + 1, rows=best[1], keep=list(best[3]), below=[(list(r[3]), r[1]) for r in res if r[1] < cur][:20]))
            if best[1] >= cur: break
            cur = best[1]; kept = list(best[3])
            if best[2]: print('EXACT'); break
        if a.json: json.dump(dict(unit=unit, addr=addr, base=base, final=cur, kept=kept, log=log), open(a.json, 'w'), indent=1)
        if a.write_best and kept: open(a.write_best, 'w', encoding='latin-1').write(variant(kept)); print('wrote', a.write_best)
        return
    deck = [((), text)] + [((c,), variant([c])) for c in cands]
    res = perm.run_deck(unit, addr, deck, int(os.environ.get('FE_JOBS', '5')))
    base = [r for r in res if r[3] == ()][0]
    print('base rows %d; %d variants' % (base[1], len(cands)))
    ok = [r for r in res if r[1] < 9999]
    if a.pairs:
        singles = [r[3][0] for r in sorted(ok, key=lambda r: r[1]) if r[3]][:12]
        deck2 = [((x, y), variant([x, y])) for x in singles for y in singles if x != y]
        res += perm.run_deck(unit, addr, deck2, int(os.environ.get('FE_JOBS', '5')))
        res.sort(key=lambda r: (r[0], r[1]))
    for w, dd, ex, key in res[:a.top]: print('%5d %s %s' % (dd, 'EXACT' if ex else '     ', ' + '.join(key) or '(base)'))
    nfail = sum(1 for r in res if r[1] >= 9999)
    print('compile failures: %d' % nfail)
    if a.json: json.dump([{'key': list(r[3]), 'rows': r[1], 'exact': r[2]} for r in res], open(a.json, 'w'), indent=0)
    if a.write_best:
        best = min(res, key=lambda r: r[1]); open(a.write_best, 'w', encoding='latin-1').write(variant(list(best[3])) if best[3] else text); print('wrote', a.write_best, best[3], best[1])
if __name__ == '__main__': main()
