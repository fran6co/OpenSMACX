#!/usr/bin/env python3
"""predict.py: what C2 will make of a function's IL, predicted from the IL alone (r107b round 2, 2026-11-27).

  uv run python predict.py numbers <unit> <0xADDR|name> [--src ALT] [--check]     C2's per-function symbol numbers
  uv run python predict.py cands   <unit> <0xADDR|name> [--src ALT] [--check]     predicted register candidates
  uv run python predict.py diff    <unit> <0xADDR|name> [--src A] B.cpp [--check] predicted change A -> B
  (--file probe.cpp instead of <unit> compiles a probe; --root, --scratch as for ildump.py)

`numbers` applies the numbering of BACKEND.md 36 to the IL stream (MAPPING.md section 2): `this` and the
parameters in the order of the function head (last to first), then the named locals by first mention, from 1;
globals, statics and string literals from 0x20 by first mention; the parameters and locals of an inline
callee after the caller's own locals, when the call is met. These are the numbers the commutative key uses
(n*32 for a variable). Temporaries are numbered by C2's optimiser and are not predicted (MAPPING.md 3).

`cands` predicts the candidate (web) set of the register allocator with the rules of MAPPING.md section 4:
named scalars, globals read twice between kills, and the CSE temporaries for repeated pure subtrees
(value numbering over each straight-line region, killed by stores to an operand and, for globals, by calls).
It is a screen with measured accuracy (MAPPING.md 5), not the back end; `--check` runs vc6trace on the same
text and prints the real web set beside the prediction.
"""
import sys, os, re, subprocess, argparse, collections
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import ildump
from ildump import Unit, undecorate, NAME, BIN, UN

TRACER = os.environ.get('VC6TRACE_HOME', os.path.join(ildump.MAIN, 'recovery/tools/analysis/vc6trace'))
FIELDS = int(os.environ.get('VC6IL_FIELDS', '2'))
KEYHOOK = 'key 9518 - [ecx+14] [[ecx+14]+1c] [[ecx+14]+4] [[[ecx+14]]+18]:s'

# ---------------------------------------------------------------- symbol numbers
def sym(unit, i):
    v = unit.locals.get(i) or unit.gl.get(i)
    return v if isinstance(v, dict) else None

def is_local(v): return v and v['kind'] == 'var' and v.get('level', 0) >= 1 and v.get('storage') in ('auto', 'param')
def is_global(v): return v and v['kind'] == 'var' and not is_local(v)

def c2_name(v, i):
    """the name C2 prints: locals and parameters `_name`, globals their decorated name, literals $SG<n>"""
    if not v.get('name'): return '$SG%d' % i
    return ('_' + v['name']) if is_local(v) else v['name']

def numbers(unit, f, inline=True, _state=None, _seen=None):
    """{IL symbol number: (C2 number, name)} in the order C2 assigns them"""
    toks = unit.tokens(f)
    st = _state if _state is not None else {'loc': 0, 'glob': 0x1f, 'out': collections.OrderedDict(), 'pending': []}
    out = st['out']
    def nextloc():
        # the local numbers stop at 0x1f; later locals are numbered by C2 after its temporaries (not predicted)
        st['loc'] += 1
        return st['loc'] if st['loc'] <= 0x1f else None
    def take(i, kind):
        if i in out: return
        v = sym(unit, i)
        if kind == 'loc' or is_local(v): out[i] = (nextloc(), c2_name(v, i) if v else '$%d' % i)
        elif is_global(v): st['glob'] += 1; out[i] = (st['glob'], c2_name(v, i))
    head = True; calls = []; chain = []      # chain: (global, offset) of the field expression being read
    for at, op, o in toks:
        if FIELDS and not head:
            # a constant-offset member of a global aggregate becomes its own (unnamed) global symbol
            if op == 0x26: chain.append([o['s'], 0, None])
            elif op == 0x33: chain.append([None, o.get('v'), None])
            elif op == 0x27 and len(chain) >= 2 and chain[-2][0] is not None and chain[-1][0] is None and isinstance(chain[-1][1], int):
                off = chain.pop()[1]; g = chain[-1]; g[1] += off
                v = sym(unit, g[0])
                k = ('fld', g[0], g[1])
                if (is_global(v) or is_local(v)) and (FIELDS == 2 or g[1] != 0) and k not in out:
                    nm = '%s.+%d' % (c2_name(v, g[0]), g[1])
                    if is_global(v): st['glob'] += 1; out[k] = (st['glob'], nm)
                    else: out[k] = (nextloc(), nm)
            else: chain = []
        if op == 0x46: head = False
        if head and op == 0x26 and is_local(sym(unit, o['s'])): take(o['s'], 'loc')      # this
        if op == 0x2d: take(o['s'], 'loc')                                                # parameters, head order
        if not head and op == 0x26: take(o['s'], None)
        if op == 0x26:
            g = unit.gl.get(o['s'])
            if isinstance(g, dict) and g['kind'] == 'func' and g.get('flags', 0) & 0x20 and g.get('defined'):
                calls.append(o['s'])
    if inline and _state is None:
        # inline callees: their own symbols after all of the caller's locals, in call order (C2 decides
        # whether a call is expanded; a call over the inline budget would not take these numbers)
        seen = set([f]); q = list(calls)
        while q:
            c = q.pop(0)
            if c in seen and False: continue
            seen.add(c)
            sub = {'loc': st['loc'], 'glob': st['glob'], 'out': collections.OrderedDict(), 'pending': []}
            numbers(unit, c, inline=False, _state=sub)
            for i, (n, nm) in sub['out'].items():
                key = ('inl', c, i, len(out))
                out[key] = (n, nm + ' (inline %s)' % undecorate(unit.gl[c]['name']))
            st['loc'] = sub['loc']; st['glob'] = sub['glob']
    return out

