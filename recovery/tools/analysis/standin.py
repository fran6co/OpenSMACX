#!/usr/bin/env python3
"""standin.py: marked stand-in search (sg r108, 2026-12-09; AGENTS.md "Byte-exact first, workarounds allowed").

    uv run python recovery/tools/analysis/standin.py run <unit> <0xADDR> [--out DIR] [--axes D,L,V,N,F,T,U,C,M,E]
        [--combine 3] [--jobs N] [--rank rung|rows] [--lines LO-HI] [--per-name 64] [--pairs 8]
    uv run python recovery/tools/analysis/standin.py tree FEALL.json OUTDIR [--max-rows N] [--only A,..] [--skip A,..]
    uv run python recovery/tools/analysis/standin.py list <unit> <0xADDR> [--axes ..]     (print the deck, no compile)

The faithful generators (autoloop ds/wide/slot/focus/rrinv/prinv/step2) never emit a stand-in. This one emits only
stand-ins, each tagged `// WORKAROUND(<kind>): <evidence>` so the cleanup pass finds it:
  D  decl      n = 1..63 dummy prototypes right before the function's ORIGINAL marker (the unit's front-end symbol
               counter, period 64: canarywin.py's D axis, padany.py)
  P  decl      n = 1..63 dummy prototypes after the unit's last #include (canarywin's T axis: the unit's own
               declarations and first references move too)
  L  decl      n = 1..31 dead `int` locals at the top of the body (the function's locals-pool records, period 32:
               canarywin's L axis)
  V  volatile  one candidate per named local / parameter (each declarator alone; a multi-declarator line is split):
               forces that value to memory
  N  noinline  per call site of a callee the image calls more often than ours (callees.py: ours expands it): the
               site goes through a const function pointer (free functions) or a member pointer (methods), the spelling
               of the existing WORKAROUND(noinline) sites (basewin has_fac, menu hide_menus)
  F  inline    per call site of a same-unit free function ours calls more often than the image (the image expands
               it): an `__forceinline` twin of its definition before the function, that site renamed to the twin
  A  volatile  one candidate per scalar local: `(void)&name;` after its declaration (address-taken: kept in memory,
               without volatile's reloads)
  S  decl      `__assume(x != 0)` / `__assume(x >= 0)` for a parameter (body top), a scalar local (after its
               declaration), or any of them before each loop: no bytes, but it moves allocation (nm r108, draw_pie)
  R  real      (no WORKAROUND tag) block-scope declarations of one name merged into one function-scope variable
               (all of them, then each alone), or a block local replaced by an existing function-scope variable of
               the same type (renamed within its block; check liveness on a hit)
  Q  decl      `x = x;` (no code; renumbers the web) for each parameter / scalar local after its declaration, before
               each loop and before its first use; then pairs of the best lowering Q singles (nm3 r108)
  T  temporary per call argument that is itself a call / member chain: the argument hoisted into a named local right
               before the statement (a named temporary for a value: step2 / splitcopy "copy" facts)
  U  volatile  per read site of a scalar local / parameter: that one read spelled `(*(T volatile *)&x)` (a load from
               the frame slot outside the variable's web; the image's separate later reload pieces; sg r108 sub_5cc940)
  C  decl      per read site: a block-local copy `T standin_cN = x;` before the statement, the site reads the copy
  M  real      (no tag) equivalent arithmetic spellings of a statement: `x <<= k` / `x *= 2^k` / `x += x` /
               `x = x << k` / `x = x * 2^k` (gt2 r32 air_power 68 -> 53)
  E  decl      a dead member re-store `a[i].f = a[i].f;` before the statement of each member chain's first read
  G  volatile  per read site of a member field (a name ending in `_`, alone or at the end of a `.`/`->`/`::` chain): that
               read through an inline template `T standin_vread(const T &)` (a volatile load in its own temporary;
               sg r108 BasePop::calculate_dimensions 122 -> 86, draw_map 151 -> 131). Not in the default axes.
U, C, M, E and Q carry their edits, so the best --pairs N of them (ranked as below) are also screened in pairs.
--rank rung (default, gt2 r37): one compile per variant gives fe rows and rungs.py's ladder (1 EH, 2 calls, 3 frame,
4 layout, 5 slots, 6 regs, 7 bytes, 8 exact); variants rank by their first differing rung up to 5 (6 and 7 are one
class), then rows,
and a variant counts as better than the base on a higher rung even with more rows (AGENTS.md "Structure first").
--rank rows keeps the fe-rows-only batch screen. --lines LO-HI keeps the stand-ins whose site is in that range.
Every single (1 stand-in) is screened with fe (FE_SLIM=0: the counter must be the full compile's). Then up to
--combine singles that lower rows are each combined with the D and L sweeps (a pad on top of a volatile ..).
A hit (fe exact) is verified: a whole-unit fe pass of every ORIGINAL marker in the unit must lose no fe-exact function
(AGENTS.md count-sensitive canaries that move are listed, c:ADDR, not a failure) and relchk must add no wrong
reference. Writes OUT/<addr>/result.json, and for each verified hit hit_<key>.cpp, .diff and .summary.
Nothing edits src/; landing stays with the coordinator.
"""
import argparse
import collections
import difflib
import json
import os
import re
import subprocess
import sys

os.environ['FE_SLIM'] = '0'
H = os.path.dirname(os.path.abspath(__file__))
T = os.path.dirname(H)
R = os.path.dirname(os.path.dirname(T))
sys.path.insert(0, T)
sys.path.insert(0, H)
import fe     # noqa: E402
import perm   # noqa: E402

KW = {'return', 'delete', 'goto', 'case', 'else', 'do', 'throw', 'new', 'sizeof', 'typedef', 'using', 'if', 'while',
      'for', 'switch', 'break', 'continue', 'default', 'operator', 'public', 'private', 'protected', 'class', 'struct',
      'enum', 'union', 'static', 'extern', 'friend', 'template', 'typename', 'register', 'volatile', 'inline'}


