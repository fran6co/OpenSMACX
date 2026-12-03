#!/usr/bin/env python3
"""reusedeck.py <unit> <0xADDR> <line> <local> [--region L1-L2] [--top N] [--all-types] [--all] [--only A,B] [--src FILE]
Role-reuse deck (MATCHING_GUIDE 3.3, "Reused function-scope variable"): replaces the references of one local
with each variable of the same declared type that is in scope at <line> (parameters, function-scope and
enclosing-block declarations made before <line>), compiles each variant with the fast fe pass and prints its
rows and rung against the unchanged source.

Use it when one value's register or slot choice is off (a value that the image keeps in a callee-saved register,
a counter that the image keeps in memory). Big functions reused locals across roles: communicate's tech scan
value is the variable the gift arm uses later (w3 r106: fe 1160 -> 1051, the scan's registers then match).

Region: by default every reference of <local> in the function; its declaration is then removed (an initialiser
becomes an assignment to the replacement). With --region L1-L2 (source lines) only the references on those
lines are replaced and the declaration stays.

Safety (bug-for-bug source). Each candidate T gets a kill probe: `T = 0x2468ACF;` inserted at the statement
that starts the region (the region's first reference).
  DEAD   the probe's store compiled away (/Og proved T dead there) and T is not named between the region's
         first and last reference: the rename cannot change what T's later readers see.
  LIVE   the store survived: some path from the region reaches a read of T. /Og's liveness is path-insensitive,
         so this is not proof of a behaviour change. Check every read of T after the region by hand: the rename
         is faithful only when each one is reached by a write of T on every feasible path (communicate's gift is
         LIVE: the switch reads it under `case 2`, which only the arm that writes it can select). A LIVE web is
         exactly what crosses calls and wants a callee-saved register, so the useful renames are often here.
  NAMED  T occurs inside the region (printed with --all only).
A region whose first reference is a read is reported with a WARNING: the variants then read the replacement's
stale value, so widen --region to the write that starts the role.
`+label` marks a region with a label in it (a goto target: the probe does not cover paths entering there).

Env: FE_PFX_BASE (first wine prefix lane, default 21), FE_JOBS (lanes, default 4).
Output columns: name, safety, fe rows (delta), rung (delta), blocks [img, ours], layout sub-cause."""
import sys, os, re, argparse, hashlib
import multiprocessing as mp
from concurrent.futures import ProcessPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
T_ = os.path.dirname(H)
R = os.path.dirname(os.path.dirname(T_))
sys.path.insert(0, T_)
sys.path.insert(0, H)
os.chdir(R)
import fe
import rungs
import armwo
from reusesweep import mask, ident_re, split_top

PB = int(os.environ.get('FE_PFX_BASE', '21'))
JOBS = int(os.environ.get('FE_JOBS', '4'))
KILL = 0x2468ACF
KILLB = KILL.to_bytes(4, 'little')
SCR = R + '/build/recovery/fe/reusedeck'
NOTDECL = {'return', 'goto', 'delete', 'case', 'else', 'do', 'throw', 'new', 'sizeof', 'typedef', 'using'}


def locate(text, addr):
    """(bs, be) of the function body the ORIGINAL marker names: armwo.locate takes the first body after the marker,
    which is a helper when one is defined between the marker and the function (editor_edit_veh's budget probe)"""
    bs, be, x = armwo.locate(text, '0x%08X' % addr)
    sym = fe.ident(text, addr)[0]
    mm = re.match(r'\?(\w+)@(?:(\w+)@)?@', sym)
    if not mm:
        return bs, be
    name = (mm.group(2) + '::' if mm.group(2) else '') + mm.group(1)
    sig = text[text.rfind('\n', 0, text.rfind(')', 0, bs)) - 400:bs]
    if re.search(r'(?<![\w:])%s\s*\(' % re.escape(name), sig):
        return bs, be
    m = mask(text)
    d = re.compile(r'(?m)^[^\n;{}]*?(?<![\w:])%s\s*\([^;{}]*\)\s*(?:const\s*)?\{' % re.escape(name)).search(m, bs)
    if not d:
        return bs, be
    b = d.end() - 1
    depth = 0
    for i in range(b, len(m)):
        if m[i] == '{':
            depth += 1
        elif m[i] == '}':
            depth -= 1
            if depth == 0:
                return b, i
    return bs, be


