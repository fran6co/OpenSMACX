#!/usr/bin/env python3
"""cmpflip.py: comparison-orientation sweep (MATCHING_GUIDE 4.0zi: operand order is not neutral for VC6).

  cmpflip.py --sites <unit> <addr>                 list the mirrorable comparison sites of one function
  cmpflip.py --fn <unit> <addr> [--show N]         sweep one function and print the ranked variants
  cmpflip.py LIST OUTDIR [--skip A,..]             sweep every `unit addr` line of LIST (resumable, OUTDIR/log.jsonl)
  cmpflip.py --from FEALL.json OUTDIR [--skip ..]  same, over the non-exact, unclaimed functions of a feall --all pass
  cmpflip.py --cover CMPSCAN.json                  which cmpscan SWAP rows fall on a line with a site (coverage check)

A site is a relational or equality comparison (`<`, `<=`, `>`, `>=`, `==`, `!=`) whose two operands are simple:
identifiers, members (`.`, `->`), subscripts, constants, casts, unary `-`/`!`/`~`/`*`/`&` and arithmetic or shifts
of those (they bind tighter, so swapping the text is safe). An operand with a call (or a function-like macro), `++`,
`--`, an assignment, a `_cast<>` or a comparison at its own level is skipped, as are preprocessor lines and operands
holding a comment; an operand that spans lines is rewritten on one line. `(x & K) == 0` is not moved to
`0 == (x & K)` unless CF_MASKZERO=1 (that spelling defeats VC6's `test [m],K` fold; the image never wanted it). The variant writes the mirror (`a < b` ->
`b > a`, `a == b` -> `b == a`): exactly equivalent for integers and for floats alike (a NaN fails `a < b` and
`b > a` the same way), so no semantics change; only the evaluation order of two side-effect-free operands moves.

Per function: every site alone (level 1), then pairs among the CF_TOP (default 12) best level-1 sites whose key
differs from the base without hurting structure (EH, calls, frame, a count or hunk rise), up to CF_MAX2 (150). Each variant is ranked by the sdeck key extended with the frame size:
(EH depth distance, named-call distance, |frame - image frame|, jcc/jmp/call/ret count distance, hunks, rows);
a variant is kept (`best`) when it beats the base: EH and calls first, then frame, then fnsweep.better on the rest.
A rows-only win whose newly matching image rows are all reg-reg `cmp`s still preceded by a differing load is
labelled `regswap` and never kept: the operands sat in each other's registers, the source order was already the
image's, and the mirror only cancelled the swap (propose_proto, draw_commerce, veh_draw, help_tech_info, 2026-11-26).
The best variant's whole file goes to OUTDIR/<addr>_<key>.cpp; `exact` lists the variants that read fe-exact.
Lanes FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1. Screen only: apply by hand, confirm with fe.py / recover measure."""
import sys, os, re, json, collections, difflib
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S)
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, sdeck, fnsweep, callees as CL
from rules import mask

R = fe.R
MAX2 = int(os.environ.get('CF_MAX2', '150'))
TOP = int(os.environ.get('CF_TOP', '12'))
MASKZERO = os.environ.get('CF_MASKZERO') == '1'
MARK = re.compile(r'// ORIGINAL: (0x[0-9A-F]{8}) \S+ (0x[0-9A-Fa-f]+)-(0x[0-9A-Fa-f]+)')
OPS3 = ('<<=', '>>=', '...')
OPS2 = ('->', '++', '--', '<<', '>>', '<=', '>=', '==', '!=', '&&', '||', '+=', '-=', '*=', '/=', '%=', '&=', '|=',
        '^=', '::')
CMP = {'<': '>', '>': '<', '<=': '>=', '>=': '<=', '==': '==', '!=': '!='}
ASSIGN = {'=', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '<<=', '>>='}
STOP = {',', ';', '{', '}', '?', ':', '&&', '||', '|', '^'} | ASSIGN
KW_STOP = {'return', 'if', 'while', 'case', 'else', 'do', 'for', 'switch', 'goto', 'throw', 'new', 'delete'}
NONCALL = {'sizeof', 'if', 'while', 'for', 'switch', 'return'}
ENDS = re.compile(r'[\w\])]$')   # a token that ends an operand: the next & * - + is binary


def tokens(mt, lo, hi):
    out = []; i = lo
    while i < hi:
        c = mt[i]
        if c.isspace(): i += 1; continue
        if c.isalpha() or c == '_':
            j = i
            while j < hi and (mt[j].isalnum() or mt[j] == '_'): j += 1
        elif c.isdigit() or (c == '.' and i + 1 < hi and mt[i + 1].isdigit()):
            j = i
            while j < hi and (mt[j].isalnum() or mt[j] in '._' or (mt[j] in '+-' and mt[j - 1] in 'eE' and not mt[i:i+2].lower() == '0x')): j += 1
        elif c in '"\'':
            j = i + 1
            while j < hi and mt[j] != c: j += 1
            j += 1
        elif mt.startswith(OPS3, i): j = i + 3
        elif mt[i:i + 2] in OPS2: j = i + 2
        else: j = i + 1
        out.append((i, j, mt[i:j])); i = j
    return out


