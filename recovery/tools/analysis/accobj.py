"""accobj.py FEALL.json [--max-diff N] [--min-diff N] [--addr A,..] [--kinds obj,val,glob,sum] [--max-sites K]
                     [--pairs K] [--json OUT] [--list] [--legacy]

Where would an inline accessor or helper change a non-exact function? A screen for accessors we have no name
for yet. Every site in the function's span is respelled, one at a time, through an identity inline:
  obj   member access `X.f` / `p->f` / `G[i].f` / implicit-this `f_` -> `acc_obj_probe(X).f` (`T &acc_obj_probe(T &)`):
        the inline level and object reference an inline accessor `X.f()` would add (do_join ClassList::num,
        veh_scoot's area-rect height read, MATCHING_GUIDE 4.0zi);
  val   a whole rvalue member/subscript chain `X.f`, `p->f`, `T[i]`, `T[i].f` -> `acc_val_probe(...)`
        (`T acc_val_probe(const T &)`: a getter returning the value);
  glob  a bare global scalar read (extern in a header) -> `acc_val_probe(G)` (a `get_G()` style helper);
  sum   two adjacent terms of an additive chain of three or more (`a + b + c`) -> `acc_val_probe(a + b) + c`
        (a helper returning a partial sum: veh_scoot's sum-order effect).
Sites are found on a comment/string-masked copy of the span, so expressions spanning lines are covered.
Both probes are declared in the base too, so the front-end symbol counter does not move.

Batched: each compile of a unit carries one site of each of the unit's selected functions (sites in different
functions); a function whose code (bytes + relocation names) equals its base is `same` without further work,
compile errors drop the offending sites (by line) and recompile. Changed functions are keyed (EH distance,
jcc/jmp/call/ret count distance, control-flow hunks, rows); every WIN is then re-evaluated alone with the full
sdeck key. `--pairs K`: per function, every pair of its K best single sites (key no worse than base), alone.
A WIN is a place to look for an original accessor (Mac witness, header inlines), not a name: never commit the
probe. Lanes FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1."""
import sys, os, re, json, argparse, queue, itertools, difflib, collections, threading
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S); R = os.path.dirname(os.path.dirname(T))
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, sdeck


def rk(k):
    # the named-call rung reads unreliably when callees.py runs in several threads at once: rank without it
    return (k[0],) + tuple(k[2:5])

PROBE = ('extern "C++" { template <class T> inline T &acc_obj_probe(T &o) { return o; } '
         'template <class T> inline T acc_val_probe(const T &v) { return v; } }')
KW = {'return', 'sizeof', 'case', 'else', 'new', 'delete', 'if', 'while', 'for', 'switch', 'do', 'goto', 'break',
      'continue', 'int', 'char', 'short', 'long', 'unsigned', 'signed', 'void', 'const', 'static', 'struct', 'class',
      'float', 'double', 'bool', 'true', 'false', 'operator', 'default', 'typedef', 'volatile', 'register', 'inline',
      'static_cast', 'reinterpret_cast', 'const_cast', 'dynamic_cast', 'NULL', 'enum', 'union', 'this', 'try',
      'catch', 'throw', '__asm', 'asm', 'public', 'private', 'protected', 'virtual', 'template', 'typename'}

# ---------------------------------------------------------------- legacy line scanner (round 46 run)
MEM = re.compile(r'(?<![\w\.>:])(this|[A-Za-z_]\w*(?:\[[^\[\]]*\])?)(\.|->)([A-Za-z_]\w*)\b(?!\s*\()')
BARE = re.compile(r'(?<![\w\.>:~])([a-z]\w*_)\b(?!\s*[\(:])')


def legacy_sites(line):
    out = []
    if 'RECOVERY' in line or 'ORIGINAL:' in line:
        return out
    code = line.split('//')[0]
    for m in MEM.finditer(code):
        x = m.group(1)
        if x in KW - {'this'}:
            continue
        obj = x if m.group(2) == '.' else '*' + x
        out.append(('obj', '%sacc_obj_probe(%s).%s%s' % (line[:m.start()], obj, m.group(3), line[m.end():])))
    for m in BARE.finditer(code):
        out.append(('obj', '%sacc_obj_probe(*this).%s%s' % (line[:m.start()], m.group(1), line[m.end():])))
    return out


