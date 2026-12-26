#!/usr/bin/env python3
"""slim.py: reduced-unit ("slim") compiles for the fast evaluator. On by default for callers that name the
function they read (fe.py --batch, so perm.py; analysis/sdeck.py; analysis/vc6alloc/search.py); FE_SLIM=0 turns it off.

A search evaluates one function but compiles its whole unit: VC6's back end (c2) spends its time on the other
functions and the front end (c1xx) ~0.4 s on the headers. `resolve(unit, srcpath, pfx, addr)` returns the path
of a reduced copy of the candidate source that compiles to the same code for the function at `addr`, or
`srcpath` itself when that cannot be shown (the caller then does the usual full compile).

Reduction (line numbers are preserved, so __LINE__ and /FAsc listings still hold):
  kept     every byte outside non-inline function definitions (declarations, types, globals, class bodies,
           inline/template/operator definitions, preprocessor lines), the target, constructors and destructors
           (called without being named), and every function whose name is mentioned by kept code, by a macro
           or by an inline body of any header under game/ and libs/, transitively: /Ob2 expands any function of the unit,
           in any definition order.
  dropped  every other function definition. A mentioned function of FE_SLIM_BIG (80) statements or more is
           dropped too (the auto-inline size cap is near 8 statements, MATCHING_GUIDE 2.1): a free function
           leaves its prototype, a member is declared by its class.
  counter  each dropped definition is replaced in place by as many one-symbol prototypes as it took from the
           front end's symbol counter (the `$SG` number; register ties follow it modulo 64, MATCHING_GUIDE "The
           symbol counter modulo 64"). Measured, not modelled: one full compile with a probe (`char *p = "zq";`)
           on both sides of each definition reads the consumption off the probes' `$SG` numbers; cached by
           definition text. With /Yu the target counter is aligned modulo 64.
  headers  the reduced copy gets `#pragma hdrstop` behind its last top #include and is compiled /Yu against a
           precompiled prefix (/Yc once per unit, prefix text and header state; FE_SLIM_PCH=0 turns it off).
Verdict (cached under <FE_SCRATCH>/slim per recipe, function, keep/drop sets and source outside the body): the
first reduction compiles the candidate both ways and compares the function's code sections and everything they
reference: bytes, relocation offsets and kinds, targets by name, and compiler-made objects (literals, EH
handlers, funclets, tables) by content. Unequal, unparseable or uncompilable -> "unsafe": that function always
gets the full compile. Every FE_SLIM_AUDIT-th slim evaluation of a function (default 50, 0 = never) repeats the
comparison on the current candidate and demotes the verdict if it fails. In fe --batch each worker
compiles an uncached plan in full on first sight and checks reduction only if the plan recurs.
A screen only, like fe: `recover measure` is the authority.

CLI:  slim.py show <unit> <addr>                             what is kept / dropped, symbol counts, verdict
      slim.py check <unit> <addr[,..]|all> [--src ALT] [--json F]   full vs slim per function (fills the cache)
      slim.py mutate <unit> <addr[,..]> [-n N] [--json F]    full vs slim on N single-site rewrites of each target
      slim.py bench <unit> <addr> [-n N]                     seconds per evaluation, full and slim
      slim.py forget [unit]                                  drop cached verdicts, counts (and prefixes)
"""
import sys, os, re, json, hashlib, time, fcntl, threading

VERSION = 5
ON = os.environ.get('FE_SLIM', '1') != '0'
AUDIT = int(os.environ.get('FE_SLIM_AUDIT', '50'))
BIG = int(os.environ.get('FE_SLIM_BIG', '80'))    # statements; the cap is near 8
PCH = os.environ.get('FE_SLIM_PCH', '1') not in ('', '0')
_fe = None


def fe():
    global _fe
    if _fe is None:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        m = sys.modules.get('fe')
        if m is None or not hasattr(m, 'compile_unit'):
            m = sys.modules.get('__main__')
            if m is None or not hasattr(m, 'compile_unit') or not hasattr(m, 'imgbytes'):
                import fe as m
        _fe = m
    return _fe


def cdir():
    d = fe().SCR + '/slim'
    os.makedirs(d, exist_ok=True)
    return d


# ---------------------------------------------------------------- source scan
_TOK = re.compile(r'''//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'|^[ \t]*\#(?:\\\r?\n|[^\n])*''', re.S | re.M)
_BL = re.compile(r'[^\n]')
_KW = set('if for while switch return sizeof catch do else __except'.split())
_INL = re.compile(r'\b(?:inline|__inline|__forceinline|template|operator)\b')
_ID = re.compile(r'[A-Za-z_]\w*')


class ParseError(Exception):
    pass


