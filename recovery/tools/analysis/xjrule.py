#!/usr/bin/env python3
"""xjrule.py [--census RUNGS.json] [--rung 4] [unit ...] [--addr A[,A]] [--src ALT.cpp] [--json OUT]

Shared-tail host screen with the branch-optimiser rule that decides each host (BACKEND 9.2-9.4).

A shared tail is a code position reached by two or more jumps (jmp or jcc) on one side: a cross-jump
host (9.3a/9.3b), a return copy that other returns jump into, or a block 9.4 moved behind one of its
jumps.  For each such position in the image, the jumps that reach it are mapped to ours through fe's
instruction alignment.  When their targets in ours do not all land on the aligned copy of the image's
position, the two sides host the tail at different source sites: one line per site, with both hosts'
source lines (our /FAsc listing; `~L` = the image host's position named through the nearest aligned
row before it, because ours deleted that copy) and the rule that decides the host:

  INVERT   the image's host copy follows a `jcc` that jumps over it, while ours turns the aligned `jcc`
           into a jump straight to our host: 9.2's inversion retry ran on ours (after a 9.3a merge left a
           bare `jmp`), so 9.4 gave the moved block to the next remaining `jmp` (air_power).  Look for what
           keeps a real instruction between that `jmp` and its label in the image (a register move on the
           other path), or for a spelling where the exit is not merged by 9.3a at that point.
  LIST     both hosts are whole blocks entered by `jmp` (nothing falls into them): 9.3b took the head of
           the label's reference list as B.  The list is ascending layout order, except that retargeted
           jumps are prepended (9.3c).  To make the image's copy host: end it with `goto` to a second label
           at the join (one that is not the break/first label there), or turn the copy ours hosts into a
           retargeted one (base_build: robotic case `goto L_4fef49`).
  FALL     one of the hosts is entered by fall-through: 9.3a keeps the fall-through copy, so the hosts
           differ because a different copy falls into the join: arm order, or which arm is the last
           statement before the join.
  JCC      only conditional jumps reach the tail on both sides: a jcc threading/hoist difference (9.2).
Screen only (registers or misalignment can fake a site): read each with fe.py --all and confirm a change
with `recover measure`.  Default input: every rung-4 function of the census's rungs.json."""
import sys, os, re, json, argparse, collections
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(H))
sys.path.insert(0, H)
import fe
import tailscan as TS

CENSUS = '/home/fran6co/code/OpenSMACX/.opensmacx/salvage/2026-12-02/census/rungs/rungs.json'


def is_jmp(t):
    return t.startswith('jmp')


def is_jcc(t):
    return t.startswith('j') and not t.startswith('jmp')


def is_term(t):
    return t.startswith('jmp') or t.startswith('ret')


