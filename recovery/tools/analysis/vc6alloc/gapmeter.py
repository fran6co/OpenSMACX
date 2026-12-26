#!/usr/bin/env python3
"""gapmeter.py UNIT 0xADDR [--src ALT] [--dispute N | --slots A,B | --reg NAME=REG] [--expr EXPR] [--k 1,2,3,4,6,8]
              [--depth 0,1] [--hidden NAME,..] [--no-probe] [--json OUT]
Hidden weight gap of a disputed allocation pair, measured in OUR compile (the compiler is the model).

The v1 model (apply.py) orders units from listing references.  When it reproduces the image from the image's
listing but not ours from ours, our source carries references that leave no instruction (tail copies merged
after allocation, gotos, dead or CSE'd reads).  Instead of predicting their weight this tool measures it:

 1. base: our unit compiled with /FAsc, the image/ours units matched (apply.analyse_fn) and the disputes listed:
    image serves LEAD before LAG, ours the other way.
 2. probes (scratch copies only): K extra real references of LEAD's expression after one statement line
    (`{ extern int __gm_sinkJ; __gm_sinkJ = (int)(EXPR); }`, one global per copy), one site per basic block of
    LEAD's live range in our listing, at the requested loop depths.  Each copy is recompiled; the pair is FLIPPED
    when LEAD's matched unit takes the image's register (callee-saved mode), when the two slots' offset order
    becomes the image's (`--slots A,B`: A must sit nearer ebp than B), or when NAME's unit takes REG (`--reg`).
    The smallest K that flips in a block is the gap there in reference units; min over depth-0 blocks and depth-1
    blocks are the summary (`gap0`, `gap1`).  `rows` = fe rows with the sink stores removed, `cs` = differing rows
    naming esi/edi/ebx/ebp, `cdis` = matched units whose register differs from the image's.
 3. hidden references (no compile needed): for each name (LEAD, LAG, --hidden), source tokens per line of the
    function against the listing's references attributed to that line (instructions of the name's unit, or
    `_name$` frame operands).  A line whose source names the variable but whose listing does not is where weight
    hides: `nocode` (the statement left no instruction: a tail copy merged into `L<n>` when an identical statement
    exists, else dead/eliminated), `fewer` (a read reused from a register or CSE'd).

Screen only (MATCHING_GUIDE 2.7 "Measuring a margin"): the sink is not a source change.  Translate a gap into a
natural spelling (tail per arm or shared, a named local or an in-place read, a statement across a merge point, a
variable split or reused) and confirm with fe / recover measure.
Lanes: FE_PFX_BASE .. FE_PFX_BASE+FE_JOBS-1."""
import sys, os, re, json, math, argparse, collections, tempfile
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
A = os.path.dirname(H)
sys.path.insert(0, H)
sys.path.insert(0, A)
sys.path.insert(0, os.path.dirname(A))
import fe
import regprio
from regprio import func_source, strip_code
import corpus as CO
import features
import model
import apply as AP

CSR = re.compile(r'\b(esi|edi|ebx|ebp|si|di|bx|bl|bh)\b')
SINK = '__gm_sink'


def build(unit, text, addr, pfx, path):
    """compile TEXT as UNIT -> (f dict as corpus.py stores it, coff, raw listing) or (None, err, None)"""
    open(path, 'w', encoding='latin-1').write(text)
    c, cod, err = CO.compile_both(unit, path, pfx)
    if c is None:
        return None, err, None
    r = fe.evaluate(c, text, addr)
    if 'error' in r:
        return None, r['error'], None
    items = CO.cod_items(cod, r['sym']) if cod else None
    F = regprio.Func(items) if items else None
    f = dict(sym=r['sym'], exact=r['exact'], diff=r['diff'], lo=r['lo'], rows=r['rows'],
             cod=(F.ins, dict(F.labels), {k: list(v) for k, v in F.tables.items()}) if F else None)
    return f, c, cod