def norm_type(t):
    return re.sub(r'\s+', ' ', re.sub(r'\s*\*', '*', t.replace('const ', '').strip()))


def decls(text, bs, be):
    """[(name, type, decl offset, scope end offset, decl stmt span (s, e), const)] of the function (bs..be = body braces)"""
    m = mask(text)
    out = []
    # parameters
    p = m.rfind(')', 0, bs)
    q, dd = p, 0
    while q > 0:
        if m[q] == ')':
            dd += 1
        elif m[q] == '(':
            dd -= 1
            if dd == 0:
                break
        q -= 1
    for prm in split_top(m[q + 1:p]):
        mm = re.fullmatch(r'\s*(?:const\s+)?([A-Za-z_][\w ]*?[\w*])\s*(\**)\s*([A-Za-z_]\w*)\s*', prm)
        if mm:
            out.append((mm.group(3), norm_type(mm.group(1) + mm.group(2)), -1, be, None, 'const' in prm.split()))
    # block ends: matching brace for every '{'
    close = {}
    st = []
    for i in range(bs, be + 1):
        if m[i] == '{':
            st.append(i)
        elif m[i] == '}' and st:
            close[st.pop()] = i
    opens = sorted(close)
    def scope_end(at):
        best = be
        for o in opens:
            if o < at < close[o] and close[o] < best:
                best = close[o]
        return best
    stmt = re.compile(r'(?:(?<=[;{}])|(?<=\bfor\s\()|(?<=\bfor\())\s*((?:const\s+|unsigned\s+|signed\s+|static\s+)*'
                      r'[A-Za-z_]\w*(?:\s*\*+)?)\s+(\**\s*[A-Za-z_]\w*[^;{}()]*(?:\([^;{}]*\))?[^;{}]*);')
    for mm in stmt.finditer(m, bs + 1, be):
        ty = mm.group(1).strip()
        first = ty.split()[0]
        if first in NOTDECL or ty in NOTDECL:
            continue
        if 'static' in ty.split():
            continue
        at = mm.start(1)
        for part in split_top(mm.group(2)):
            pm = re.match(r'\s*(\**)\s*([A-Za-z_]\w*)\s*(\[)?', part)
            if not pm or pm.group(3):
                continue  # arrays are not reuse targets
            rest = part[pm.end():].strip()
            if rest and not rest.startswith('='):
                continue  # a constructor call or an expression statement
            out.append((pm.group(2), norm_type(ty + pm.group(1)), at, scope_end(at), (mm.start(), mm.end()),
                        'const' in ty.split() and not pm.group(1)))
    return out


def stmt_start(m, i, bs):
    """offset just after the ';', '{' or '}' (outside parentheses) that starts the statement containing offset i;
    a reference inside a for header or a call's arguments starts at the enclosing statement"""
    d, last = 0, bs + 1
    for j in range(bs + 1, i):
        ch = m[j]
        if ch == '(':
            d += 1
        elif ch == ')':
            d -= 1
        elif ch in ';{}' and d == 0:
            last = j + 1
    return last


def line_of(text, off):
    return text.count('\n', 0, off) + 1


