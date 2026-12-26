#!/usr/bin/env python3
"""slotsub.py <unit> <0xADDR> MEMBER [MEMBER ..] [--src ALT.cpp] [--keep DIR]
slotsub.py <unit> <0xADDR> --image|--same [--max-members K] [--keep DIR]
slotsub.py --from FEALL.json --image|--same [--skip-addrs a,..] [--skip-units u,..] [--max-rows N] [--json OUT] [--keep DIR]

Exhaustive subset merge screen (MATCHING_GUIDE 3.3 "One reused function-scope variable per image home"): every
subset (two or more) of a member set is renamed into ONE function-scope variable, named after the subset's first
member, and fe'd: frame difference, slot-map difference (reusesweep.frame_slots) and rows.  Where imgmerge.py adds
slots one rename at a time and rolesplit.py --merge proves each move textually, this tries every combination of a
small set, so a merge that only pays together with another (or only without one) is found.  Nothing proves the
lifetimes disjoint: hand-check every kept variant (the compile only refuses undeclared names).

MEMBER  `name` = a function-scope variable (whole function), `name@LINE` = the block-local (or for-init variable)
        declared on that source line, renamed over its scope.  Members must be integer-like scalars declared alone
        or in a declarator list (`int a, b = 2;` is split around the member).  If the subset's first member is a
        block-local, `TYPE name;` is hoisted to the top of the function and every member's declaration becomes an
        assignment.
--image member sets from varset.collect: for each image frame slot, our named variables (no compiler temporaries)
        whose aligned accesses use it; slots with two or more members (at most --max-members, default 5).
--same  member sets of same-named block-locals declared two or more times (the hoist of a name the original
        declared once at function scope; none declared at the function's top level).
--from  every non-exact function of a feall report (lanes FE_PFX_BASE..+FE_JOBS-1, one function per lane), with
        --max-rows to skip giant functions.  Prints only the improving variants: `KEEP` = same frame as the image
        and fewer rows, `SLOT` = same frame, smaller slot difference and at most 10 more rows.
--keep  writes the KEEP/SLOT variants' whole units there (named <ADDR>_<subset>.cpp) to diff and apply by hand.
Screen only; confirm with `recover measure`.  Results 2026-11-25/26 (round 41): the tree passes found the six merges
of dfc4ed2904 and probe 0x0059F120 (energy+cost, 680 -> 652)."""
import sys, os, re, itertools, argparse, json, collections, multiprocessing
H = os.path.dirname(os.path.abspath(__file__))
T_ = os.path.dirname(H)
R = os.path.dirname(os.path.dirname(T_))
sys.path.insert(0, T_)
sys.path.insert(0, H)
os.chdir(R)
import fe
import reusesweep as rs
import imgmerge

TYPE = r'(?:const\s+)?(?:unsigned\s+|signed\s+)?(?:int|BOOL|uint\d+_t|int\d+_t|short|char|bool|long|DWORD|WORD|BYTE)'
DECL = re.compile(r'^(\s*)(for\s*\(\s*)?(%s)\s+([^;]*?);(.*)$' % TYPE)
DCL1 = re.compile(r'^\s*([A-Za-z_]\w*)\s*(?:=\s*(.*?))?\s*$')
SCR = R + '/build/recovery/fe/slotsub'


def split_top(s):
    out, d, cur = [], 0, ''
    for ch in s:
        if ch in '([{':
            d += 1
        elif ch in ')]}':
            d -= 1
        if ch == ',' and d == 0:
            out.append(cur)
            cur = ''
        else:
            cur += ch
    out.append(cur)
    return out


def code(s):
    return re.sub(r'"(\\.|[^"\\])*"|\'(\\.|[^\'\\])*\'|//.*', '', s)