# ---------------------------------------------------------------- tracer side
def trace(S, unit, func, src=None, file=None, tag='pr', lane=None):
    """run vc6trace with the key hook; returns (dump text, {name: number}, webs list)"""
    env = dict(os.environ, VC6TRACE_LANE=str(lane or os.environ.get('VC6TRACE_LANE', '25')))
    cmd = ['uv', 'run', 'python', TRACER + '/vc6trace.py', S]
    if file: cmd += ['--file', file, func]
    else:
        cmd += [unit, func]
        if src: cmd += ['--src', src]
    cmd += ['--tag', tag, '--hook', KEYHOOK]
    p = subprocess.run(cmd, capture_output=True, text=True, cwd=TRACER, env=env)
    dump = p.stdout; nums = {}
    log = os.path.join(S, 'trace', tag + '.log')
    if os.path.exists(log):
        for l in open(log, errors='replace'):
            if not l.startswith('B key'): continue
            m = re.search(r'\[\[ecx\+14\]\+1c\]=([0-9a-f]+) \[\[ecx\+14\]\+4\]=([0-9a-f]+) \[\[\[ecx\+14\]\]\+18\]=[0-9a-f]+"([^"]*)"', l)
            if m and m.group(3): nums[m.group(3)] = int(m.group(1), 16)
    webs = []
    m = re.search(r'webs in creation order[^:]*:(.*)', dump)
    if m: webs = [w for w in re.findall(r'(\S+?)(?:\(kind \d+\))?#[0-9a-f]+', m.group(1))]
    return dump, nums, webs

# ---------------------------------------------------------------- candidates
COMM = (2, 4, 0xb, 0xc, 0xd)
def lin(n, unit, atoms=None):
    """linear form {atom key: coef}, constant of an integer expression; atoms (non-linear parts) are collected
    as nodes in `atoms` so their own values can be listed"""
    op = n.op
    if op == 0x33 and isinstance(n.o.get('v'), int): return {}, n.o['v']
    if op in (2, 3):
        a, ca = lin(n.kids[0], unit, atoms); b, cb = lin(n.kids[1], unit, atoms); sg = 1 if op == 2 else -1
        d = dict(a)
        for k, v in b.items(): d[k] = d.get(k, 0) + sg * v
        return {k: v for k, v in d.items() if v}, ca + sg * cb
    if op == 4:
        for x, y in ((0, 1), (1, 0)):
            if n.kids[y].op == 0x33 and isinstance(n.kids[y].o.get('v'), int):
                a, ca = lin(n.kids[x], unit, atoms); m = n.kids[y].o['v']
                return {k: v * m for k, v in a.items()}, ca * m
    if op == 0x2c and n.kids and (n.o.get('t', 0) & 15) in (1, 2) and ((n.o.get('t', 0) >> 4) & 31) == 4:
        return lin(n.kids[0], unit, atoms)
    if atoms is not None: atoms.append(n)
    if op == 0x3e and inline_call(n, unit): return {('inlatom', id(n)): 1}, 0
    k = key(n, unit)
    return ({k: 1} if k is not None else {('impure', id(n)): 1}), 0

