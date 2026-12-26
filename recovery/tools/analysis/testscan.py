#!/usr/bin/env python3
"""testscan.py [units..] [--json OUT] [--jobs N] [--pfx-base N]
Bit-test form census, image against ours, every marker (exact included).
Site = `test X, imm` (and `and r, imm` feeding a jcc). Form:
  M32 test dword [m],K   M16 test word [m],K   M8 test byte [m+d],K (idx=d%4)
  RH test r8h,K          RL test r8l,K          R32 test r32,K   R16
  suffix +L when the register was loaded from memory just before (load+test).
Mask normalised to its 32-bit position (M8 by its displacement mod 4, RH << 8; a strength-reduced
base pointer makes that wrong, so read the instruction before trusting a high-byte M8 row).
Prints, for every non-exact function, the masks whose form multiset differs at equal site count
(image -> ours) with ours' source lines (/FAsc). 90 s tree-wide on 10 lanes. Screen only."""
import sys, os, re, json, argparse, collections, struct
from concurrent.futures import ThreadPoolExecutor
TOOLS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, TOOLS)
sys.path.insert(0, TOOLS + '/analysis')
import fe  # noqa
import maskscan  # noqa

MARK = re.compile(r'// ORIGINAL: 0x([0-9A-F]{8}) (\S+) 0x[0-9A-Fa-f]+-0x[0-9A-Fa-f]+([^\n]*)')
R8H = {'ah': 'eax', 'bh': 'ebx', 'ch': 'ecx', 'dh': 'edx'}
R8L = {'al': 'eax', 'bl': 'ebx', 'cl': 'ecx', 'dl': 'edx'}
R32 = {'eax', 'ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp'}
R16 = {'ax': 'eax', 'bx': 'ebx', 'cx': 'ecx', 'dx': 'edx', 'si': 'esi', 'di': 'edi'}


def fam(r):
    return R8H.get(r) or R8L.get(r) or R16.get(r) or (r if r in R32 else None)


def rawdisp(data, off):
    ins = next(fe.md.disasm(data[off:off + 16], 0), None)
    if ins is None:
        return None
    m = re.search(r'\[([^\]]*)\]', ins.op_str)
    if not m:
        return None
    d = re.findall(r'([+-]) (0x[0-9a-f]+|\d+)$', m.group(1))
    if d:
        v = int(d[0][1], 0)
        return -v if d[0][0] == '-' else v
    if re.fullmatch(r'0x[0-9a-f]+|\d+', m.group(1).strip()):
        return int(m.group(1), 0)
    return 0


def sites(ins, data):
    """ins: [(off, text)] -> list of (off, mask32, form)"""
    out = []
    for i, (off, t) in enumerate(ins):
        mn, _, rest = t.partition(' ')
        if mn not in ('test', 'and'):
            continue
        ops = [o.strip() for o in rest.split(',')]
        if len(ops) != 2:
            continue
        try:
            imm = int(ops[1], 0) & 0xffffffff
        except ValueError:
            continue
        a = ops[0]
        if mn == 'and':
            # only an and whose flags feed a jcc directly
            if i + 1 >= len(ins) or not ins[i + 1][1].startswith(('je', 'jne')):
                continue
            if fam(a) is None:
                continue
        if a.startswith('dword ptr'):
            form, mask = 'M32', imm
        elif a.startswith('word ptr'):
            d = rawdisp(data, off)
            form, mask = 'M16', imm << (8 * ((d or 0) % 4))
        elif a.startswith('byte ptr'):
            d = rawdisp(data, off)
            idx = (d % 4) if d is not None else 0
            form, mask = 'M8', (imm & 0xff) << (8 * idx)
        elif a in R8H:
            form, mask = 'RH', (imm & 0xff) << 8
        elif a in R8L:
            form, mask = 'RL', imm & 0xff
        elif a in R16:
            form, mask = 'R16', imm & 0xffff
        elif a in R32:
            form, mask = 'R32', imm
        else:
            continue
        if mn == 'and':
            form = 'AND' + form[1:]
        if form[0] in 'RA':
            f = fam(a)
            for k in range(i - 1, max(-1, i - 6), -1):
                m2, _, r2 = ins[k][1].partition(' ')
                o2 = [o.strip() for o in r2.split(',')]
                if o2 and fam(o2[0]) == f and m2 in ('mov', 'movzx', 'movsx'):
                    if '[' in r2.split(',', 1)[-1]:
                        form += '+L'
                    break
                if o2 and fam(o2[0]) == f:
                    break
        out.append((off, mask, form))
    return out


