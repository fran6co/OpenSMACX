#!/usr/bin/env python3
"""ksweep_all.py <unit> <0xADDR[,..]> [--pos top,diff,mid,q3] [--max 41] [--json OUT] [--show] [--src ALT.cpp] [--min K0] [--step S]
       ksweep_all.py --list FILE [--json OUT] ...      (FILE: lines `unit addr`, e.g. game/tech.cpp 005BA0E0)
       ksweep_all.py --write <unit> <0xADDR> <pos> <K>  (insert the WORKAROUND(decl) block in the worktree source)
Local-counter tie screen (MATCHING_GUIDE 3.4, "imul operand order is a local-counter tie"): VC6 breaks some
allocation/scheduling ties by a per-function counter of defined locals (first-reference order, window of 32), so K
dead definitions `int lcN = 0;` placed before the locals they renumber can give the image's form. For each function
and each insertion position, K = 0..max-1 dead defs are inserted and compiled; each variant is keyed like sdeck
(EH unwind-depth distance, named call multiset distance, frame size mismatch, jcc/jmp/call/ret count distance,
control-flow hunks, fe rows), so a K that moves a higher rung (the locals also count in /Ob2 decisions, order_veh)
is not mistaken for a gain.
Positions: `top` after the body's opening brace; `diff` before the statement holding our first differing row
(from a /FAsc listing of the base compile); `mid`/`q3` before the statement at 1/2, 3/4 of the body. Insertion
lines are statement starts whose previous code line ends in `;`, `{` or `}` (never between an `if` and an
unbraced arm); variants that do not compile are dropped.
Output per position: K values that are fe-exact (EXACT), and K values whose key beats K=0 with the higher rungs
(EH, calls, frame, branch counts) not worse (GAIN, rows). Lanes FE_PFX_BASE..+FE_JOBS-1. Screen only."""
import sys, os, re, json, difflib, collections, argparse, queue, threading
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S)
sys.path.insert(0, T); import fe
sys.path.insert(0, S); import callees as CL, sdeck, regprio

LANES = queue.Queue()
BASE = int(fe.PFX); JOBS = int(os.environ.get('FE_JOBS', '5'))
for _p in range(BASE, BASE + JOBS): LANES.put(_p)
KS = os.path.join(fe.SCR, 'ksweep_all'); os.makedirs(KS, exist_ok=True)


def frame(ins):
    for t in ins[:12]:
        m = re.match(r'sub esp, (0x[0-9a-f]+|\d+)$', t)
        if m: return int(m.group(1), 0)
    return 0


