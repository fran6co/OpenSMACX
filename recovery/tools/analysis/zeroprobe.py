#!/usr/bin/env python3
"""zeroprobe.py <unit> <0xADDR> [--src ALT.cpp] [--kinds zero,false] [--top N] [--json F]
   zeroprobe.py <unit> <0xADDR> --uses        (aligned rows where only one side reads its zero register)
   zeroprobe.py --scan [--from FEALL.json] [unit ..] [--json F]      (which functions to probe)
   zeroprobe.py --tree [--from FEALL.json] [unit ..] [--max N] [--json F]   (scan, then probe every hit)
Zero-register diagnostic (MATCHING_GUIDE 4.0zi "Zero-register margin", Net::internal_receive): when only our compile
holds 0 in a callee-saved register, the zero web is often one or two references over its margin. Every literal `0`
(and `false`) of the function body is replaced, one at a time, by an opaque `extern int __zp_<k>` (declared at the top of
the unit; the base gets one unused declaration so the front-end symbol count is the same), and the function is
keyed by sdeck's structural key (EH distance, named call distance, jcc/jmp/call/ret count distance, control-flow hunks,
rows) plus the number of callee-saved registers zeroed by `xor r,r` (`z=image/ours`). A probe whose key or zero count
moves toward the image names a critical zero use; then look for the source structure around it (an inlined helper's
spelling, a merged store, an extra temporary) as in internal_receive. Sites that do not compile with an int (pointer
contexts) are skipped; `case 0`, subscripts' array sizes, `0x`/float literals and preprocessor lines are never probed.
`--scan` compiles each unit once and lists non-exact functions where ours zeroes more callee-saved registers with
`xor r,r` than the image (anywhere, and in the first ZP_HEAD=24 instructions: `head`). Probes are scratch-only and
must never be landed. FE_PFX_BASE / FE_JOBS lanes."""
import sys, os, re, json, argparse, collections, threading
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S); R = os.path.dirname(os.path.dirname(T))
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, rules
import inlweight as IW
from concurrent.futures import ThreadPoolExecutor

CS = ('ebx', 'esi', 'edi', 'ebp')
HEAD = int(os.environ.get('ZP_HEAD', '24'))
ZP_USES = int(os.environ.get('ZP_USES', '4'))


def zeroregs(ins, head=None):
    """callee-saved registers set by `xor r,r` (all, and within the first `head` instructions)"""
    al, hd = set(), set()
    for n, (m, op) in enumerate(ins):
        if m in ('xor', 'sub'):
            ps = [x.strip() for x in op.split(',')]
            if len(ps) == 2 and ps[0] == ps[1] and ps[0] in CS:
                al.add(ps[0])
                if head is None or n < head: hd.add(ps[0])
    return al, hd


def zerouses(ins):
    """reads of a callee-saved register while it holds the 0 of an `xor r,r` (straight-line order: the zero web's
    uses up to the register's next write)"""
    held = set(); n = 0
    for m, op in ins:
        ps = [x.strip() for x in op.split(',')] if op else []
        if m == 'xor' and len(ps) == 2 and ps[0] == ps[1] and ps[0] in CS:
            held.add(ps[0]); continue
        src = ps[1:] if m not in ('cmp', 'test', 'push') else ps
        for r in list(held):
            if any(re.search(r'\b' + r + r'\b', x) for x in src): n += 1
        if ps and ps[0] in held and m not in ('cmp', 'test', 'push'): held.discard(ps[0])
        if m in ('pop',) and ps and ps[0] in held: held.discard(ps[0])
    return n


def zero_offsets(insa):
    """offsets of instructions that read a callee-saved register holding an `xor r,r` zero (same tracking as zerouses);
    insa: capstone instructions"""
    held = set(); out = set()
    for i in insa:
        m, op = i.mnemonic, i.op_str
        ps = [x.strip() for x in op.split(',')] if op else []
        if m == 'xor' and len(ps) == 2 and ps[0] == ps[1] and ps[0] in CS:
            held.add(ps[0]); continue
        src = ps[1:] if m not in ('cmp', 'test', 'push') else ps
        if any(re.search(r'\b' + r + r'\b', x) for r in held for x in src): out.add(i.address)
        if ps and ps[0] in held and m not in ('cmp', 'test', 'push'): held.discard(ps[0])
    return out


