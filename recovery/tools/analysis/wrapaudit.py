#!/usr/bin/env python3
"""wrapaudit.py [unit ...] [--exact] [--json OUT] [--quiet] [--show]
   wrapaudit.py --try [unit ...] [--json OUT]      (also screens the image's form at every DISAGREE site)
X-wrap site audit (MATCHING_GUIDE 4.0zi / 4.0zj, map.h's three wrap spellings).

Every image instruction of a function that reads MapIsFlat (0x0094988C) starts a site, and so does every wrap
shape (`test x,x; jge` then `cmp x,b` against MapLongitudeBounds) whose flat test reads a cached `MapIsFlat & 1`.  Each side's site is
classified by its arms (the x < 0 arm after the `test x,x` / `cmp x,0`, the x >= bounds arm after `cmp x,b`):
  INPLACE   both arms add/sub into the tested register itself and nothing copies the result out
            (wrap_x_in_place; also wrap_map_x / xrange when the argument is a dead temporary)
  NEW       an arm builds into a new register: `lea r2,[x+b]` / `mov r2,x; add` (N), `add b,x` into the
            bounds register (B, xrange's `return x + bounds`, also the ternary's when the bounds die), a
            copy-out `sub x,b; mov r2,x` (>N, in the arm or at the join: J>N), or a store of each arm (s)
            (wrap_map_x or xrange: the arms alone do not tell them apart, VC6 CSEs the ternary's bounds
            reads into one load as often as not, so the bounds column is a hint only)
  OTHER     no x < 0 / x >= bounds pair after the flat test (distance code, flat-only tests)
Signature: `b=H1` bounds loaded once after the flat test, `b=R0` bounds already in a register (hoisted above
the site), `b=Pn` n reads with some in the arms; per arm the destination X/N/B plus `>N` / `s`; `J>N`/`Js`
what the join does with x.
Image sites are paired with ours through fe's row alignment (nearest aligned row before the site), ours
are attributed to the source line that governs the flat test in the /FAsc listing (inlined code carries the
call site's line).  Source spelling per line: wrap_map_x / xrange / wrap_x_in_place / another *xrange helper
/ hand (MapIsFlat written out) / ? (nothing on the line).
Verdict: AGREE (same signature), FORM-OK (same form, other details: bounds reads, B against N), DISAGREE
(INPLACE against NEW: try the image's helper), UNPAIRED (no flat read of ours near the image's), OURS-ONLY.  Default: non-exact functions (feall-style: no BYTE_EXACT on the marker); --exact adds the
claimed ones (constraints: report only).
--try: per DISAGREE / FORM-OK site of a non-exact function, the line's helper replaced by each other helper alone, then
the window-improving singles of a function combined; each scored by sdeck's structural key and the site's own
window (fe --win: differing rows whose image address falls in the site, flat read .. arm end + 8).  WIN = the
site's window rows drop and the structural rungs (EH, named calls, branch counts) are not worse.  Screen only: confirm with
`recover measure`.  Lanes FE_PFX_BASE..+FE_JOBS-1; one /FAsc compile per unit."""
import sys, os, re, json, argparse, bisect
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE)); sys.path.insert(0, HERE)
import fe
from tailscan import compile_listing, lines_of

FLAT, BOUNDS = 0x0094988C, 0x00949870
HELPERS = ('wrap_map_x', 'xrange', 'wrap_x_in_place')
FORM_HELPER = {'INPLACE': 'wrap_x_in_place', 'NEW': 'wrap_map_x|xrange'}
SPELL = re.compile(r'\b(wrap_map_x|xrange|wrap_x_in_place|\w+_xrange|xrange_\w+)\s*\(')
REG = r'(?:e[abcd]x|e[sd]i|ebp|esp)'


def norm_img(lo, hi):
    out = []
    for i in fe.md.disasm(fe.imgbytes(lo, hi), lo):
        op = i.op_str.replace('[0x94988c]', '[FLAT]').replace('[0x949870]', '[BOUNDS]')
        if i.mnemonic.startswith('j') and re.fullmatch(r'0x[0-9a-f]+', op) and lo <= int(op, 16) < hi:
            op = hex(int(op, 16) - lo)  # local targets as offsets, like ours
        out.append((i.address - lo, i.mnemonic, op))
    return out