class Fn:
    def __init__(self, text, addr):
        self.L = text.split('\n')
        L = self.L
        self.mk = next(i for i, l in enumerate(L) if l.startswith('// ORIGINAL: 0x%08X ' % addr))
        self.end = next((i for i in range(self.mk + 1, len(L)) if L[i].startswith('// ORIGINAL:')), len(L))
        # the body of the function the marker's symbol names (a marker may be followed by inline helpers)
        bs, be, _ = imgmerge.locate(text, '0x%08X' % addr)
        self.hdr = text.count('\n', 0, bs)       # the line of the body's opening brace
        self.close = text.count('\n', 0, be - 1)  # the line of its closing brace

    def decl(self, i, name):
        """declaration of `name` on line i -> (indent, for, type, declarators, tail, index) or None"""
        m = DECL.match(self.L[i])
        if not m:
            return None
        body = m.group(4)
        ds = split_top(body)
        for k, d in enumerate(ds):
            dm = DCL1.match(d)
            if dm and dm.group(1) == name:
                return m.group(1), m.group(2), m.group(3), ds, m.group(5), k
        return None

    def scope_end(self, i):
        """last line of the scope of a declaration on line i"""
        m = DECL.match(self.L[i])
        if m and m.group(2):     # for-init: the for statement
            d, opened = 0, False
            for j in range(i, self.close + 1):
                for ch in code(self.L[j]):
                    if ch == '{':
                        d += 1
                        opened = True
                    elif ch == '}':
                        d -= 1
                if opened and d <= 0:
                    return j
                if not opened and j > i and code(self.L[j]).rstrip().endswith(';'):
                    return j
            return self.close
        d = 0
        for j in range(i, self.close + 1):
            for ch in code(self.L[j]):
                if ch == '{':
                    d += 1
                elif ch == '}':
                    d -= 1
                    if d < 0:
                        return j
        return self.close

    def decls_of(self, name):
        return [i for i in range(self.hdr + 1, self.close) if self.decl(i, name)]

    def member(self, spec):
        """'name' or 'name@LINE' -> (name, decl line, scope lo, scope hi) or None"""
        if '@' in spec:
            n, l = spec.split('@')
            i = int(l) - 1
            if not self.decl(i, n):
                return None
            return n, i, i, self.scope_end(i)
        ds = [i for i in self.decls_of(spec) if re.match(r'^    \S', self.L[i])]
        if not ds:
            return None
        return spec, ds[0], self.hdr, self.close

    def build(self, sub):
        """sub = [(name, decl, lo, hi), ..] -> text with all renamed into sub[0]'s name, or None"""
        L = list(self.L)
        owner, odecl, olo, ohi = sub[0]
        hoist = olo != self.hdr
        ty = re.sub(r'const\s+', '', self.decl(odecl, owner)[2])
        moved = sub if hoist else sub[1:]
        # 1. declarations: every member's declarator leaves its list (an initializer becomes an assignment)
        by_line = collections.defaultdict(list)
        for n, dl, lo, hi in moved:
            by_line[dl].append(n)
        for dl, names in by_line.items():
            m = DECL.match(self.L[dl])
            ind, forp, t, body, tail = m.groups()
            ds = split_top(body)
            if forp:
                if len(ds) != 1 or len(names) != 1:
                    return None
                init = DCL1.match(ds[0]).group(2)
                if init is None:
                    return None
                c = comment_at(tail)    # the for header's test and step name the variable too
                tail = re.sub(r'(?<![.>:\w])%s\b' % re.escape(names[0]), owner, tail[:c]) + tail[c:]
                L[dl] = '%s%s%s = %s;%s' % (ind, forp, owner, init, tail)
                continue
            parts, keep = [], []
            for d in ds:
                dm = DCL1.match(d)
                if dm and dm.group(1) in names:
                    if keep and dm.group(2) is not None:
                        parts.append('%s %s;' % (t, ','.join(keep).strip()))
                        keep = []
                    if dm.group(2) is not None:
                        parts.append('%s = %s;' % (owner, dm.group(2)))
                else:
                    keep.append(d)
            if keep:
                parts.append('%s %s;' % (t, ','.join(keep).strip()))
            L[dl] = ind + ' '.join(parts) + tail if parts else ''
        # 2. references, in code only (comments keep their words)
        for n, dl, lo, hi in moved:
            skip = set(by_line)
            for j in self.decls_of(n):    # other declarations of n nested in this scope keep their own name
                if j != dl and lo <= j <= hi:
                    skip.update(range(j, self.scope_end(j) + 1))
            for j in range(lo, hi + 1):
                if j in skip:
                    continue
                c = comment_at(L[j])
                L[j] = re.sub(r'(?<![.>:\w])%s\b' % re.escape(n), owner, L[j][:c]) + L[j][c:]
        for dl in by_line:    # a declaration line's other code (initializers) may name another member
            m = DECL.match(self.L[dl])
            if m and m.group(2):
                c = comment_at(L[dl])
                for n, _, lo, hi in moved:
                    if lo <= dl <= hi and n not in by_line[dl]:
                        L[dl] = re.sub(r'(?<![.>:\w])%s\b' % re.escape(n), owner, L[dl][:c]) + L[dl][c:]
        if hoist:
            L[self.hdr] = L[self.hdr] + '\n    %s %s;' % (ty, owner)
        else:
            # a const owner is assigned now
            L[odecl] = re.sub(r'^(\s*)const\s+', r'\1', L[odecl])
        return '\n'.join(L)