def uses(unit, addr, src=None):
    """aligned fe rows where exactly one side reads its zero register (the zero web's one-side references)"""
    unit = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
    path = src or R + '/' + unit; text = open(path, encoding='latin-1').read()
    c, _ = fe.compile_unit(unit, path, fe.PFX)
    r = fe.evaluate(c, text, addr); sym, lo, hi = fe.ident(text, addr)
    s = c.function(sym); sec = c.sections[s.section - 1]
    zi = zero_offsets(fe.md.disasm(fe.imgbytes(lo, hi), lo)); zo = zero_offsets(fe.md.disasm(sec.data, 0))
    ni = no = 0
    for k, o, c_ in r['rows']:
        a_ = o is not None and lo + o[0] in zi; b_ = c_ is not None and c_[0] in zo
        if a_ != b_:
            print('%s %-6s %-44s | %-4s %s' % ('I' if a_ else 'O', '%x' % (lo + o[0]) if o else '', o[1] if o else '',
                                            '%x' % c_[0] if c_ else '', c_[1] if c_ else ''))
            ni += a_; no += b_
    print('image-only zero reads %d, ours-only %d (of %d / %d)' % (ni, no, len(zi), len(zo)))


def img_ins(lo, hi): return [(i.mnemonic, i.op_str) for i in fe.md.disasm(fe.imgbytes(lo, hi), lo)]


def our_ins(c, sym):
    s = c.function(sym); sec = c.sections[s.section - 1]
    return [(i.mnemonic, i.op_str) for i in fe.md.disasm(sec.data, 0)]


def span(text, addr):
    mt = rules.mask(text)
    m = re.search(r'// ORIGINAL: 0x%08X (\S+)' % addr, text)
    b = IW.body_open(mt, m.end(), m.group(1)); e = rules.match(mt, b, '{', '}')
    return m.start(), b, e


def sites(text, b, e, kinds):
    mt = rules.mask(text); out = []
    for m in re.finditer(r'(?<![\w.])(0|false)(?![\w.])', mt[b:e]):
        p = b + m.start(); tok = m.group(1)
        if tok == '0' and 'zero' not in kinds: continue
        if tok == 'false' and 'false' not in kinds: continue
        ls = mt.rfind('\n', 0, p) + 1; le = mt.find('\n', p); line = mt[ls:le]
        if line.lstrip().startswith('#'): continue
        pre = mt[ls:p].rstrip()
        if re.search(r'\bcase\s*$', pre): continue
        # array dimension in a declaration (`T a[0]`) or a bitfield width
        if re.search(r'\b[A-Za-z_]\w*\s+[A-Za-z_]\w*\s*\[\s*$', pre): continue
        out.append((p, len(tok), text.count('\n', 0, p) + 1, line.strip()))
    return out


def variant(text, mpos, site, k):
    p, n, _, _ = site
    decl = 'extern int __zp_%d;\n' % k
    t = text[:p] + '__zp_%d' % k + text[p + n:]
    return decl + t   # at the top: a marker can sit after a body that its own text references


def key(c, text, addr):
    k, ex = IW.skey(c, text, "%08X" % addr)
    if k is None: return None, ex, None
    sym, lo, hi = fe.ident(text, addr)
    zi, zih = zeroregs(img_ins(lo, hi), HEAD); zo, zoh = zeroregs(our_ins(c, sym), HEAD)
    ui, uo = zerouses(img_ins(lo, hi)), zerouses(our_ins(c, sym))
    return k, ex, (ui, uo, sorted(zi), sorted(zo))


_lk = threading.Lock(); _free = None


def lane():
    global _free
    with _lk:
        if _free is None:
            b = int(fe.PFX); _free = list(range(b, b + int(os.environ.get('FE_JOBS', '5'))))
        return _free.pop()


def rel(k):
    with _lk: _free.append(k)


def ev(unit, text, addr, tag):
    k = lane()
    try:
        path = '%s/zp_%d_%s.cpp' % (fe.SCR, k, os.path.basename(unit).split('.')[0])
        open(path, 'w', encoding='latin-1').write(text)
        c, err = fe.compile_unit(unit, path, str(k))
    finally:
        rel(k)
    if c is None: return None
    return key(c, text, addr)


