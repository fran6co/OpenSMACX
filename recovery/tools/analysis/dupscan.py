#!/usr/bin/env python3
"""dupscan.py <unit> <0xADDR[,..]> [--src ALT.cpp] [--pfx N] [--list]
       dupscan.py --tree [unit ...] [--from FEALL.json] [--json OUT] [--all]
Written-twice tail screen (MATCHING_GUIDE 3.2 S1 "merged-duplicate step", NetWin::draw_factions 0x0047FED0).

VC6 flushes pending cdecl argument pops before a join it builds itself: each arm that reaches the
join `jmp`s there after its own `add esp,N`, and the join starts with nothing pending.  A cross-jump
made after allocation (two identical statement copies, one per arm) has no such flush: the jumping
arm leaves its pops pending and lands inside the other arm's copy, and the copy's single
`add esp,N` pops the calls of both arms.  So a jump target T whose fallthrough code reaches a flush
that pops more than the cdecl calls after T pushed (a DEFERRED target) is a tail the original wrote
in both arms:

  IMG-XJ    the image has a deferred target and ours none there: the original wrote the tail (from T
            up to the flush, the statement range printed) in both arms; ours writes it once after
            the join.  Write it in each arm.  If the copies do not merge, the arms' allocation differs
            (the removed copy still stepped the scratch cursor): respell the arm's temporaries/labels
            until both copies allocate identically (draw_factions: label_text + the direct table read).
  OURS-XJ   the reverse: ours cross-jumps a written-twice tail the image keeps as one join: write the
            tail once after the join (or keep the copies from merging).

A deferred pop is computed from callee conventions: ours through the relocation names (mangled
conventions), the image through the ORIGINAL markers of the whole tree (`call [IAT]`, virtual and
unknown callees count as callee-pops, so the deferral is a lower bound).  Each candidate also
lists the cursorsim.py flags (image-only `+k`, the hidden step of the removed copy) within the
window.  --all also reports functions where both sides agree.  Screen only; confirm with fe.py."""
import sys, os, re, json, argparse, glob
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
import fe
import tailscan as ts
import cursorsim as cs

_CONV = None


def conv_of_mangled(n):
    """'c' caller pops, 'p' callee pops, None unknown"""
    if n.startswith('?'):
        if n.startswith('??_') and n[3:4] in ('E', 'G'):   # vector/scalar deleting destructors: thiscall
            return 'p'
        i = n.find('@@')
        if i < 0:
            return None
        k = n[i + 2:]
        if k.startswith('$$F'):
            k = k[3:]
        if not k:
            return None
        if k[0] == 'Y':
            c = k[1:2]
        elif k[0] in 'CDKLST':        # static member
            c = k[1:2]
        elif k[0] in 'ABEFIJMNQRUV':  # member with this qualifier
            c = k[2:3]
        else:
            return None
        return {'A': 'c', 'B': 'c', 'E': 'p', 'F': 'p', 'G': 'p', 'H': 'p', 'I': 'p', 'J': 'p'}.get(c)
    if re.search(r'@\d+$', n):
        return 'p'
    if n.startswith('_'):
        return 'c'
    return None


def conv_table():
    global _CONV
    if _CONV is None:
        _CONV = {}
        for p in [q for d in ('/game/', '/libs/') for q in glob.glob(fe.R + d + '**/*.cpp', recursive=True)] + [q for d in ('/game/', '/libs/') for q in glob.glob(fe.R + d + '**/*.c', recursive=True)]:
            try:
                t = open(p, encoding='latin-1').read()
            except OSError:
                continue
            for m in re.finditer(r'// ORIGINAL: 0x([0-9A-F]{8}) (\S+)', t):
                cv = conv_of_mangled(m.group(2))
                if cv:
                    _CONV[int(m.group(1), 16)] = cv
    return _CONV


def callee_conv(txt, ours):
    m = re.match(r'call (.*)$', txt)
    op = m.group(1).strip()
    if '[' in op:            # IAT import, virtual call or function-pointer slot
        if ours:
            mm = re.search(r'__imp_(_?\w+(?:@\d+)?)', op)
            if mm:
                n = mm.group(1)
                return 'p' if re.search(r'@\d+$', n) else 'c'
        if re.search(r'\[e[bs]p\s*[+-]', op):
            return 'c'       # pointer held in a local: assume cdecl
        return 'p'
    if re.fullmatch(r'e[a-z]x|e[sd]i', op):
        return 'c'           # function pointer: assume cdecl
    if ours:
        return conv_of_mangled(op) or 'c'
    try:
        return conv_table().get(int(op, 16), 'c')
    except ValueError:
        return 'c'