def mask(text):
    """-> (same-length text with comments, literal contents and preprocessor lines blanked, [(a, b)] pp spans)"""
    pp = []

    def sub(m):
        s = m.group(0)
        c = s.lstrip(' \t')[:1]
        if c == '#':
            pp.append((m.start(), m.end()))
            return _BL.sub(' ', s)
        if c == '"' or c == "'":
            return c + ' ' * (len(s) - 2) + c
        return _BL.sub(' ', s)
    out = _TOK.sub(sub, text)
    # `#if 0` ... `#else/#endif` is dead text
    depth = 0
    dead = None
    cut = []
    for a, b in pp:
        d = text[a:b].lstrip(' \t#').lstrip(' \t')
        if d.startswith('if'):
            if dead is None and re.match(r'if\s+0\s*(//.*|/\*.*)?$', d):
                dead = (depth, b)
            depth += 1
        elif d.startswith('endif') or ((d.startswith('else') or d.startswith('elif')) and dead and dead[0] == depth - 1):
            if dead and dead[0] == depth - 1:
                cut.append((dead[1], a))
                dead = None
            if d.startswith('endif'):
                depth -= 1
    if cut:
        parts = []
        last = 0
        for a, b in cut:
            parts.append(out[last:a])
            parts.append(_BL.sub(' ', out[a:b]))
            last = b
        parts.append(out[last:])
        out = ''.join(parts)
    return out, pp


def _strip_parens(h):
    """head with every parenthesised group removed -> (text, ok)"""
    out = []
    d = 0
    for ch in h:
        if ch == '(':
            d += 1
            if d == 1:
                out.append('(')
        elif ch == ')':
            d -= 1
            if d < 0:
                return '', False
            if d == 0:
                out.append(')')
        elif d == 0:
            out.append(ch)
    return ''.join(out), d == 0


def _func_head(head):
    """-> None (not a function definition) or (name or None, droppable)"""
    h = re.sub(r'__declspec\s*\([^()]*(?:\([^()]*\))?[^()]*\)', ' ', head).strip()
    if not h or '(' not in h:
        return None
    flat, ok = _strip_parens(h)
    if not ok:
        return None
    if _INL.search(flat):
        return (None, False) if re.search(r'\)\s*(?:const\s*)?(?:throw\s*\(\)\s*)?(?::[^{};]*)?$', flat) else None
    if '=' in flat:
        return None
    m = re.match(r'^(.*?)\(\)\s*(const\s*)?(throw\s*\(\)\s*)?(:.*)?$', flat, re.S)
    if not m:
        return None
    pre = m.group(1)
    n = re.search(r'(~?[A-Za-z_]\w*)\s*$', pre)
    if not n or n.group(1) in _KW:
        return (None, False)
    member = bool(re.search(r'::\s*~?[A-Za-z_]\w*\s*$', pre))
    # constructors and destructors are called without being named (members, bases, temporaries)
    implicit = bool(re.search(r'\b(\w+)\s*::\s*~?\1\s*$', pre))
    return (n.group(1).lstrip('~'), True, member, implicit)


class Item:
    __slots__ = ('start', 'body', 'end', 'name', 'drop', 'member', 'implicit', 'ids', 'weight')

    def __init__(s, start, body, end, name, drop, member=False, implicit=False):
        s.start, s.body, s.end, s.name, s.drop, s.member, s.implicit, s.ids, s.weight = start, body, end, name, drop, member, implicit, None, 0


_BR = re.compile(r'[{};]')


def scan(text):
    """-> (masked, pp spans, [Item]) for every file-scope function definition"""
    m, pp = mask(text)
    items = []
    scope = 0          # transparent blocks open (namespace, extern "C")
    start = 0
    it = _BR.finditer(m)
    for t in it:
        ch = t.group(0)
        p = t.start()
        if ch == ';':
            start = p + 1
            continue
        if ch == '}':
            if not scope:
                raise ParseError('unbalanced } at %d' % p)
            scope -= 1
            start = p + 1
            continue
        head = m[start:p]
        if re.search(r'(?:\bnamespace\b\s*\w*|\bextern\s*"\s*")\s*$', head):
            scope += 1
            start = p + 1
            continue
        fh = _func_head(head)
        d = 1
        for u in it:
            c2 = u.group(0)
            if c2 == '{':
                d += 1
            elif c2 == '}':
                d -= 1
                if d == 0:
                    break
        if d:
            raise ParseError('unterminated block at %d' % p)
        end = u.end()
        if fh is None:
            continue           # type or initializer: the declaration runs on to its `;`
        s0 = start + len(head) - len(head.lstrip())
        items.append(Item(s0, p, end, fh[0], fh[1], len(fh) > 2 and fh[2], len(fh) > 3 and fh[3]))
        items[-1].weight = m.count(';', p, end)
        start = end
    if scope:
        raise ParseError('unterminated scope')
    return m, pp, items


def _short(sym):
    """the source name inside a decorated symbol, or None"""
    k = re.match(r'\?\?[01](\w+)@', sym) or re.match(r'\?(\w+)@', sym) or re.match(r'[_@](\w+?)(?:@\d+)?$', sym)
    return k.group(1) if k else None


def target_item(text, m, items, addr, sym=None):
    """the definition the ORIGINAL marker stands on: the first one behind it (declarations and marked
    inline helpers may sit between), by the symbol's name when it has one"""
    mk = re.search(r'// ORIGINAL: 0x%08X [^\n]*\n((?://[^\n]*\n|\*/[ \t]*\n)*)' % addr, text)
    if not mk or 'RECOVERY_FRAGMENT' in mk.group(0):
        return None
    nx = text.find('// ORIGINAL:', mk.end())
    cand = [i for i, x in enumerate(items) if x.start >= mk.end() and (nx < 0 or x.start < nx)]
    name = sym and _short(sym)
    for i in cand:
        if name and items[i].name == name:
            return i
    return cand[0] if cand and not name else None