def comment_at(s):
    """index of a `//` comment outside string and character literals (len(s) when none)"""
    q = None
    k = 0
    while k < len(s):
        ch = s[k]
        if q:
            if ch == '\\':
                k += 2
                continue
            if ch == q:
                q = None
        elif ch in '"\'':
            q = ch
        elif s.startswith('//', k):
            return k
        k += 1
    return len(s)


def evaluate(unit, path, addr, pfx):
    text = open(path, encoding='latin-1').read()
    c, err = fe.compile_unit(unit, path, pfx)
    if c is None:
        e = [l for l in (err or '').split('\n') if 'error' in l][:1]
        return dict(err=(e[0] if e else (err or '')[-200:]).strip()[-160:])
    try:
        r = fe.evaluate(c, text, addr)
    except Exception as ex:
        return dict(err=repr(ex)[:160])
    fd, sd, fo = rs.frame_slots(r)
    return dict(frame=fd, slot=sd, rows=r['diff'], ours=fo)


def image_sets(unit, addr, pfx, maxm):
    import varset
    d = varset.collect(unit, R + '/' + unit, addr, pfx)
    if d is None:
        return []
    fn = Fn(open(unit, encoding='latin-1').read(), addr)
    out = []
    for s, names in d['rev'].items():
        if s >= 0:
            continue
        ms = []
        for nm in names:
            if nm.startswith(('T', '$', 'tv')) and not re.match(r'^[A-Za-z_]\w*(#\d+)?$', nm):
                continue
            if re.match(r'^(T-0x|T0x|\$T|tv\d)', nm):
                continue
            base = nm.split('#')[0]
            if '#' not in nm:
                if fn.member(base):
                    ms.append(base)
                continue
            lines = [x[0] for x in d['sites'][(nm, s)]]
            if not lines:
                continue
            lo = min(lines) - 1
            for i in range(lo, fn.hdr, -1):
                if fn.decl(i, base):
                    ms.append('%s@%d' % (base, i + 1))
                    break
        ms = list(dict.fromkeys(ms))
        if len(ms) >= 2:
            out.append((s, ms[:maxm]))
    return out


def same_sets(unit, addr, maxm):
    fn = Fn(open(unit, encoding='latin-1').read(), addr)
    names = collections.defaultdict(list)
    for i in range(fn.hdr + 1, fn.close):
        m = DECL.match(fn.L[i])
        if not m:
            continue
        for d in split_top(m.group(4)):
            dm = DCL1.match(d)
            if dm:
                names[dm.group(1)].append(i)
    out = []
    for n, ls in names.items():
        if len(ls) < 2 or any(re.match(r'^    \S', fn.L[i]) for i in ls):
            continue
        out.append((n, ['%s@%d' % (n, i + 1) for i in ls[:maxm]]))
    return out


def run_sets(unit, addr, sets, pfx, keep, src=None):
    """sets [(label, [member spec..])] -> (base result, [(label, subset tag, result)])"""
    srcp = src or R + '/' + unit
    fn = Fn(open(srcp, encoding='latin-1').read(), addr)
    base = evaluate(unit, srcp, addr, pfx)
    os.makedirs(SCR, exist_ok=True)
    tmp = '%s/v%d.cpp' % (SCR, pfx)
    res = []
    for label, specs in sets:
        mem = [fn.member(s) for s in specs]
        bad = [s for s, m in zip(specs, mem) if m is None]
        if bad:
            res.append((label, '+'.join(bad), dict(err='no declaration for ' + ','.join(bad))))
        mem = [(s, m) for s, m in zip(specs, mem) if m is not None]
        for k in range(2, len(mem) + 1):
            for sub in itertools.combinations(mem, k):
                tag = '+'.join(s for s, _ in sub)
                t = fn.build([m for _, m in sub])
                if t is None:
                    res.append((label, tag, dict(err='unsupported declaration')))
                    continue
                open(tmp, 'w', encoding='latin-1').write(t)
                e = evaluate(unit, tmp, addr, pfx)
                e['mark'] = mark(base, e)
                if keep and e['mark']:
                    os.makedirs(keep, exist_ok=True)
                    open('%s/%08X_%s.cpp' % (keep, addr, re.sub(r'[^\w+@]', '_', tag)[:80]), 'w',
                         encoding='latin-1').write(t)
                res.append((label, tag, e))
    return base, res