# ---------------------------------------------------------------- masked-text scanner
def mask(t):
    """same length; comments, string/char literals and preprocessor lines blanked (newlines kept)."""
    o = list(t); i = 0; n = len(t); bol = True
    while i < n:
        c = t[i]
        if bol and c == '#' or (bol and c in ' \t' and t[i:].lstrip(' \t').startswith('#')):
            j = t.find('\n', i); j = n if j < 0 else j
            for k in range(i, j): o[k] = ' '
            i = j; continue
        if c == '\n':
            bol = True; i += 1; continue
        if c not in ' \t':
            bol = False
        if t.startswith('//', i):
            j = t.find('\n', i); j = n if j < 0 else j
            for k in range(i, j): o[k] = ' '
            i = j; continue
        if t.startswith('/*', i):
            j = t.find('*/', i + 2); j = n if j < 0 else j + 2
            for k in range(i, j):
                if o[k] != '\n': o[k] = ' '
            i = j; continue
        if c in '"\'':
            j = i + 1
            while j < n and t[j] != c:
                j += 2 if t[j] == '\\' else 1
            for k in range(i + 1, min(j, n)): o[k] = ' '
            i = j + 1; continue
        i += 1
    return ''.join(o)

TOK = re.compile(r'\s*(0[xX][0-9A-Fa-f]+[uUlL]*|\d+(?:\.\d*)?[uUlLfF]*|[A-Za-z_]\w*|->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|'
                 r'\|\||\+=|-=|\*=|/=|%=|&=|\|=|\^=|::|"[^"\n]*"|\'[^\'\n]*\'|.)', re.S)
ASSIGN = {'=', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '<<=', '>>=', '++', '--'}
SEP = ASSIGN | {',', ';', '?', ':', '<', '>', '<=', '>=', '==', '!=', '&&', '||', '|', '^', '<<', '>>', '{', '}',
                'return', 'case'}


def tokens(m):
    out = []; i = 0
    while i < len(m):
        x = TOK.match(m, i)
        if not x: break
        s = x.group(1)
        if s.strip():
            out.append((s, x.end() - len(s), x.end()))
        i = x.end()
    return out


def match_close(tk, i):
    o = tk[i][0]; c = {'(': ')', '[': ']', '{': '}'}[o]; d = 0
    for j in range(i, len(tk)):
        if tk[j][0] == o: d += 1
        elif tk[j][0] == c:
            d -= 1
            if d == 0: return j
    return None


def is_ident(s): return re.match(r'[A-Za-z_]\w*$', s) is not None