def keepset(text, m, pp, items, tgt):
    """-> (keep, stub): the function items that stay (undroppable ones, the target, the name closure) and the
    referenced ones over the auto-inline size cap, which /Ob2 never expands (MATCHING_GUIDE 2.1): those lose
    their bodies too (a free function keeps its prototype)"""
    last = 0
    base = set()
    for x in items:
        base.update(_ID.findall(m, last, x.start))
        last = x.end
    base.update(_ID.findall(m, last))
    for a, b in pp:            # macro bodies name functions too
        base.update(_ID.findall(text, a, b))
    hdr = header_ids()         # and so do the inline bodies of the headers
    byname = {}
    for i, x in enumerate(items):
        x.ids = set(_ID.findall(m, x.body, x.end))
        if not x.drop or i == tgt:
            base |= x.ids
        else:
            byname.setdefault(x.name, []).append(i)
    keep = {i for i, x in enumerate(items) if not x.drop or i == tgt}
    stub = set()
    work = [n for n in byname if n in base or n in hdr or any(items[i].implicit for i in byname[n])]
    seen = set(work)
    while work:
        n = work.pop()
        for i in byname[n]:
            if items[i].weight >= BIG:
                stub.add(i)
                continue
            keep.add(i)
            for k in items[i].ids:
                if k in byname and k not in seen:
                    seen.add(k)
                    work.append(k)
    return keep, stub


def body_ids(text):
    """identifiers a header can make an includer's code depend on: everything inside function bodies (file
    scope or in-class), their heads (constructor initializers), brace initializers and macro definitions"""
    try:
        m, pp = mask(text)
    except Exception:
        return set(_ID.findall(text))
    ids = set()
    for a, b in pp:
        ids.update(_ID.findall(text, a, b))
    stack = []
    depth = 0
    last = 0
    for t in _BR.finditer(m):
        p = t.start()
        ch = t.group(0)
        if depth:
            ids.update(_ID.findall(m, last, p))
        if ch == '{':
            head = m[last:p]
            f = bool(re.search(r'\)\s*(?:const\s*)?(?:throw\s*\(\s*\)\s*)?$', head)) or '=' in head
            if f and not depth:
                ids.update(_ID.findall(head))
            stack.append(f)
            depth += f
        elif ch == '}' and stack:
            depth -= stack.pop()
        last = p + 1
    return ids


_HDR = [0, None, None]


def header_ids():
    """body_ids of every header under game/ and libs/ (a superset of any unit's includes), cached by file state"""
    now = time.time()
    if _HDR[1] is not None and now - _HDR[0] < 5:
        return _HDR[1]
    files = []
    for d, _, fs in [w for r in ('/game', '/libs') for w in os.walk(fe().R + r)]:
        for f in fs:
            if f.endswith(('.h', '.inc', '.hpp', '.inl')):
                st = os.stat(d + '/' + f)
                files.append((d + '/' + f, st.st_mtime_ns, st.st_size))
    files.sort()
    sig = hashlib.md5(repr((VERSION, files)).encode()).hexdigest()[:12]
    if _HDR[2] != sig:
        p = '%s/hdr.%s.json' % (cdir(), sig)
        try:
            ids = set(json.load(open(p)))
        except Exception:
            ids = set()
            for f, _, _ in files:
                ids |= body_ids(open(f, encoding='latin-1').read())
            tmp = p + '.%d.tmp' % os.getpid()
            json.dump(sorted(ids), open(tmp, 'w'))
            os.replace(tmp, p)
        _HDR[1], _HDR[2] = ids, sig
    _HDR[0] = now
    return _HDR[1]


def _pp_inside(text, pp, a, b):
    return [(x, y) for x, y in pp if a <= x and y <= b]


def stub_text(text, x):
    """the prototype left for a dropped free function that kept code still calls"""
    return re.sub(r'\bstatic\b', '      ', text[x.start:x.body]).rstrip() + ';'


def build(text, pp, items, keep, stub, pads, probes=False):
    """the reduced text: dropped items -> [prototype] + pads[i] one-symbol prototypes + their preprocessor
    lines, newlines preserved. probes=True wraps each stub prototype in counter probes instead of padding."""
    out = []
    last = 0
    for i, x in enumerate(items):
        if i in keep:
            continue
        out.append(text[last:x.start])
        pos = x.start
        if i in stub and not x.member:
            st = stub_text(text, x)
            out.append('char *fe_prb_%d_a="zq";%s char *fe_prb_%d_b="zq";' % (i, st, i) if probes else st)
            pos = x.body
        if not probes:
            out.append(''.join('void fe_pd%d_%d();' % (i, k) for k in range(pads[i])))
        for a, b in _pp_inside(text, pp, pos, x.end):
            out.append('\n' * text.count('\n', pos, a))
            out.append(text[a:b])
            pos = b
        out.append('\n' * text.count('\n', pos, x.end))
        last = x.end
    out.append(text[last:])
    return ''.join(out)


def probed(text, items, only=None):
    """the full text with a counter probe before and after each droppable item"""
    out = []
    last = 0
    for i, x in enumerate(items):
        if not x.drop or (only is not None and i not in only):
            continue
        out.append(text[last:x.start])
        out.append('char *fe_prb_%d_a="zq";' % i)
        out.append(text[x.start:x.end])
        out.append('char *fe_prb_%d_b="zq";' % i)
        last = x.end
    out.append(text[last:])
    return ''.join(out)