def inline_call(n, unit):
    c = n.kids[0] if n.kids else None
    if c is not None and c.op == 0x99: c = c.kids[0]
    g = unit.gl.get(c.o['s']) if c is not None and c.op == 0x26 else None
    return isinstance(g, dict) and g.get('flags', 0) & 0x20 and g.get('defined')

def key(n, unit):
    """value number of a pure tree; None for an impure one (store, call, volatile load)"""
    op = n.op
    if op == 0x26: return ('s', n.o['s'])
    if op == 0x33: return ('c', n.o.get('v', n.o.get('f')))
    if op in PURE:
        if op == 0x30 and n.o.get('t', 0) & 0x1000: return None
        ks = [key(k, unit) for k in n.kids]
        if None in ks: return None
        if op in COMM: ks = sorted(ks, key=repr)
        return (op, n.o.get('t', 0) & ~0x2000 & 0xfff, tuple(ks))
    return None

PURE = set(BIN) - {0x32, 0x35, 0x36, 0x44} - set(range(0x0f, 0x1a)) | set(UN) | {0x27, 0x28, 0x2c, 0x30, 0x37}

def atoms_of(k, acc):
    if isinstance(k, tuple):
        if k and k[0] == 's': acc.add(k[1])
        else:
            for x in k: atoms_of(x, acc)
    return acc

def is_var_load(k): return isinstance(k, tuple) and len(k) == 3 and k[0] == 0x30 and k[2][0][0] == 's'

def values(n, unit, out):
    """every non-trivial value of the tree, as canonical keys: the variable part of a linear expression (an
    index, a sum, a scaled value; constants dropped, C2 reassociates x*4 + 4) and other pure operator trees"""
    op = n.op
    if op in (2, 3, 4) or op == 0x28:
        expr = n.kids[1] if op == 0x28 else n
        atoms = []; L, c = lin(expr, unit, atoms)
        if op == 0x28: values(n.kids[0], unit, out)
        def p2(c): c = abs(c); return c & (c - 1) == 0
        for a_, c_ in L.items():            # a scaled term that is not a shift is an imul result
            if not p2(c_): out.append(('mul', a_, c_))
        if len(L) == 1 and not p2(list(L.values())[0]): pass
        elif L and not any(k[0] == 'impure' for k in L) and \
           not (len(L) == 1 and list(L.values())[0] == 1 and (op != 0x28 or is_var_load(list(L)[0]))):
            out.append(('lin', tuple(sorted(L.items(), key=repr))))
        for a in atoms:
            for k in a.kids: values(k, unit, out)
            ka = key(a, unit)
            if ka is not None and a.op not in (0x26, 0x33, 0x30, 0x2c, 0x27) and not is_var_load(ka): out.append(ka)
        return
    for k in n.kids: values(k, unit, out)
    k = key(n, unit)
    if k is not None and op in PURE and op not in (0x26, 0x33, 0x30, 0x2c, 0x27, 0x28) and not is_var_load(k):
        out.append(k)
    if op == 0x30 and k is not None and not is_var_load(k):
        out.append(('mem', k))          # a memory read through an address expression: CSE-able until a store
    if op == 0x3e and n.kids and n.kids[0].op in (0x26, 0x99):
        c = n.kids[0] if n.kids[0].op == 0x26 else n.kids[0].kids[0]
        g = unit.gl.get(c.o['s']) if c.op == 0x26 else None
        if isinstance(g, dict) and g.get('flags', 0) & 0x20 and g.get('defined') and (n.o.get('t', 7) & 15) != 7:
            out.append(('inlret', c.o['s'], id(n)))     # an expanded inline call's result
    if op in (5, 6) and n.kids[1].op == 0x33: out.append(('div', k, id(n))); out.append(('div2', k, id(n)))

def calls_in(n, acc=None):
    """(callee symbol, symbols in its arguments) of every direct call in the tree"""
    acc = [] if acc is None else acc
    if n.op == 0x3e and n.kids and n.kids[0].op == 0x26:
        acc.append((n.kids[0].o['s'], set().union(*[leaves(k, set()) for k in n.kids[1:]]) if n.kids[1:] else set()))
    for k in n.kids: calls_in(k, acc)
    return acc

def leaves(n, acc):
    if n.op == 0x26: acc.add(n.o['s'])
    for k in n.kids: leaves(k, acc)
    return acc