def flush_of(I, n):
    """bytes popped by I[n] (an `add esp, N` or a run start of `pop ecx` right after a call) or 0"""
    t = I[n][1]
    m = re.match(r'add esp, (0x[0-9a-f]+|\d+)$', t)
    if m:
        return int(m.group(1), 0)
    if t == 'pop ecx' and n > 0 and I[n - 1][1].startswith('call'):
        k = n
        while k < len(I) and I[k][1] == 'pop ecx':
            k += 1
        return 4 * (k - n)
    return 0


def deferred_targets(I, ours):
    """[(target_idx, flush_idx, deferred_bytes, [jumper idx])] for every local jump target whose
    straight-line code reaches a flush popping more than the cdecl calls after the target pushed"""
    idx = {x[0]: i for i, x in enumerate(I)}
    jumpers = {}
    for i, x in enumerate(I):
        if x[3] is not None and x[3] in idx and not x[1].startswith('call'):
            jumpers.setdefault(idx[x[3]], []).append(i)
    out = []
    for t, js in sorted(jumpers.items()):
        if t == 0:
            continue
        pend = grp = 0
        for n in range(t, min(len(I), t + 80)):
            tx = I[n][1]
            f = flush_of(I, n)
            if f:
                if f > pend:
                    out.append((t, n, f - pend, js))
                break
            if tx.startswith('push'):
                grp += 4
            elif tx.startswith('call'):
                if callee_conv(tx, ours) == 'c':
                    pend += grp
                grp = 0
            elif tx.startswith(('j', 'ret', 'loop')) or re.match(r'(sub|add|lea|mov) esp', tx):
                break
    return out