def probe_numbers(c):
    """{(item, 'a'|'b'): $SG number} from an object compiled from probed text"""
    out = {}
    rel = {}
    for s in c.symbols.values():
        k = re.search(r'fe_prb_(\d+)_([ab])', s.name)
        if not k or s.section <= 0:
            continue
        if s.section not in rel:
            rel[s.section] = {r[0]: r[1] for r in c.sections[s.section - 1].relocations}
        t = c.symbols.get(rel[s.section].get(s.value))
        g = t and re.fullmatch(r'\$SG(\d+)', t.name)
        if g:
            out[(int(k.group(1)), k.group(2))] = int(g.group(1))
    return out


# ---------------------------------------------------------------- object comparison
_GEN = re.compile(r'\$|__\w*\$')      # compiler-made labels: $SG1, $L2, $T3, __ehhandler$f, __unwindfunclet$f$0


def _bounds(c):
    b = getattr(c, '_slim_bounds', None)
    if b is None:
        b = {}
        for s in c.symbols.values():
            if s.section > 0:
                b.setdefault(s.section, set()).add(s.value)
        b = {k: sorted(v) for k, v in b.items()}
        c._slim_bounds = b
    return b


def _target(c, secno, sy, memo, root):
    """a name-free description of what a relocation points at"""
    if sy is None:
        return ('nosym',)
    if root and sy.section == secno:
        return ('self', sy.value)
    if sy.section <= 0 or sy.storage == 2 or sy.type & 0x20:
        # a function or global is its name, defined here or not; an anonymous-namespace name embeds the
        # path of the file being compiled, which is the reduced copy's
        return ('ext', re.sub(r'\?%[^@]*@', '?%@', sy.name))
    if not _GEN.match(sy.name):
        return ('static', sy.name)
    return ('chunk', _chunk(c, sy.section, sy.value, memo))


def _chunk(c, secno, value, memo):
    """digest of the bytes from a compiler-made label to the next symbol of its section, with what they
    reference: literals, EH handlers, funclets and tables are compared by content, not by label number"""
    key = (secno, value)
    if key in memo:
        return memo[key]
    memo[key] = 'rec'
    sec = c.sections[secno - 1]
    bs = _bounds(c).get(secno, [])
    import bisect
    k = bisect.bisect_right(bs, value)
    end = bs[k] if k < len(bs) else max(len(sec.data), value)
    rows = [(off - value, ty, _target(c, secno, c.symbols.get(si), memo, False))
            for off, si, ty in sorted(sec.relocations) if value <= off < end]
    data = bytes(sec.data[value:end])
    if not sec.flags & 0x20:
        data = data.rstrip(b'\0')      # alignment fill behind the object depends on what follows it
    memo[key] = hashlib.md5(repr((sec.name, data, rows)).encode()).hexdigest()
    return memo[key]


def subject(c, sym):
    """comparable form of a function: its code sections with everything they reference -> tuple, or None"""
    try:
        s = c.function(sym)
    except Exception:
        return None
    memo = {}
    out = []
    for n in c.code_sections(s):
        sec = c.sections[n - 1]
        out.append((bytes(sec.data), tuple((off, ty) + _target(c, n, c.symbols.get(si), memo, True)
                                           for off, si, ty in sorted(sec.relocations))))
    return tuple(out)


def explain(a, b):
    """why two subjects differ (first difference)"""
    if a is None or b is None:
        return 'nosymbol'
    if len(a) != len(b):
        return 'sections %d/%d' % (len(a), len(b))
    for x, y in zip(a, b):
        if len(x[0]) != len(y[0]):
            return 'size %d/%d' % (len(x[0]), len(y[0]))
        if x[0] != y[0]:
            n = sum(1 for i in range(len(x[0])) if x[0][i] != y[0][i])
            return 'bytes %d of %d' % (n, len(x[0]))
        if x[1] != y[1]:
            for r, q in zip(x[1], y[1]):
                if r != q:
                    return 'reloc %s / %s' % (r[:4], q[:4])
            return 'reloc count %d/%d' % (len(x[1]), len(y[1]))
    return 'equal'


# ---------------------------------------------------------------- cache
_LOCK = threading.Lock()
_MEM = {}


def _cmdkey(unit):
    F = fe()
    cmd = F.compile_cmd(unit) or []
    return hashlib.md5((' '.join(cmd) + '|' + os.environ.get('FE_DROP_FLAGS', '') + '|%d' % VERSION).encode()).hexdigest()[:10]


def _cpath(unit):
    return '%s/%s.%s.json' % (cdir(), unit.replace('/', '_'), _cmdkey(unit))


def _load(unit):
    p = _cpath(unit)
    try:
        st = os.stat(p).st_mtime_ns
    except OSError:
        return {'gaps': {}, 'verdict': {}}
    e = _MEM.get(p)
    if e and e[0] == st:
        return e[1]
    try:
        d = json.load(open(p))
    except Exception:
        d = {'gaps': {}, 'verdict': {}}
    _MEM[p] = (st, d)
    return d


def _update(unit, gaps=None, verdict=None):
    """merge into the on-disk cache (caller holds the unit lock)"""
    p = _cpath(unit)
    try:
        d = json.load(open(p))
    except Exception:
        d = {'gaps': {}, 'verdict': {}}
    d['gaps'].update(gaps or {})
    d['verdict'].update(verdict or {})
    tmp = p + '.%d.%d.tmp' % (os.getpid(), threading.get_ident())
    json.dump(d, open(tmp, 'w'))
    os.replace(tmp, p)
    _MEM.pop(p, None)
    return d