def scan_unit(unit, addrs, exact, pfx):
    text = open(fe.R + '/' + unit, encoding='latin-1').read()
    src = text.split('\n')
    c, lines, err = maskscan.compile_listing(unit, pfx)
    if c is None:
        return [dict(error=err, unit=unit)]
    res = []
    for addr in addrs:
        r = fe.evaluate(c, text, addr)
        if 'error' in r:
            continue
        rows = r['rows']
        img = [(o[0], o[1]) for _, o, _c in rows if o is not None]
        ours = [(c_[0], c_[1]) for _, _o, c_ in rows if c_ is not None]
        idn = fe.ident(text, addr)
        idata = fe.imgbytes(idn[1], idn[2])
        s = c.function(r['sym'])
        odata = c.sections[s.section - 1].data
        ln = lines.get(r['sym'], {})
        lk = sorted(ln)

        def line_of(off):
            best = 0
            for o_ in lk:
                if o_ > off:
                    break
                best = ln[o_]
            return best
        # image offset -> aligned ours offset
        i2o = {}
        last = None
        for k_, o, c_ in reversed(rows):
            if c_ is not None:
                last = c_[0]
            if o is not None:
                i2o[o[0]] = last
        si = sites(img, idata)
        so = sites(ours, odata)
        res.append(dict(unit=unit, addr='%08X' % addr, fn=r['sym'], exact=r['exact'], diff=r['diff'],
                        img=[(r['lo'] + o, m, f, line_of(i2o.get(o) or 0)) for o, m, f in si],
                        ours=[(o, m, f, line_of(o)) for o, m, f in so],
                        src={}))
        for x in res[-1]['img'] + res[-1]['ours']:
            L = x[3]
            if 0 < L <= len(src):
                res[-1]['src'][L] = src[L - 1].strip()[:110]
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('units', nargs='*')
    ap.add_argument('--json')
    ap.add_argument('--jobs', type=int, default=int(os.environ.get('FE_JOBS', '5')))
    ap.add_argument('--pfx-base', type=int, default=int(os.environ.get('FE_PFX_BASE', '21')))
    a = ap.parse_args()
    cc = json.load(open(fe.MAIN + '/build/compile_commands.json'))
    units = [e['file'][len(fe.MAIN) + 1:] for e in cc if e['file'].startswith((fe.MAIN + '/game/', fe.MAIN + '/libs/'))]
    units = [u for u in units if '/vendor/' not in u and u.endswith('.cpp') and os.path.exists(fe.R + '/' + u)]
    if a.units:
        units = [u for u in units if u in a.units or os.path.basename(u) in a.units]
    work = {}
    for u in units:
        t = open(fe.R + '/' + u, encoding='latin-1').read()
        ad = [int(m.group(1), 16) for m in MARK.finditer(t)]
        if ad:
            work[u] = ad
    units = list(work)
    fe.compile_cmd(units[0])

    def lane(k):
        r = []
        for i in range(k, len(units), a.jobs):
            try:
                r += scan_unit(units[i], work[units[i]], None, a.pfx_base + k)
            except Exception as e:
                r.append(dict(error=repr(e), unit=units[i]))
        return r
    res = []
    with ThreadPoolExecutor(a.jobs) as ex:
        for o in ex.map(lane, range(a.jobs)):
            res += o
    for e in res:
        if 'error' in e:
            print('ERROR', e['unit'], (e['error'] or '')[:200])
    res = [x for x in res if 'error' not in x]
    if a.json:
        json.dump(res, open(a.json, 'w'))
    base = lambda f: f.replace('+L', '')
    n = 0
    for x in res:
        if x['exact']:
            continue
        I = collections.defaultdict(list)
        O = collections.defaultdict(list)
        for s in x['img']:
            I[s[1]].append(s)
        for s in x['ours']:
            O[s[1]].append(s)
        for m in sorted(set(I) | set(O)):
            fi = collections.Counter(base(s[2]) for s in I[m])
            fo = collections.Counter(base(s[2]) for s in O[m])
            if fi != fo and sum(fi.values()) == sum(fo.values()):
                n += 1
                src = ' | '.join(x['src'].get(L, '')[:70] for L in sorted({s[3] for s in O[m]}))
                print('%s %-32s %#-10x %s -> %s :: %s' % (x['addr'], x['fn'][:32], m, dict(fi), dict(fo), src[:160]))
    print('functions', len(res), 'form differences', n)


if __name__ == '__main__':
    main()