def build(text, bs, be, local, ltype, ldecl, T, region):
    m = mask(text)
    rx = ident_re(local)
    refs = [x.start() for x in rx.finditer(m, bs, be)]
    if ldecl and ldecl[2] >= 0:
        refs = [r for r in refs if ldecl[2] <= r <= ldecl[3]]  # this declaration's scope only
    if ldecl and ldecl[4]:
        refs = [r for r in refs if not (ldecl[4][0] <= r < ldecl[4][1])]
    rewrite = not region
    if region:
        a, b = region
        refs = [r for r in refs if a <= line_of(text, r) <= b]
        if ldecl and ldecl[4] and a <= line_of(text, ldecl[2]) <= b:
            rewrite = True  # the declaration is in the region: its initialiser starts the role
    if not refs:
        return None, 'no references'
    lo, hi = refs[0], refs[-1] + len(local)
    named = ident_re(T).search(m, lo, hi) is not None
    # the region must start with a write of <local> (an assignment, or its address passed out): a region that
    # starts with a read takes the replacement's stale value
    after = m[lo + len(local):lo + len(local) + 3]
    before = m[:lo].rstrip()[-1:]
    readfirst = not (re.match(r'\s*=(?!=)', after) or before == '&')
    lbl = re.search(r'(?m)^\s*[A-Za-z_]\w*\s*:(?!:)', m[lo:hi]) is not None and \
        re.search(r'(?m)^\s*(?:case\b|default\b|public|private|protected)', m[lo:hi]) is None
    t = text
    for r in reversed(refs):
        t = t[:r] + T + t[r + len(local):]
    if rewrite and ldecl and ldecl[4]:
        s, e = ldecl[2], ldecl[4][1]  # from the type, so the line keeps its indentation
        # rewrite the declaration statement without `local`
        ms = mask(t)[s:e]
        tym = re.match(r'(\s*(?:const\s+|unsigned\s+|signed\s+)*[A-Za-z_]\w*(?:\s*\*+)?)\s+', ms)
        head = t[s:s + tym.end()]
        body = t[s + tym.end():e - 1]
        keep, init = [], None
        pos = 0
        for pr in split_top(mask(body)):
            raw = body[pos:pos + len(pr)]
            pos += len(pr) + 1
            pm = re.match(r'\s*\**\s*([A-Za-z_]\w*)', pr)
            if pm and pm.group(1) == local:
                eq = raw.find('=')
                if eq >= 0:
                    init = raw[eq + 1:].strip()
                    readfirst = False  # the role starts at the initialiser, now an assignment
            else:
                keep.append(raw.strip())
        new = (head + ', '.join(keep) + ';') if keep else ''
        if init is not None:
            new += (' ' if new else '') + '%s = %s;' % (T, init)
        indent_line = t.rfind('\n', 0, s) + 1
        if not new and not t[indent_line:s].strip() and t[e:t.find('\n', e)].strip() == '':
            t = t[:indent_line] + t[t.find('\n', e) + 1:]
        else:
            t = t[:s] + (new if new else '') + t[e:]
    return t, (lo, named, lbl, readfirst)


def kill_text(text, bs, lo, T, ttype):
    m = mask(text)
    s = stmt_start(m, lo, bs)
    cast = '' if ttype in ('int', 'BOOL', 'long', 'LONG', 'unsigned int', 'unsigned', 'DWORD') else '(%s)' % ttype
    return text[:s] + ' %s = %s0x%X;' % (T, cast, KILL) + text[s:]


LANE = None


def _init(q):
    global LANE
    LANE = q.get()