def raw_uses(n, s_, parent, incmp=False):
    """(loads of s_ used as a plain value, whether s_ is read by a comparison)"""
    raw = 0; t = False
    if n.op == 0x30 and n.kids and n.kids[0].op == 0x26 and n.kids[0].o['s'] == s_:
        if incmp: return 0, True
        if parent is not None and (parent.op in (4, 0x28, 9) or parent.op == 2): return 0, False
        return 1, False
    if n.op in (0x35, 0x36, 0x0f, 0x10) and n.kids and n.kids[0].op == 0x26 and n.kids[0].o['s'] == s_: return 0, False
    for k in n.kids:
        r, tt = raw_uses(k, s_, n, incmp or 0x1f <= n.op <= 0x24)
        raw += r; t = t or tt
    return raw, t

def loops(stmts):
    """(first, last) statement index of each natural loop: a jump back to an earlier label"""
    pos = {}; out = []
    for j, (line, n) in enumerate(stmts):
        if n.op == 0x29: pos[n.o['s']] = j
        if n.op in (0x38, 0x39, 0x3a) and n.o['s'] in pos: out.append((pos[n.o['s']], j))
    return out

def candidates(unit, f):
    stmts = ildump.build(unit.tokens(f)); p = ildump.Printer(unit, f)
    loads = collections.Counter(); stores = collections.Counter(); taken = set(); store_at = collections.defaultdict(list)
    vals = []          # (statement index, value key, atoms)
    memstore_at = set()
    calls_at = []
    def walk(n, parent, j):
        if n.op == 0x3e: calls_at.append(j)
        if n.op == 0x30 and n.kids and n.kids[0].op == 0x26: loads[n.kids[0].o['s']] += 1
        if n.op == 0x26 and parent is not None and parent.op not in (0x30, 0x32, 0x27, 0x28, 0x37, 0x35, 0x36, 0x3e, 0x99) \
           and not (0x0f <= parent.op <= 0x19): taken.add(n.o['s'])
        if n.op in (0x32, 0x35, 0x36) or 0x0f <= n.op <= 0x19:
            d = n.kids[0]
            if d.op == 0x26: stores[d.o['s']] += 1; store_at[d.o['s']].append(j)
            if not (d.op == 0x26 and is_local(sym(unit, d.o['s']))): memstore_at.add(j)
        for k in n.kids: walk(k, n, j)
    for j, (line, n) in enumerate(stmts):
        walk(n, None, j)
        vs = []
        for k in n.kids: values(k, unit, vs)
        for v in vs: vals.append((j, v, atoms_of(v, set())))
    lp = loops(stmts)
    # CSE: the same value twice in one region (regions end at labels; a store to an atom or, for a value
    # that reads a global, a call kills it)
    temps = collections.OrderedDict(); avail = {}
    lab = [j for j, (l, n) in enumerate(stmts) if n.op == 0x29]
    vi = 0
    for j, (line, n) in enumerate(stmts):
        if n.op == 0x29: avail.clear()
        while vi < len(vals) and vals[vi][0] == j:
            _, v, at = vals[vi]; vi += 1
            if v[0] in ('div', 'div2'): temps.setdefault(v, 'div'); continue
            if v[0] == 'inlret': temps.setdefault(v, 'inline result'); continue
            if v[0] == 'mul':
                temps.setdefault(v, 'mul'); continue
            if v in avail: temps.setdefault(v, 'cse')
            else: avail[v] = j
        if j in memstore_at or j in calls_at:
            for v in [v for v in avail if isinstance(v, tuple) and v and v[0] == 'mem']: del avail[v]
        kills = [s for s, js in store_at.items() if j in js]
        for v in [v for v in avail if atoms_of(v, set()) & set(kills)]: del avail[v]
        if j in calls_at:
            for v in [v for v in avail if any(is_global(sym(unit, s)) for s in atoms_of(v, set()))]: del avail[v]
    # loops: invariant values are hoisted; scaled uses of a variable stepped by a constant become induction
    # temporaries (one per distinct scaled form), and such a variable loses its own web when every use is a
    # compare, its step or a scaled form
    gone = set()
    for (a, b) in lp:
        inloop = [(j, v, at) for (j, v, at) in vals if a <= j <= b]
        modified = set(s for s, js in store_at.items() if any(a <= x <= b for x in js))
        callin = any(a <= x <= b for x in calls_at)
        steps = set(s for s in modified if all(stmts[x][1].op in (0x4b,) and stmts[x][1].kids and
                    stmts[x][1].kids[0].op in (0x35, 0x36, 0x0f, 0x10) and stmts[x][1].kids[0].kids[1].op == 0x33
                    for x in store_at[s] if a <= x <= b))
        memin = any(a <= x <= b for x in memstore_at)
        for (j, v, at) in inloop:
            ismem = isinstance(v, tuple) and v and v[0] == 'mem'
            if not (at & modified) and not (callin and any(is_global(sym(unit, s)) for s in at)) \
               and not (ismem and (memin or callin)) and v[0] not in ('mul', 'div', 'div2', 'inlret'):
                temps.setdefault(v, 'inv')
            elif at & steps and v[0] == 'lin':
                temps.setdefault(('ind', v, a), 'ind')         # one induction temporary per loop
        for s_ in steps:
            if not is_local(sym(unit, s_)): continue
            # the variable disappears into induction temporaries when it is read only by the loop test, its
            # step and scaled forms (an index or a multiply)
            raw = 0; tested = False
            for j in range(a, b + 1):
                n = stmts[j][1]
                r, t = raw_uses(n, s_, None)
                raw += r; tested = tested or (n.op in (0x38, 0x39) and t)
            if raw == 0 and tested:
                gone.add(s_); temps.setdefault(('ctr', s_), 'counter')
        for j in range(a, b + 1):
            for c in calls_in(stmts[j][1]):
                g = unit.gl.get(c[0], {})
                if isinstance(g, dict) and g.get('flags', 0) & 0x20 and any(x in steps for x in c[1]):
                    temps.setdefault(('inl', c[0], j), 'inline-induction')
    def contains(big, small):
        if big == small: return True
        return isinstance(big, tuple) and any(contains(x, small) for x in big)
    loopvals = set(k[1] for k, w in temps.items() if w == 'ind') | set(k for k, w in temps.items() if w == 'inv')
    for k in [k for k, w in temps.items() if w == 'cse' and k in loopvals]: del temps[k]
    cses = [k for k, w in temps.items() if w == 'cse']
    for k in cses:
        if any(o is not k and o != k and contains(o, k) for o in cses): temps.pop(k, None)
    named = set()
    for i in set(loads) | set(stores):
        v = sym(unit, i)
        if not is_local(v) or (v.get('type', 0) & 15) == 6 or i in taken or i in gone: continue
        if stores[i] <= 1 and loads[i] <= 1 and v.get('storage') != 'param': continue   # forwarded
        named.add(c2_name(v, i))
    return {'named': named, 'temps': ['%s %s' % (why, pretty(k, unit)) for k, why in temps.items()]}