class _unitlock:
    def __init__(s, unit):
        s.p = _cpath(unit) + '.lock'

    def __enter__(s):
        s.f = open(s.p, 'w')
        fcntl.flock(s.f, fcntl.LOCK_EX)

    def __exit__(s, *a):
        fcntl.flock(s.f, fcntl.LOCK_UN)
        s.f.close()


def _h(s):
    return hashlib.md5(s.encode('latin-1', 'replace')).hexdigest()[:16]


# ---------------------------------------------------------------- precompiled include prefix
# The front end spends ~0.4 s on the unit's headers whatever is left of the unit. The reduced copy therefore
# gets `#pragma hdrstop` behind its last top #include and is compiled with /Yu against a precompiled prefix
# (/Yc, once per unit, prefix text and header state). The verdict is taken through the same route.
EXTRA = {}          # source path -> extra compiler arguments (read by fe.compile_unit and corpus.compile_both)
_NOPCH = set()
_INC = {}


def extra(path):
    return EXTRA.get(path, [])


def include_sig(unit):
    """state of every file the unit's include prefix can read (project headers and the recipe's other -I trees)"""
    now = time.time()
    e = _INC.get(unit)
    if e and now - e[0] < 5:
        return e[1]
    header_ids()
    F = fe()
    rows = []
    for t in F.compile_cmd(unit) or []:
        if t.startswith('/FI'):
            st = os.stat(t[3:])
            rows.append((t[3:], st.st_mtime_ns, st.st_size))
        if not t.startswith('-I') or (t[2:] + '/').startswith((F.R + '/game/', F.R + '/libs/')) or not t[2:].startswith((F.R, F.MAIN)):
            continue
        for d, _, fs in os.walk(t[2:]):
            for f in fs:
                st = os.stat(d + '/' + f)
                rows.append((d + '/' + f, st.st_mtime_ns, st.st_size))
    sig = _HDR[2] + hashlib.md5(repr(sorted(rows)).encode()).hexdigest()[:8]
    _INC[unit] = (now, sig)
    return sig


# /Yu advances the counter by three symbols at the target (measured with
# $SG probes). Restore the residue before any user declarations. A matching
# baseline alone can hide a register tie that changes on a body edit.
_PCH_PADS = ''.join('void fe_pchpad%d();' % i for i in range(64 - 3))


def hdrstop(text, cut, use=False):
    pads = _PCH_PADS + '\n' if use else ''
    return '\n#pragma hdrstop\n%s#line %d\n' % (pads, text.count('\n', 0, cut) + 2)


def pch_for(unit, plan, pfx):
    """-> path of the precompiled prefix for this candidate, building it when missing; None = compile plainly"""
    if not PCH or plan.cut is None:
        return None
    pre = plan.text[:plan.cut] + hdrstop(plan.text, plan.cut)
    key = _h(pre + '|' + _cmdkey(unit) + '|' + include_sig(unit))
    d = cdir() + '/pch'
    os.makedirs(d, exist_ok=True)
    path = '%s/%s.pch' % (d, key)
    if os.path.exists(path):
        return path
    if key in _NOPCH:
        return None
    f = open(path + '.lock', 'w')
    fcntl.flock(f, fcntl.LOCK_EX)
    try:
        if not os.path.exists(path):
            src = _write('%s/%s.w%s.cpp' % (d, key, pfx), pre)
            tmp = '%s.w%s.tmp' % (path, pfx)
            EXTRA[src] = ['/Yc', '/Fp' + tmp]
            c, err = fe().compile_unit(unit, src, pfx)
            EXTRA.pop(src, None)
            if c is None or not os.path.exists(tmp):
                _NOPCH.add(key)
                return None
            os.replace(tmp, path)
    finally:
        fcntl.flock(f, fcntl.LOCK_UN)
        f.close()
    return path


# ---------------------------------------------------------------- driver
STATS = dict(slim=0, full=0, calib=0, audit=0, demoted=0)
_COUNT = {}