def sinkless(c, text, addr):
    """regflip.evaluate: fe rows / callee-saved rows with every sink-store instruction removed from our side"""
    sym, lo, hi = fe.ident(text, addr)
    O = fe.imgdis(lo, hi)
    s = c.function(sym)
    sec = c.sections[s.section - 1]
    C = fe.dis(sec.data, 0, sec.relocations, selfsec=s.section, syms=c.symbols)
    sink = set()
    for r in sec.relocations:
        sy = c.symbols.get(r[1])
        if sy is not None and SINK in sy.name:
            sink.add(r[0])
    C = [x for x in C if not any(x[0] <= o < x[0] + x[2] for o in sink)]
    Aa = [x[1] for x in O]
    B = [x[1] for x in C]
    nd = cs = 0
    for t, i1, i2, j1, j2 in fe.align(Aa, B):
        if t != 'equal':
            nd += max(i2 - i1, j2 - j1)
            cs += sum(1 for x in Aa[i1:i2] + B[j1:j2] if CSR.search(x.replace('ebp +', '').replace('ebp -', '')))
    return nd, cs


def frame_offsets(cod, sym):
    """`_name$ = -8` symbol lines of SYM's listing -> {name: offset}"""
    i = cod.find(sym + ' PROC')
    if i < 0:
        return {}
    j = max(cod.rfind(' ENDP', 0, i), cod.rfind('SEGMENT', 0, i), 0)
    out = {}
    for m in re.finditer(r'(?m)^_(\w+?)\$(\d*) = (-?\d+)\s*$', cod[j:i]):
        out[m.group(1) + ('$' + m.group(2) if m.group(2) else '')] = int(m.group(3))
    return out


def analyse(f, P):
    fi = features.analyse(f, 'image')
    fo = features.analyse(f, 'ours')
    if not fi or not fo:
        return None, None, None
    model.simulate(fi, P)
    model.simulate(fo, P)
    m = AP.match_units(fi, fo, f['rows'])
    return fi, fo, m


def cdis(fi, fo, m):
    return sum(1 for p, q in m.items() if not fi['units'][p]['fixed'] and fi['units'][p]['reg'] != fo['units'][q]['reg'])


# ------------------------------------------------------------------------------------------------ hidden refs
def src_lines(text, addr):
    first, fl = func_source(text, addr)
    return first, fl


def norm_stmt(s):
    return ' '.join(strip_code(s).split())


def stmt_groups(fl, first):
    """statements of the function body as (first line, last line, normalised text): continuation lines join the
    statement they continue (a group ends at ';', '{', '}' or a label colon)"""
    out = []
    cur = []
    for k, l in enumerate(fl[1:], 1):
        c = strip_code(l).strip()
        if not c:
            continue
        cur.append(first + k)
        if c.endswith((';', '{', '}', ':')) or c.startswith('#'):
            out.append((cur[0], cur[-1], ' '.join(norm_stmt(fl[x - first]) for x in cur)))
            cur = []
    if cur:
        out.append((cur[0], cur[-1], ' '.join(norm_stmt(fl[x - first]) for x in cur)))
    return out


def hidden(text, addr, f, fo, names, unit_of):
    """per name: statements where the source names it more often than the listing attributes references to it
    (instructions of the name's units or its `_name$` frame operand, each instruction once)"""
    first, fl = src_lines(text, addr)
    ins, labels, tables = f['cod']
    oidx = {off: j for j, off in enumerate(fo['offs'])}
    groups = stmt_groups(fl, first)
    g_of = {}
    for gi, (a, b, t) in enumerate(groups):
        for ln in range(a, b + 1):
            g_of[ln] = gi
    coded = collections.Counter()
    for off, ln, tx in ins:
        if ln in g_of:
            coded[g_of[ln]] += 1
    twin = collections.defaultdict(list)
    for gi, (a, b, t) in enumerate(groups):
        if t.endswith(';'):
            twin[t].append(gi)
    out = {}
    for name in names:
        qs = unit_of.get(name, [])
        refi = set()
        for q in qs:
            refi.update(fo['units'][q]['refs'])
        pat = re.compile(r'_%s\$\d*\[' % re.escape(name))
        lst = collections.Counter()
        for off, ln, tx in ins:
            if ln in g_of and ((oidx.get(off) in refi) or pat.search(tx)):
                lst[g_of[ln]] += 1
        tok = re.compile(r'(?<![\w.>])%s\b' % re.escape(name)) if name != 'this' else re.compile(r'\bthis\b')
        rows = []
        tot_s = tot_l = 0
        for gi, (a, b, t) in enumerate(groups):
            ns = len(tok.findall(t))
            nl = lst.get(gi, 0)
            tot_s += ns
            tot_l += nl
            if ns > nl:
                if not coded.get(gi):
                    tw = [x for x in twin.get(t, ()) if x != gi and coded.get(x)]
                    cls, note = ('nocode', 'tail copy merged into L%d' % groups[tw[0]][0]) if tw else ('nocode', 'no instruction')
                else:
                    cls, note = 'fewer', ''
                rows.append((a, ns, nl, cls, note, t[:72]))
        out[name] = dict(rows=rows, src=tot_s, lst=tot_l, unit=qs)
    return out