def pretty(k, unit):
    if not isinstance(k, tuple): return str(k)
    if k[0] == 's':
        v = sym(unit, k[1]); return undecorate(v['name']) if v and v.get('name') else '$%d' % k[1]
    if k[0] == 'c': return str(k[1])
    if k[0] == 'lin': return ' + '.join(('%s*%s' % (c, pretty(a, unit)) if c != 1 else pretty(a, unit)) for a, c in k[1])
    if k[0] == 'ind': return pretty(k[1], unit) + ' (loop at statement %d)' % k[2]
    if k[0] == 'inlatom': return '<inline result>'
    if k[0] == 'mem': return '*' + pretty(k[1], unit)
    if k[0] == 'inlret': return 'result of inline %s' % pretty(('s', k[1]), unit)
    if k[0] == 'mul': return '%d*%s' % (k[2], pretty(k[1], unit))
    if k[0] in ('div', 'div2'): return 'division %s' % pretty(k[1], unit)
    if k[0] == 'ctr': return 'loop counter replacing %s' % pretty(('s', k[1]), unit)
    if k[0] == 'inl': return 'inlined %s on a stepped variable' % pretty(('s', k[1]), unit)
    op, t, kids = k
    if op == 0x30: return pretty(kids[0], unit) if kids[0][0] == 's' else '*(%s)' % pretty(kids[0], unit)
    nm = BIN.get(op) or UN.get(op) or NAME.get(op, 'op%02x' % op)
    return '(%s)' % (' %s ' % nm).join(pretty(x, unit) for x in kids) if len(kids) == 2 else '%s(%s)' % (nm, ', '.join(pretty(x, unit) for x in kids))