class Plan:
    """one candidate text, scanned for one target"""

    def __init__(s, unit, text, addr):
        s.unit, s.text, s.addr = unit, text, addr
        s.why = None
        s.m = s.pp = s.items = s.keep = s.tgt = None
        try:
            s.m, s.pp, s.items = scan(text)
        except ParseError as e:
            s.why = 'parse: %s' % e
            return
        idn = fe().ident(text, addr)
        s.sym = idn and idn[0]
        if not s.sym:
            s.why = 'no ORIGINAL marker'
            return
        s.tgt = target_item(text, s.m, s.items, addr, s.sym)
        if s.tgt is None:
            s.why = 'no definition behind the marker'
            return
        # where the include prefix ends: the last #include before the first definition, at file scope
        first = s.items[0].start
        inc = [b for a, b in s.pp if b <= first and re.match(r'[ \t]*#[ \t]*include\b', text[a:b])]
        s.cut = None
        if inc and text[inc[-1]:inc[-1] + 1] == '\n' and s.m.count('{', 0, inc[-1]) == s.m.count('}', 0, inc[-1]):
            d = [text[a:b].lstrip(' \t#').lstrip() for a, b in s.pp if b <= inc[-1]]
            if sum(x.startswith('if') for x in d) == sum(x.startswith('endif') for x in d):
                s.cut = inc[-1]
        s.keep, s.stub = keepset(text, s.m, s.pp, s.items, s.tgt)
        s.protos = [i for i in s.stub if not s.items[i].member]
        s.dropped = [i for i in range(len(s.items)) if i not in s.keep]
        if not s.dropped and not (PCH and s.cut is not None):
            s.why = 'nothing to drop'       # (with a precompiled prefix the header time is still saved)
            return
        s.hash = {i: _h(text[s.items[i].start:s.items[i].end]) for i in s.dropped}
        # A dropped definition can change VC6 register ties in a later function
        # even after measuring its new symbol count. Reuse the comparison only
        # across edits to the target body with the same reduction plan.
        target = s.items[s.tgt]
        context = _h(text[:target.body] + '\0' + text[target.end:])
        s.key = '%08X:%s:%s' % (addr, context, _h('|'.join('%s' % s.items[i].name for i in s.dropped) + '#' + '|'.join(
            '%s' % s.items[i].name for i in sorted(s.keep)) + '#' + '|'.join('%s' % s.items[i].name for i in sorted(s.protos))
            + ('#pch' + _PCH_PADS if PCH and s.cut is not None else '')))

    def slim_text(s, gaps, pch=False):
        pads = {i: gaps[s.hash[i]] - (gaps['s:' + s.hash[i]] if i in s.protos else 0) for i in s.dropped}
        if pads and min(pads.values()) < 0:
            raise ValueError('a prototype takes more symbols than its definition')
        t = build(s.text, s.pp, s.items, s.keep, s.stub, pads)
        return t[:s.cut] + hdrstop(t, s.cut, use=True) + t[s.cut + 1:] if pch else t

    def write(s, path, gaps, pfx, pch=True):
        """the reduced copy at `path`, against the precompiled prefix when there is one and it is wanted"""
        pch = pch_for(s.unit, s, pfx) if pch else None
        _write(path, s.slim_text(gaps, pch is not None))
        if pch:
            EXTRA[path] = ['/Yu', '/Fp' + pch]
        else:
            EXTRA.pop(path, None)
        return path

    def missing(s, gaps):
        return [i for i in s.dropped if s.hash[i] not in gaps or (i in s.protos and 's:' + s.hash[i] not in gaps)]


def _write(path, text):
    open(path, 'w', encoding='latin-1').write(text)
    return path


def measure_gaps(unit, plan, pfx, need, known):
    """{item hash: counter consumption} for the items in `need`: one probed full compile for the definitions,
    one probed reduced compile for the prototypes left behind; None on failure"""
    F = fe()
    out = {}
    full = [i for i in need if plan.hash[i] not in known]
    if full:
        path = _write('%s/w%s_probe.cpp' % (cdir(), pfx), probed(plan.text, plan.items, set(full)))
        c, err = F.compile_unit(unit, path, pfx)
        if c is None:
            return None
        nums = probe_numbers(c)
        for i in full:
            a, b = nums.get((i, 'a')), nums.get((i, 'b'))
            if a is None or b is None or b - a - 2 < 0:
                return None
            out[plan.hash[i]] = b - a - 2
    pro = [i for i in need if i in plan.protos and 's:' + plan.hash[i] not in known]
    if pro:
        path = _write('%s/w%s_probe.cpp' % (cdir(), pfx), build(plan.text, plan.pp, plan.items, plan.keep, plan.stub, None, probes=True))
        c, err = F.compile_unit(unit, path, pfx)
        if c is None:
            return None
        nums = probe_numbers(c)
        for i in pro:
            a, b = nums.get((i, 'a')), nums.get((i, 'b'))
            if a is None or b is None or b - a - 2 < 0:
                return None
            out['s:' + plan.hash[i]] = b - a - 2
    return out


def compare(unit, plan, pfx, gaps, srcpath, full=None, pch=True):
    """compile the candidate slim and full -> (equal, why, full object)"""
    F = fe()
    cf = full if full is not None else F.compile_unit(unit, srcpath, pfx)[0]
    if cf is None:
        return None, 'candidate does not compile', None
    b = subject(cf, plan.sym)
    if b is None:
        return False, 'nosymbol in the full object', cf
    try:
        sp = plan.write('%s/w%s_slim.cpp' % (cdir(), pfx), gaps, pfx, pch)
    except ValueError as e:
        return False, str(e), cf
    cs, err = F.compile_unit(unit, sp, pfx)
    if cs is None:
        return False, 'slim does not compile: %s' % (err or '')[:200], cf
    w = explain(b, subject(cs, plan.sym))
    return w == 'equal', w, cf


def judge(unit, plan, pfx, gaps, srcpath, full=None, pch=True):
    """the verdict for this candidate: with the precompiled prefix, else without it, else unsafe. None when
    the candidate itself does not compile. (The prefix restores the front end's tables in another order, and
    a few functions with symbol-order ties read that: 6 of 346 in the six big units.)"""
    pch = bool(pch and PCH and plan.cut is not None)
    eq, why, cf = compare(unit, plan, pfx, gaps, srcpath, full, pch)
    if eq is None:
        return None
    if not eq and pch:
        eq2, why2, cf = compare(unit, plan, pfx, gaps, srcpath, cf, False)
        if eq2:
            eq, why, pch = True, 'equal without the precompiled prefix (with it: %s)' % why, False
    return dict(safe=bool(eq), why=why, pch=pch, dropped=len(plan.dropped), kept=len(plan.keep))