def operand(tk, k, step):
    """token index range of the operand next to the comparison at tk[k] (step -1 left, +1 right) or None"""
    d = 0; i = k + step; last = None
    while 0 <= i < len(tk):
        s = tk[i][2]
        if s in '([':
            if step < 0:
                if d == 0: break
                d -= 1
            else: d += 1
        elif s in ')]':
            if step > 0:
                if d == 0: break
                d -= 1
            else: d += 1
        elif d == 0:
            if s in STOP or s in KW_STOP: break
            if s in CMP: return None   # chained comparison at this level
            if s == '&':
                # binary & binds looser than the comparison: it ends the operand; unary & belongs to it
                if step > 0:
                    if last is not None: break
                else:
                    prev = tk[i - 1][2] if i else ';'
                    if ENDS.search(prev) and prev not in KW_STOP: break
            if s == '#': return None
        last = i; i += step
    if last is None or d: return None
    a, b = (last, k - 1) if step < 0 else (k + 1, last)
    seg = [x[2] for x in tk[a:b + 1]]
    for j, s in enumerate(seg):
        if s in ('++', '--', '=', 'operator', 'template', '<<=', '>>=') or s in ASSIGN: return None
        if s == '(' and j and re.match(r'[A-Za-z_]\w*$', seg[j - 1]) and seg[j - 1] not in NONCALL:
            # a call, a function-like macro or a functional cast: skip unless it is a parenthesised type cast
            return None
        if s.endswith('_cast'): return None
    return a, b


def sites(t, addr):
    """[(start, end, replacement, label)] for the function at addr"""
    lo, hi, _, _ = fnsweep.span(t, addr)
    mt = mask(t)
    b = mt.find('{', mt.find('\n', lo))
    if b < 0 or b > hi: return []
    # blank preprocessor lines
    body = re.sub(r'(?m)^[ \t]*#.*$', lambda m: ' ' * len(m.group(0)), mt[b:hi])
    mt = mt[:b] + body + mt[hi:]
    tk = tokens(mt, b, hi)
    out = []
    for k, (p, q, s) in enumerate(tk):
        if s not in CMP: continue
        if k and tk[k - 1][2] == 'operator': continue
        L = operand(tk, k, -1); Rr = operand(tk, k, 1)
        if not L or not Rr: continue
        ls, le = tk[L[0]][0], tk[L[1]][1]; rs, re_ = tk[Rr[0]][0], tk[Rr[1]][1]
        # an operand that spans lines is written on one line (whitespace collapsed)
        lt, rt = ' '.join(t[ls:le].split()), ' '.join(t[rs:re_].split())
        if lt == rt or '//' in t[ls:re_] or '/*' in t[ls:re_]: continue
        # `(x & K) == 0` -> `0 == (x & K)` only ever turned the image's `test [m],K` into `mov; and; test cl,cl`
        # (draw_commerce, give_hints, BasePop, gen_terrain_poly, probe 2026-11-26): skipped unless CF_MASKZERO=1
        if s in ('==', '!=') and rt == '0' and '&' in lt and not MASKZERO: continue
        line = t.count('\n', 0, p) + 1
        rep = '%s %s %s' % (rt, CMP[s], lt)
        out.append((ls, re_, rep, '%s@%d' % ('x' if s in ('==', '!=') else s.replace('<', 'L').replace('>', 'G').replace('=', 'E'), line)))
    # unique labels
    seen = collections.Counter()
    res = []
    for s_, e_, r_, l_ in out:
        seen[l_] += 1
        res.append((s_, e_, r_, l_ if seen[l_] == 1 else '%s.%d' % (l_, seen[l_])))
    return res


def apply(t, chosen):
    for s, e, rep, _ in sorted(chosen, key=lambda c: -c[0]): t = t[:s] + rep + t[e:]
    return t


def frame(code):
    """the prologue's `sub esp, N` (0 when none in the first 8 instructions)"""
    for n, i in enumerate(fe.md.disasm(code, 0)):
        if n > 8: break
        if i.mnemonic == 'sub' and i.op_str.startswith('esp, '):
            try: return int(i.op_str[5:], 0)
            except ValueError: return 0
    return 0