def sites(unit, addr, text, c, cod):
    r = fe.evaluate(c, text, addr)
    if 'error' in r:
        return r.get('sym', '?'), None, []
    sym = r['sym']
    _, lo, hi = fe.ident(text, addr)
    s = c.function(sym)
    sec = c.sections[s.section - 1]
    C = fe.dis(sec.data, 0, sec.relocations, selfsec=s.section, syms=c.symbols)
    O = fe.imgdis(lo, hi)
    src = TS.lines_of(cod, sym, os.path.basename(unit).lower())
    i2o, o2i = {}, {}          # aligned rows, differing rows included (a register difference keeps the position)
    for k, o, c_ in r['rows']:
        if o and c_:
            i2o[o[0]] = c_[0]
            o2i[c_[0]] = o[0]
    ioffs = sorted(i2o)
    coffs = sorted(o2i)
    Oi = {x[0]: i for i, x in enumerate(O)}
    Ci = {x[0]: i for i, x in enumerate(C)}

    def oline(off):
        return src.get(off, '?')

    def iline(off):
        import bisect
        j = bisect.bisect_right(ioffs, off) - 1
        if j < 0:
            return '~?'
        a = ioffs[j]
        return (oline(i2o[a]) if a == off else '~' + oline(i2o[a]))

    def refs(I):
        d = collections.defaultdict(list)
        for x in I:
            if x[3] is not None:
                d[x[3]].append(x)
        return d
    ri, rc = refs(O), refs(C)

    def entered(I, idx, t):
        """'fall' if the tuple before t falls into it, else 'jump'"""
        i = idx.get(t)
        if i is None or i == 0:
            return 'jump'
        return 'jump' if is_term(I[i - 1][1]) else 'fall'

    def over(I, idx, t):
        """the jcc just before position t jumps past the block starting at t (a skipped copy) -> the real
        instructions between the block's end and the jcc's target (they block 9.2's inversion), or None"""
        i = idx.get(t)
        if i is None or i == 0 or not is_jcc(I[i - 1][1]):
            return None
        j = i
        while j < len(I) and not is_term(I[j][1]):
            j += 1
        for k in range(j + 1, min(j + 5, len(I))):
            if I[i - 1][3] == I[k][0]:
                return [x[1] for x in I[j + 1:k]]
        return None

    def blines(I, idx, t, line):
        """distinct source lines of the block at t up to its terminator"""
        i = idx.get(t)
        ls = []
        while i is not None and i < len(I):
            l = line(I[i][0])
            if l not in ls:
                ls.append(l)
            if is_term(I[i][1]):
                break
            i += 1
        return ','.join(ls[:4])
    out = []
    seen = set()
    for X, srcs in sorted(ri.items()):
        if len(srcs) < 2:
            continue
        Xo = i2o.get(X)
        tg = collections.Counter()
        mapped = 0
        for x in srcs:
            so = i2o.get(x[0])
            if so is None or so not in Ci:
                continue
            t = C[Ci[so]][3]
            if t is None:      # our counterpart is not a jump: the image jumps where ours falls/inlines
                continue
            mapped += 1
            tg[t] += 1
        if mapped < 2:
            continue
        Y, n = tg.most_common(1)[0]
        if Xo is not None and Y == Xo:
            continue
        if Xo is not None and tg.get(Xo, 0) >= n:
            continue
        Yi = o2i.get(Y)
        if Yi is None:             # ours' copy has no image row (the image deleted it): name it by the row before
            import bisect
            j = bisect.bisect_right(coffs, Y) - 1
            Yi = o2i[coffs[j]] if j >= 0 else None
        if Yi is None or abs(Yi - X) <= 8:   # ours' host must sit at another image position (else misalignment)
            continue
        # the image host and ours host must hold the same code (first instruction text)
        if X in Oi and Y in Ci and O[Oi[X]][1].split()[0] != C[Ci[Y]][1].split()[0]:
            continue
        key = (Y, oline(Y))
        if key in seen:
            continue
        seen.add(key)
        kinds_i = {('jmp' if is_jmp(x[1]) else 'jcc') for x in srcs}
        kinds_o = {('jmp' if is_jmp(x[1]) else 'jcc') for x in rc.get(Y, [])}
        ei, eo = entered(O, Oi, X), entered(C, Ci, Y)
        # INVERT: image host is a skipped copy behind a jcc; ours' aligned jcc goes straight to Y
        rule = None
        why = ''
        i = Oi.get(X)
        sk = over(O, Oi, X)
        if sk is not None and i is not None:
            jo = i2o.get(O[i - 1][0])
            if jo is not None and jo in Ci and C[Ci[jo]][3] == Y:
                rule = 'INVERT'
                why = 'image jcc skips: ' + '; '.join(sk) if sk else 'image jcc not inverted'
        if rule is None:
            if 'fall' in (ei, eo):
                rule = 'FALL'
            elif is_term(O[Oi[X] - 1][1]) if X in Oi and Oi[X] else False:
                rule = 'LIST'      # a whole block on both sides: 9.3b chose the host (jccs only point into it)
            else:
                rule = 'JCC'
        out.append(dict(rule=rule, why=why, img=lo + X, img_line=blines(O, Oi, X, iline), ours=Y,
                        ours_line=blines(C, Ci, Y, oline),
                        ours_at_img=('%x' % (lo + Yi)) if Yi is not None else '-', n_img=len(srcs),
                        n_ours=len(rc.get(Y, [])), enter='%s/%s' % (ei, eo),
                        jumps='%s/%s' % ('+'.join(sorted(kinds_i)), '+'.join(sorted(kinds_o)) or '-'),
                        code=O[Oi[X]][1] if X in Oi else '?'))
    return sym, r['diff'], out