def norm_ours(c, sym):
    s = c.function(sym); sec = c.sections[s.section - 1]
    rel = sorted((r[0], r[1]) for r in sec.relocations); ro = [r[0] for r in rel]
    out = []
    for i in fe.md.disasm(sec.data, 0):
        op = i.op_str
        k = bisect.bisect_left(ro, i.address)
        while k < len(ro) and ro[k] < i.address + i.size:
            sy = c.symbols.get(rel[k][1]); name = sy.name if sy is not None else ''
            disp = int.from_bytes(sec.data[ro[k]:ro[k] + 4], 'little')
            tag = None
            if 'MapStorage' in name:
                tag = {0x1c: 'FLAT', 0: 'BOUNDS'}.get(disp)
            elif 'MapIsFlat' in name:
                tag = 'FLAT'
            elif 'MapLongitudeBounds' in name:
                tag = 'BOUNDS'
            if tag:
                op = re.sub(r'\[(?:0x%x|%d)\]' % (disp, disp), '[%s]' % tag, op)
            k += 1
        out.append((i.address, i.mnemonic, op))
    return out


def classify(ins, k):
    """ins = [(off, mnem, op)], k = index of the FLAT read -> (form, signature, end index)"""
    n = len(ins); at = {o: i for i, (o, _, _) in enumerate(ins)}
    lim = min(n, k + 24); j = k; x = None; jt = None; bl = 0; breg = None
    while j < lim:
        _, m, op = ins[j]
        if m == 'mov' and re.fullmatch(REG + r', dword ptr \[BOUNDS\]', op):
            breg = op.split(',')[0]; bl += 1
        mt = re.fullmatch(r'(\S+), \1', op) if m == 'test' else None
        mc = re.fullmatch(r'(.+), 0', op) if m == 'cmp' else None
        if (mt or mc) and j + 1 < n and ins[j + 1][1] in ('jge', 'jns', 'jl', 'js'):
            x = (mt or mc).group(1); jt = j + 1; break
        j += 1
    if x is None:
        return 'OTHER', '-', k
    hoist = breg is not None
    jtgt = ins[jt][2]
    tgt = at.get(int(jtgt, 16)) if re.fullmatch(r'0x[0-9a-f]+', jtgt) else None
    fall = jt + 1
    neg, pos = (fall, tgt) if ins[jt][1] in ('jge', 'jns') else (tgt, fall)
    if neg is None or pos is None or not 0 < neg - jt <= 8:
        return 'OTHER', 'x=%s' % x, k  # the x < 0 arm sits right after its test (the other may be laid apart)
    # arm 2 opens with cmp x, b (after a reload of the bounds, the ternary's per-arm read)
    reads = [0]
    while pos < n - 1 and ins[pos][1] == 'mov' and ins[pos][2].endswith('dword ptr [BOUNDS]'):
        reads[0] += 1; pos += 1
    _, m, op = ins[pos]
    if not (m == 'cmp' and op.startswith(x + ', ') and pos + 1 < n and ins[pos + 1][1] in ('jl', 'jge', 'jb', 'jae')):
        return 'OTHER', 'x=%s nocmp' % x, k
    b = op.split(', ', 1)[1]

    def arm(s, kind, stop):
        dest = None; tag = ''; i = s; loaded = set()
        while i < n and i < s + 8:
            o, m, op = ins[i]
            if stop is not None and o >= stop:
                break
            if m.startswith('j') or m == 'ret' or m == 'cmp':
                break
            if '[BOUNDS]' in op:
                reads[0] += 1
            a = op.split(', ')
            if m == 'mov' and len(a) == 2 and a[1] == 'dword ptr [BOUNDS]':
                loaded.add(a[0])
            if dest is None:
                if m == kind and a[0] == x:
                    dest = 'X'
                elif m == kind and a[0] == b and a[1] == x:
                    dest = 'B'
                elif m == kind and a[0] in loaded and a[1] == x:
                    dest = 'N'
                elif m == 'lea' and kind == 'add' and x in a[1]:
                    dest = 'X' if a[0] == x else 'N'
                elif m == 'mov' and len(a) == 2 and a[1] == x and re.fullmatch(REG, a[0]):
                    dest = 'N'
            elif m == 'mov' and len(a) == 2 and a[1] == x and dest == 'X':
                tag += '>N' if re.fullmatch(REG, a[0]) else 's'
            elif m == 'mov' and len(a) == 2 and '[' in a[0]:
                tag += 's'
            i += 1
        end = ins[i] if i < n else None
        join = None
        if end and end[1] == 'jmp' and re.fullmatch(r'0x[0-9a-f]+', end[2]):
            join = int(end[2], 16)
        return dest, tag, i, join

    jo = None
    # the flat test's own branch usually goes straight to the join
    for i in range(k + 1, jt):
        if ins[i][1] in ('jne', 'je') and re.fullmatch(r'0x[0-9a-f]+', ins[i][2]):
            jo = int(ins[i][2], 16)
    d1, t1, e1, j1 = arm(neg, 'add', None)
    join = j1 or jo
    d2, t2, e2, _ = arm(pos + 2, 'sub', join)
    # what the join does with x
    jtag = ''
    if join is not None and join in at:
        o, m, op = ins[at[join]]
        a = op.split(', ')
        if m == 'mov' and len(a) == 2 and a[1] == x:
            jtag = 'J>N' if re.fullmatch(REG, a[0]) else 'Js'
    bsig = ('b=H%d' % bl) if hoist and not reads[0] else ('b=R%d' % bl if not hoist and not reads[0] else 'b=P%d' % (bl + reads[0]))
    sig = '%s a1=%s%s a2=%s%s %s' % (bsig, d1, t1, d2, t2, jtag)
    arms = [(d1, t1), (d2, t2)]
    if any(d in ('B', 'N') or '>N' in t or 's' in t for d, t in arms) or jtag == 'J>N':
        form = 'NEW'
    elif d1 is None and d2 is None:
        form = 'OTHER'
    else:
        form = 'INPLACE'
    return form, sig.strip(), max(e1, e2)


