#!/usr/bin/env python3
"""maccalldiff.py [--from FEALL.json] [unit ...] [--addr A[,A]] [--json OUT] [--show ADDR] [--mac PATH]

Tree-wide Mac call-structure diff (2026-11-26). For every non-exact function (from a feall
`--out` report; fe-inexact rows) whose name has a twin in the Mac witness (CodeWarrior, PowerPC,
`.opensmacx/witness/mac/acx/Alien Crossfire`), four call multisets per callee name:

  mac   the Mac twin's out-of-line `bl` targets (named; the statically linked runtime is dropped)
  direct our unit compiled at /Ob0: every call our source spells (inline helpers included)
  src   the same, with every callee the Mac twin does not call replaced by its own callees
        (CodeWarrior expanded it, or the recovery invented it), to depth 4
  ours  our unit compiled as built (/Ob2): the out-of-line calls VC6 keeps
  img   the pinned image's direct and IAT calls in the marker's span (callees.py naming)

Lead classes, per callee k:
  HAND    mac > src and k is a function the tree defines or calls elsewhere: the source calls a
          helper ours never names (a body written out by hand, a different predicate, or a dead
          test: enemy_strategy's bad_reg, spot_all's synch_bit/bitmask). `HAND+` when img > ours
          too (the image keeps the call out of line: the strongest form).
  VIA     mac > direct but src >= mac: ours reaches k only through another helper the Mac twin
          does not call (spot_all's synch_bit); the Mac source names k at the site.
  CALL    img != ours (the Windows call multiset rung); `=mac` when the Mac count equals img.
  EXTRA   src > mac > 0: ours calls a helper more often than the Mac twin.
Score = 4*HAND+ + 2*CALL(=mac) + HAND + CALL + (VIA + EXTRA)/2 (per unit of count difference);
functions are ranked by score, then by fe rows.

SITE rows: each Mac call without an image counterpart is placed between its aligned neighbours
in the image's call sequence; the image window between them and the fe hunk rows inside it
say whether a HAND/VIA lead sits where our code differs (+3 per site with hunks).

`--show ADDR` prints the Mac and /Ob0 ordered call sequences aligned, with the Mac `bl` offsets
(disassemble around them with r57b-style capstone PPC: `--dis ADDR` prints the whole twin).
A lead is a candidate: the 2003 Mac source can differ from the 1999 Windows one, and the image
decides. Lanes: FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1, one serial lane per worker thread."""
import argparse, collections, difflib, glob, json, os, re, struct, sys
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
T = os.path.dirname(H)
sys.path.insert(0, T)
sys.path.insert(0, H)
import fe  # noqa: E402
import callees  # noqa: E402
from witness.pef import Pef, demangle  # noqa: E402
from witness import w1  # noqa: E402
from witness.w1 import msvc_name, norm  # noqa: E402

R = fe.R
MAC = os.path.join(fe.MAIN, '.opensmacx/witness/mac/acx/Alien Crossfire')


def nm(sym):
    return norm(msvc_name(callees.norm_ours(sym)))


def mac_calls_pc(p, fn):
    """[(pc, name)] of one Mac function's named `bl` targets"""
    start, size, _ = fn
    out = []
    for pc in range(start, start + size, 4):
        w = struct.unpack_from('>I', p.code, pc)[0]
        if w >> 26 != 18 or w & 3 != 1:
            continue
        li = w & 0x03FFFFFC
        if li & 0x02000000:
            li -= 0x04000000
        t = pc + li
        f = p._by_start.get(t)
        n = demangle(f[2]) if f else p.glue_target(t)
        if n and t != start:
            out.append((pc, n))
    return out


def _section(coff, sym):
    try:
        return coff.function(sym).section
    except Exception:
        return None


def expand(coff, sym, keep, depth, seen=None):
    """/Ob0 callees of `sym`, normalized; a callee the Mac twin does not call (CodeWarrior expanded it,
    or the recovery invented it) is replaced by its own callees, recursively. Labels inside the
    function's own section (EH funclets, `$L` targets) and cycles are not expanded."""
    seen = (seen or set()) | {_section(coff, sym)}
    out = []
    for s in w1._raw_calls(coff, sym) or ():
        k = nm(s)
        sec = _section(coff, s)
        if sec is not None and sec in seen:
            continue
        if k not in keep and depth and sec is not None:
            inner = w1._raw_calls(coff, s)
            if inner is not None:
                out.extend(expand(coff, s, keep, depth - 1, seen))
                continue
        out.append(k)
    return out


def image_seq(lo, hi):
    """[(addr, name)] of the image's direct/IAT calls in a span, in address order"""
    a2s, imp = callees.addr2sym(), callees.iat()
    out = []
    for ins in fe.md.disasm(fe.imgbytes(lo, hi), lo):
        if ins.mnemonic != 'call':
            continue
        b = ins.bytes
        if b[0] == 0xE8:
            t = int(ins.op_str, 16)
            if not lo <= t < hi:
                out.append((ins.address, nm(a2s.get(t, 'sub_%x' % t))))
        elif b[0] == 0xFF and b[1] == 0x15:
            slot = struct.unpack_from('<I', b, 2)[0]
            out.append((ins.address, nm(imp.get(slot, a2s.get(slot, 'iat_%x' % slot)))))
    return out