def resolve(unit, srcpath, pfx, addr, text=None, force=False, full=None, *, batch_seen=None):
    """-> path to compile for the function at `addr`: a reduced copy, or `srcpath` (full compile)"""
    if not (ON or force):
        return srcpath
    if not unit.startswith(('game/', 'libs/')):
        unit = 'game/' + unit
    if text is None:
        text = open(srcpath, encoding='latin-1').read()
    plan = Plan(unit, text, addr)
    if plan.why:
        STATS['full'] += 1
        return srcpath
    cache = _load(unit)
    v = cache['verdict'].get(plan.key)
    # Helper edits can give every candidate a different key. Comparing each
    # one both ways under the unit lock serializes the whole deck for no reuse.
    if v is None and batch_seen is not None and plan.key not in batch_seen:
        batch_seen.add(plan.key)
        STATS['full'] += 1
        return srcpath
    need = plan.missing(cache['gaps'])
    if v is None or (v['safe'] and need):
        with _unitlock(unit):
            cache = _update(unit)
            v = cache['verdict'].get(plan.key)
            need = plan.missing(cache['gaps'])
            if need and (v is None or v['safe']):
                STATS['calib'] += 1
                g = measure_gaps(unit, plan, pfx, need, cache['gaps'])
                if g is None:
                    # the candidate may simply not compile: no verdict from it
                    c = full if full is not None else fe().compile_unit(unit, srcpath, pfx)[0]
                    if c is not None:
                        _update(unit, verdict={plan.key: dict(safe=False, why='probe compile failed')})
                    STATS['full'] += 1
                    return srcpath
                cache = _update(unit, gaps=g)
            if v is None:
                v = judge(unit, plan, pfx, cache['gaps'], srcpath, full)
                if v is None:
                    STATS['full'] += 1
                    return srcpath
                _update(unit, verdict={plan.key: v})
    if not v['safe']:
        STATS['full'] += 1
        return srcpath
    n = _COUNT[plan.key] = _COUNT.get(plan.key, 0) + 1
    if AUDIT and n % AUDIT == 0:
        STATS['audit'] += 1
        w = judge(unit, plan, pfx, cache['gaps'], srcpath, full, v.get('pch', True))
        if w is not None and (not w['safe'] or w['pch'] != v.get('pch', True)):
            STATS['demoted'] += 1
            w['why'] = 'audit: ' + w['why']
            with _unitlock(unit):
                _update(unit, verdict={plan.key: w})
            v = w
            if not v['safe']:
                STATS['full'] += 1
                return srcpath
    STATS['slim'] += 1
    return plan.write('%s/w%s_%s.cpp' % (cdir(), pfx, hashlib.md5(srcpath.encode()).hexdigest()[:6]), cache['gaps'], pfx, v.get('pch', True))


def verdict(unit, addr, text):
    """the cached verdict for this candidate, or None"""
    if not unit.startswith(('game/', 'libs/')):
        unit = 'game/' + unit
    plan = Plan(unit, text, addr)
    if plan.why:
        return dict(safe=False, why=plan.why)
    return _load(unit)['verdict'].get(plan.key)


# ---------------------------------------------------------------- CLI
def _addrs(text, spec):
    if spec == 'all':
        return [int(x, 16) for x in re.findall(r'// ORIGINAL: 0x([0-9A-F]{8}) ', text)]
    return [int(x, 16) for x in spec.split(',')]