def _compile(job):
    name, unit, addr, src, kind = job
    os.makedirs(SCR, exist_ok=True)
    p = '%s/%s_%x_%s_%s.cpp' % (SCR, os.path.basename(unit).replace('.', '_'), addr, kind, name)
    open(p, 'w', encoding='latin-1').write(src)
    c, err = fe.compile_unit(unit, p, LANE, addr)
    if c is None:
        return name, kind, dict(error='compile: ' + str(err)[:200])
    sym, lo, hi = fe.ident(src, addr)
    if kind == 'kill':
        s = c.function(sym)
        data = bytes(c.sections[s.section - 1].data)
        return name, kind, dict(live=KILLB in data)
    r = rungs.one(c, src, unit, addr)
    if r is None or 'error' in r:
        return name, kind, dict(error=str(r and r.get('error')))
    if r.get('exact'):
        return name, kind, dict(exact=True, diff=0, rung=8)
    L = r.get('layout', {})
    return name, kind, dict(diff=r['diff'], rung=r['rung'], blocks=L.get('blocks'), sub=L.get('sub'))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[1])
    ap.add_argument('unit')
    ap.add_argument('addr')
    ap.add_argument('line', type=int)
    ap.add_argument('local')
    ap.add_argument('--region')
    ap.add_argument('--top', type=int, default=0)
    ap.add_argument('--all', action='store_true', help='also print LIVE/NAMED candidates')
    ap.add_argument('--all-types', action='store_true', help='candidates of any scalar type, not only the same one')
    ap.add_argument('--only', help='comma-separated candidate names')
    ap.add_argument('--src', help='read this source instead of <unit> (the unit still names the compile)')
    a = ap.parse_args()
    addr = int(a.addr, 16)
    text = open(a.src or a.unit, encoding='latin-1').read()
    bs, be = locate(text, addr)
    D = decls(text, bs, be)
    lines = text.split('\n')
    at = sum(len(x) + 1 for x in lines[:a.line - 1])
    mine = [d for d in D if d[0] == a.local]
    if not mine:
        raise SystemExit('%s: no declaration in the function' % a.local)
    ldecl = max((d for d in mine if d[2] <= at), key=lambda d: d[2], default=mine[0])
    ltype = ldecl[1]
    region = tuple(int(x) for x in a.region.split('-')) if a.region else None
    seen, cands = set(), []
    for d in D:
        n, ty, dat, dend, _, isconst = d
        if n == a.local or n in seen or isconst:
            continue  # a const variable cannot take the role's writes
        if not (dat < at <= dend):
            continue
        if not a.all_types and ty != ltype:
            continue
        if a.all_types and ('*' in ty) != ('*' in ltype):
            continue
        if a.only and n not in a.only.split(','):
            continue
        seen.add(n)
        cands.append((n, ty))
    print('%s %s: %s (%s) at line %d, %d in-scope candidates' % (a.unit, a.addr, a.local, ltype, a.line, len(cands)),
          flush=True)
    jobs = [('BASE', a.unit, addr, text, 'var')]
    meta = {}
    for n, ty in cands:
        t, info = build(text, bs, be, a.local, ltype, ldecl, n, region)
        if t is None:
            raise SystemExit(info)
        lo, named, lbl, readfirst = info
        meta[n] = dict(named=named, label=lbl, type=ty)
        if readfirst and not cands.index((n, ty)):
            print('WARNING: the region starts with a read of %s (line %d): widen --region to its write'
                  % (a.local, line_of(text, lo)), flush=True)
        if not named:
            jobs.append((n, a.unit, addr, kill_text(text, bs, lo, n, ty), 'kill'))
        if named and not a.all:
            continue  # NAMED: skipped unless --all
        jobs.append((n, a.unit, addr, t, 'var'))
    q = mp.Manager().Queue()
    for k in range(JOBS):
        q.put(str(PB + k))
    res = {}
    with ProcessPoolExecutor(JOBS, initializer=_init, initargs=(q,)) as ex:
        for n, kind, r in ex.map(_compile, jobs):
            res.setdefault(n, {})[kind] = r
    base = res['BASE']['var']
    print('BASE fe %s rung %s blocks %s sub %s' % (base.get('diff'), base.get('rung'), base.get('blocks'), base.get('sub')))
    rows = []
    for n, mt in meta.items():
        r = res.get(n, {})
        if mt['named']:
            safe = 'NAMED'
        elif 'error' in r.get('kill', {}):
            safe = '?'
        else:
            safe = 'LIVE' if r.get('kill', {}).get('live') else 'DEAD'
        if mt['label']:
            safe += '+label'
        if safe.startswith('NAMED') and not a.all:
            continue
        v = r.get('var')
        if not v:
            continue
        rows.append((n, safe, v))
    def key(x):
        v = x[2]
        return ('error' in v, -(v.get('rung') or 0), v.get('diff', 1 << 30))
    rows.sort(key=key)
    if a.top:
        rows = rows[:a.top]
    for n, safe, v in rows:
        if 'error' in v:
            print('%-40s %-11s %s' % (n, safe, v['error']))
            continue
        dd = v['diff'] - (base.get('diff') or 0)
        dr = v['rung'] - (base.get('rung') or 0)
        print('%-40s %-11s fe %5d (%+d) rung %d (%+d) blocks %s sub %s' % (n, safe, v['diff'], dd, v['rung'], dr,
                                                                       v.get('blocks'), v.get('sub')))


if __name__ == '__main__':
    main()