def site_windows(mc, iseq, lo, hi):
    """Mac calls with no image counterpart -> (name, mac pc, image window lo..hi) between the
    neighbouring aligned calls"""
    A = [x for _, x in mc]
    B = [x for _, x in iseq]
    sm = difflib.SequenceMatcher(None, A, B, autojunk=False)
    match = {}
    for t, i1, i2, j1, j2 in sm.get_opcodes():
        if t == 'equal':
            for q in range(i2 - i1):
                match[i1 + q] = iseq[j1 + q][0]
    out = []
    for i, (pc, n) in enumerate(mc):
        if i in match:
            continue
        a = max([match[k] for k in match if k < i], default=lo)
        b = min([match[k] for k in match if k > i], default=hi)
        out.append((n, pc, a, b))
    return out


def sources():
    files = [q for d in ('/game/', '/libs/') for q in glob.glob(R + d + '**/*.cpp', recursive=True)] + [q for d in ('/game/', '/libs/') for q in glob.glob(R + d + '**/*.h', recursive=True)]
    texts, where = {}, {}
    for f in files:
        t = open(f, encoding='latin-1').read()
        texts[f] = t
        for m in re.finditer(r'// ORIGINAL: 0x([0-9A-F]{8}) ', t):
            where.setdefault(int(m.group(1), 16), f)
    return texts, where


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('units', nargs='*')
    ap.add_argument('--from', dest='frm', default=os.path.join(T, 'feall.json'))
    ap.add_argument('--addr')
    ap.add_argument('--json')
    ap.add_argument('--mac', default=MAC)
    ap.add_argument('--show')
    ap.add_argument('--dis')
    ap.add_argument('--top', type=int, default=60)
    a = ap.parse_args()

    mac = Pef(a.mac)
    mac_by = collections.defaultdict(list)
    for f in mac.functions:
        mac_by[norm(demangle(f[2]))].append(f)
    mac_names = set(mac_by)
    texts, where = sources()
    defined = {norm(msvc_name(s)) for s in callees.addr2sym().values()}

    if a.dis:
        import capstone
        md = capstone.Cs(capstone.CS_ARCH_PPC, capstone.CS_MODE_32 | capstone.CS_MODE_BIG_ENDIAN)
        tw = mac_by[norm(a.dis)] if not a.dis.startswith('0x') else [mac.function_at(int(a.dis, 16))]
        names = {g[0]: demangle(g[2]) for g in mac.functions}
        for f in tw:
            print('==', f)
            for i in md.disasm(bytes(mac.code[f[0]:f[0] + f[1]]), f[0]):
                s = i.op_str
                if i.mnemonic == 'bl':
                    t = int(s, 16)
                    s += '  ; ' + str(names.get(t) or mac.glue_target(t) or '')
                print('%x %s %s' % (i.address, i.mnemonic, s))
        return

    rows = json.load(open(a.frm))
    want = {int(x, 16) for x in (a.addr or a.show or '').split(',') if x}
    work = collections.defaultdict(list)
    for r in rows:
        ad = int(r['addr'], 16)
        if want and ad not in want:
            continue
        if not want and r.get('exact'):
            continue
        if a.units and r['unit'] not in a.units:
            continue
        work[r['unit']].append(r)
    units = sorted(work)
    jobs = int(os.environ.get('FE_JOBS', '5'))
    base = int(fe.PFX)

    def do_unit(unit, pfx):
        c, err = fe.compile_unit(unit, R + '/' + unit, pfx)
        c0, err0 = w1.compile_ob0(unit, pfx)
        out = []
        for r in work[unit]:
            ad = int(r['addr'], 16)
            f = where.get(ad)
            idn = f and fe.ident(texts[f], ad)
            if not idn:
                continue
            sym, lo, hi = idn
            key = norm(msvc_name(sym))
            twins = mac_by.get(key)
            if not twins:
                continue
            img = collections.Counter()
            for k, v in callees.image_calls(lo, hi).items():
                img[nm(k)] += v
            ours = collections.Counter()
            if c is not None:
                try:
                    for k, v in callees.our_calls(c, sym).items():
                        ours[nm(k)] += v
                except Exception:
                    pass
            if c0 is None:
                continue
            direct = w1._raw_calls(c0, sym)
            if direct is None:
                continue
            best = None
            for tw in twins:
                mc = [(pc, norm(x)) for pc, x in mac_calls_pc(mac, tw)]
                sc = sum((collections.Counter(x for _, x in mc) & collections.Counter(nm(x) for x in direct)).values())
                if best is None or sc > best[0]:
                    best = (sc, tw, mc)
            _, tw, mc = best
            M = collections.Counter(x for _, x in mc)
            src = expand(c0, sym, set(M), 4)
            S = collections.Counter(src)
            own = _section(c0, sym)
            D = collections.Counter(nm(x) for x in direct if _section(c0, x) != own)
            via = collections.defaultdict(set)   # callee -> our helpers whose expansion reaches it
            for x in set(direct):
                if nm(x) not in M and _section(c0, x) not in (None, own):
                    for y in expand(c0, x, set(M), 3, {own}):
                        via[y].add(nm(x))
            leads = []
            score = 0.0
            for k in sorted(set(M) | set(S) | set(img) | set(ours)):
                m_, s_, o_, i_ = M[k], S[k], ours[k], img[k]
                tags = []
                if m_ > s_ and (k in defined or k in S or k in img or k in ours or k in mac_names):
                    if i_ > o_:
                        tags.append('HAND+'); score += 4 * (m_ - s_)
                    else:
                        tags.append('HAND'); score += (m_ - s_)
                elif m_ > D[k] and k in defined:
                    tags.append('VIA'); score += 0.5 * (m_ - D[k])
                if i_ != o_ and k != '<indirect>' and not k.startswith('sub_'):
                    if m_ == i_:
                        tags.append('CALL=mac'); score += 2 * abs(i_ - o_)
                    else:
                        tags.append('CALL'); score += abs(i_ - o_)
                if s_ > m_ > 0:
                    tags.append('EXTRA'); score += 0.5 * (s_ - m_)
                if tags:
                    leads.append(dict(callee=k, mac=m_, direct=D[k], src=s_, ours=o_, img=i_, tags=tags,
                                      via=sorted(via.get(k, ()))))
            hunks = []
            if c is not None:
                try:
                    ev = fe.evaluate(c, texts[f], ad)
                    hunks = [lo + row[1][0] for row in ev.get('rows', ()) if row[0] != '  ' and row[1] is not None]
                except Exception:
                    pass
            lead_names = {l['callee'] for l in leads if {'HAND', 'HAND+', 'VIA'} & set(l['tags'])}
            sites = []
            for n_, pc, wa, wb in site_windows(mc, image_seq(lo, hi), lo, hi):
                if n_ in lead_names:
                    h = sum(1 for x in hunks if wa <= x <= wb)
                    sites.append(dict(callee=n_, mac_pc='0x%X' % pc, lo='0x%X' % wa, hi='0x%X' % wb, hunks=h))
                    if h:
                        score += 3
            rec = dict(unit=unit, addr='0x%08X' % ad, sym=sym, mac=tw[2], mac_off='0x%X' % tw[0],
                       rows=r.get('diff'), score=score, leads=leads, sites=sites)
            if a.show:
                A = [x for _, x in mc]
                sm = difflib.SequenceMatcher(None, A, src, autojunk=False)
                print('== %s %s mac %s @0x%X' % (rec['addr'], sym, tw[2], tw[0]))
                for t, i1, i2, j1, j2 in sm.get_opcodes():
                    for q in range(max(i2 - i1, j2 - j1)):
                        mi = mc[i1 + q] if i1 + q < i2 else None
                        sj = src[j1 + q] if j1 + q < j2 else ''
                        print('%s %8s %-34s %-34s' % ('  ' if t == 'equal' else '!!',
                                                      '%X' % mi[0] if mi else '', mi[1] if mi else '', sj))
            out.append(rec)
        return out

    def lane(i):
        res = []
        for k in range(i, len(units), jobs):
            res += do_unit(units[k], base + i)
        return res

    report = []
    with ThreadPoolExecutor(jobs) as ex:
        for o in ex.map(lane, range(min(jobs, max(1, len(units))))):
            report += o
    report.sort(key=lambda r: (-r['score'], r['rows'] or 0))
    if a.json:
        json.dump(report, open(a.json, 'w'), indent=1)
    if a.show:
        return
    shown = 0
    for r in report:
        if not r['leads']:
            continue
        shown += 1
        if shown > a.top:
            break
        print('%5.1f %s %-44s rows %-5s %s' % (r['score'], r['addr'], msvc_name(r['sym'])[:44], r['rows'], r['unit']))
        for l in sorted(r['leads'], key=lambda l: l['tags']):
            print('        %-10s %-30s mac %2d direct %2d src %2d ours %2d img %2d%s' % (
                ','.join(l['tags']), l['callee'][:30], l['mac'], l['direct'], l['src'], l['ours'], l['img'],
                ('  via ' + ','.join(l['via'])[:60]) if l.get('via') and 'VIA' in l['tags'] else ''))
        for st in r['sites']:
            if st['hunks']:
                print('        SITE       %-30s mac %s  image %s-%s  fe hunk rows %d' % (
                    st['callee'][:30], st['mac_pc'], st['lo'], st['hi'], st['hunks']))
    n = sum(1 for r in report if r['leads'])
    print('MACCALLDIFF: %d functions with a Mac twin, %d with leads' % (len(report), n))


if __name__ == '__main__':
    main()