def evaluate(unit, addr, text, pfx):
    path = '%s/k%s.cpp' % (KS, pfx); open(path, 'w', encoding='latin-1').write(text)
    c, err = fe.compile_unit(unit, path, str(pfx))
    if c is None: return None
    r = fe.evaluate(c, text, addr)
    if 'error' in r: return None
    sym, lo, hi = fe.ident(text, addr); s = c.function(sym); sec = c.sections[s.section - 1]
    bi = [i for i in fe.md.disasm(sec.data, 0)]; ai = [i for i in fe.md.disasm(fe.imgbytes(lo, hi), lo)]
    b = [i.mnemonic for i in bi if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    a = [i.mnemonic for i in ai if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    ca = collections.Counter(sdeck.toks(a)); cb = collections.Counter(sdeck.toks(b))
    cnt = sum(abs(ca[k] - cb[k]) for k in set(ca) | set(cb))
    h = sum(1 for op in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if op[0] != 'equal')
    d = CL.diff(c, text, addr); named = None
    if d:
        ci, co = d; named = sum(((ci - co) + (co - ci)).values())
    fr = int(frame(['%s %s' % (i.mnemonic, i.op_str) for i in ai]) != frame(['%s %s' % (i.mnemonic, i.op_str) for i in bi]))
    first = next((row[2][0] for row in r['rows'] if row[0] != '  ' and row[2] is not None), None)
    return dict(key=(sdeck.ehdist(lo, c, sym), named if named is not None else 99, fr, cnt, h, r['diff']),
                exact=r['exact'], first=first, sym=sym)


def body_span(text, addr):
    """-> (open brace index, close brace index) of the function body following the ORIGINAL marker."""
    m = re.search(r'// ORIGINAL: 0x%08X ' % addr, text)
    i = m.end()
    # skip the marker's comment block, then the signature up to the first '{' that ends a line
    j = re.compile(r'\{[ \t]*(//[^\n]*)?\n').search(text, i).start()
    depth = 0; k = j; n = len(text)
    while k < n:
        ch = text[k]
        if ch == '/' and text.startswith('//', k): k = text.index('\n', k); continue
        if ch == '/' and text.startswith('/*', k): k = text.index('*/', k) + 2; continue
        if ch in '"\'':
            q = ch; k += 1
            while text[k] != q: k += 2 if text[k] == '\\' else 1
        elif ch == '{': depth += 1
        elif ch == '}':
            depth -= 1
            if depth == 0: return j, k
        k += 1
    raise ValueError('unbalanced body')


def code_of(line):
    return re.sub(r'//.*$', '', line).rstrip()


def candidates(text, ob, cb):
    """statement-start line offsets inside the body (beginning-of-line index, line number, indent)."""
    out = []; prev = '{'
    pos = text.index('\n', ob) + 1; ln = text.count('\n', 0, pos) + 1
    while pos < cb:
        e = text.index('\n', pos); line = text[pos:e]; c = code_of(line).strip()
        if c:
            ok = prev[-1:] in (';', '{', '}') and not re.match(r'(else\b|case\b|default\s*:|\}|#|\w+\s*:(?!:)|\)|&&|\|\||\?|:)', c)
            if ok: out.append((pos, ln, re.match(r'[ \t]*', line).group(0)))
            if not c.startswith('#'): prev = c
        pos = e + 1; ln += 1
    return out


def insert(text, at, indent, K, tag='lc'):
    if K == 0: return text
    return text[:at] + indent + 'int ' + ', '.join('%s%d = 0' % (tag, j) for j in range(K)) + ';\n' + text[at:]


def line_of_offset(unit, path, sym, off):
    items, _ = regprio.cod_listing(unit, path, BASE, sym)
    line = None
    for it in items:
        if it[0] == 'line': line = it[1]
        elif it[0] == 'ins' and it[1] >= off: return line
    return line


def sweep(unit, addr, poss, kmax, show=False, src=None, step=1, kmin=1):
    text = open(src or fe.R + '/' + unit, encoding='latin-1').read()
    fe.compile_cmd(unit)
    ob, cb = body_span(text, addr)
    cands = candidates(text, ob, cb)
    base = evaluate(unit, addr, text, BASE)
    if base is None: return dict(unit=unit, addr='%08X' % addr, error='base does not compile')
    P = {}
    if 'top' in poss: P['top'] = (text.index('\n', ob) + 1, text.count('\n', 0, ob) + 2, cands[0][2] if cands else '    ')
    if 'diff' in poss and base['first'] is not None and cands:
        path = '%s/k%s.cpp' % (KS, BASE); open(path, 'w', encoding='latin-1').write(text)
        ln = line_of_offset(unit, path, base['sym'], base['first'])
        if ln:
            c = [x for x in cands if x[1] <= ln]
            if c and c[-1][1] != P.get('top', (0, 0))[1]: P['diff'] = c[-1]
    for name, frac in (('mid', 0.5), ('q1', 0.25), ('q3', 0.75)):
        if name in poss and len(cands) > 3:
            P[name] = cands[int(len(cands) * frac)]
    # deduplicate same line
    seen = {};
    for k in list(P):
        if P[k][1] in seen: del P[k]
        else: seen[P[k][1]] = k
    jobs = [(p, K) for p in P for K in range(kmin, kmax, step)]
    res = collections.defaultdict(dict)

    def run(job):
        p, K = job
        at, ln, ind = P[p]
        pf = LANES.get()
        try: return p, K, evaluate(unit, addr, insert(text, at, ind, K), pf)
        finally: LANES.put(pf)
    with ThreadPoolExecutor(JOBS) as ex:
        for p, K, r in ex.map(run, jobs): res[p][K] = r
    out = dict(unit=unit, addr='%08X' % addr, sym=base['sym'], base=list(base['key']), pos={})
    bk = base['key']
    for p in P:
        ex_ = [K for K in sorted(res[p]) if res[p][K] and res[p][K]['exact']]
        gain = [(K, res[p][K]['key'][5]) for K in sorted(res[p]) if res[p][K] and not res[p][K]['exact']
                and all(res[p][K]['key'][i] <= bk[i] for i in range(5)) and res[p][K]['key'][5] < bk[5]]
        worse = [K for K in sorted(res[p]) if res[p][K] and any(res[p][K]['key'][i] > bk[i] for i in range(5))]
        out['pos'][p] = dict(line=P[p][1], exact=ex_, gain=gain, higher_worse=worse,
                             fail=[K for K in sorted(res[p]) if res[p][K] is None],
                             best=min((res[p][K]['key'] for K in res[p] if res[p][K]), default=None))
        if show:
            for K in sorted(res[p]):
                r = res[p][K]; print('  %-4s L%-5d K=%2d %s' % (p, P[p][1], K, (r['key'], r['exact']) if r else None))
    return out


def fmt(o):
    if 'error' in o: return '%s %s %s' % (o['unit'], o['addr'], o['error'])
    s = ['%s %s %s base=%s' % (o['unit'], o['addr'], o['sym'][:40], tuple(o['base']))]
    for p, v in o['pos'].items():
        g = ' '.join('%d:%d' % kv for kv in v['gain'])
        s.append('   %-4s L%-5d EXACT %s  GAIN %s  worse-higher %d  fail %d  best %s' % (
            p, v['line'], v['exact'] or '-', g or '-', len(v['higher_worse']), len(v['fail']),
            tuple(v['best']) if v['best'] else None))
    return '\n'.join(s)


def write(unit, addr, pos, K, lo, hi):
    text = open(fe.R + '/' + unit, encoding='latin-1').read()
    ob, cb = body_span(text, addr); cands = candidates(text, ob, cb)
    if pos == 'top': at, ind = text.index('\n', ob) + 1, cands[0][2]
    else:
        ln = int(pos.lstrip('L')); at, _, ind = next(x for x in cands if x[1] == ln)
    blk = (ind + '// WORKAROUND(decl): local-counter tie (MATCHING_GUIDE 3.4), window %s..%s\n' % (lo, hi)
           + ind + 'int ' + ', '.join('lc%d = 0' % j for j in range(K)) + ';\n')
    open(fe.R + '/' + unit, 'w', encoding='latin-1').write(text[:at] + blk + text[at:])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('args', nargs='*'); ap.add_argument('--list'); ap.add_argument('--json')
    ap.add_argument('--pos', default='top,diff,mid,q3'); ap.add_argument('--max', type=int, default=41)
    ap.add_argument('--show', action='store_true'); ap.add_argument('--write', action='store_true'); ap.add_argument('--src'); ap.add_argument('--step', type=int, default=1); ap.add_argument('--min', type=int, default=1)
    a = ap.parse_args()
    if a.write:
        unit, addr, pos, K, lo, hi = a.args
        return write(unit, int(addr, 16), pos, int(K), lo, hi)
    todo = []
    if a.list:
        for l in open(a.list):
            if l.strip() and not l.startswith('#'): u, ad = l.split()[:2]; todo.append((u, int(ad, 16)))
    else:
        todo = [(a.args[0], int(x, 16)) for x in a.args[1].split(',')]
    done = set()
    if a.json and os.path.exists(a.json):
        for l in open(a.json): o = json.loads(l); done.add((o['unit'], o['addr']))
    for u, ad in todo:
        if (u, '%08X' % ad) in done: continue
        try: o = sweep(u, ad, a.pos.split(','), a.max, a.show, a.src, a.step, a.min)
        except Exception as e: o = dict(unit=u, addr='%08X' % ad, error=repr(e)[:200])
        print(fmt(o), flush=True)
        if a.json: open(a.json, 'a').write(json.dumps(o) + '\n')


if __name__ == '__main__':
    main()