def run_unit(unit, addrs, src, pfx):
    text = open(src, encoding='latin-1').read()
    c, cod = TS.compile_listing(unit, src, pfx)
    if c is None:
        return [(unit, a, '?', None, 'COMPILE FAIL') for a in addrs]
    res = []
    for a in addrs:
        try:
            sym, diff, s = sites(unit, a, text, c, cod)
            res.append((unit, a, sym, diff, s))
        except Exception as e:
            res.append((unit, a, '?', None, 'error %s' % e))
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('units', nargs='*')
    ap.add_argument('--census', default=CENSUS)
    ap.add_argument('--rung', type=int, default=4, help='0: every rung')
    ap.add_argument('--addr')
    ap.add_argument('--src')
    ap.add_argument('--json')
    a = ap.parse_args()
    work = collections.OrderedDict()
    if a.addr:
        u = a.units[0] if a.units[0].startswith(('game/', 'libs/')) else 'game/' + a.units[0]
        work[u] = [int(x, 16) for x in a.addr.split(',')]
    else:
        for x in json.load(open(a.census)):
            if x.get('rung') is None or (a.rung and x.get('rung') != a.rung):
                continue
            if a.units and x['unit'] not in a.units and x['unit'][4:] not in a.units:
                continue
            work.setdefault(x['unit'], []).append(int(x['addr'], 16))
    jobs = int(os.environ.get('FE_JOBS', '5'))
    base = int(os.environ.get('FE_PFX_BASE', '10'))
    fe.compile_cmd(next(iter(work)))
    items = list(work.items())

    def lane(k):
        r = []
        for i in range(k, len(items), jobs):
            u, ad = items[i]
            src = os.path.abspath(a.src) if a.src else fe.R + '/' + u
            r += run_unit(u, ad, src, str(base + k))
        return r
    allr = []
    with ThreadPoolExecutor(min(jobs, len(items))) as ex:
        for o in ex.map(lane, range(min(jobs, len(items)))):
            allr += o
    allr.sort(key=lambda x: -(x[3] or 0))
    tot = collections.Counter()
    for unit, addr, sym, diff, s in allr:
        if isinstance(s, str):
            print('%08X %s %s' % (addr, unit, s))
            continue
        if not s:
            continue
        print('%08X %-22s %-34s diff=%s sites=%d' % (addr, unit[4:], sym[:34], diff, len(s)))
        for x in s:
            tot[x['rule']] += 1
            print('   %-6s img %x %-8s (%d jumps) <- ours host %x %-7s (%d jumps, img copy %s) enter %s jumps %s  %s' % (
                x['rule'], x['img'], x['img_line'], x['n_img'], x['ours'], x['ours_line'], x['n_ours'],
                x['ours_at_img'], x['enter'], x['jumps'], x['code']))
            if x['why']:
                print('          ' + x['why'])
    print('sites', sum(tot.values()), ' '.join('%s=%d' % kv for kv in sorted(tot.items())))
    if a.json:
        json.dump([dict(unit=u, addr='%08X' % ad, sym=sy, diff=d, sites=s) for u, ad, sy, d, s in allr
                   if isinstance(s, list) and s], open(a.json, 'w'), indent=0)


if __name__ == '__main__':
    main()