def split_flushes(rows, O, C):
    """flushes one side makes at a join (`add esp,N` right before a jump target or a `jmp`) that the
    other side lacks, where the other side's next flush pops this flush plus this side's next one:
    -> [(side, this_idx, f, next_this_idx, next_this, other_idx, other_bytes)]"""
    sides = ((1, O, C, 2), (2, C, O, 1))
    out = []
    for si, I, J, so in sides:
        idx = {x[0]: i for i, x in enumerate(I)}
        jdx = {x[0]: i for i, x in enumerate(J)}
        tg = {x[3] for x in I if x[3] is not None and not x[1].startswith('call')}
        for n, row in enumerate(rows):
            x, y = row[si], row[so]
            if x is None or row[0] == '  ':
                continue
            i = idx[x[0]]
            f = flush_of(I, i)
            if not f:
                continue
            if y is not None and flush_of(J, jdx[y[0]]) == f:
                continue
            e = i + (f // 4 if I[i][1] == 'pop ecx' else 1)
            if e >= len(I):
                continue
            jn = I[e][0] in tg or I[e][1].startswith('jmp')
            # this side's next flush, the other side's next flush after the aligned position
            nt = next((k for k in range(e, min(len(I), e + 60)) if flush_of(I, k)
                       and not (I[k][1] == 'pop ecx' and I[k - 1][1] == 'pop ecx')), None)
            no = None
            for m in range(n, min(len(rows), n + 80)):
                z = rows[m][so]
                if z is not None and flush_of(J, jdx[z[0]]):
                    no = jdx[z[0]]
                    break
            if nt is None or no is None:
                continue
            if flush_of(J, no) == f + flush_of(I, nt):
                out.append(('img' if si == 1 else 'ours', i, f, nt, flush_of(I, nt), no, flush_of(J, no), jn))
    return out


def scan(unit, addr, text, c, cod, listing=False, every=False):
    r = fe.evaluate(c, text, addr)
    if 'error' in r:
        return ['DS %08X %s' % (addr, r['error'])], None
    sym = r['sym']
    _, lo, hi = fe.ident(text, addr)
    s = c.function(sym)
    sec = c.sections[s.section - 1]
    Cs = fe.dis(sec.data, 0, sec.relocations, selfsec=s.section, syms=c.symbols)
    Os = fe.imgdis(lo, hi)
    C = ts.named(sec.data, 0, sec.relocations, c.symbols, Cs)
    O = ts.image_named(lo, hi, Os)
    src = ts.lines_of(cod, sym, os.path.basename(unit).lower())
    i2o, o2i = {}, {}
    for k_, o, c_ in r['rows']:
        if k_ != '!!' and o and c_:
            i2o[o[0]] = c_[0]
            o2i[c_[0]] = o[0]
    isort = sorted(i2o)

    def iline(off):
        best = None
        for io in isort:
            if io <= off:
                best = io
            else:
                break
        return ('~' + src.get(i2o[best], '?')) if best is not None else '~?'

    def lines(I, a, e, ours):
        ls = []
        for x in I[a:e + 1]:
            l = src.get(x[0], '?') if ours else iline(x[0])
            if l not in ls:
                ls.append(l)
        return ','.join(ls[:6]) + (',..' if len(ls) > 6 else '')

    DI = deferred_targets(O, False)
    DC = deferred_targets(C, True)
    # pair by alignment: row number of each target in fe's rows; a pair lies within 6 rows
    rowi, rowc = {}, {}
    for n, row in enumerate(r['rows']):
        if row[1] is not None:
            rowi[row[1][0]] = n
        if row[2] is not None:
            rowc[row[2][0]] = n
    cmatched = set()
    out = []
    cflags = cursor_flags(r)
    for t, f, d, js in DI:
        ri = rowi.get(O[t][0], -99)
        hit = None
        for k, (t2, f2, d2, js2) in enumerate(DC):
            if k not in cmatched and (abs(rowc.get(C[t2][0], 1 << 30) - ri) <= 12 or (
                    d2 == d and iline(O[t][0])[1:] == src.get(C[t2][0], '?'))):
                hit = k
                break
        if hit is not None:
            cmatched.add(hit)
            if every:
                out.append('  agree   img @%x deferred %d' % (lo + O[t][0], d))
            continue
        out.append('  IMG-XJ  @%x..%x deferred %d (flush %s) tail %s; jumpers %s%s' % (
            lo + O[t][0], lo + O[f][0], d, O[f][1], lines(O, t, f, False),
            ','.join('@%x %s %s' % (lo + O[j][0], O[j][1].split()[0], iline(O[j][0])) for j in js),
            near_flags(cflags, O[t][0] - 64, O[f][0], lo)))
        if listing:
            for x in O[max(0, t - 6):f + 1]:
                out.append('        %x %s%s' % (lo + x[0], '>' if x is O[t] else ' ', x[1]))
    for k, (t, f, d, js) in enumerate(DC):
        if k in cmatched:
            continue
        out.append('  OURS-XJ @%x..%x deferred %d (flush %s) tail %s; jumpers %s' % (
            C[t][0], C[f][0], d, C[f][1], lines(C, t, f, True),
            ','.join('@%x %s %s' % (C[j][0], C[j][1].split()[0], src.get(C[j][0], '?')) for j in js)))
        if listing:
            for x in C[max(0, t - 6):f + 1]:
                out.append('        %x %s%s' % (x[0], '>' if x is C[t] else ' ', x[1]))
    for side, i, f, nt, fn, no, fo, jn in split_flushes(r['rows'], O, C):
        ours = side == 'ours'
        I, J = (C, O) if ours else (O, C)
        org, jorg = (0, lo) if ours else (lo, 0)
        out.append('  %s @%x flush %d %s, next flush %d @%x; other side merges %d @%x; tail %s' % (
            'IMG-MERGED ' if ours else 'OURS-MERGED', org + I[i][0], f,
            'at a join' if jn else 'mid-run (a cross-jumped join?)', fn, org + I[nt][0], fo, jorg + J[no][0],
            lines(I, i + 1, nt, ours)))
        if listing:
            for x in I[max(0, i - 6):nt + 1]:
                out.append('        %x %s%s' % (org + x[0], '>' if x is I[i] else ' ', x[1]))
    nx = sum(1 for l in out if l.startswith(('  IMG', '  OURS')))
    head = 'DS %08X %-40s diff=%d img-deferred=%d ours-deferred=%d cand=%d' % (
        addr, sym[:40], r['diff'], len(DI), len(DC), nx)
    return [head] + out, dict(addr='%08X' % addr, sym=sym, diff=r['diff'], img=len(DI), ours=len(DC), cand=nx,
                              exact=r['exact'])


def cursor_flags(r):
    try:
        I, IA, O, OA, RI, RO = cs.split_rows(r)
        _, si = cs.simulate(I)
        _, so = cs.simulate(O)
    except Exception:
        return []
    fo = {RO[x['i']]: x for x in so}
    res = []
    for x in si:
        if x['step']:
            y = fo.get(RI[x['i']])
            if not (y and y['step']):
                res.append((IA[x['i']], x['step']))
    return res


def near_flags(fl, a, b, lo=0):
    k = ['@%x+%d' % (lo + q, s) for q, s in fl if a <= q <= b]
    return ('; img-only cursor ' + ','.join(k)) if k else ''


def run_unit(unit, addrs, src, pfx, listing, every):
    text = open(src, encoding='latin-1').read()
    c, cod = ts.compile_listing(unit, src, pfx)
    if c is None:
        return [(['COMPILE FAIL ' + unit], None)]
    res = []
    for a in addrs:
        try:
            res.append(scan(unit, a, text, c, cod, listing, every))
        except Exception as e:
            res.append((['DS %08X error %s' % (a, e)], None))
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit', nargs='?')
    ap.add_argument('addr', nargs='?')
    ap.add_argument('--tree', nargs='*')
    ap.add_argument('--from', dest='frm')
    ap.add_argument('--src')
    ap.add_argument('--pfx', default=os.environ.get('FE_PFX_BASE', '21'))
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--all', action='store_true', help='also exact functions / agreeing targets')
    ap.add_argument('--json')
    a = ap.parse_args()
    conv_table()
    if a.tree is not None:
        work = {}
        for x in json.load(open(a.frm or fe.R + '/build/recovery/fe/appb2-base.json')):
            if a.all or not x.get('exact'):
                work.setdefault(x['unit'], []).append(int(x['addr'], 16))
        if a.tree:
            work = {u: v for u, v in work.items() if u in a.tree or os.path.basename(u) in a.tree}
        work = sorted(work.items())
        jobs = int(os.environ.get('FE_JOBS', '5'))
        fe.compile_cmd(work[0][0])
        base = int(a.pfx)

        def lane(k):
            r = []
            for i in range(k, len(work), jobs):
                u, ad = work[i]
                for lines, row in run_unit(u, ad, fe.R + '/' + u, str(base + k), False, False):
                    if row and (row['cand'] or a.all):
                        row['unit'] = u
                        r.append((lines, row))
            return r
        allr = []
        with ThreadPoolExecutor(jobs) as ex:
            for o in ex.map(lane, range(jobs)):
                allr += o
        allr.sort(key=lambda x: (x[1]['unit'], x[1]['addr']))
        for lines, row in allr:
            if row['cand']:
                print(row['unit'][4:], '\n'.join(lines))
        print('functions with a candidate', sum(1 for _, x in allr if x['cand']),
              'IMG-XJ', sum(sum(1 for l in L if l.startswith('  IMG')) for L, _ in allr),
              'OURS-XJ', sum(sum(1 for l in L if l.startswith('  OURS')) for L, _ in allr))
        if a.all:
            ex_ = [x for _, x in allr if x['exact']]
            print('exact functions %d: image deferred targets %d, ours %d, disagreeing %d' % (
                len(ex_), sum(x['img'] for x in ex_), sum(x['ours'] for x in ex_), sum(1 for x in ex_ if x['cand'])))
        if a.json:
            json.dump([dict(x, lines=L) for L, x in allr], open(a.json, 'w'), indent=0)
        return
    unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    src = os.path.abspath(a.src) if a.src else fe.R + '/' + unit
    text = open(src, encoding='latin-1').read()
    addrs = ts.markers(text) if a.addr is None else [int(x, 16) for x in a.addr.split(',')]
    for lines, _ in run_unit(unit, addrs, src, a.pfx, a.list, a.all):
        print('\n'.join(lines))


if __name__ == '__main__':
    main()