def evaluate(unit, addr, lo, hi, text, pfx):
    """sdeck.evaluate's key with the frame distance inserted after the named-call distance"""
    path = '%s/cf%s.cpp' % (sdeck.SCR, pfx); open(path, 'w', encoding='latin-1').write(text)
    c, err = fe.compile_unit('src/' + unit, path, str(pfx))
    if c is None: return None
    r = fe.evaluate(c, text, addr)
    if 'error' in r: return None
    sym, _, _ = fe.ident(text, addr); s = c.function(sym); sec = c.sections[s.section - 1]
    img = fe.imgbytes(lo, hi)
    jm = lambda code, base: [i.mnemonic for i in fe.md.disasm(code, base) if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    b = jm(sec.data, 0); a = jm(img, lo)
    ca = collections.Counter(sdeck.toks(a)); cb = collections.Counter(sdeck.toks(b))
    cnt = sum(abs(ca[k] - cb[k]) for k in set(ca) | set(cb))
    h = sum(1 for op in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if op[0] != 'equal')
    d = CL.diff(c, text, addr); named = None
    if d: ci, co = d; named = sum(((ci - co) + (co - ci)).values())
    key = (sdeck.ehdist(lo, c, sym), named, abs(frame(sec.data) - frame(img)), cnt, h, r['diff'])
    OFFS[key + (pfx, hash(text))] = {o[0]: o[1] for k, o, _ in r['rows'] if k != '  ' and o is not None}
    return key


OFFS = {}   # (key, lane, text hash) -> {image offset: image text} of the variant's differing image rows


def regswap(base_d, var_d, img_rows):
    """a rows-only win whose newly matching image rows are all reg-reg `cmp`s still preceded by a differing load:
    the mirror cancelled a register swap instead of fixing the orientation (the operands were loaded into each
    other's registers, the source order was already the image's)"""
    fixed = [o for o in base_d if o not in var_d]
    if not fixed: return False
    for o in fixed:
        t = base_d[o]
        if not re.match(r'cmp e[a-z]{2}, e[a-z]{2}$', t): return False
        prev = max((x for x in img_rows if x < o), default=None)
        if prev is None or prev not in var_d: return False
    return True


def better(a, b):
    if a is None or a[-1] == 'regswap': return False
    if b is None: return True
    if a[:2] != b[:2]: return a[:2] < b[:2]
    if a[2] != b[2]: return a[2] < b[2]
    return fnsweep.better(a[:2] + a[3:], b[:2] + b[3:])


def worse_struct(a, b):
    """a hurts structure against b (EH, calls, frame or a count/hunk rise)"""
    if a is None: return True
    return a[:3] > b[:3] or a[3] > b[3] + 1 or (a[3] >= b[3] and a[4] > b[4])


def sweep_fn(unit, addr, lanes, show=0):
    a = int(addr, 16); t = open(R + '/' + unit, encoding='latin-1').read()
    st = sites(t, a)
    rec = dict(fn=[unit, addr], n1=len(st))
    if not st: return rec
    _, _, ilo, ihi = fnsweep.span(t, a)
    u = unit[4:]
    B = evaluate(u, a, ilo, ihi, t, lanes[0])
    rec['base'] = B
    if B is None: return rec
    Bd = OFFS[B + (lanes[0], hash(t))]
    img_rows = [o[0] for o in fe.imgdis(ilo, ihi)]

    def run(deck):
        res = [None] * len(deck)

        def lane(j):
            for i in range(j, len(deck), len(lanes)):
                res[i] = evaluate(u, a, ilo, ihi, deck[i][1], lanes[j])
                if res[i] is not None and res[i][:5] == B[:5] and res[i][5] < B[5] \
                        and regswap(Bd, OFFS[res[i] + (lanes[j], hash(deck[i][1]))], img_rows):
                    res[i] = res[i] + ('regswap',)
        with ThreadPoolExecutor(len(lanes)) as ex: list(ex.map(lane, range(len(lanes))))
        return res
    d1 = [(c[3], apply(t, [c])) for c in st]
    r1 = run(d1)
    moved = [i for i in range(len(st)) if r1[i] is not None and r1[i] != B]
    moved.sort(key=lambda i: (not better(r1[i], B), r1[i]))
    # pairs: the CF_TOP best moved sites that do not hurt structure alone
    moved = [i for i in moved if not worse_struct(r1[i], B)][:TOP]
    d2 = []; idx2 = []
    for x in range(len(moved)):
        for y in range(x + 1, len(moved)):
            ci, cj = st[moved[x]], st[moved[y]]
            if ci[1] > cj[0] and cj[1] > ci[0]: continue   # overlapping (nested) sites
            idx2.append((moved[x], moved[y]))
    idx2.sort(key=lambda p: (r1[p[0]], r1[p[1]]))
    idx2 = idx2[:MAX2]
    d2 = [(st[i][3] + '+' + st[j][3], apply(t, [st[i], st[j]])) for i, j in idx2]
    r2 = run(d2) if d2 else []
    deck = d1 + d2; res = r1 + r2
    rec['n2'] = len(d2); rec['moved'] = len(moved)
    rec['wins'] = sorted([(deck[i][0], res[i]) for i in range(len(deck)) if better(res[i], B)], key=lambda kv: kv[1])[:20]
    rec['exact'] = [deck[i][0] for i, r in enumerate(res) if r and r[5] == 0]
    rec['regswap'] = [deck[i][0] for i, r in enumerate(res) if r and r[-1] == 'regswap']
    best = None
    for i, r in enumerate(res):
        if better(r, B) and (best is None or better(r, res[best])): best = i
    if best is not None:
        rec['best'] = deck[best][0]; rec['key'] = res[best]; rec['text'] = deck[best][1]
    if show:
        order = sorted(range(len(deck)), key=lambda i: (res[i] is None, res[i] or ()))
        print('base', B, 'sites', len(st), 'moved', len(moved), 'pairs', len(d2))
        for i in order[:show]: print('  ', res[i], deck[i][0])
    return rec


def lanes_env():
    base = int(os.environ.get('FE_PFX_BASE', '21')); jobs = int(os.environ.get('FE_JOBS', '5'))
    return [base + j for j in range(jobs)]


def cover(path):
    """cmpscan SWAP/SWAPINV rows against the sites on their source line"""
    rows = json.load(open(path)); n = hit = 0
    for x in rows:
        sw = [f for f in x['flags'] if 'SWAP' in f['kind']]
        if not sw: continue
        t = open(R + '/' + x['unit'], encoding='latin-1').read()
        lines = collections.defaultdict(list)
        for s in sites(t, int(x['addr'], 16)): lines[int(s[3].split('@')[1].split('.')[0])].append(s[3])
        for f in sw:
            n += 1; m = re.match(r'L?(\d+)$', str(f['line'])); ln = int(m.group(1)) if m else None
            ok = ln in lines
            hit += ok
            print('%-6s %s %s %-34s line %-6s %s' % ('ok' if ok else 'MISS', x['addr'], f['kind'], x['fn'][:34], ln,
                                                  ','.join(lines.get(ln, [])) if ok else f['img_txt'] + ' / ' + f['ours_txt']))
    print('swap rows %d on a site line %d' % (n, hit))


def main():
    a = sys.argv[1:]
    opt = lambda k, d=None: a[a.index(k) + 1] if k in a else d
    if '--sites' in a:
        i = a.index('--sites'); unit, addr = a[i + 1], a[i + 2]
        unit = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
        t = open(R + '/' + unit, encoding='latin-1').read()
        for s, e, rep, lab in sites(t, int(addr, 16)): print('%-12s %-40s -> %s' % (lab, t[s:e], rep))
        return
    if '--cover' in a: return cover(opt('--cover'))
    lanes = lanes_env()
    if '--fn' in a:
        i = a.index('--fn'); unit, addr = a[i + 1], a[i + 2]
        unit = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
        rec = sweep_fn(unit, addr, lanes, show=int(opt('--show', '12')))
        print('best', rec.get('best'), rec.get('key'), 'exact', rec.get('exact'))
        return
    skip = set(x.upper().replace('0X', '') for x in (opt('--skip', '') or '').split(',') if x)
    if '--from' in a:
        outd = a[a.index('--from') + 2]
        work = [(x['unit'], x['addr']) for x in json.load(open(opt('--from')))
                if not x['exact'] and x['diff'] > 0 and not x.get('claimed')]
    else:
        outd = a[1]; work = [tuple(l.split()[:2]) for l in open(a[0]) if l.strip()]
    os.makedirs(outd, exist_ok=True)
    logp = outd + '/log.jsonl'; done = set()
    if os.path.exists(logp):
        for l in open(logp): done.add(tuple(json.loads(l)['fn']))
    fe.compile_cmd(work[0][0])
    for unit, addr in work:
        if (unit, addr) in done or addr.upper().replace('0X', '') in skip: continue
        try:
            rec = sweep_fn(unit, addr, lanes)
        except Exception as e:
            rec = dict(fn=[unit, addr], error=repr(e)[:200])
        text = rec.pop('text', None)
        if text:
            open('%s/%s_%s.cpp' % (outd, addr, re.sub(r'[^\w+]', '_', rec['best'])), 'w', encoding='latin-1').write(text)
        print(unit, addr, rec.get('n1'), rec.get('n2'), rec.get('base'), '->', rec.get('key'), rec.get('best'),
              'EXACT' if rec.get('exact') else '', flush=True)
        open(logp, 'a').write(json.dumps(rec) + '\n')


if __name__ == '__main__':
    main()