XTEST = ('jge', 'jns', 'jl', 'js')


def sites(ins):
    """site starts: every MapIsFlat read, plus every wrap shape whose flat test reads a cached copy (the
    `MapIsFlat & 1` CSE'd into a slot or register): `test x,x; jge` with one arm adding to x and the other
    opening `cmp x,b` against the bounds.  A shape start backs up to just after the previous branch."""
    n = len(ins); at = {o: i for i, (o, _, _) in enumerate(ins)}
    out = [k for k, (_, m, op) in enumerate(ins) if '[FLAT]' in op]
    covered = set()
    for k in out:
        f, _, e = classify(ins, k)
        if f != 'OTHER':
            covered.update(range(k, min(e, k + 30) + 1))
    for j in range(n - 1):
        _, m, op = ins[j]
        mt = re.fullmatch(r'(\S+), \1', op) if m == 'test' else re.fullmatch(r'(.+), 0', op) if m == 'cmp' else None
        if not mt or ins[j + 1][1] not in XTEST or j in covered:
            continue
        x = mt.group(1); tgt = ins[j + 1][2]
        if not re.fullmatch(r'0x[0-9a-f]+', tgt) or int(tgt, 16) not in at:
            continue
        pos = at[int(tgt, 16)] if ins[j + 1][1] in ('jge', 'jns') else j + 2
        while pos < n - 1 and ins[pos][1] == 'mov' and ins[pos][2].endswith('dword ptr [BOUNDS]'):
            pos += 1
        if not (ins[pos][1] == 'cmp' and ins[pos][2].startswith(x + ', ')):
            continue
        neg = at[int(tgt, 16)] if ins[j + 1][1] in ('jl', 'js') else j + 2
        if not any((o[1] in ('add', 'lea') and x in o[2]) or (o[1] == 'mov' and o[2].endswith(', ' + x))
                   for o in ins[neg:neg + 3]):
            continue  # on_map's `x >= 0 && x < bounds`, not a wrap
        b = ins[pos][2].split(', ', 1)[1]
        near = ins[max(0, j - 6):j] + ins[pos:pos + 1]
        if b != 'dword ptr [BOUNDS]' and not any(o[1] == 'mov' and o[2] == b + ', dword ptr [BOUNDS]' for o in near) \
                and '[BOUNDS]' not in ''.join(o[2] for o in ins[j:pos + 4]):
            continue
        s = j
        while s > max(0, j - 6) and not (ins[s - 1][1].startswith('j') or ins[s - 1][1] in ('ret', 'call')):
            s -= 1
        out.append(s)
    return sorted(set(out))