def scan(src, globs, kinds, member_fn):
    """-> [(kind, start, end, replacement)] edits on src (one site each)."""
    m = mask(src); tk = tokens(m); out = []
    n = len(tk)

    def tok(i): return tk[i][0] if 0 <= i < n else ''

    def rvalue(i0, j1):
        # i0 first token of the expression, j1 one past its last token
        p, q = tok(i0 - 1), tok(j1)
        if q in ASSIGN or q in ('[', '(', '.', '->'): return False
        if p in ('++', '--', 'sizeof', '.', '->', '::', '~'): return False
        if p == '&' and (i0 - 2 < 0 or not (is_ident(tok(i0 - 2)) or tok(i0 - 2) in (')', ']'))): return False
        if is_ident(p) and p not in ('return', 'case', 'else', 'do'): return False   # declaration `T x`
        return True
    i = 0
    while i < n:
        s = tk[i][0]
        if member_fn and 'obj' in kinds and re.match(r'[A-Z]\w*$', s) and tok(i + 1) == '::' and tok(i - 1) not in ('.', '->', '::', '~') \
                and re.match(r'[a-z]\w*_$', tok(i + 2)) and tok(i + 3) not in ('(', '::'):
            # a base-qualified implicit-this member (`Dialog::margin_` inside a ListBox member)
            out.append(('obj', tk[i][1], tk[i + 2][2], 'acc_obj_probe(*this).' + src[tk[i][1]:tk[i + 2][2]]))
            i += 3; continue
        if not is_ident(s) or s in KW and s != 'this' or tok(i - 1) in ('.', '->', '::', '~') or tok(i + 1) == '::':
            i += 1; continue
        if tok(i + 1) == '(':
            i += 1; continue
        # postfix chain from head i
        steps = []   # (kind, op token index, end token index exclusive)
        j = i + 1
        while j < n:
            if tok(j) == '[':
                c = match_close(tk, j)
                if c is None: break
                steps.append(('[', j, c + 1)); j = c + 1
            elif tok(j) in ('.', '->') and is_ident(tok(j + 1)):
                if tok(j + 2) == '(':
                    steps.append(('call', j, j + 2)); break
                steps.append((tok(j), j, j + 2)); j += 2
            else:
                break
        a = tk[i][1]
        if s == 'this' and not (steps and steps[0][0] == '->'):
            i += 1; continue
        bare = (not steps or steps[0][0] != 'call') and re.match(r'[a-z]\w*_$', s) and member_fn
        # obj sites
        if 'obj' in kinds:
            if bare and tok(i - 1) not in ('.', '->'):
                out.append(('obj', a, tk[i][2], 'acc_obj_probe(*this).' + s))
            for k, (kd, oi, ej) in enumerate(steps):
                if kd in ('.', '->') and (k + 1 == len(steps) or steps[k + 1][0] != 'call' or True):
                    if kd == 'call': continue
                    pre = src[a:tk[oi][1]]
                    obj = pre if kd == '.' else ('*' + pre if s != 'this' or k else '*this')
                    out.append(('obj', a, tk[oi][2], 'acc_obj_probe(%s).' % obj))
        # val site: the whole data chain (drop a trailing method call)
        data = [x for x in steps if x[0] != 'call']
        callt = len(data) != len(steps)
        if 'val' in kinds and data and not callt:
            e = data[-1][2]
            if rvalue(i, e):
                b = tk[e - 1][2]
                out.append(('val', a, b, 'acc_val_probe(%s)' % src[a:b]))
            # element of a subscript followed by a member: T[i] -> acc_obj_probe(T[i]) covered by obj
        elif 'val' in kinds and bare and not steps and rvalue(i, i + 1):
            out.append(('val', a, tk[i][2], 'acc_val_probe(%s)' % s))
        if 'glob' in kinds and not steps and s in globs and rvalue(i, i + 1):
            out.append(('glob', a, tk[i][2], 'acc_val_probe(%s)' % s))
        # continue inside subscripts
        i += 1
    if 'sum' in kinds:
        out += sum_sites(src, tk)
    # unique edits
    seen = set(); res = []
    for e in out:
        k = (e[1], e[2], e[3])
        if k not in seen:
            seen.add(k); res.append(e)
    return res


def sum_sites(src, tk):
    """adjacent `+`-joined terms of additive chains of three or more operands."""
    n = len(tk); out = []
    # operand ends a binary +/-: previous token is ident/number/)/]
    def opnd_end(t): return is_ident(t) and t not in KW or re.match(r'[\d]', t) is not None or t in (')', ']') or t == 'this'
    # walk every bracket level: a segment is a run of tokens at one depth between separators
    stack = [[]]; segs = []
    for idx, (s, a, b) in enumerate(tk):
        if s in ('(', '['):
            stack[-1].append(('grp', idx)); stack.append([])
        elif s in (')', ']'):
            if len(stack) > 1:
                segs.append(stack.pop())
                stack[-1].append(('end', idx))
        elif s in SEP or (s in ('&',) and idx and opnd_end(tk[idx - 1][0])):
            segs.append(stack[-1]); stack[-1] = []
        else:
            stack[-1].append(('t', idx))
    segs += stack
    for seg in segs:
        # rebuild token index run: positions of depth-0 entries; split at binary + / -
        ops = []; first = None; last = None; terms = []; cur = None
        for kind, idx in seg:
            s = tk[idx][0]
            if kind == 't' and s in ('+', '-') and cur is not None and opnd_end(tk[idx - 1][0]):
                terms.append((cur, last)); ops.append(s); cur = None; continue
            if cur is None: cur = idx
            if kind == 'grp':
                # the group extends to its close
                c = match_close(tk, idx)
                last = c if c is not None else idx
            elif kind == 'end':
                last = idx
            else:
                last = idx
        if cur is not None: terms.append((cur, last))
        if len(terms) < 3 or len(ops) != len(terms) - 1:
            continue
        for k in range(len(terms) - 1):
            if k > 0 and ops[k - 1] != '+':
                continue
            a = tk[terms[k][0]][1]; b = tk[terms[k + 1][1]][2]
            if tk[terms[k][0]][0] in ('+', '-', '*', '&', '!', '~') and k == 0:
                pass
            out.append(('sum', a, b, 'acc_val_probe(%s)' % src[a:b]))
    return out