# ---------------------------------------------------------------- command line
def load(a, src, tag, root):
    S = a.scratch
    if a.file:
        path = src or a.file
        return Unit(ildump.capture(S, path, flags=a.flags, tag=tag)), open(path, errors='replace').read()
    path = os.path.abspath(src) if src else root + '/' + a.unit
    return Unit(ildump.capture_unit(S, a.unit, src=path, root=root, tag=tag)), open(path, errors='replace').read()

def show_numbers(u, f):
    return ['%5s  %s' % ('%x' % n if n is not None else 'late', nm) for i, (n, nm) in numbers(u, f).items()]

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('mode', choices=['numbers', 'cands', 'diff'])
    ap.add_argument('unit', nargs='?'); ap.add_argument('func', nargs='?'); ap.add_argument('other', nargs='?')
    ap.add_argument('--file'); ap.add_argument('--flags', default='/Og /Ot /Gs /Gy /Ob2 /Oy- /Z7')
    ap.add_argument('--src'); ap.add_argument('--root'); ap.add_argument('--check', action='store_true')
    ap.add_argument('--scratch', default=os.environ.get('VC6IL_SCRATCH', '/tmp/vc6il'))
    a = ap.parse_args()
    if a.file: a.other, a.func, a.unit = a.func, a.unit, None
    root = os.path.abspath(a.root or ildump.ROOT); a.scratch = os.path.abspath(a.scratch); os.makedirs(a.scratch, exist_ok=True)
    ua, ta = load(a, a.src, 'A', root); fa = ildump.pick(ua, a.func, ta); name = ua.gl[fa]['name']
    def real(src, tag):
        tf = a.file if not src else src
        return trace(a.scratch, a.unit, a.func if a.func.startswith('0x') else name, src=src if not a.file else None,
                     file=(src or a.file) if a.file else None, tag=tag)
    if a.mode == 'numbers':
        pred = numbers(ua, fa)
        if not a.check: print('\n'.join(show_numbers(ua, fa))); return
        dump, nums, webs = real(a.src, 'pnA'); ok = bad = 0
        for i, (n, nm) in pred.items():
            base = nm.split(' (')[0]
            r = nums.get(base)
            mark = '' if r is None else ('late (C2 %x)' % r if n is None else 'ok' if r == n else 'C2 %x' % r)
            ok += mark == 'ok'; bad += mark.startswith('C2')
            print('%5s  %-40s %s' % ('%x' % n if n is not None else 'late', nm, mark))
        print('checked %d (names C2 printed as operands), agree %d, differ %d' % (ok + bad, ok, bad)); return
    if a.mode == 'cands':
        c = candidates(ua, fa)
        print('named:', ' '.join(sorted(c['named']))); print('CSE temporaries (%d):' % len(c['temps']))
        for t in c['temps']: print('   ', t)
        if a.check:
            dump, nums, webs = real(a.src, 'pcA')
            rn = set(w for w in webs if w.startswith('_')); rt = [w for w in webs if w.startswith('sym')]
            print('C2 named webs:', ' '.join(sorted(rn))); print('C2 temporary webs: %d' % len(rt))
            print('named: predicted-only %s, C2-only %s' % (sorted(c['named'] - rn), sorted(rn - c['named'])))
        return
    ub, tb = load(a, a.other, 'B', root); fb = ildump.pick(ub, a.func if a.func.startswith('0x') else name, tb)
    ca, cb = candidates(ua, fa), candidates(ub, fb)
    print('predicted named webs: +%s -%s' % (sorted(cb['named'] - ca['named']), sorted(ca['named'] - cb['named'])))
    print('predicted CSE temporaries: %d -> %d' % (len(ca['temps']), len(cb['temps'])))
    for t in sorted(set(cb['temps']) - set(ca['temps'])): print('   + ' + t)
    for t in sorted(set(ca['temps']) - set(cb['temps'])): print('   - ' + t)
    if a.check:
        _, _, wa = real(a.src, 'pdA'); _, _, wb = real(a.other, 'pdB')
        na = set(w for w in wa if w.startswith('_')); nb = set(w for w in wb if w.startswith('_'))
        print('C2 named webs: +%s -%s' % (sorted(nb - na), sorted(na - nb)))
        print('C2 temporary webs: %d -> %d' % (sum(w.startswith('sym') for w in wa), sum(w.startswith('sym') for w in wb)))

if __name__ == '__main__':
    main()