def mark(base, e):
    if 'err' in e or 'err' in base or e['frame'] != 0:
        return ''
    if e['rows'] < base['rows']:
        return 'KEEP'
    if e['slot'] < base['slot'] and e['rows'] <= base['rows'] + 10:
        return 'SLOT'
    return ''


def fmt(e):
    if 'err' in e:
        return 'ERR ' + e['err']
    return 'frame %+d slot %d rows %d %s' % (e['frame'], e['slot'], e['rows'], e.get('mark', ''))


_Q = None


def _init(q):
    global _Q
    _Q = q.get()


def _one(job):
    unit, addr, mode, maxm, keep = job
    pfx = _Q
    try:
        sets = image_sets(unit, addr, pfx, maxm) if mode == 'image' else same_sets(unit, addr, maxm)
        sets = [('%s' % (hex(s) if isinstance(s, int) else s), ms) for s, ms in sets]
        if not sets:
            return unit, addr, None, []
        base, res = run_sets(unit, addr, sets, pfx, keep)
        return unit, addr, base, res
    except Exception as ex:
        return unit, addr, dict(err=repr(ex)[:200]), []


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit', nargs='?')
    ap.add_argument('addr', nargs='?')
    ap.add_argument('members', nargs='*')
    ap.add_argument('--src')
    ap.add_argument('--image', action='store_true')
    ap.add_argument('--same', action='store_true')
    ap.add_argument('--max-members', type=int, default=5)
    ap.add_argument('--from', dest='frm')
    ap.add_argument('--skip-addrs', default='')
    ap.add_argument('--skip-units', default='')
    ap.add_argument('--max-rows', type=int, default=10 ** 9)
    ap.add_argument('--json')
    ap.add_argument('--keep')
    a = ap.parse_args()
    pb = int(os.environ.get('FE_PFX_BASE', '21'))
    jobs = int(os.environ.get('FE_JOBS', '5'))
    keep = os.path.abspath(a.keep) if a.keep else None
    mode = 'image' if a.image else 'same'
    if a.frm:
        rep = json.load(open(a.frm))
        sa = set(int(x, 16) for x in a.skip_addrs.split(',') if x)
        su = set(u if u.startswith(('game/', 'libs/')) else 'game/' + u for u in a.skip_units.split(',') if u)
        work = [(e['unit'], int(e['addr'], 16), mode, a.max_members, keep) for e in rep
                if not e.get('exact') and not e.get('error') and int(e['addr'], 16) not in sa
                and e['unit'] not in su and e['diff'] <= a.max_rows]
        work.sort(key=lambda w: -[e['diff'] for e in rep if int(e['addr'], 16) == w[1]][0])
        q = multiprocessing.Manager().Queue()
        for k in range(jobs):
            q.put(pb + k)
        out = {}
        with multiprocessing.Pool(jobs, _init, (q,)) as pool:
            for unit, addr, base, res in pool.imap_unordered(_one, work):
                if base is None:
                    continue
                out['%08X' % addr] = dict(unit=unit, base=base, variants=[dict(set=l, subset=t, **e) for l, t, e in res])
                good = [(l, t, e) for l, t, e in res if e.get('mark')]
                print('%s %08X base %s  variants %d  errors %d' % (unit, addr, fmt(base), len(res),
                      sum('err' in e for _, _, e in res)), flush=True)
                for l, t, e in sorted(good, key=lambda x: x[2]['rows']):
                    print('    %-8s %-50s %s' % (l, t, fmt(e)), flush=True)
                if a.json:
                    json.dump(out, open(a.json, 'w'), indent=1)
        return
    unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    addr = int(a.addr, 16)
    if a.members:
        sets = [('args', a.members)]
    elif a.image:
        sets = [(hex(s), ms) for s, ms in image_sets(unit, addr, pb, a.max_members)]
    else:
        sets = same_sets(unit, addr, a.max_members)
    base, res = run_sets(unit, addr, sets, pb, keep, os.path.abspath(a.src) if a.src else None)
    print('BASE %s' % fmt(base))
    for l, t, e in res:
        print('  %-8s %-50s %s' % (l, t, fmt(e)))


if __name__ == '__main__':
    main()