def globals_set():
    g = set()
    for root, _, fs in os.walk(R + '/src'):
        for f in fs:
            if not f.endswith(('.h', '.hpp')): continue
            for line in open(os.path.join(root, f), encoding='latin-1'):
                mm = re.match(r'\s*extern\s+(?!"C")[^;(]*?\b([A-Za-z_]\w*)\s*(?:\[[^;]*\])?\s*;', line)
                if mm: g.add(mm.group(1))
    return g


def fn_spans(text):
    """{addr: (start, end)} char spans from each ORIGINAL marker to the next."""
    ms = [(mm.start(), int(mm.group(1), 16)) for mm in re.finditer(r'(?m)^\s*// ORIGINAL: 0x([0-9A-Fa-f]{8})', text)]
    out = {}
    for k, (p, ad) in enumerate(ms):
        out[ad] = (p, ms[k + 1][0] if k + 1 < len(ms) else len(text))
    return out


def qualified(sym):
    """decorated `?name@Class@@...` -> 'Class::name' (or 'name'); undecorated `_name` -> 'name'."""
    m = re.match(r'\?([A-Za-z_]\w*)@((?:[A-Za-z_]\w*@)*)@', sym)
    if not m:
        return sym.lstrip('_').split('@')[0]
    return '::'.join([x for x in m.group(2).split('@') if x][::-1] + [m.group(1)])


def body_span(text, sp, sym):
    """(start, end) char span of the function's definition. The body normally follows its marker (the span `sp`
    from the marker to the next one); when that span holds no definition of the qualified name (bodies kept apart
    from their marker: write_strings, write_strings_height, DDInit::init), the definition of the same name that no
    marker introduces is used. None when no definition is found."""
    q = qualified(sym); m = mask(text)
    pat = re.compile(r'(?m)^[^\s#/*][^;{}()]*?(?<![\w:])' + re.escape(q) + r'\s*\(')

    def span_from(x):
        o = m.find('{', x); semi = m.find(';', x)
        if o < 0 or 0 <= semi < o: return None
        d = 0
        for k in range(o, len(m)):
            if m[k] == '{': d += 1
            elif m[k] == '}':
                d -= 1
                if d == 0: return x, k + 1
        return None
    p0, p1 = sp
    for mm in pat.finditer(m, p0, p1):
        r = span_from(mm.start())
        if r: return sp      # the usual layout: keep the marker span (statics and fragments before the body too)
    cands = []
    for mm in pat.finditer(m):
        r = span_from(mm.start())
        if not r: continue
        # owned: another marker's comment block directly above the definition
        pre = text[:mm.start()].rstrip('\n').split('\n')
        k = len(pre) - 1
        while k >= 0 and pre[k].lstrip().startswith('//') and 'ORIGINAL: 0x' not in pre[k]: k -= 1
        cands.append((k >= 0 and 'ORIGINAL: 0x' in pre[k], r))
    free = [r for o, r in cands if not o]
    if len(free) == 1: return free[0]
    if len(cands) == 1: return cands[0][1]
    return None


# ---------------------------------------------------------------- evaluation
_IMG = {}