def probe(unit, addr, text=None, kinds=('zero', 'false'), top=40, quiet=False):
    unit = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
    text = text or open(R + '/' + unit, encoding='latin-1').read()
    mpos, b, e = span(text, addr)
    st = sites(text, b, e, kinds)
    # base: same declaration count, unused
    base_t = 'extern int __zp_base;\n' + text
    jobs = [('BASE', base_t)] + [(i, variant(text, mpos, s, i)) for i, s in enumerate(st)]
    nj = int(os.environ.get('FE_JOBS', '5'))
    res = [ev(unit, jobs[0][1], addr, 'BASE')]   # serial first: callees/ehcensus build their lazy tables unlocked
    with ThreadPoolExecutor(nj) as ex:
        res += list(ex.map(lambda j: ev(unit, j[1], addr, j[0]), jobs[1:]))
    b0 = res[0]
    if b0 is None or b0[0] is None:
        print('BASE FAIL %s %08X' % (unit, addr)); return None
    k0, _, z0 = b0
    if not quiet: print('BASE %s %08X key=%s z=%d/%d img%s ours%s sites=%d' % (unit, addr, k0, z0[0], z0[1], z0[2], z0[3], len(st)))
    rows = []
    for (i, _), r in zip(jobs[1:], res[1:]):
        s = st[i]
        if r is None or r[0] is None: rows.append(dict(site=i, line=s[2], src=s[3], fail=True)); continue
        k1, ex1, z1 = r
        better = k1 < k0; zbetter = abs(z1[1] - z1[0]) < abs(z0[1] - z0[0])
        rows.append(dict(site=i, line=s[2], src=s[3], key=k1, exact=ex1, z=z1[:2], zo=z1[3], better=better, zmove=zbetter,
                         rows_delta=k1[4] - k0[4]))
    good = sorted([x for x in rows if not x.get('fail') and (x['better'] or x['zmove'])], key=lambda x: (x['key'], x['line']))
    if not quiet:
        for x in good[:top]:
            print('  %s%s L%-5d key=%s z=%d/%d %s  | %s' % ('B' if x['better'] else ' ', 'Z' if x['zmove'] else ' ', x['line'], x['key'],
                                                        x['z'][0], x['z'][1], x['zo'], x['src'][:90]))
        nf = sum(1 for x in rows if x.get('fail'))
        print('  sites %d, not compiled %d, better %d, zero-count moved %d' % (len(rows), nf, sum(1 for x in rows if x.get('better')),
                                                                          sum(1 for x in rows if x.get('zmove'))))
    return dict(unit=unit, addr='%08X' % addr, base=k0, z=z0[:2], rows=rows)


def scan(fe_json, only_units=None):
    base = json.load(open(fe_json))
    by = collections.defaultdict(list)
    for x in base:
        if x['diff'] > 0 and not x['exact'] and (not only_units or x['unit'] in only_units or os.path.basename(x['unit']) in only_units):
            by[x['unit']].append(int(x['addr'], 16))
    out = []
    def one(item):
        u, addrs = item
        text = open(R + '/' + u, encoding='latin-1').read(); k = lane()
        try: c, _ = fe.compile_unit(u, R + '/' + u, str(k))
        finally: rel(k)
        if c is None: return []
        res = []
        for a in addrs:
            idn = fe.ident(text, a)
            if not idn: continue
            sym, lo, hi = idn
            try: oi = our_ins(c, sym)
            except Exception: continue
            ii = img_ins(lo, hi); zi, zih = zeroregs(ii, HEAD); zo, zoh = zeroregs(oi, HEAD)
            ui, uo = zerouses(ii), zerouses(oi)
            if len(zo) > len(zi) or len(zoh) > len(zih) or (zo and uo >= ui + ZP_USES):
                res.append(dict(unit=u, addr='%08X' % a, sym=sym, img=sorted(zi), ours=sorted(zo), img_head=sorted(zih),
                                ours_head=sorted(zoh), uses=(ui, uo)))
        return res
    nj = int(os.environ.get('FE_JOBS', '5'))
    with ThreadPoolExecutor(nj) as ex:
        for r in ex.map(one, sorted(by.items())): out += r
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('args', nargs='*'); ap.add_argument('--src'); ap.add_argument('--kinds', default='zero,false')
    ap.add_argument('--top', type=int, default=40); ap.add_argument('--json'); ap.add_argument('--scan', action='store_true')
    ap.add_argument('--tree', action='store_true'); ap.add_argument('--from', dest='fej', default=T + '/feall.json')
    ap.add_argument('--max', type=int, default=0); ap.add_argument('--uses', action='store_true')
    a = ap.parse_args()
    if a.scan or a.tree:
        hits = scan(a.fej, set(a.args) or None)
        for h in hits:
            print('ZREG %s %s %-40s img=%s ours=%s head img=%s ours=%s uses %d/%d' % (h['unit'], h['addr'], h['sym'][:40], h['img'], h['ours'],
                                                                     h['img_head'], h['ours_head'], h['uses'][0], h['uses'][1]))
        print('functions', len(hits))
        res = hits
        if a.tree:
            res = []
            for h in hits[:a.max or None]:
                r = probe(h['unit'], int(h['addr'], 16), kinds=a.kinds.split(','), top=a.top)
                if r: res.append(r)
        if a.json: json.dump(res, open(a.json, 'w'), indent=1)
        return
    unit, addr = a.args[0], int(a.args[1], 16)
    if a.uses: return uses(unit, addr, a.src)
    text = open(a.src, encoding='latin-1').read() if a.src else None
    r = probe(unit, addr, text, a.kinds.split(','), a.top)
    if a.json and r: json.dump(r, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