def spelling(src, line):
    """the wrap spelling of source line `line` (1-based) and the statement's continuation lines"""
    if not line:
        return '?', None
    for ln in range(line, min(len(src), line + 4) + 1):
        t = src[ln - 1].split('//')[0]
        ms = SPELL.findall(t)
        if ms:
            return (ms[0] if len(set(ms)) == 1 else '+'.join(ms)), ln
        if 'MapIsFlat' in t:
            return 'hand', ln
        if t.rstrip().endswith((';', '{', '}')) and ln > line:
            break
    return '?', None


def audit_fn(unit, addr, text, src, c, cod, exact):
    idn = fe.ident(text, addr)
    if not idn:
        return []
    sym, lo, hi = idn
    I = norm_img(lo, hi)
    isites = sites(I)
    if not isites:
        return []
    try:
        O = norm_ours(c, sym)
    except Exception:
        return [dict(unit=unit, addr='%08X' % addr, sym=sym, exact=exact, img='%x' % (lo + I[k][0]),
                     form='?', verdict='NOSYM') for k in isites]
    r = fe.evaluate(c, text, addr)
    pairs = [(o[0], c_[0]) for kk, o, c_ in r['rows'] if kk == '  ' and o and c_]
    po = [p[0] for p in pairs]
    osites = sites(O); ooffs = [O[k][0] for k in osites]; used = set()
    lines = lines_of(cod, sym, os.path.basename(unit).lower())
    loffs = sorted(lines)
    # pair globally, cheapest first: |our offset - offset predicted from the nearest aligned row before the
    # image site| (blocks move, so no order is assumed)
    icls = [classify(I, k) for k in isites]; ocls = [classify(O, k) for k in osites]
    cost = []
    for a_, k in enumerate(isites):
        ioff = I[k][0]; q = bisect.bisect_right(po, ioff) - 1
        pred = pairs[q][1] + (ioff - pairs[q][0]) if q >= 0 else ioff
        for b_, o in enumerate(ooffs):
            cost.append((abs(o - pred) + (0 if icls[a_][0] == ocls[b_][0] else 24), a_, b_))
    match = {}
    for cst, a_, b_ in sorted(cost):
        if cst <= 400 and a_ not in match and b_ not in used:
            match[a_] = b_; used.add(b_)
    out = []
    for a_, k in enumerate(isites):
        ioff = I[k][0]
        f_i, s_i, e_i = icls[a_]
        row = dict(unit=unit, addr='%08X' % addr, sym=sym, exact=exact, img='%x' % (lo + ioff),
                   iend='%x' % (lo + I[min(e_i, len(I) - 1)][0]), form=f_i, sig=s_i)
        if a_ not in match:
            if f_i != 'OTHER':
                row.update(verdict='UNPAIRED'); out.append(row)
            continue
        idx = match[a_]
        ko = osites[idx]; f_o, s_o, _ = classify(O, ko)
        li = bisect.bisect_right(loffs, O[ko][0]) - 1
        ltag = lines.get(loffs[li]) if li >= 0 else None
        line = int(ltag[1:]) if ltag and ltag.startswith('L') else None
        sp, sline = spelling(src, line)
        v = 'AGREE' if (f_o, s_o) == (f_i, s_i) else 'FORM-OK' if f_o == f_i else 'DISAGREE'
        if f_i == 'OTHER' and f_o == 'OTHER':
            v = 'AGREE'
        row.update(ours='%x' % O[ko][0], oform=f_o, osig=s_o, line=sline or line, spell=sp, verdict=v,
                   want=FORM_HELPER.get(f_i))
        if v != 'AGREE':
            row['iwin'] = ['%x %s %s' % (lo + o, m, op) for o, m, op in I[k:k + 16]]
            row['owin'] = ['%x %s %s' % (o, m, op) for o, m, op in O[ko:ko + 16]]
        out.append(row)
    for idx, ko in enumerate(osites):
        if idx in used:
            continue
        f_o, s_o, _ = classify(O, ko)
        if f_o == 'OTHER':
            continue
        li = bisect.bisect_right(loffs, O[ko][0]) - 1
        ltag = lines.get(loffs[li]) if li >= 0 else None
        line = int(ltag[1:]) if ltag and ltag.startswith('L') else None
        sp, sline = spelling(src, line)
        out.append(dict(unit=unit, addr='%08X' % addr, sym=sym, exact=exact, img='-', form='-', sig='',
                        ours='%x' % O[ko][0], oform=f_o, osig=s_o, line=sline or line, spell=sp,
                        verdict='OURS-ONLY'))
    return out