def main():
    import argparse
    sys.modules.setdefault('slim', sys.modules['__main__'])     # fe looks the module up by name
    ap = argparse.ArgumentParser()
    ap.add_argument('cmd', choices=['show', 'check', 'mutate', 'bench', 'forget'])
    ap.add_argument('unit', nargs='?')
    ap.add_argument('addr', nargs='?')
    ap.add_argument('--src')
    ap.add_argument('--json')
    ap.add_argument('--pfx')
    ap.add_argument('-n', type=int, default=5)
    a = ap.parse_args()
    F = fe()
    pfx = a.pfx or F.PFX
    if a.cmd == 'forget':
        for f in os.listdir(cdir()):
            if f.endswith('.json') and not f.startswith('hdr.') and (not a.unit or f.startswith(a.unit.replace('/', '_'))):
                os.remove(cdir() + '/' + f)
        if not a.unit and os.path.isdir(cdir() + '/pch'):
            for f in os.listdir(cdir() + '/pch'):
                os.remove(cdir() + '/pch/' + f)
        return
    unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    srcpath = os.path.abspath(a.src) if a.src else F.R + '/' + unit
    text = open(srcpath, encoding='latin-1').read()
    if a.cmd == 'show':
        plan = Plan(unit, text, int(a.addr, 16))
        if plan.items is None or plan.keep is None:
            print('FULL', plan.why)
            return
        g = _load(unit)['gaps']
        for i, x in enumerate(plan.items):
            k = 'TARGET' if i == plan.tgt else 'keep' if i in plan.keep else 'proto' if i in plan.protos else 'drop'
            print('%-6s %6d w=%-4d %-40s %s' % (k, text.count('\n', 0, x.start) + 1, x.weight, x.name or '(inline/other)',
                                         '' if i in plan.keep else 'syms=%s' % g.get(plan.hash[i], '?')))
        print('items %d kept %d dropped %d  %s  verdict %s' % (len(plan.items), len(plan.keep), len(plan.dropped), plan.why or '',
                                                              _load(unit)['verdict'].get(plan.key) if not plan.why else None))
        return
    if a.cmd == 'check':
        rows = []
        cf, err = F.compile_unit(unit, srcpath, pfx)
        if cf is None:
            print('COMPILE FAIL', err)
            raise SystemExit(2)
        for addr in _addrs(text, a.addr):
            t0 = time.time()
            p = resolve(unit, srcpath, pfx, addr, text=text, force=True, full=cf)
            v = verdict(unit, addr, text) or {}
            row = dict(unit=unit, addr='%08X' % addr, safe=bool(v.get('safe')), why=v.get('why'), pch=v.get('pch'), dropped=v.get('dropped'), kept=v.get('kept'))
            if p != srcpath:
                # an independent comparison of what a search would be handed
                cs, err = F.compile_unit(unit, p, pfx)
                plan = Plan(unit, text, addr)
                w = explain(subject(cf, plan.sym), subject(cs, plan.sym)) if cs is not None else 'slim does not compile'
                row['equal'] = w == 'equal'
                row['recheck'] = w
                r1 = F.evaluate(cf, text, addr)
                r2 = F.evaluate(cs, text, addr) if cs is not None else {}
                row['fe_same'] = (r1.get('diff'), r1.get('exact')) == (r2.get('diff'), r2.get('exact'))
                row['exact'] = r1.get('exact')
            else:
                r1 = F.evaluate(cf, text, addr)
                row['exact'] = r1.get('exact')
            row['secs'] = round(time.time() - t0, 2)
            rows.append(row)
            print('%s %s %-5s equal=%-5s pch=%-5s drop=%s keep=%s %s' % (unit, row['addr'], 'SLIM' if p != srcpath else 'FULL', row.get('equal'), row['pch'], row['dropped'], row['kept'], row['why']), flush=True)
        if a.json:
            json.dump(rows, open(a.json, 'w'), indent=0)
        return
    if a.cmd == 'mutate':
        # the verdict is taken on one text and then trusted for edited targets: test that on real rewrites
        import random
        import rules as RL
        random.seed(11)
        rows = []
        tmp = '%s/w%s_mut.cpp' % (cdir(), pfx)
        for addr in _addrs(text, a.addr):
            plan = Plan(unit, text, addr)
            if plan.why:
                print('%s %08X FULL %s' % (unit, addr, plan.why), flush=True)
                continue
            x = plan.items[plan.tgt]
            mt = RL.mask(text)
            cands = []
            for name in ('stmtswap', 'declswap', 'ifswap', 'cmpswap', 'expand', 'contract', 'ternary', 'earlyret', 'unname', 'iftern', 'declsplit'):
                k = 0
                try:
                    for c in RL.RULES[name](text, mt, x.body):
                        if c[0] >= x.end or c[1] > x.end:
                            break
                        cands.append((name, text[:c[0]] + c[2] + text[c[1]:]))
                        k += 1
                        if k >= 12:
                            break
                except Exception:
                    pass
            random.shuffle(cands)
            res = dict(equal=0, differ=0, full=0, nocompile=0)
            bad = []
            for name, cand in cands:
                if res['equal'] + res['differ'] + res['full'] >= a.n:
                    break
                _write(tmp, cand)
                cf, err = F.compile_unit(unit, tmp, pfx)
                if cf is None:
                    res['nocompile'] += 1
                    continue
                p = resolve(unit, tmp, pfx, addr, text=cand, force=True, full=cf)
                if p == tmp:
                    res['full'] += 1
                    continue
                cs, err = F.compile_unit(unit, p, pfx)
                w = explain(subject(cf, plan.sym), subject(cs, plan.sym)) if cs is not None else 'slim does not compile'
                res['equal' if w == 'equal' else 'differ'] += 1
                if w != 'equal':
                    bad.append((name, w))
            rows.append(dict(unit=unit, addr='%08X' % addr, bad=bad, **res))
            print('%s %08X %s %s' % (unit, addr, res, bad), flush=True)
        if a.json:
            json.dump(rows, open(a.json, 'w'), indent=0)
        return
    if a.cmd == 'bench':
        addr = int(a.addr, 16)
        for mode in ('full', 'slim'):
            ts = []
            for i in range(a.n + 1):
                t0 = time.time()
                p = resolve(unit, srcpath, pfx, addr, text=text, force=True) if mode == 'slim' else srcpath
                t1 = time.time()
                c, err = F.compile_unit(unit, p, pfx)
                t2 = time.time()
                r = F.evaluate(c, text, addr)
                ts.append((t1 - t0, t2 - t1, time.time() - t2))
            ts = ts[1:]
            n = len(ts)
            print('%s %s %08X %s: resolve %.2f compile %.2f evaluate %.2f total %.2f s  (%s)' % (
                unit, mode, addr, 'slim' if p != srcpath else 'FULL', sum(t[0] for t in ts) / n, sum(t[1] for t in ts) / n,
                sum(t[2] for t in ts) / n, sum(sum(t) for t in ts) / n, 'diff=%s' % r.get('diff')))


if __name__ == '__main__':
    main()