# ------------------------------------------------------------------------------------------------ source scanning
def code_mask(s):
    """s with comments, string and char literals blanked (same length): brace / paren matching on code only"""
    out = list(s)
    i, n = 0, len(s)
    while i < n:
        c = s[i]
        if c == '/' and s.startswith('//', i):
            j = s.find('\n', i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = ' '
            i = j
        elif c == '/' and s.startswith('/*', i):
            j = s.find('*/', i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != '\n':
                    out[k] = ' '
            i = j
        elif c in '"\'':
            j = i + 1
            while j < n and s[j] != c:
                j += 2 if s[j] == '\\' else 1
            for k in range(i + 1, min(j, n)):
                out[k] = ' '
            i = j + 1
        else:
            i += 1
    return ''.join(out)


def match_close(m, i, op='{', cl='}'):
    d = 0
    for j in range(i, len(m)):
        if m[j] == op:
            d += 1
        elif m[j] == cl:
            d -= 1
            if d == 0:
                return j
    return -1


def locate(text, addr):
    """(marker start, body '{' index, body '}' index, signature start) of the function marked ORIGINAL addr"""
    tag = '// ORIGINAL: 0x%08X' % addr
    p = text.find(tag)
    if p < 0:
        return None
    c, e = text.rfind('/*', 0, p), text.rfind('*/', 0, p)
    if c > e:
        p = c
    m = code_mask(text)
    idn = fe.ident(text, addr)
    fn, cls = demangle(idn[0]) if idn else (None, None)
    # the definition after the marker: `Class::name(` / `name(` whose ')' is followed by the body '{' (helpers that a
    # marker comment block precedes, e.g. terraform's WORKAROUND(inline) owners, are skipped)
    if fn:
        pat = (r'\b%s\s*::\s*' % re.escape(cls) if cls else r'(?<![\w:~])') + re.escape(fn) + r'\s*\('
        for d in re.finditer(pat, m[p:]):
            o = p + d.end() - 1
            c = match_close(m, o, '(', ')')
            r = re.match(r'\s*(const\s*)?(:[^{;]*)?\{', m[c + 1:]) if c > 0 else None
            if not r:
                continue
            b = c + r.end()   # the body '{' (r matched from c + 1)
            e = match_close(m, b)
            sig = line_start(text, p + d.start())
            return (p, b, e, sig) if e > 0 else None
    # the first line after the marker comment block that is code: the signature; its first top-level '{' the body
    q = p
    while True:
        nl = text.find('\n', q)
        line = text[q:nl]
        if line.strip().startswith('//') or line.strip().startswith('*/') or not line.strip():
            q = nl + 1
            continue
        break
    sig = q
    b = m.find('{', sig)
    if b < 0:
        return None
    e = match_close(m, b)
    return (p, b, e, sig) if e > 0 else None


def line_start(text, i):
    return text.rfind('\n', 0, i) + 1


def indent_of(text, i):
    ls = line_start(text, i)
    return re.match(r'[ \t]*', text[ls:]).group(0)


def top_commas(m, a, b):
    out, d = [], 0
    for j in range(a, b):
        ch = m[j]
        if ch in '([{':
            d += 1
        elif ch in ')]}':
            d -= 1
        elif ch == ',' and d == 0:
            out.append(j)
    return out


DECL = re.compile(r'(?m)^([ \t]*)((?:const[ \t]+|unsigned[ \t]+|signed[ \t]+|struct[ \t]+|class[ \t]+|enum[ \t]+|long[ \t]+|short[ \t]+)*'
                  r'[A-Za-z_]\w*(?:::\w+)*(?:<[^;(){}]*?>)?)([ \t]*[*&][ \t*&]*|[ \t]+)([A-Za-z_]\w*)[ \t]*(=|;|\[|,)')


def locals_(text, loc):
    """named declarators in the body: [(name, line start, statement end ';', specifier, declarator spans)]"""
    _, b, e, _ = loc
    m = code_mask(text)
    out = []
    for d in DECL.finditer(m, b + 1, e):
        spec = d.group(2).strip()
        first = spec.split()[0]
        if first in KW or spec in KW or d.group(4) in KW:
            continue
        if not d.group(3).strip() and spec in ('const', 'unsigned', 'signed'):
            continue
        end = m.find(';', d.end(4))
        if end < 0 or end > e:
            continue
        # declarator list: from the first declarator to ';' split at top-level commas
        ds = d.start(3)
        cs = top_commas(m, ds, end)
        parts, a_ = [], ds
        for c_ in cs + [end]:
            parts.append((a_, c_))
            a_ = c_ + 1
        names = []
        for pa, pb in parts:
            mm = re.match(r'[ \t]*([*&][ \t*&]*)?[ \t]*([A-Za-z_]\w*)', m[pa:pb])
            if not mm:
                names = None
                break
            names.append((mm.group(2), pa, pb))
        if not names:
            continue
        out.append(dict(ls=d.start(), spec=d.group(1) + d.group(2), sstart=d.start(2), dstart=ds, end=end, decls=names))
    return out


def add_volatile(decl_text):
    """'int x = 1' / '*p' / 'a[3]' -> with volatile on the object itself"""
    mm = re.match(r'([ \t]*)((?:[*&][ \t]*)*)([ \t]*)([A-Za-z_]\w*)', decl_text)
    stars = mm.group(2)
    if stars.strip():
        return mm.group(1) + stars.rstrip() + ' volatile ' + decl_text[mm.end(3):]
    return mm.group(1) + 'volatile ' + decl_text[mm.end(1):]


# ------------------------------------------------------------------------------------------------ generators
def mk(key, kind, ev, text):
    return dict(key=key, kind=kind, evidence=ev, text=text)


def gen_D(text, loc, ns=range(1, 64), tag='sg'):
    p = loc[0]
    out = []
    for n in ns:
        pad = '// WORKAROUND(decl): %d dummy declarations move the unit symbol counter (period 64) to the image\'s tie; ' \
              'standin.py D axis, fe exact at %d.\n' % (n, n)
        pad += ''.join('void StandinDecl_%s_%d();' % (tag, i) for i in range(n)) + '\n'
        out.append(mk('D%d' % n, 'decl', 'D=%d' % n, text[:p] + pad + text[p:]))
    return out


def gen_P(text, loc, ns=range(1, 64), tag='sg'):
    """n dummy prototypes after the unit's last #include (canarywin's T axis): every symbol the unit itself declares
    or first references after the includes moves, not only the function's own literals"""
    t = [mm.end() for mm in re.finditer(r'(?m)^#include[^\n]*\n', text[:loc[0]])]
    t = t[-1] if t else 0
    out = []
    for n in ns:
        pad = '// WORKAROUND(decl): %d dummy declarations after the includes move the unit symbol counter (period 64); ' \
              'standin.py P axis.\n' % n
        pad += ''.join('void StandinPDecl_%s_%d();' % (tag, i) for i in range(n)) + '\n'
        out.append(mk('P%d' % n, 'decl', 'P=%d' % n, text[:t] + pad + text[t:]))
    return out


def gen_L(text, loc, ns=range(1, 32)):
    b = loc[1]
    ind = '    '
    out = []
    for n in ns:
        pad = '\n%s// WORKAROUND(decl): %d dead locals move the function\'s locals-pool numbering (period 32); standin.py L axis.\n' % (ind, n)
        pad += ind + ' '.join('int standin_l%d = 0; (void)standin_l%d;' % (i, i) for i in range(n))
        out.append(mk('L%d' % n, 'decl', 'L=%d' % n, text[:b + 1] + pad + text[b + 1:]))
    return out


def gen_V(text, loc):
    out = []
    for d in locals_(text, loc):
        if 'volatile' in d['spec'] or 'static' in d['spec'].split():
            continue
        ind = re.match(r'[ \t]*', d['spec']).group(0)
        spec = d['spec'].strip()
        for k, (nm, pa, pb) in enumerate(d['decls']):
            if len(d['decls']) == 1:
                new = text[d['ls']:pa] + add_volatile(text[pa:pb]) + text[pb:d['end']]
            else:   # split the line: one declaration per declarator, same order
                ds_ = []
                for j, (nm2, qa, qb) in enumerate(d['decls']):
                    dt = text[qa:qb].strip()
                    ds_.append('%s%s %s;' % (ind if j == 0 else ' ', spec, add_volatile(dt).strip() if j == k else dt))
                new = ''.join(ds_)[:-1]
            note = '%s// WORKAROUND(volatile): `%s` forced to memory (the image keeps it in a stack slot / reloads it); ' \
                   'standin.py V axis.\n' % (ind, nm)
            t2 = text[:d['ls']] + note + new + text[d['end']:]
            out.append(mk('V:%s@%d' % (nm, text.count('\n', 0, d['ls']) + 1), 'volatile', 'volatile %s' % nm, t2))
    return out


def gen_A(text, loc):
    """one candidate per scalar local: `(void)&name;` after its declaration (the front end marks it address-taken, so
    it lives in its frame slot without volatile's reloads)"""
    out = []
    for d in locals_(text, loc):
        if 'static' in d['spec'].split() or '[' in text[d['dstart']:d['end']]:
            continue
        ind = re.match(r'[ \t]*', d['spec']).group(0)
        for nm, pa, pb in d['decls']:
            note = '\n%s// WORKAROUND(volatile): `%s` address-taken (kept in its frame slot); standin.py A axis.\n%s(void)&%s;' % (
                ind, nm, ind, nm)
            t2 = text[:d['end'] + 1] + note + text[d['end'] + 1:]
            out.append(mk('A:%s@%d' % (nm, text.count('\n', 0, d['ls']) + 1), 'volatile', 'address-taken %s' % nm, t2))
    return out


def param_names(text, loc):
    _, b, _, sig = loc
    m = code_mask(text)
    o = m.find('(', sig)
    if o < 0 or o > b:
        return []
    c = match_close(m, o, '(', ')')
    out, a_ = [], o + 1
    for k in top_commas(m, o + 1, c) + [c]:
        seg = m[a_:k]
        mm = re.search(r'([A-Za-z_]\w*)\s*$', seg)
        if mm and len(seg.split()) >= 2 and mm.group(1) not in KW and '[' not in seg and '(' not in seg:
            out.append(mm.group(1))
        a_ = k + 1
    return out


def gen_S(text, loc, cap=160):
    """`__assume(x != 0)` / `__assume(x >= 0)` (no bytes, but the back end sees the fact; nm r108: draw_pie 5 -> 7 for
    every `__assume(unused != K)`): parameters at the body top, each scalar local right after its declaration, and every
    parameter / earlier local before each loop"""
    _, b, e, _ = loc
    m = code_mask(text)
    ps = param_names(text, loc)
    ls_ = [(nm, d['end']) for d in locals_(text, loc) if '[' not in text[d['dstart']:d['end']] and 'static' not in d['spec'].split()
           for nm, _, _ in d['decls']]
    sites = [(b + 1, nm, 'top') for nm in ps] + [(end + 1, nm, 'decl') for nm, end in ls_]
    for x in re.finditer(r'(?m)^[ \t]*(for|while|do)\b', m[:e]):
        if x.start() <= b:
            continue
        ln = text.count('\n', 0, x.start()) + 1
        for nm in ps + [nm for nm, end in ls_ if end < x.start()]:
            sites.append((x.start(), nm, 'loop@%d' % ln))
    out = []
    # first: each early-return guard's negation right after the guard (gt r108: draw_tech 137 -> 100 with
    # `__assume(tech >= 0);` after `if (tech < 0) return 0;`)
    for x in re.finditer(r'\bif\s*\(', m[:e]):
        if x.start() <= b:
            continue
        o = x.end() - 1
        c = match_close(m, o, '(', ')')
        if c < 0 or c > e:
            continue
        r = re.match(r'\s*return\b[^;]*;', m[c + 1:])
        if r:
            end = c + 1 + r.end()
        else:
            r = re.match(r'\s*\{', m[c + 1:])
            if not r:
                continue
            ob = c + r.end()
            cb = match_close(m, ob)
            if cb < 0 or not re.search(r'\breturn\b[^;]*;\s*$', m[ob + 1:cb]):
                continue
            end = cb + 1
        if re.match(r'\s*else\b', m[end:]):
            continue
        cond = ' '.join(text[o + 1:c].split())
        ln = text.count('\n', 0, x.start()) + 1
        stmt = '__assume(!(%s));' % cond
        note = ' // WORKAROUND(decl): __assume: the guard at line %d returned, so `%s` holds here; no bytes, it moves ' \
               'allocation; standin.py S axis.' % (ln, cond[:60])
        out.append(mk('S:guard@%d' % ln, 'decl', '__assume: !(%s) after the guard at line %d' % (cond[:60], ln),
                      text[:end] + '\n' + indent_of(text, x.start()) + stmt + note + text[end:]))
    for at, nm, where in sites:
        for op in ('!= 0', '>= 0'):
            stmt = '__assume(%s %s);' % (nm, op)
            note = ' // WORKAROUND(decl): __assume: `%s` gives the back end a fact (no bytes) that moves allocation; standin.py S axis.\n' % stmt
            if where.startswith('loop'):
                ins = indent_of(text, at) + stmt + note
            else:
                ins = '\n' + stmt + note.rstrip('\n')
            out.append(mk('S:%s%s@%s' % (nm, op.replace(' ', ''), where), 'decl', stmt + ' ' + where, text[:at] + ins + text[at:]))
    return out[:cap]


FORDECL = re.compile(r'\bfor\s*\(\s*((?:const\s+|unsigned\s+|signed\s+)*[A-Za-z_]\w*(?:::\w+)*)\s*(\**)\s*([A-Za-z_]\w*)\s*=')


def scoped_decls(text, loc):
    """single-declarator scalar locals with their brace depth (1 = function scope) and enclosing block end:
    [dict(name, type, depth, start, end, repl, scope_end, kind)]; `repl` is the statement without its type"""
    _, b, e, _ = loc
    m = code_mask(text)
    depth = [0] * (e - b + 1)
    dd = 0
    for i in range(b, e + 1):
        if m[i] == '{':
            dd += 1
        depth[i - b] = dd
        if m[i] == '}':
            dd -= 1

    def block_end(pos):
        d0 = depth[pos - b]
        for i in range(pos, e + 1):
            if m[i] == '}' and depth[i - b] == d0:
                return i
        return e
    out = []
    for d in locals_(text, loc):
        if len(d['decls']) != 1:
            continue
        spec = d['spec'].strip()
        if set(spec.split()) & {'static', 'const', 'volatile', 'struct', 'class'}:
            continue
        nm, pa, pb = d['decls'][0]
        dt = text[pa:pb]
        if '[' in dt or '(' in m[pa:pb].split('=')[0]:
            continue
        mm = re.match(r'[ \t]*((?:\*[ \t]*)*)([A-Za-z_]\w*)[ \t]*(=.*)?$', dt, re.S)
        if not mm:
            continue
        ty = spec + (' ' + mm.group(1).replace(' ', '').replace('\t', '') if mm.group(1).strip() else '')
        init = mm.group(3)
        sst = d['sstart']
        repl = ('%s %s;' % (nm, init.strip())) if init else ''
        out.append(dict(name=nm, type=ty, depth=depth[sst - b], start=sst, end=d['end'] + 1, repl=repl,
                        scope_end=block_end(sst), kind='decl', line=text.count('\n', 0, sst) + 1))
    for x in FORDECL.finditer(m, b, e):
        ty = x.group(1).strip() + (' ' + x.group(2) if x.group(2) else '')
        if x.group(1).strip() in KW:
            continue
        out.append(dict(name=x.group(3), type=ty, depth=depth[x.start() - b], start=x.start(1), end=x.end(3),
                        repl=x.group(3), scope_end=block_end(x.start()), kind='for', line=text.count('\n', 0, x.start()) + 1))
    return out


def apply_edits(text, edits):
    for a_, b_, new in sorted(edits, key=lambda t: -t[0]):
        text = text[:a_] + new + text[b_:]
    return text


def gen_R(text, loc, cap=120):
    """real source restructurings (no WORKAROUND tag; time_warp, air_power, setup_player r108): (1) every block-scope
    declaration of one name (same type) merged into one function-scope variable (or into the function-scope variable
    of that name and type that already exists); (2) a block local replaced by an existing function-scope variable of
    the same type, renamed within its block"""
    _, b, e, _ = loc
    m = code_mask(text)
    D = scoped_decls(text, loc)
    top = [d for d in D if d['depth'] == 1 and d['kind'] == 'decl']
    inner = [d for d in D if not (d['depth'] == 1 and d['kind'] == 'decl')]
    out = []
    groups = {}
    for d in inner:
        groups.setdefault((d['name'], d['type']), []).append(d)
    ind = '    '
    for (nm, ty), ds in groups.items():
        same = [t for t in top if t['name'] == nm]
        if same and same[0]['type'] != ty:
            continue
        clash = [d for d in inner if d['name'] == nm and d['type'] != ty]
        if clash:
            continue
        sets = [ds] + ([[d] for d in ds] if len(ds) > 1 else [])
        for k, S_ in enumerate(sets):
            edits = [(d['start'], d['end'], d['repl']) for d in S_]
            if not same:
                prior = [t for t in top if t['end'] <= S_[0]['start']]
                at = prior[-1]['end'] if prior else b + 1
                edits.append((at, at, '\n%s%s %s;' % (ind, ty, nm)))
            t2 = apply_edits(text, edits)
            what = 'all %d' % len(S_) if k == 0 else 'line %d' % S_[0]['line']
            out.append(mk('R:merge:%s:%s' % (nm, 'all' if k == 0 else S_[0]['line']), 'real',
                          'merge %s %s (%s) into function scope%s' % (ty, nm, what, ' (existing)' if same else ''), t2))
    for d in inner:
        for t in top:
            if t['type'] != d['type'] or t['name'] == d['name'] or t['end'] > d['start']:
                continue
            if any(x['name'] == t['name'] and x is not t for x in D):
                continue
            edits = [(d['start'], d['end'], d['repl'].replace(d['name'], t['name'], 1))]
            for r in re.finditer(r'(?<![\w.>:])%s\b' % re.escape(d['name']), m[d['end']:d['scope_end']]):
                p0 = d['end'] + r.start()
                edits.append((p0, p0 + len(d['name']), t['name']))
            out.append(mk('R:reuse:%s->%s@%d' % (d['name'], t['name'], d['line']), 'real',
                          'block local %s (line %d) reuses function-scope %s %s; check liveness' % (d['name'], d['line'], t['type'], t['name']),
                          apply_edits(text, edits)))
    return out[:cap]


def gen_Q(text, loc, cap=400):
    """`x = x;` dead self-assignments (no code, but they renumber the local's web; nm3 r108: time_warp 7 -> 3, go_to
    25 -> 23) for every parameter and scalar local at three points: right after the declarations (a parameter: after
    the function-scope declaration run; a local: after its own declaration), before each loop, and before the
    statement of its first use. Each candidate carries its edit (`edit`) so pairs can be composed."""
    _, b, e, _ = loc
    m = code_mask(text)
    ps = param_names(text, loc)
    D = [d for d in scoped_decls(text, loc) if d['kind'] == 'decl']
    top = [d for d in D if d['depth'] == 1]
    lead_end = b + 1
    for d in sorted(top, key=lambda d: d['start']):   # the leading declaration run
        if m[lead_end:d['start']].strip() == '':
            lead_end = d['end']
        else:
            break
    names = [(nm, lead_end) for nm in ps] + [(d['name'], d['end']) for d in D]
    loops = [x.start() for x in re.finditer(r'(?m)^[ \t]*(for|while|do)\b', m[:e]) if x.start() > b]

    def stmt_start(pos):
        ls = line_start(text, pos)
        prev = m[:ls].rstrip()
        return ls if prev and prev[-1] in ';{}' and not re.match(r'\s*(else|case|default)\b', m[ls:pos]) else None
    sites = []
    seen = set()
    for nm, after in names:
        if nm in seen:
            continue   # one web per name: its first declaration
        seen.add(nm)
        sites.append((after, nm, 'decl', True))
        for lp in loops:
            if lp > after:
                sites.append((lp, nm, 'loop@%d' % (text.count('\n', 0, lp) + 1), False))
        for r in re.finditer(r'(?<![\w.>:])%s\b' % re.escape(nm), m[after:e]):
            ss = stmt_start(after + r.start())
            if ss is not None and ss >= after:
                sites.append((ss, nm, 'use@%d' % (text.count('\n', 0, ss) + 1), False))
                break
    out = []
    for at, nm, where, inline in sites:
        stmt = '%s = %s; // WORKAROUND(decl): dead self-assignment renumbers the web of `%s`; standin.py Q axis.' % (nm, nm, nm)
        ins = ('\n' + '    ' + stmt) if inline else (indent_of(text, at) + stmt + '\n')
        out.append(dict(mk('Q:%s@%s' % (nm, where), 'decl', 'x = x: %s at %s' % (nm, where), text[:at] + ins + text[at:]), edit=(at, at, ins)))
    return out[:cap]


def demangle(name):
    """'?f@C@@...' -> ('f', 'C'), '?f@@...' -> ('f', None), '_f' -> ('f', None)"""
    m = re.match(r'\?([A-Za-z_]\w*)@(?:([A-Za-z_]\w*)@)?@', name)
    if m:
        return m.group(1), m.group(2)
    m = re.match(r'[_@]?([A-Za-z_]\w*?)(?:@\d+)?$', name)
    return (m.group(1), None) if m else (None, None)


def call_sites(text, loc, fn):
    _, b, e, _ = loc
    m = code_mask(text)
    return [x.start(1) for x in re.finditer(r'(?<![\w~])(%s)\s*\(' % re.escape(fn), m[:e]) if x.start() > b]


def call_diff(unit, path, addr, text):
    import callees as CE
    c, err = fe.compile_unit(unit, path, os.environ.get('FE_PFX_BASE', '4'))
    if c is None:
        return None
    return CE.diff(c, text, addr)


def gen_N(text, loc, more_img):
    """callees the image calls more often than ours: route one site at a time through a pointer"""
    out = []
    m = code_mask(text)
    for name, k in more_img.items():
        fn, cls = demangle(name)
        if not fn:
            continue
        for s in call_sites(text, loc, fn):
            pre = m[max(0, s - 2):s]
            ln = text.count('\n', 0, s) + 1
            ind = indent_of(text, s)
            note = '%s// WORKAROUND(noinline): the image calls %s out of line here (%s, image %d more call(s)); ' \
                   'standin.py N axis.\n' % (ind, fn, name, k)
            st = line_start(text, s)
            if cls:
                # obj->f( / obj.f( / f( inside a member -> (obj->*&C::f)( / (this->*&C::f)(
                if pre.endswith('->') or pre.endswith('.'):
                    q = s - 80 if s >= 80 else 0
                    ob = re.search(r'((?:\(\s*\*\s*)?[A-Za-z_][\w]*(?:\[[^\]]*\])*(?:(?:->|\.)[A-Za-z_]\w*(?:\[[^\]]*\])*)*)\s*(->|\.)\s*$', m[q:s])
                    if not ob:
                        continue
                    os_ = q + ob.start(1)
                    expr = '(%s%s*&%s::%s)' % (text[os_:q + ob.end(1)], ob.group(2), cls, fn)
                    t2 = text[:os_] + expr + text[s + len(fn):]
                else:
                    t2 = text[:s] + '(this->*&%s::%s)' % (cls, fn) + text[s + len(fn):]
                out.append(mk('N:%s@%d' % (fn, ln), 'noinline', 'member pointer %s::%s' % (cls, fn), t2[:st] + note + t2[st:]))
            else:
                if pre.endswith('->') or pre.endswith('.') or pre.endswith('::'):
                    continue
                # `(*&f)(..)`: the call through the function's address (the const-pointer spelling of basewin has_fac
                # without naming its type)
                t3 = text[:s] + '(*&%s)' % fn + text[s + len(fn):]
                out.append(mk('N:%s@%d' % (fn, ln), 'noinline', 'address-of call %s' % fn, t3[:st] + note + t3[st:]))
    return out


def find_definition(text, fn):
    """a free function definition `... fn(...) {` in the unit: (start of line, '{', '}')"""
    m = code_mask(text)
    for d in re.finditer(r'(?m)^[^\n;{}()]*?\b%s\s*\(' % re.escape(fn), m):
        o = m.find('(', d.end() - 1)
        c = match_close(m, o, '(', ')')
        if c < 0:
            continue
        r = re.match(r'\s*(const\s*)?\{', m[c + 1:])
        if not r:
            continue
        b = c + 1 + r.end() - 1
        e = match_close(m, b)
        if e > 0 and '::' not in m[d.start():d.end()]:
            return d.start(), b, e
    return None


def gen_F(text, loc, more_ours):
    out = []
    for name, k in more_ours.items():
        fn, cls = demangle(name)
        if not fn or cls:
            continue
        df = find_definition(text, fn)
        if not df:
            continue
        a_, b_, e_ = df
        head = text[a_:b_]
        head = re.sub(r'^\s*(static\s+|inline\s+|__inline\s+|__forceinline\s+)*', '', head)
        twin_name = 'standin_inline_%s' % fn
        head = re.sub(r'\b%s\s*\(' % re.escape(fn), twin_name + '(', head, count=1)
        twin = '// WORKAROUND(inline): expanded twin of %s (%s); the image expands it at one site where ours calls it ' \
               '(ours %d more call(s)); standin.py F axis.\n__forceinline %s%s\n' % (fn, name, k, head, text[b_:e_ + 1])
        if df[0] > loc[0]:
            continue   # its definition follows: the twin would need a prototype of its callees; skip
        for s in call_sites(text, loc, fn):
            pre = code_mask(text)[max(0, s - 2):s]
            if pre.endswith('->') or pre.endswith('.') or pre.endswith('::'):
                continue
            ln = text.count('\n', 0, s) + 1
            t2 = text[:s] + twin_name + text[s + len(fn):]
            t2 = t2[:loc[0]] + twin + t2[loc[0]:]
            out.append(mk('F:%s@%d' % (fn, ln), 'inline', '__forceinline twin of %s' % fn, t2))
    return out


def t_sites(text, loc, cap=60):
    """call arguments that are a call or a member chain, on a line that starts a statement: [(line start, arg start,
    arg text, line no)]"""
    _, b, e, _ = loc
    m = code_mask(text)
    out, seen = [], set()
    for x in re.finditer(r'(?<![\w.>])([A-Za-z_]\w*)\s*\(', m[:e]):
        if x.start() <= b or x.group(1) in KW:
            continue
        o = x.end() - 1
        c = match_close(m, o, '(', ')')
        if c < 0 or c > e:
            continue
        ls = line_start(text, x.start())
        prev = m[:ls].rstrip()
        if not prev or prev[-1] not in ';{}' or re.match(r'\s*(else|case|default|for|while|if|switch|do)\b', m[ls:x.start()]):
            continue
        a_ = o + 1
        for k in top_commas(m, o + 1, c) + [c]:
            arg = m[a_:k]
            st_ = a_ + len(arg) - len(arg.lstrip())
            argt = text[st_:k].strip()
            a_ = k + 1
            if not argt or not (re.search(r'\w\s*\(', argt) or '->' in argt) or '?' in argt or '"' in argt or st_ in seen:
                continue
            seen.add(st_)
            out.append((ls, st_, argt, text.count('\n', 0, x.start()) + 1))
            if len(out) >= cap:
                return out
    return out


PROBE_ERR = re.compile(r"\((\d+)\) : error C2440: 'initializing' : cannot convert from '(.+?)' to '(?:struct )?StandinProbeType'")


def probe_types(unit, text, sites):
    """one compile of the unit with `StandinProbeType standin_probe = (arg);` before each site's statement: the
    C2440 messages name each argument's type"""
    if not sites:
        return {}
    ins = collections.defaultdict(list)
    for i, (ls, st_, argt, ln) in enumerate(sites):
        ins[ls].append('StandinProbeType standin_probe%d = (%s);' % (i, argt))
    t2, last, lines = [], 0, {}
    for ls in sorted(ins):
        t2.append(text[last:ls])
        t2.append(' '.join(ins[ls]) + '\n')
        last = ls
    t2.append(text[last:])
    t2 = 'struct StandinProbeType { int standin_; };\n' + ''.join(t2)
    # probe line numbers: each probe line is at (its site line + 1 + the probes before it)
    shift = 1
    for ls in sorted(ins):
        ln = text.count('\n', 0, ls) + 1
        lines[ln + shift] = ls
        shift += 1
    src = '%s/standin_probe_%s.cpp' % (fe.SCR, os.environ.get('FE_PFX_BASE', '4'))
    open(src, 'w', encoding='latin-1').write(t2)
    cmd = fe.compile_cmd(unit)
    obj = '%s/standin_probe_%s.obj' % (fe.SCR, os.environ.get('FE_PFX_BASE', '4'))
    out = []
    for tk in cmd:
        if tk.startswith('/Fo'):
            tk = '/Fo' + obj
        elif tk.startswith('/Fd') or tk.startswith('--repro-root') or tk == '/W4':
            continue
        elif tk == R + '/' + unit:
            tk = src
        out.append(tk)
    env = dict(os.environ, VC6_PREFIX='%s/.opensmacx/wine/worker-%s' % (fe.MAIN, os.environ.get('FE_PFX_BASE', '4')))
    p = subprocess.run(out, cwd=fe.SCR, env=env, capture_output=True, text=True)
    types = collections.defaultdict(list)
    for mm in PROBE_ERR.finditer(p.stdout + p.stderr):
        ls = lines.get(int(mm.group(1)))
        if ls is not None:
            types[ls].append(mm.group(2))
    res = {}
    for ls, tys in types.items():
        idx = [i for i, sv in enumerate(sites) if sv[0] == ls]
        for i, ty in zip(idx, tys):
            ty = re.sub(r'^const char \[\d+\]$', 'const char *', ty)
            if '[' in ty or '(' in ty or ty.startswith('overloaded'):
                continue
            res[i] = ty
    return res


def gen_T(text, loc, unit, cap=60):
    """hoist one call argument (a call or a member chain) into a named local of its probed type before its statement"""
    sites = t_sites(text, loc, cap)
    types = probe_types(unit, text, sites)
    out = []
    for i, (ls, st_, argt, ln) in enumerate(sites):
        ty = types.get(i)
        if not ty:
            continue
        ind = indent_of(text, ls)
        nm = 'standin_t%d' % i
        note = '%s// WORKAROUND(decl): named temporary for `%s`; standin.py T axis.\n' % (ind, argt[:60])
        t2 = text[:st_] + nm + text[st_ + len(argt):]
        t2 = t2[:ls] + note + '%s%s %s = %s;\n' % (ind, ty, nm, argt) + t2[ls:]
        out.append(mk('T:%d@%d' % (i, ln), 'decl', 'temporary %s %s' % (ty, argt[:40]), t2))
    return out


# ------------------------------------------------------------------------------------------------ per-use stand-ins
WRITE_AFTER = re.compile(r'\s*(?:=(?!=)|\+=|-=|\*=|/=|%=|<<=|>>=|&=|\|=|\^=|\+\+|--)')


def param_types(text, loc):
    """[(name, type)] of the scalar parameters (type = the parameter text before its name)"""
    _, b, _, sig = loc
    m = code_mask(text)
    o = m.find('(', sig)
    if o < 0 or o > b:
        return []
    c = match_close(m, o, '(', ')')
    out, a_ = [], o + 1
    for k in top_commas(m, o + 1, c) + [c]:
        seg = text[a_:k]
        mm = re.search(r'([A-Za-z_]\w*)\s*$', m[a_:k])
        if mm and len(m[a_:k].split()) >= 2 and mm.group(1) not in KW and '[' not in seg and '(' not in seg and '&' not in seg:
            out.append((mm.group(1), ' '.join(seg[:mm.start()].split())))
        a_ = k + 1
    return out


def scalars(text, loc):
    """[(name, type, first position the name is in scope)]: parameters and single-declarator scalar locals (one per
    name: a name declared twice with different types is skipped)"""
    seen, out = {}, []
    for nm, ty in param_types(text, loc):
        seen[nm] = (ty, loc[1] + 1)
    for d in scoped_decls(text, loc):
        if d['name'] in seen and seen[d['name']] is None:
            continue
        if d['name'] in seen and seen[d['name']][0] != d['type']:
            seen[d['name']] = None
        elif d['name'] not in seen:
            seen[d['name']] = (d['type'], d['end'])
    return [(nm, v[0], v[1]) for nm, v in seen.items() if v]


def read_uses(text, loc, nm, after):
    """positions of plain reads of `nm` in the body after `after`: not a member, not address-taken, not written
    (assignment, compound assignment, ++/--), not a declarator"""
    _, b, e, _ = loc
    m = code_mask(text)
    out = []
    for r in re.finditer(r'(?<![\w.>:~])%s\b' % re.escape(nm), m[after:e]):
        p0 = after + r.start()
        p1 = p0 + len(nm)
        pre = m[max(b, p0 - 3):p0].rstrip()
        if pre.endswith('&') and not pre.endswith('&&'):
            continue
        if pre.endswith('++') or pre.endswith('--') or pre.endswith('->') or pre.endswith('.'):
            continue
        if WRITE_AFTER.match(m, p1) or re.match(r'\s*[\[(]', m[p1:p1 + 4]):
            continue
        mem = re.match(r'(?:\s*(?:\.|->)\s*\w+)+', m[p1:p1 + 200])
        if mem and WRITE_AFTER.match(m, p1 + mem.end()):
            continue   # a member write (`x.f -= 3`): the copy would take the store
        ls = line_start(text, p0)
        if DECL.match(m, ls) and re.search(r'\b%s\s*(=|;|,|\[)' % re.escape(nm), m[ls:p1 + 3]) and \
                re.match(r'\s*[\w:<>*& \t]+\b%s\b' % re.escape(nm), m[ls:p1]):
            continue   # the declarator itself
        out.append(p0)
    return out


def stmt_begin(m, b, pos):
    """start of the statement holding pos: after the last ';', '{' or '}' before it"""
    j = max(m.rfind(';', b, pos), m.rfind('{', b, pos), m.rfind('}', b, pos))
    j += 1
    while j < pos and m[j] in ' \t\r\n':
        j += 1
    return j


def note_at(text, pos, msg):
    """an edit inserting a `// WORKAROUND(..)` line above the line of pos"""
    ls = line_start(text, pos)
    return (ls, ls, indent_of(text, ls) + msg + '\n')


def in_lines(text, ps):
    """positions inside --lines (all without it)"""
    if not LINES:
        return ps
    return [p0 for p0 in ps if LINES[0] <= text.count('\n', 0, p0) + 1 <= LINES[1]]


def gen_U(text, loc, per_name=None, cap=1500):
    """per read site of a scalar local / parameter: `(*(T volatile *)&x)` there only (the use becomes a load from the
    frame slot and leaves the variable's web; sg r108 sub_5cc940, the image's separate later reload pieces)"""
    out = []
    for nm, ty, after in scalars(text, loc):
        for k, p0 in enumerate(in_lines(text, read_uses(text, loc, nm, after))[:per_name or PER_NAME]):
            ln = text.count('\n', 0, p0) + 1
            ed = [note_at(text, p0, '// WORKAROUND(volatile): this read of `%s` as a memory load (the image reloads it '
                                    'here); standin.py U axis.' % nm),
                  (p0, p0 + len(nm), '(*(%s volatile *)&%s)' % (ty, nm))]
            out.append(dict(mk('U:%s@%d.%d' % (nm, ln, k), 'volatile', 'volatile read of %s at line %d' % (nm, ln),
                               apply_edits(text, ed)), edits=ed))
    return out[:cap]


def gen_G(text, loc, cap=600):
    """per read site of a member field (`name_`, alone or ending a ./->/:: chain): the read goes through a per-variant
    inline template volatile read (sg r108: the image's separate field loads; the U axis covers locals only)"""
    p, b, e, _ = loc
    m = code_mask(text)
    out = []
    for r in re.finditer(r'\b[A-Za-z_][A-Za-z_0-9]*_\b', m[b:e]):
        st, en = b + r.start(), b + r.end()
        j = st
        while j > b and (m[j - 1].isalnum() or m[j - 1] in '_.:' or (m[j - 1] == '>' and m[j - 2] == '-') or
                         (m[j - 1] == '-' and m[j] == '>')):
            j -= 1
        rest = m[en:en + 8].lstrip()
        if rest[:1] in '.([' or rest[:2] in ('->', '::'):
            continue
        if WRITE_AFTER.match(m, en) or re.match(r'\s*(\+\+|--)', m[en:en + 4]):
            continue
        pre = m[max(b, j - 3):j].rstrip()
        if pre.endswith('++') or pre.endswith('--') or (pre.endswith('&') and not pre.endswith('&&')):
            continue
        expr = text[j:en]
        if not re.match(r'[A-Za-z_]', expr):
            continue
        k = len(out)
        ln = text.count('\n', 0, st) + 1
        helper = ('// WORKAROUND(volatile): single field read helper (standin.py G axis).\n'
                  'template <class T> inline T standin_vread_%d(const T &x) { return *(const volatile T *)&x; }\n\n' % k)
        ls = line_start(text, p)
        ed = [(ls, ls, helper),
              note_at(text, j, '// WORKAROUND(volatile): this read of `%s` as its own load (the image loads it '
                               'separately); standin.py G axis.' % expr),
              (j, en, 'standin_vread_%d(%s)' % (k, expr))]
        out.append(dict(mk('G:%s@%d.%d' % (expr, ln, k), 'volatile', 'volatile field read of %s at line %d' % (expr, ln),
                           apply_edits(text, ed)), edits=ed))
        if len(out) >= cap:
            break
    return out


def gen_C(text, loc, per_name=None, cap=1000):
    """per read site: a block-local copy `T standin_c = x;` right before the statement, the site reads the copy (a
    named temporary: a separate web for that use)"""
    _, b, e, _ = loc
    m = code_mask(text)
    out = []
    n = 0
    for nm, ty, after in scalars(text, loc):
        for k, p0 in enumerate(in_lines(text, read_uses(text, loc, nm, after))[:per_name or PER_NAME]):
            ss = stmt_begin(m, b, p0)
            ls = line_start(text, ss)
            if m[ls:ss].strip() or re.match(r'(for|while|do|else|case|default)\b', m[ss:]) or ss < after:
                continue
            if re.search(r'(?<![\w.>:])%s\b%s' % (re.escape(nm), WRITE_AFTER.pattern), m[ss:p0]):
                continue
            ln = text.count('\n', 0, p0) + 1
            c = 'standin_c%d' % n
            n += 1
            ind = indent_of(text, ls)
            ed = [(ls, ls, '%s// WORKAROUND(decl): block-local copy of `%s` for this use; standin.py C axis.\n%s%s %s = %s;\n'
                   % (ind, nm, ind, ty, c, nm)), (p0, p0 + len(nm), c)]
            out.append(dict(mk('C:%s@%d.%d' % (nm, ln, k), 'decl', 'copy of %s for its use at line %d' % (nm, ln),
                               apply_edits(text, ed)), edits=ed))
    return out[:cap]


SHIFT_ASSIGN = re.compile(r'([A-Za-z_][\w.\[\]>-]*)\s*<<=\s*(\d+)\s*;')
MUL_ASSIGN = re.compile(r'([A-Za-z_][\w.\[\]>-]*)\s*\*=\s*(\d+)\s*;')
ADD_SELF = re.compile(r'([A-Za-z_][\w.\[\]>-]*)\s*\+=\s*([A-Za-z_][\w.\[\]>-]*)\s*;')
SELF_OP = re.compile(r'([A-Za-z_][\w.\[\]>-]*)\s*=\s*([A-Za-z_][\w.\[\]>-]*)\s*(<<|\*)\s*(\d+)\s*;')


def gen_M(text, loc):
    """equivalent arithmetic spellings of one statement (real, no tag; gt2 r32 air_power: `val *= 2` for `val <<= 1`,
    68 -> 53): `x <<= k` / `x *= 2^k` / `x += x` / `x = x << k` / `x = x * 2^k`"""
    _, b, e, _ = loc
    m = code_mask(text)
    out = []

    def forms(x, k):
        f = ['%s <<= %d;' % (x, k), '%s *= %d;' % (x, 1 << k), '%s = %s << %d;' % (x, x, k), '%s = %s * %d;' % (x, x, 1 << k)]
        if k == 1:
            f.append('%s += %s;' % (x, x))
        return f
    sites = []
    for r in SHIFT_ASSIGN.finditer(m, b, e):
        sites.append((r.start(), r.end(), r.group(1), int(r.group(2))))
    for r in MUL_ASSIGN.finditer(m, b, e):
        v = int(r.group(2))
        if v > 1 and v & (v - 1) == 0:
            sites.append((r.start(), r.end(), r.group(1), v.bit_length() - 1))
    for r in ADD_SELF.finditer(m, b, e):
        if r.group(1) == r.group(2):
            sites.append((r.start(), r.end(), r.group(1), 1))
    for r in SELF_OP.finditer(m, b, e):
        v = int(r.group(4))
        if r.group(1) == r.group(2) and (r.group(3) == '<<' or (v > 1 and v & (v - 1) == 0)):
            sites.append((r.start(), r.end(), r.group(1), v if r.group(3) == '<<' else v.bit_length() - 1))
    for a_, b_, x, k in sites:
        cur = ' '.join(text[a_:b_].split())
        ln = text.count('\n', 0, a_) + 1
        for j, f in enumerate(forms(x, k)):
            if f.replace(' ', '') == cur.replace(' ', ''):
                continue
            ed = [(a_, b_, f)]
            out.append(dict(mk('M:%s@%d.%d' % (x, ln, j), 'real', '`%s` for `%s` at line %d' % (f, cur, ln), apply_edits(text, ed)),
                            edits=ed))
    return out


MEMBER = re.compile(r'(?<![\w.>\]])([A-Za-z_]\w*(?:\[[^\[\]\n()]*\])?(?:\s*(?:\.|->)\s*[A-Za-z_]\w*(?:\[[^\[\]\n()]*\])?)+)(?![\w\[]|\s*\()')


def gen_E(text, loc, cap=60):
    """dead member re-store `a.b = a.b;` before the statement of the member's first read (the store is kept: the
    field's value is loaded and stored there, an extra memory reference ordering the later reads)"""
    _, b, e, _ = loc
    m = code_mask(text)
    out, seen = [], set()
    for r in MEMBER.finditer(m, b + 1, e):
        ch = re.sub(r'\s+', '', text[r.start():r.end()])
        if ch in seen or WRITE_AFTER.match(m, r.end()) or '++' in ch or '--' in ch:
            continue
        pre = m[max(b, r.start() - 2):r.start()]
        if pre.endswith('&') and not pre.endswith('&&'):
            continue
        seen.add(ch)
        ss = stmt_begin(m, b, r.start())
        ls = line_start(text, ss)
        if m[ls:ss].strip() or re.match(r'(for|while|do|else|case|default)\b', m[ss:]):
            continue
        ln = text.count('\n', 0, r.start()) + 1
        ind = indent_of(text, ls)
        ed = [(ls, ls, '%s%s = %s; // WORKAROUND(decl): dead member re-store; standin.py E axis.\n' % (ind, ch, ch))]
        out.append(dict(mk('E:%s@%d' % (ch, ln), 'decl', 'dead re-store of %s before line %d' % (ch, ln), apply_edits(text, ed)),
                        edits=ed))
        if len(out) >= cap:
            break
    return out


def edits_of(c):
    return c.get('edits') or ([c['edit']] if c.get('edit') else None)


def compatible(e1, e2):
    """two edit lists that touch disjoint text (insertions at one point may share it)"""
    for a1, b1, _ in e1:
        for a2, b2, _ in e2:
            if a1 < b2 and a2 < b1:
                return False
    return True


# ------------------------------------------------------------------------------------------------ screen
def unit_fe(unit, src, addrs):
    """{addr: (exact, diff)} for every marker, one fe compile"""
    p = subprocess.run(['uv', 'run', 'python', T + '/fe.py', '--quiet', '--src', src, unit, ','.join(addrs), '--pfx',
                        os.environ.get('FE_PFX_BASE', '4')], cwd=R, capture_output=True, text=True)
    res = {}
    for m in re.finditer(r'FE (\w{8}) \S+ exact=(\w+) diff=(-?\d+)', p.stdout):
        res[m.group(1).upper()] = (m.group(2) == 'True', int(m.group(3)))
    return res


def canaries():
    try:
        t = open(R + '/AGENTS.md', encoding='utf-8').read()
        t = t[t.index('Count-sensitive canaries'):]
        t = t[:t.index('Fast tools')]
    except (OSError, ValueError):
        return set()
    return {x.upper()[2:] for x in re.findall(r'0x00[0-9A-Fa-f]{6}', t)}


def relchk(unit, addr, src):
    p = subprocess.run(['uv', 'run', 'python', H + '/relchk.py', unit, '0x%08X' % addr] + (['--src', src] if src else []),
                       cwd=R, capture_output=True, text=True)
    m = re.search(r'hits=(\d+)', p.stdout + p.stderr)
    return int(m.group(1)) if m else None


RANK = 'rows'
LINES = None
PER_NAME = 16


def screen(unit, addr, deck, jobs):
    """{key: (rows, exact, rung)}; rung = the first differing rung of rungs.py (1 EH .. 7 bytes, 8 = fe exact), None
    with --rank rows"""
    if RANK == 'rung':
        return screen_rung(unit, addr, deck, jobs)
    res = perm.run_deck(unit, '0x%08X' % addr, [(c['key'], c['text']) for c in deck], jobs)
    return {k: (dd, ex, None) for w, dd, ex, k in res}


def screen_rung(unit, addr, deck, jobs):
    """one compile per variant, fe rows and rungs.one's rung ladder from the same object; one lane per job
    (FE_PFX_BASE + k)"""
    import rungs
    from concurrent.futures import ThreadPoolExecutor
    d = R + '/build/recovery/standin/lanes'
    os.makedirs(d, exist_ok=True)
    base = int(os.environ.get('FE_PFX_BASE', '21'))

    def lane(k):
        out = {}
        path = '%s/l%d.cpp' % (d, base + k)
        for i in range(k, len(deck), jobs):
            c = deck[i]
            open(path, 'w', encoding='latin-1').write(c['text'])
            obj, err = fe.compile_unit(unit, path, str(base + k))
            if obj is None:
                out[c['key']] = (9999, False, 0)
                continue
            try:
                rec = rungs.one(obj, c['text'], unit, addr)
            except Exception:
                rec = None
            if not rec or rec.get('error'):
                out[c['key']] = (9999, False, 0)
            elif rec.get('exact'):
                out[c['key']] = (0, True, 8)
            else:
                out[c['key']] = (rec['diff'], False, rec['rung'])
        return out
    res = {}
    with ThreadPoolExecutor(jobs) as ex:
        for o in ex.map(lane, range(jobs)):
            res.update(o)
    return res


def rank(v):
    """sort key: structural rung first (1 EH .. 5 slots; higher = more structure equal), then rows. Rungs 6 (register
    rows) and 7 (byte rows) count as one: a stand-in that adds instructions turns register-only rows into shape rows,
    which reads as 7 without being closer"""
    rows, ex, rung = v[0], v[1], v[2]
    return (-(8 if ex else min(rung or 0, 6)), rows)


def better(v, base):
    """a variant that beats the base: a higher first rung, or the same rung with fewer rows"""
    return v[0] >= 0 and v[0] < 9999 and rank(v) < rank(base)


def build_deck(unit, addr, text, axes, path):
    loc = locate(text, addr)
    if not loc:
        return [], None, None
    deck = []
    more_img = more_ours = collections.Counter()
    if 'N' in axes or 'F' in axes:
        cd = call_diff(unit, path, addr, text)
        if cd:
            ci, co = cd
            more_img, more_ours = ci - co, co - ci
    for ax in axes:
        if ax == 'D':
            deck += gen_D(text, loc)
        elif ax == 'L':
            deck += gen_L(text, loc)
        elif ax == 'P':
            deck += gen_P(text, loc)
        elif ax == 'V':
            deck += gen_V(text, loc)
        elif ax == 'N':
            deck += gen_N(text, loc, more_img)
        elif ax == 'F':
            deck += gen_F(text, loc, more_ours)
        elif ax == 'T':
            deck += gen_T(text, loc, unit)
        elif ax == 'A':
            deck += gen_A(text, loc)
        elif ax == 'S':
            deck += gen_S(text, loc)
        elif ax == 'R':
            deck += gen_R(text, loc)
        elif ax == 'Q':
            deck += gen_Q(text, loc)
        elif ax == 'U':
            deck += gen_U(text, loc)
        elif ax == 'C':
            deck += gen_C(text, loc)
        elif ax == 'M':
            deck += gen_M(text, loc)
        elif ax == 'E':
            deck += gen_E(text, loc)
        elif ax == 'G':
            deck += gen_G(text, loc)
    if LINES:
        lo, hi = LINES
        deck = [c for c in deck if (lambda mm: mm and lo <= int(mm.group(1)) <= hi)(re.search(r'@(\d+)', c['key']))]
    return deck, loc, (dict(more_img), dict(more_ours))


def run_one(unit, addr, out, axes='D,L,V,N,F,T', combine=3, jobs=4, log=print, pair_top=8):
    unit = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
    path = R + '/' + unit
    text = open(path, encoding='latin-1').read()
    W = '%s/%08X' % (out, addr)
    os.makedirs(W, exist_ok=True)
    rj = W + '/result.json'
    if os.path.exists(rj):
        return json.load(open(rj))
    base = screen(unit, addr, [dict(key='base', text=text)], 1).get('base', (None, False, None))
    deck, loc, cd = build_deck(unit, addr, text, axes.split(','), path)
    log('== %s %08X base %s rung %s deck %d (%s) calls %s' % (unit, addr, base[0], base[2], len(deck),
        ' '.join('%s:%d' % (k, v) for k, v in collections.Counter(c['key'][0] for c in deck).items()), cd), flush=True)
    res = dict(unit=unit, addr='%08X' % addr, base=base[0], base_rung=base[2], n=len(deck), singles={}, combos={}, rungs={},
               hits=[], calls=cd)
    if not deck:
        json.dump(res, open(rj, 'w'), indent=1)
        return res
    S = screen(unit, addr, deck, jobs)
    res['singles'] = {k: v[0] for k, v in S.items()}
    res['rungs'] = {k: v[2] for k, v in S.items()}
    byk = {c['key']: c for c in deck}
    hits = [k for k, v in S.items() if v[1]]
    # combos: the best singles that lower rows (not D/L themselves) under the D and L sweeps
    if not hits and combine and base[0]:
        best = sorted((k for k, v in S.items() if better(v, base) and k[0] not in 'DLP'), key=lambda k: rank(S[k]))[:combine]
        cdeck = []
        for k in best:
            t1 = byk[k]['text']
            l1 = locate(t1, addr)
            for c in gen_D(t1, l1) + gen_L(t1, l1):
                cdeck.append(dict(c, key='%s+%s' % (k, c['key']), evidence='%s + %s' % (byk[k]['evidence'], c['evidence'])))
        if cdeck:
            log('   combos %d on %s' % (len(cdeck), best), flush=True)
            S2 = screen(unit, addr, cdeck, jobs)
            res['combos'] = {k: v[0] for k, v in S2.items()}
            res['rungs'].update({k: v[2] for k, v in S2.items()})
            S.update(S2)
            for c in cdeck:
                byk[c['key']] = c
            hits += [k for k, v in S2.items() if v[1]]
    # pairs of the best singles that carry their edits (Q, U, C, M, E compose), ranked rung first
    if not hits and any(edits_of(c) for c in deck):
        bq = sorted((k for k, v in S.items() if k in byk and edits_of(byk[k]) and better(v, base)), key=lambda k: rank(S[k]))[:pair_top]
        pdeck = []
        for i in range(len(bq)):
            for j in range(i + 1, len(bq)):
                a1, a2 = byk[bq[i]], byk[bq[j]]
                e1, e2 = edits_of(a1), edits_of(a2)
                if not compatible(e1, e2):
                    continue
                pdeck.append(dict(key='%s+%s' % (bq[i], bq[j]), kind=a1['kind'] if a1['kind'] == a2['kind'] else a1['kind'] + '+' + a2['kind'],
                                  evidence='%s + %s' % (a1['evidence'], a2['evidence']), text=apply_edits(text, e1 + e2)))
        if pdeck:
            log('   pairs %d on %s' % (len(pdeck), bq), flush=True)
            S3 = screen(unit, addr, pdeck, jobs)
            res['combos'].update({k: v[0] for k, v in S3.items()})
            res['rungs'].update({k: v[2] for k, v in S3.items()})
            S.update(S3)
            for c in pdeck:
                byk[c['key']] = c
            hits += [k for k, v in S3.items() if v[1]]
    # the best variants that lower rows, kept as files (autoloop's standin generator checks them like other levers)
    allr = dict(res['singles'], **res['combos'])
    res['best'] = []
    for k in sorted((k for k in allr if k in byk and k in S and better(S[k], base)), key=lambda k: rank(S[k]))[:5]:
        vp = '%s/best_%s.cpp' % (W, re.sub(r'[^\w]+', '_', k))
        open(vp, 'w', encoding='latin-1').write(byk[k]['text'])
        res['best'].append(dict(key=k, rows=allr[k], rung=S[k][2], kind=byk[k]['kind'], evidence=byk[k]['evidence'], path=vp))
    log('   best %s; fe-exact %d' % (['%s rows %s rung %s' % (b_['key'], b_['rows'], b_['rung']) for b_ in res['best']], len(hits)), flush=True)
    if hits:
        marks = sorted({m.group(1) for m in re.finditer(r'// ORIGINAL: 0x([0-9A-Fa-f]{8})', text)})
        ub = unit_fe(unit, path, marks)
        rel0 = relchk(unit, addr, None)
        can = canaries()
        # fewest stand-in lines first
        for k in sorted(hits, key=lambda k: (k.count('+'), len(byk[k]['text'])))[:6]:
            c = byk[k]
            vp = '%s/hit_%s.cpp' % (W, re.sub(r'[^\w]+', '_', k))
            open(vp, 'w', encoding='latin-1').write(c['text'])
            uv = unit_fe(unit, vp, marks)
            lost = [a for a in marks if ub.get(a.upper(), (False,))[0] and not uv.get(a.upper(), (False,))[0]]
            gained = [a for a in marks if not ub.get(a.upper(), (False,))[0] and uv.get(a.upper(), (False,))[0]]
            moved = [a for a in marks if ub.get(a.upper()) != uv.get(a.upper())]
            lost_c = [a for a in lost if a.upper() in can]
            lost_n = [a for a in lost if a.upper() not in can]
            rel = relchk(unit, addr, vp)
            ok = not lost_n and rel is not None and rel0 is not None and rel <= rel0
            dt = ''.join(difflib.unified_diff(text.splitlines(True), c['text'].splitlines(True), 'a/' + unit, 'b/' + unit))
            open(vp[:-4] + '.diff', 'w').write(dt)
            h = dict(key=k, kind=c['kind'], evidence=c['evidence'], ok=ok, lost=lost_n, lost_canaries=lost_c, gained=gained,
                     moved=moved, relchk=(rel0, rel), diff=vp[:-4] + '.diff')
            res['hits'].append(h)
            open(vp[:-4] + '.summary', 'w').write(
                'function: %s %08X (%s)\nrows: %s -> 0 (fe)\nstand-in: %s [%s]\nevidence: %s\nunit fe (all %d markers): lost %s, '
                'canaries lost %s, gained %s, moved %s\nrelchk: %s -> %s\nverdict: %s\n' % (
                    unit, addr, fe.ident(text, addr)[0] if fe.ident(text, addr) else '?', base[0], k, c['kind'], c['evidence'],
                    len(marks), lost_n or 'none', lost_c or 'none', gained or 'none', moved or 'none', rel0, rel,
                    'ACCEPT' if ok else 'REJECT'))
            log('   HIT %s ok=%s lost=%s canaries=%s gained=%s rel=%s' % (k, ok, lost_n, lost_c, gained, (rel0, rel)), flush=True)
            if ok:
                break
    json.dump(res, open(rj, 'w'), indent=1)
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cmd', choices=['run', 'tree', 'list'])
    ap.add_argument('a1')
    ap.add_argument('a2')
    ap.add_argument('--out', default=R + '/build/recovery/standin')
    ap.add_argument('--axes', default='D,L,V,A,N,F,T,R')
    ap.add_argument('--combine', type=int, default=3)
    ap.add_argument('--jobs', type=int, default=int(os.environ.get('FE_JOBS', '4')))
    ap.add_argument('--max-rows', type=int, default=10 ** 9)
    ap.add_argument('--only', default='')
    ap.add_argument('--skip', default='')
    ap.add_argument('--rank', choices=['rung', 'rows'], default='rung', help='rung: one compile per variant gives rows and '
                    'the rungs.py ladder; variants rank by first differing rung (EH, calls, frame, layout, slots, regs, '
                    'bytes), then rows. rows: fe rows only (perm batch, faster)')
    ap.add_argument('--lines', help='LO-HI: keep only stand-ins whose site line (the key\'s @line) is in LO..HI '
                    '(D/L/P/V/A/S have none and drop out)')
    ap.add_argument('--per-name', type=int, default=64, help='U/C: read sites per variable (first N in the body or range)')
    ap.add_argument('--pairs', type=int, default=8, help='pair the best N singles that carry their edits')
    a = ap.parse_args()
    global RANK, LINES, PER_NAME
    RANK = a.rank
    PER_NAME = a.per_name
    if a.lines:
        LINES = tuple(int(x) for x in a.lines.split('-'))
    if a.cmd == 'list':
        unit = a.a1 if a.a1.startswith(('game/', 'libs/')) else 'game/' + a.a1
        text = open(R + '/' + unit, encoding='latin-1').read()
        deck, loc, cd = build_deck(unit, int(a.a2, 16), text, a.axes.split(','), R + '/' + unit)
        print('calls', cd)
        for c in deck:
            print(c['key'], c['kind'], c['evidence'])
        return 0
    if a.cmd == 'run':
        r = run_one(a.a1, int(a.a2, 16), a.out, a.axes, a.combine, a.jobs, pair_top=a.pairs)
        return 0 if any(h['ok'] for h in r['hits']) else 1
    rows = [x for x in json.load(open(a.a1)) if not x['exact'] and x['diff'] > 0 and x['diff'] <= a.max_rows]
    only = {x.upper().replace('0X', '').zfill(8) for x in a.only.split(',') if x}
    skip = {x.upper().replace('0X', '').zfill(8) for x in a.skip.split(',') if x}
    for x in sorted(rows, key=lambda x: x['diff']):
        if (only and x['addr'] not in only) or x['addr'] in skip:
            continue
        try:
            r = run_one(x['unit'], int(x['addr'], 16), a.a2, a.axes, a.combine, a.jobs, pair_top=a.pairs)
        except Exception as e:   # one function's failure never stops the tree
            print('   ERROR %s %r' % (x['addr'], e), flush=True)
            continue
        for h in r['hits']:
            if h['ok']:
                print('ACCEPT %s %s %s %s' % (x['addr'], x['sym'], h['key'], h['diff']), flush=True)
    return 0


if __name__ == '__main__':
    sys.exit(main())