def markers(text, exact):
    for m in re.finditer(r'// ORIGINAL: 0x([0-9A-F]{8}) \S+ 0x[0-9A-Fa-f]+-0x[0-9A-Fa-f]+([^\n]*)', text):
        ex = 'BYTE_EXACT' in m.group(2)
        if exact or not ex:
            yield int(m.group(1), 16), ex


def audit_unit(unit, pfx, exact, srcpath=None):
    srcpath = srcpath or fe.R + '/' + unit
    text = open(srcpath, encoding='latin-1').read()
    if 'MapIsFlat' not in text and not SPELL.search(text) and 'map.h' not in text:
        return []
    c, cod = compile_listing(unit, srcpath, pfx)
    if c is None:
        return [dict(unit=unit, addr='?', verdict='COMPILE-FAIL')]
    src = text.split('\n'); res = []
    for a, ex in markers(text, exact):
        try:
            res += audit_fn(unit, a, text, src, c, cod, ex)
        except Exception as e:
            res.append(dict(unit=unit, addr='%08X' % a, verdict='ERROR %r' % e))
    return res


def fmt(r):
    if 'form' not in r:
        return '%-22s %s %s' % (r['unit'], r['addr'], r['verdict'])
    return '%-9s %-22s %s %-7s L%-5s %-16s img %-8s %-22s ours %-8s %-22s %s' % (
        r['verdict'], r['unit'][4:], r['addr'], r['img'], r.get('line'), r.get('spell'), r['form'], r.get('sig'),
        r.get('oform', ''), r.get('osig', ''), '(exact)' if r['exact'] else '')