def img_calls(lo, hi):
    if (lo, hi) not in _IMG:
        _IMG[(lo, hi)] = [i.mnemonic for i in fe.md.disasm(fe.imgbytes(lo, hi), lo) if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    return _IMG[(lo, hi)]


def fingerprint(c, sym):
    # raw section bytes + relocations by target name (no disassembly: cheap under the GIL)
    try:
        s = c.function(sym)
    except Exception:
        return None
    sec = c.sections[s.section - 1]
    return (bytes(sec.data), tuple((o, c.symbols[x].name if x in c.symbols else x, k) for o, x, k in sec.relocations))


def quick_key(c, text, ad, lo, hi, sym):
    r = fe.evaluate(c, text, ad)
    if 'error' in r: return None
    s = c.function(sym); sec = c.sections[s.section - 1]
    b = [i.mnemonic for i in fe.md.disasm(sec.data, 0) if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    a = img_calls(lo, hi)
    ca = collections.Counter(sdeck.toks(a)); cb = collections.Counter(sdeck.toks(b))
    cnt = sum(abs(ca[k] - cb[k]) for k in set(ca) | set(cb))
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    h = sum(1 for op in sm.get_opcodes() if op[0] != 'equal')
    return (sdeck.ehdist(lo, c, sym), None, cnt, h, r['diff'])


def proxy(c, sym, lo, hi):
    """cheap O(n) screen: (jcc/jmp/call/ret count distance, unigram+bigram bag distance) against the image."""
    try:
        s = c.function(sym)
    except Exception:
        return None
    sec = c.sections[s.section - 1]
    C = [x[1] for x in fe.dis(sec.data, 0, sec.relocations, selfsec=s.section, syms=c.symbols)]
    O = [x[1] for x in fe.imgdis(lo, hi)]
    def bag(X): return collections.Counter(X) + collections.Counter(zip(X, X[1:]))
    def cf(X): return collections.Counter(('jcc' if m.split()[0][0] == 'j' and m.split()[0] != 'jmp' else m.split()[0])
                                          for m in X if m.split()[0][0] == 'j' or m.split()[0] in ('call', 'ret'))
    a, b = bag(O), bag(C); ca, cb = cf(O), cf(C)
    return (sum(abs(ca[k] - cb[k]) for k in set(ca) | set(cb)), sum(((a - b) + (b - a)).values()))


def apply_edits(text, edits):
    for (a, b, rep) in sorted(edits, key=lambda e: -e[0]):
        text = text[:a] + rep + text[b:]
    return text


# ---------------------------------------------------------------- process pool (one wine lane per worker process)
_LANE = None


def _init(q):
    global _LANE
    _LANE = q.get()
    fe.compile_cmd('src/x.cpp')


def _compile(u, text):
    path = '%s/acc%d.cpp' % (sdeck.SCR, _LANE)
    open(path, 'w', encoding='latin-1').write(text)
    return fe.compile_unit(u, path, str(_LANE))


def _base(job):
    u, text, fns = job   # fns: [(ad, sym, lo, hi)]
    c, err = _compile(u, text)
    if c is None:
        return u, None, (err or '')[:300]
    return u, [(fingerprint(c, sym), quick_key(c, text, ad, lo, hi, sym), proxy(c, sym, lo, hi)) for ad, sym, lo, hi in fns], None


def _line_of(text, x): return text.count('\n', 0, x)


def _batch(job):
    """job = (u, text, members); member = dict(ad, sym, lo, hi, fp, base, addr, fsym, site=(kind, x, y, rep)).
    -> list of records."""
    u, text, members = job
    out = []

    def rec(m, tag, key=None):
        kd, x, y, rep = m['site']
        return dict(tag=tag, unit=u, addr=m['addr'], sym=m['fsym'], kind=kd, start=x, end=y, line=_line_of(text, x),
                    old=text[x:y], new=rep, base=m['base'], key=key)

    def go(ms):
        if not ms: return
        for attempt in range(4):
            vt = apply_edits(text, [m['site'][1:] for m in ms])
            c, err = _compile(u, vt)
            if c is not None: break
            bad = {int(b) for b in re.findall(r'\((\d+)\)\s*:\s*error', err or '')}
            keep = []
            for m in ms:
                kd, x, y, rep = m['site']
                before = [o['site'][1:] for o in ms if o['site'][2] <= x]
                ln = apply_edits(text[:x], before).count('\n') + 1
                ln2 = ln + rep.count('\n') + text[x:y].count('\n')
                if any(ln <= b <= ln2 for b in bad): out.append(rec(m, 'ERR'))
                else: keep.append(m)
            if len(keep) == len(ms):
                if len(ms) == 1:
                    out.append(rec(ms[0], 'ERR')); return
                h = len(ms) // 2
                go(ms[:h]); go(ms[h:]); return
            ms = keep
            if not ms: return
        else:
            return
        for m in ms:
            fp = fingerprint(c, m['sym'])
            if fp == m['fp']:
                out.append(rec(m, 'same', m['base'])); continue
            px = proxy(c, m['sym'], m['lo'], m['hi'])
            if px and m.get('px') and px[0] >= m['px'][0] and px[1] >= m['px'][1] and px[1] > 0:
                out.append(rec(m, 'worse~', None)); continue   # no rung the screen sees improved: skip the full key
            key = quick_key(c, vt, m['ad'], m['lo'], m['hi'], m['sym'])
            base = m['base']
            tag = 'ERR' if key is None else ('EXACT' if key[4] == 0 and key[0] == 0 else
                                            ('WIN' if rk(key) < rk(base) else ('tie' if rk(key) == rk(base) else 'worse')))
            out.append(rec(m, tag, key))
    go(list(members))
    return out


def _verify(job):
    u, text, ad, lo, hi, edits = job
    uu = u[4:] if u.startswith(('game/', 'libs/')) else u
    base = sdeck.evaluate(uu, ad, lo, hi, text, _LANE)
    v = sdeck.evaluate(uu, ad, lo, hi, apply_edits(text, edits), _LANE)
    return base, v


def main():
    import multiprocessing as mp
    ap = argparse.ArgumentParser()
    ap.add_argument('feall'); ap.add_argument('--max-diff', type=int, default=100000); ap.add_argument('--min-diff', type=int, default=1)
    ap.add_argument('--addr'); ap.add_argument('--skip'); ap.add_argument('--kinds', default='obj,val,glob,sum')
    ap.add_argument('--max-sites', type=int, default=100000); ap.add_argument('--json'); ap.add_argument('--list', action='store_true')
    ap.add_argument('--pairs', type=int, default=0); ap.add_argument('--groups', action='store_true'); ap.add_argument('--legacy', action='store_true')
    ap.add_argument('--no-verify', action='store_true'); ap.add_argument('--probe-before-marker', action='store_true')
    ap.add_argument('--resume', help='a previous --json: its evaluated sites are not compiled again')
    a = ap.parse_args()
    d = json.load(open(a.feall))
    bad = [r for r in d if not r.get('exact') and r.get('diff') is not None and a.min_diff <= r['diff'] <= a.max_diff
           and not r.get('claimed')]
    if a.addr:
        want = {int(x, 16) for x in a.addr.split(',')}
        bad = [r for r in d if int(r['addr'], 16) in want and not r.get('exact')]
    if a.skip:
        sk = {int(x, 16) for x in a.skip.split(',')}
        bad = [r for r in bad if int(r['addr'], 16) not in sk]
    kinds = set(a.kinds.split(','))
    globs = globals_set()
    texts = {}; work = collections.OrderedDict()
    for r in bad:
        u = r['unit']
        if u not in texts:
            t = open(R + '/' + u, encoding='latin-1').read()
            lines = t.split('\n')
            inc = max([i for i, l in enumerate(lines[:400]) if l.startswith('#include')] or [0])
            pos = sum(len(l) + 1 for l in lines[:inc + 1])
            if a.probe_before_marker:   # a unit whose last top #include sits inside an initializer
                pos = re.search(r'(?m)^// ORIGINAL: 0x', t).start()
            texts[u] = t[:pos] + PROBE + '\n' + t[pos:]
        t = texts[u]
        ad = int(r['addr'], 16)
        sp = fn_spans(t).get(ad); idn = fe.ident(t, ad)
        if not sp or not idn: continue
        sp = body_span(t, sp, idn[0])
        if not sp:
            print('NOBODY', u, r['addr'], r['sym'][:40], file=sys.stderr); continue
        p0, p1 = sp; body = t[p0:p1]
        member_fn = re.search(r'@@[QUIAE]', idn[0]) is not None
        if a.legacy:
            st = []; off = p0
            for line in body.split('\n'):
                if not line.strip().startswith(('//', '*', '/*', '#')):
                    for kd, new in legacy_sites(line):
                        st.append((kd, off, off + len(line), new))
                off += len(line) + 1
        else:
            st = [(kd, p0 + x, p0 + y, rep) for kd, x, y, rep in scan(body, globs, kinds, member_fn)]
        if st:
            work.setdefault(u, []).append(dict(addr=r['addr'], fsym=r['sym'], sym=idn[0], ad=ad, lo=idn[1], hi=idn[2],
                                               sites=st[:a.max_sites]))
    nsite = sum(len(f['sites']) for fs in work.values() for f in fs)
    print(len(work), 'units', sum(len(v) for v in work.values()), 'functions', nsite, 'sites',
          dict(collections.Counter(s[0] for fs in work.values() for f in fs for s in f['sites'])), file=sys.stderr, flush=True)
    if a.list:
        for u, fs in work.items():
            for f in fs:
                for kd, x, y, rep in f['sites']:
                    t = texts[u]
                    print(f['addr'], f['fsym'][:36], kd, 'L%d' % _line_of(t, x), t[x:y].replace('\n', ' ')[:60], '->', rep.replace('\n', ' ')[:80])
        return
    base_pf = int(os.environ.get('FE_PFX_BASE', fe.PFX)); jobs = int(os.environ.get('FE_JOBS', '10'))
    mgr = mp.Manager(); q = mgr.Queue()
    for l in range(jobs): q.put(base_pf + l)
    pool = mp.Pool(jobs, _init, (q,))
    outj = []
    done = set()
    if a.resume and os.path.exists(a.resume):
        for o in json.load(open(a.resume)):
            if 'start' in o and o['tag'] != 'PAIR':
                outj.append(o); done.add((o['unit'], o['addr'], o['start'], o['end'], o['new']))
        print('resume', len(done), 'sites', file=sys.stderr, flush=True)
    bres = pool.map(_base, [(u, texts[u], [(f['ad'], f['sym'], f['lo'], f['hi']) for f in work[u]]) for u in work])
    for u_, res, err in bres:
        if res is None:
            print('BASEERR', u_, err[:200], flush=True); work[u_] = []; continue
        for f, (fp, key, px) in zip(work[u_], res):
            f['fp'] = fp; f['base'] = key; f['px'] = px
    tasks = []
    for u, fs in work.items():
        fs = [f for f in fs if f.get('fp')]
        for f in fs:
            f['todo'] = [s for s in f['sites'] if (u, f['addr'], s[1], s[2], s[3]) not in done]
        for k in range(max([len(f['todo']) for f in fs] or [0])):
            ms = [dict(ad=f['ad'], sym=f['sym'], lo=f['lo'], hi=f['hi'], fp=f['fp'], base=f['base'], px=f['px'], addr=f['addr'], fsym=f['fsym'],
                       site=f['todo'][k]) for f in fs if k < len(f['todo'])]
            tasks.append((u, texts[u], ms))
    tasks.sort(key=lambda t: -len(t[2]))
    print(len(tasks), 'batched compiles', file=sys.stderr, flush=True)
    n = 0
    for recs in pool.imap_unordered(_batch, tasks, chunksize=1):
        outj += recs; n += 1
        for o in recs:
            if o['tag'] in ('WIN', 'EXACT'):
                print(o['tag'], o['unit'], o['addr'], o['sym'][:36], o['kind'], 'L%d' % o['line'], o['base'], '->', o['key'], '|',
                      o['old'].replace('\n', ' ')[:50], '->', o['new'].replace('\n', ' ')[:70], flush=True)
        if n % 500 == 0:
            print('progress', n, '/', len(tasks), file=sys.stderr, flush=True)
            if a.json: json.dump(outj, open(a.json, 'w'), indent=0)
    if a.json: json.dump(outj, open(a.json, 'w'), indent=0)
    # one FN row per function (base key, sites, tag counts): an all-neutral run still leaves evidence
    for u, fs in work.items():
        for f in fs:
            cnt = collections.Counter(o['tag'] for o in outj if o['unit'] == u and o['addr'] == f['addr'] and 'start' in o)
            print('FN', u, f['addr'], f['fsym'][:40], 'base', f.get('base'), 'sites', len(f['sites']),
                  ' '.join('%s=%d' % kv for kv in sorted(cnt.items())), flush=True)
    fmap = {(u, f['addr']): f for u, fs in work.items() for f in fs}
    if not a.no_verify:
        wins = [o for o in outj if o['tag'] in ('WIN', 'EXACT') and (o['unit'], o['addr']) in fmap]
        vj = [(o['unit'], texts[o['unit']], fmap[(o['unit'], o['addr'])]['ad'], fmap[(o['unit'], o['addr'])]['lo'],
               fmap[(o['unit'], o['addr'])]['hi'], [(o['start'], o['end'], o['new'])]) for o in wins]
        for o, (base, v) in zip(wins, pool.map(_verify, vj, chunksize=1)):
            o['vbase'] = base; o['vkey'] = v
            print('VERIFY', 'WIN' if v and base and rk(v) < rk(base) else 'no', o['addr'], o['sym'][:36], o['kind'], 'L%d' % o['line'],
                  base, '->', v, '|', o['old'].replace('\n', ' ')[:50], flush=True)
        if a.json: json.dump(outj, open(a.json, 'w'), indent=0)
    if a.groups:
        # every site of one (kind, expression) in a function at once: an accessor used at all its reads
        gj = []; gk = []
        for u, fs in work.items():
            for f in fs:
                if not f.get('fp'): continue
                g = collections.defaultdict(list)
                for s in f['sites']:
                    g[(s[0], re.sub(r'\s+', ' ', texts[u][s[1]:s[2]]))].append(s)
                for (kd, ex), ss in g.items():
                    ss2 = []
                    for s in sorted(ss, key=lambda s: s[1]):
                        if not ss2 or s[1] >= ss2[-1][2]: ss2.append(s)
                    if len(ss2) < 2: continue
                    gk.append((u, f, kd, ex, len(ss2)))
                    gj.append((u, texts[u], f['ad'], f['lo'], f['hi'], [s[1:] for s in ss2]))
        print(len(gj), 'groups', file=sys.stderr, flush=True)
        for (u, f, kd, ex, n_), (base, v) in zip(gk, pool.imap(_verify, gj, chunksize=1)):
            if v and base and rk(v) < rk(base):
                print('GROUP', f['addr'], f['fsym'][:36], kd, 'x%d' % n_, base, '->', v, '|', ex[:70], flush=True)
                outj.append(dict(tag='GROUP', unit=u, addr=f['addr'], sym=f['fsym'], kind=kd, expr=ex, n=n_, key=v, base=base))
        if a.json: json.dump(outj, open(a.json, 'w'), indent=0)
    if a.pairs:
        byf = collections.defaultdict(list)
        for o in outj:
            if o['tag'] in ('WIN', 'EXACT', 'tie', 'worse') and o.get('key') and o.get('base') and rk(o['key']) <= rk(o['base']) \
                    and (o['unit'], o['addr']) in fmap:
                byf[(o['unit'], o['addr'])].append(o)
        pt = []
        for (u, ad), lst in byf.items():
            lst.sort(key=lambda o: (rk(o['key']), o['key'][4]))
            # one site per (position) keeps distinct candidates
            top = []
            for o in lst:
                if all(not (o['start'] < p['end'] and p['start'] < o['end']) for p in top): top.append(o)
                if len(top) >= a.pairs: break
            for x, y in itertools.combinations(top, 2):
                f = fmap[(u, ad)]
                pt.append(((x, y), (u, texts[u], [dict(ad=f['ad'], sym=f['sym'], lo=f['lo'], hi=f['hi'], fp=f['fp'], base=f['base'],
                                                       addr=f['addr'], fsym=f['fsym'], site=('pair', 0, 0, ''))])))
        print(len(pt), 'pairs', file=sys.stderr, flush=True)
        pj = []
        for (x, y), (u, text, ms) in pt:
            m = ms[0]
            pj.append((u, text, m['ad'], m['lo'], m['hi'], [(x['start'], x['end'], x['new']), (y['start'], y['end'], y['new'])]))
        for ((x, y), _), (base, v) in zip(pt, pool.imap(_verify, pj, chunksize=1)):
            if v and base and rk(v) < rk(base) and (rk(v) < min(rk(x.get('vkey') or x['key']), rk(y.get('vkey') or y['key'])) or v[4] == 0):
                print('PAIR', x['addr'], x['sym'][:36], 'L%d+L%d' % (x['line'], y['line']), base, '->', v, '|',
                      x['old'].replace('\n', ' ')[:30], '+', y['old'].replace('\n', ' ')[:30], flush=True)
                outj.append(dict(tag='PAIR', unit=x['unit'], addr=x['addr'], sym=x['sym'], a=x, b=y, key=v, base=base))
        if a.json: json.dump(outj, open(a.json, 'w'), indent=0)
    pool.close()


if __name__ == '__main__':
    main()