# ------------------------------------------------------------------------------------------------ probes
def stmt_sites(text, addr):
    first, fl = src_lines(text, addr)
    sites = []
    for k, l in enumerate(fl[1:-1], 1):
        c = strip_code(l).rstrip()
        if c.endswith(';') and not c.lstrip().startswith(('return', 'break', 'continue', 'goto', 'case ', 'default', 'for ', 'for(')) \
                and c.count('(') == c.count(')'):
            sites.append(first + k)
    return sites


def block_sites(f, fo, sites, blocks_wanted):
    """one statement line per wanted block: a line whose instructions all lie in that block"""
    ins, labels, tables = f['cod']
    oidx = {off: j for j, off in enumerate(fo['offs'])}
    line_blocks = collections.defaultdict(set)
    bof = None
    # block of each of our instructions: features keeps blocks per unit only; recompute from the Code object
    code = features.side_code(f, 'ours')
    for off, ln, tx in ins:
        j = oidx.get(off)
        if j is not None:
            line_blocks[ln].add(code.bof[j])
    out = {}
    sset = set(sites)
    for ln in sorted(line_blocks):
        if ln not in sset:
            continue
        bs = line_blocks[ln]
        if len(bs) == 1:
            b = next(iter(bs))
            if b in blocks_wanted and b not in out:
                out[b] = ln
    # blocks with no single-block line: the last line touching it
    for b in blocks_wanted:
        if b not in out:
            cand = [ln for ln, bs in line_blocks.items() if b in bs and ln in sset]
            if cand:
                out[b] = max(cand)
    return out