# ---------------------------------------------------------------- --try
def score(unit, addr, lo, hi, text, pfx, wins):
    """sdeck's structural key (EH, named calls, branch counts, hunks, rows) plus the image rows of each window"""
    import sdeck
    path = '%s/wa%s.cpp' % (sdeck.SCR, pfx); open(path, 'w', encoding='latin-1').write(text)
    c, err = fe.compile_unit('src/' + unit, path, str(pfx))
    if c is None:
        return None
    r = fe.evaluate(c, text, addr, wins)
    if 'error' in r:
        return None
    sym = fe.ident(text, addr)[0]; s = c.function(sym); sec = c.sections[s.section - 1]
    cf = lambda ins: [('jcc' if i.mnemonic[0] == 'j' and i.mnemonic != 'jmp' else i.mnemonic) for i in ins
                      if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    a = cf(fe.md.disasm(fe.imgbytes(lo, hi), lo)); b = cf(fe.md.disasm(sec.data, 0))
    import collections, difflib
    ca, cb = collections.Counter(a), collections.Counter(b)
    cnt = sum(abs(ca[k] - cb[k]) for k in set(ca) | set(cb))
    h = sum(1 for op in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if op[0] != 'equal')
    d = sdeck.CL.diff(c, text, addr); named = None
    if d:
        ci, co = d; named = sum(((ci - co) + (co - ci)).values())
    return dict(key=(sdeck.ehdist(lo, c, sym), named, cnt, h, r['diff']), win=r['win'], exact=r['exact'])


def try_function(unit, addr, rows, pfx0, jobs):
    text = open(fe.R + '/' + unit, encoding='latin-1').read(); L = text.split('\n')
    sym, lo, hi = fe.ident(text, int(addr, 16))
    tsites = [r for r in rows if r['verdict'] in ('DISAGREE', 'FORM-OK') and r.get('spell') in HELPERS and r.get('line')]
    if not tsites:
        return None
    wins = [(int(r['img'], 16), int(r['iend'], 16) + 8) for r in tsites]

    def variant(assign):
        LL = list(L)
        for r, h in assign:
            ln = r['line'] - 1
            LL[ln] = re.sub(r'\b%s\s*\(' % r['spell'], h + '(', LL[ln], count=1)
        return '\n'.join(LL)

    deck = [('base', [])]
    for i, r in enumerate(tsites):
        for h in HELPERS:
            if h != r['spell']:
                deck.append(('%d:%s' % (i, h), [(r, h)]))
    res = {}

    def lane(k):
        for i in range(k, len(deck), jobs):
            key, asg = deck[i]; res[key] = score(unit[4:], int(addr, 16), lo, hi, variant(asg), pfx0 + k, wins)
    score(unit[4:], int(addr, 16), lo, hi, text, pfx0, wins)  # warm caches serially
    with ThreadPoolExecutor(jobs) as ex:
        list(ex.map(lane, range(jobs)))
    base = res.get('base')
    if not base:
        return dict(unit=unit, addr=addr, base=None, singles=[], combined=None)
    singles = []
    for key, val in res.items():
        if key == 'base' or val is None:
            continue
        i, h = key.split(':'); i = int(i); r = tsites[i]
        singles.append(dict(i=i, site=r['img'], line=r['line'], spell=r['spell'], to=h, want=r['want'],
                            key=val['key'], win=val['win'][i], bwin=base['win'][i], exact=val['exact'],
                            struct_ok=val['key'][:3] <= base['key'][:3]))
    singles.sort(key=lambda s: (s['i'], s['win'], s['key']))
    # combined: per site the single with the fewest window rows when it beats the base window and keeps structure
    pick = {}
    for s in singles:
        if s['struct_ok'] and s['win'] < s['bwin'] and (s['i'] not in pick or (s['win'], s['key']) < (pick[s['i']]['win'], pick[s['i']]['key'])):
            pick[s['i']] = s
    comb = None
    if len(pick) > 1:
        v = score(unit[4:], int(addr, 16), lo, hi, variant([(tsites[i], s['to']) for i, s in pick.items()]), pfx0, wins)
        comb = dict(sites=[(s['line'], s['spell'], s['to']) for s in pick.values()], **(v or {}))
    return dict(unit=unit, addr=addr, sym=sym, base=base, singles=singles, combined=comb,
                picks=[(s['line'], s['spell'], s['to']) for s in pick.values()])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('units', nargs='*')
    ap.add_argument('--exact', action='store_true')
    ap.add_argument('--json')
    ap.add_argument('--quiet', action='store_true')
    ap.add_argument('--try', dest='try_', action='store_true')
    ap.add_argument('--src')
    ap.add_argument('--show', action='store_true', help='print both windows of every non-AGREE site')
    a = ap.parse_args()
    cc = json.load(open(fe.MAIN + '/build/compile_commands.json'))
    units = [e['file'][len(fe.MAIN) + 1:] for e in cc if e['file'].startswith((fe.MAIN + '/game/', fe.MAIN + '/libs/'))]
    if a.units:
        units = [u for u in units if u in a.units or os.path.basename(u) in a.units]
    jobs = int(os.environ.get('FE_JOBS', '5')); base = int(fe.PFX)
    fe.compile_cmd(units[0])
    res = {}

    def lane(k):
        for i in range(k, len(units), jobs):
            res[units[i]] = audit_unit(units[i], str(base + k), a.exact, a.src if a.src and len(units) == 1 else None)
    with ThreadPoolExecutor(jobs) as ex:
        list(ex.map(lane, range(jobs)))
    rows = [r for u in units for r in res.get(u, [])]
    if not a.quiet:
        for r in rows:
            print(fmt(r))
            if a.show and 'iwin' in r:
                for p, q in zip(r['iwin'], r['owin']):
                    print('      %-44s | %s' % (p, q))
    cnt = {}
    for r in rows:
        k = (r['verdict'], r.get('exact', False)); cnt[k] = cnt.get(k, 0) + 1
    print('SUMMARY', ' '.join('%s%s=%d' % (v, '(exact)' if e else '', n) for (v, e), n in sorted(cnt.items())))
    tries = []
    if a.try_:
        fns = {}
        for r in rows:
            if not r.get('exact') and r['verdict'] in ('DISAGREE', 'FORM-OK'):
                fns.setdefault((r['unit'], r['addr']), []).append(r)
        for (u, ad), rr in sorted(fns.items()):
            t = try_function(u, ad, rr, base, jobs)
            if not t:
                continue
            tries.append(t)
            print('TRY', u, ad, t.get('sym', '')[:40], 'base', t['base'] and t['base']['key'])
            for s in t['singles']:
                print('   %-6s L%-5s %s %-16s -> %-16s want %-16s win %d -> %d %s%s' % (
                    'WIN' if s['struct_ok'] and s['win'] < s['bwin'] else '', s['line'], s['site'], s['spell'], s['to'],
                    s['want'], s['bwin'], s['win'], s['key'], ' EXACT' if s['exact'] else ''))
            if t['combined']:
                print('   COMBINED', t['combined'].get('sites'), t['combined'].get('key'), t['combined'].get('win'))
    if a.json:
        json.dump(dict(rows=rows, tries=tries), open(a.json, 'w'), indent=1, default=str)


if __name__ == '__main__':
    main()