def variant(lines, ln, expr, k):
    L = list(lines)
    L[ln - 1] = L[ln - 1] + ' { %s }' % ' '.join('extern int %s%d; %s%d = (int)(%s);' % (SINK, j, SINK, j, expr) for j in range(k))
    return '\n'.join(L)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('addr')
    ap.add_argument('--src')
    ap.add_argument('--dispute', type=int)
    ap.add_argument('--slots', help='A,B: A must be nearer ebp than B (image order)')
    ap.add_argument('--slot-at', help='NAME=OFF: flip when NAME\'s frame slot is at offset OFF (the image\'s)')
    ap.add_argument('--reg', help='NAME=REG: flip when the unit named NAME (ours) takes REG')
    ap.add_argument('--expr', help='probe expression (default: the lead name / slot A)')
    ap.add_argument('--k', default='1,2,3,4,6,8')
    ap.add_argument('--depth', default='0,1')
    ap.add_argument('--hidden', default='')
    ap.add_argument('--no-probe', action='store_true')
    ap.add_argument('--all-blocks', action='store_true', help='probe every block at the depths, not only the lead\'s live range')
    ap.add_argument('--lines', help='A-B: probe these statement lines instead of one per block')
    ap.add_argument('--model', default=model.DEFAULT)
    ap.add_argument('--json')
    a = ap.parse_args()
    unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    addr = int(a.addr, 16)
    src = os.path.abspath(a.src) if a.src else fe.R + '/' + unit
    text = open(src, encoding='latin-1').read()
    P = model.params(a.model)
    nj = int(os.environ.get('FE_JOBS', '5'))
    pb = int(os.environ.get('FE_PFX_BASE', '2'))
    tmpd = tempfile.mkdtemp(prefix='gapmeter_', dir=fe.SCR)
    ext = os.path.splitext(unit)[1]
    f, c, cod = build(unit, text, addr, pb, '%s/base%s' % (tmpd, ext))
    if f is None:
        raise SystemExit('base does not compile: %s' % (c or '')[-800:])
    base_rows, base_cs = sinkless(c, text, addr)
    fi, fo, m = analyse(f, P)
    r = AP.analyse_fn(f, P)
    report = dict(addr='%08X' % addr, sym=f['sym'], rows=base_rows, cs=base_cs, exact=f['exact'])
    print('%08X %s rows %d cs %d exact %s  cdis %d  image ok %s ours ok %s' % (
        addr, f['sym'], base_rows, base_cs, f['exact'], cdis(fi, fo, m) if fi else -1,
        r and r['image_ok'], r and r['ours_ok']))
    # name -> our unit index
    cod_lst = {off: (ln, tx) for off, ln, tx in f['cod'][0]}
    unit_of = {}
    for q, u in enumerate(fo['units']):
        nm = AP.name_unit(u, fo, 'ours', cod_lst, fo['offs'])
        u['_name'] = nm
        if nm:
            unit_of.setdefault(nm, []).append(q)
    fo_ = frame_offsets(cod, f['sym'])
    print('our frame: ' + ' '.join('%s=%d' % (k, v) for k, v in sorted(fo_.items(), key=lambda t: -t[1]) if v > -0x80))
    print('our units:')
    for q, u in enumerate(fo['units']):
        p = [p_ for p_, q_ in m.items() if q_ == q]
        print('  o%-2d %-4s %-26s name %-14s refs %3d score %7.1f L%s  image %s' % (
            q, u['reg'], u['role'][:26], u['_name'], u['nrefs'], u['_s'], u['line'],
            ('i%d %s' % (p[0], fi['units'][p[0]]['reg'])) if p else '-'))
    disputes = r['disputes'] if r else []
    # image unit indices of each dispute (re-derive: apply stores names/roles only)
    so_i = AP.serve_order(fi)
    so_o = AP.serve_order(fo)
    pairs = []
    for e, l in sorted(so_i):
        if e in m and l in m:
            qe, ql = m[e], m[l]
            if (ql, qe) in so_o or (fo['units'][ql]['reg'] != fo['units'][qe]['reg'] and ql in fo['inter'][qe] and
                                    fo['regs'].index(fo['units'][ql]['reg']) < fo['regs'].index(fo['units'][qe]['reg'])):
                pairs.append((e, l, qe, ql))
    print('disputes (image serves LEAD first, ours LAG):')
    for k, (e, l, qe, ql) in enumerate(pairs):
        ue, ul = fo['units'][qe], fo['units'][ql]
        print('  [%d] LEAD %s (image %s, ours %s, %s) vs LAG %s (image %s, ours %s, %s): model gap %.1f' % (
            k, ue['_name'] or ue['role'][:20], fi['units'][e]['reg'], ue['reg'], ue['role'][:20],
            ul['_name'] or ul['role'][:20], fi['units'][l]['reg'], ul['reg'], ul['role'][:20], ul['_s'] - ue['_s']))
    report['disputes'] = [dict(lead=fo['units'][qe]['_name'] or fo['units'][qe]['role'], lag=fo['units'][ql]['_name'] or fo['units'][ql]['role'],
                               img=(fi['units'][e]['reg'], fi['units'][l]['reg']), ours=(fo['units'][qe]['reg'], fo['units'][ql]['reg']),
                               model_gap=fo['units'][ql]['_s'] - fo['units'][qe]['_s']) for e, l, qe, ql in pairs]
    # ---- hidden references
    names = [x for x in a.hidden.split(',') if x]
    mode = None
    lead_q = None
    if a.slots:
        sa, sb = a.slots.split(',')
        names += [sa, sb]
        offs = frame_offsets(cod, f['sym'])
        print('slots ours: %s %s, %s %s' % (sa, offs.get(sa), sb, offs.get(sb)))
        mode = ('slots', sa, sb)
        expr = a.expr or sa
    elif a.slot_at:
        nm, of = a.slot_at.split('=')
        names.append(nm)
        mode = ('slotat', nm, int(of, 0))
        expr = a.expr or nm.split('$')[0]
    elif a.reg:
        nm, rg = a.reg.split('=')
        names.append(nm)
        mode = ('reg', nm, rg)
        expr = a.expr or nm
        lead_q = (unit_of.get(nm) or [None])[0]
    elif pairs:
        k = a.dispute or 0
        e, l, qe, ql = pairs[k]
        for q in (qe, ql):
            if fo['units'][q]['_name']:
                names.append(fo['units'][q]['_name'])
        mode = ('pair', e, l)
        lead_q = qe
        expr = a.expr or fo['units'][qe]['_name'] or ('this' if fo['units'][qe]['role'] == 'this' else None)
    else:
        expr = a.expr
    seen = set()
    names = [x for x in names if not (x in seen or seen.add(x))]
    hid = hidden(text, addr, f, fo, names, unit_of) if names else {}
    report['hidden'] = hid
    for nm, h in hid.items():
        print('hidden refs of %s: source %d tokens, listing %d references (units %s + frame)' % (
            nm, h['src'], h['lst'], ','.join('o%d' % q for q in h['unit']) or '-'))
        for ln, ns, nl, cls, note, t in h['rows']:
            print('   L%-5d src %d lst %d %-6s %-32s %s' % (ln, ns, nl, cls, note, t))
    if a.no_probe or mode is None or expr is None:
        if mode is not None and expr is None:
            print('no probe expression for the lead (role %s): pass --expr' % fo['units'][lead_q]['role'])
        if a.json:
            json.dump(report, open(a.json, 'w'), indent=1, default=str)
        return
    # ---- probe sites
    lines = text.split('\n')
    sites = stmt_sites(text, addr)
    if re.fullmatch(r'\w+', expr) and expr != 'this':
        # a block-scoped name: probe only between its first and last mention (compile failures are skipped anyway)
        tk = re.compile(r'(?<![\w.>])%s\b' % re.escape(expr))
        ml = [k + 1 for k, l in enumerate(lines) if tk.search(strip_code(l))]
        first_, fl_ = func_source(text, addr)
        ml = [x for x in ml if first_ < x <= first_ + len(fl_)]
        if ml:
            sites = [x for x in sites if ml[0] <= x <= ml[-1]]
    depths = {int(x) for x in a.depth.split(',')}
    code = features.side_code(f, 'ours')
    if a.lines:
        lo_, hi_ = (int(x) for x in a.lines.split('-'))
        oidx = {off: j for j, off in enumerate(fo['offs'])}
        lb = collections.defaultdict(set)
        for off, ln, tx in f['cod'][0]:
            if off in oidx:
                lb[ln].add(fo['blocks'][code.bof[oidx[off]]]['depth'])
        bsite = {('L%d' % ln): ln for ln in sites if lo_ <= ln <= hi_}
        bdepth = {k: (max(lb[ln]) if lb.get(ln) else 0) for k, ln in bsite.items()}
        depths = depths | set(bdepth.values())
    else:
        if lead_q is not None and not a.all_blocks:
            u = fo['units'][lead_q]
            want = set(u['refb']) | set(u['liveb'])
        else:
            want = set(range(len(fo['blocks'])))
        want = {b for b in want if fo['blocks'][b]['depth'] in depths}
        bs = block_sites(f, fo, sites, want)
        bsite = {}
        for b, ln in sorted(bs.items()):
            if ln not in bsite.values():
                bsite[b] = ln
        bdepth = {b: fo['blocks'][b]['depth'] for b in bs}
    ks = [int(x) for x in a.k.split(',')]
    jobs = [(b, ln, k) for b, ln in sorted(bsite.items(), key=lambda t: t[1]) for k in ks]
    print('probe %r: %d sites x K %s = %d compiles' % (expr, len(bsite), ks, len(jobs)))

    def flipped(f2, c2, cod2, t2):
        fi2, fo2, m2 = analyse(f2, P)
        rows, cs = sinkless(c2, t2, addr)
        cd = cdis(fi2, fo2, m2) if fi2 else None
        if mode[0] == 'slots':
            o = frame_offsets(cod2, f2['sym'])
            fl = o.get(mode[1]) is not None and o.get(mode[2]) is not None and o[mode[1]] > o[mode[2]]
            tag = '%s %s/%s %s' % (mode[1], o.get(mode[1]), mode[2], o.get(mode[2]))
        elif mode[0] == 'slotat':
            o = frame_offsets(cod2, f2['sym'])
            hit = [v for k, v in o.items() if k == mode[1] or k.split('$')[0] == mode[1]]
            fl = mode[2] in hit
            tag = '%s %s' % (mode[1], hit)
        elif mode[0] == 'reg':
            q2 = None
            for q, u in enumerate(fo2['units']):
                if AP.name_unit(u, fo2, 'ours', {off: (ln, tx) for off, ln, tx in f2['cod'][0]}, fo2['offs']) == mode[1]:
                    q2 = q
                    break
            fl = q2 is not None and fo2['units'][q2]['reg'] == mode[2]
            tag = '%s %s' % (mode[1], fo2['units'][q2]['reg'] if q2 is not None else '-')
        else:
            e, l = mode[1], mode[2]
            qe2, ql2 = m2.get(e), m2.get(l)
            fl = (qe2 is not None and fo2['units'][qe2]['reg'] == fi['units'][e]['reg']) or rows == 0
            tag = 'lead %s lag %s' % (fo2['units'][qe2]['reg'] if qe2 is not None else '-',
                                      fo2['units'][ql2]['reg'] if ql2 is not None else '-')
        return fl, rows, cs, cd, tag

    def work(i):
        out = []
        for b, ln, k in jobs[i::nj]:
            t2 = variant(lines, ln, expr, k)
            try:
                f2, c2, cod2 = build(unit, t2, addr, pb + i, '%s/v%d%s' % (tmpd, i, ext))
                if f2 is None:
                    out.append((b, ln, k, None))
                    continue
                out.append((b, ln, k, flipped(f2, c2, cod2, t2)))
            except Exception as ex:
                out.append((b, ln, k, ('ERR %r' % ex,)))
        return out
    res = {}
    with ThreadPoolExecutor(nj) as ex:
        for o in ex.map(work, range(nj)):
            for b, ln, k, v in o:
                res[(b, k)] = (ln, v)
    print('BASE rows %d cs %d' % (base_rows, base_cs))
    summary = {}
    prow = []
    for b, ln in sorted(bsite.items(), key=lambda t: t[1]):
        kmin = None
        cells = []
        for k in ks:
            ln_, v = res[(b, k)]
            if v is None or len(v) < 5:
                cells.append('%d:x' % k)
                continue
            fl, rows, cs, cd, tag = v
            cells.append('%d:%s%d/%d' % (k, 'F' if fl else '', rows, cs))
            if fl and kmin is None:
                kmin = k
        d = bdepth[b]
        print('  %-6s d%s L%-5d kmin %-4s %s  | %s' % (b, d, ln, kmin if kmin else '>%d' % ks[-1], ' '.join(cells),
                                                       lines[ln - 1].strip()[:60]))
        prow.append(dict(block=b, depth=d, line=ln, kmin=kmin, cells=cells))
        if kmin is not None:
            summary.setdefault(d, []).append(kmin)
    for d in sorted(depths):
        v = summary.get(d)
        print('gap%d = %s' % (d, min(v) if v else '>%d' % ks[-1]))
    report['probes'] = prow
    report['gap'] = {str(d): (min(v) if v else None) for d, v in summary.items()}
    if a.json:
        json.dump(report, open(a.json, 'w'), indent=1, default=str)
    for fn in os.listdir(tmpd):
        os.remove(os.path.join(tmpd, fn))
    os.rmdir(tmpd)


if __name__ == '__main__':
    main()
