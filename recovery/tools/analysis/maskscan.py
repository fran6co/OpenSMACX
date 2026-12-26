#!/usr/bin/env python3
"""maskscan.py [unit ..] [--addr A,..] [--from FEALL.json] [--all] [--json F] [--pfx-base N] [--jobs N]
Masked-byte read forms (MATCHING_GUIDE 3.4 "Masked byte: inline compare or local"). A byte field read
through a mask or shift has a few VC6 shapes, decided by how the source consumes it (micro-probes, 2026-11-25):

  xor r,r; mov rl,[m]; and r,0xffffffe0; cmp r,K   `alt_at(..) >= K>>5` or `(f & ~0x1F) >= K` compared
                                                    inline (a second inline compare repeats the read, or is
                                                    CSE'd to one read with two cmps)
  xor r,r; mov rl,[m]; mov s,r; shr s,5            `int a = alt_at(..)` (the shift survives in a local)
  xor r,r; mov rl,[m]; mov s,r; and s,imm32        `int a = f & ~0x1F` (int mask held in a register)
  mov rl,[m]; and rl,0xe0; cmp rl,K; jb            `(f & 0xE0) >= K` inline (byte compare, unsigned jcc)
  mov rl,[m]; and r,0xe0                           `int a = f & 0xE0` (positive mask assigned to an int)
  xor r,r; mov rl,[m]; and rl,0xe0; cmp r,K         `f & 0xE0` read through an int-returning call or
                                                    char local (zero extension before a byte and)

For each byte load (mov r8/movzx/movsx from memory) the screen follows the loaded register to its first
and/shr/sar/shl/test and records the shape: extension (xor/movzx/movsx/none), op width (8/32), op and mask
(masks normalised to 8 bits), and the consumer (cmp8/cmp32 with the compare count before the register is
redefined, a copy to another register, a store, other). Per function and per (op, mask8) key, the shapes
of the image and ours are compared as multisets; a key whose shapes differ is a site. Ours' sites carry
the source line from a /FAsc listing; image sites carry the line of the nearest aligned row.

Default population: every non-exact marker (fe) of the given units; `--from` a feall report takes the
non-exact rows of it instead. Screen only: hand-verify each hit."""
import sys, os, re, json, argparse, subprocess, collections
from concurrent.futures import ThreadPoolExecutor
T = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, T)
import fe  # noqa: E402

MARK = re.compile(r'// ORIGINAL: 0x([0-9A-F]{8}) (\S+) 0x[0-9A-Fa-f]+-0x[0-9A-Fa-f]+([^\n]*)')
R8 = {'al': 'eax', 'bl': 'ebx', 'cl': 'ecx', 'dl': 'edx', 'ah': 'eax', 'bh': 'ebx', 'ch': 'ecx', 'dh': 'edx'}
FAM = {'eax': ('eax', 'ax', 'al', 'ah'), 'ebx': ('ebx', 'bx', 'bl', 'bh'), 'ecx': ('ecx', 'cx', 'cl', 'ch'),
       'edx': ('edx', 'dx', 'dl', 'dh'), 'esi': ('esi', 'si'), 'edi': ('edi', 'di'), 'ebp': ('ebp', 'bp')}
REGOF = {s: f for f, ss in FAM.items() for s in ss}
OPS = ('and', 'shr', 'sar', 'shl', 'test')


def split(txt):
    mn, _, rest = txt.partition(' ')
    return mn, [o.strip() for o in rest.split(',')] if rest else []


def regs_in(txt):
    return {REGOF[t] for t in re.findall(r'\b([a-d][lhx]|e[a-d]x|e?[sd]i|e?bp)\b', txt) if t in REGOF}


def num(s):
    try:
        return int(s, 0)
    except ValueError:
        return None


def sites(ins):
    """ins: [(off, text)] -> [dict(off, key, shape, cons)]"""
    out = []
    n = len(ins)
    for i, (off, t) in enumerate(ins):
        mn, ops = split(t)
        if len(ops) != 2 or 'byte ptr [' not in ops[1]:
            continue
        if mn == 'mov' and ops[0] in R8:
            r8 = ops[0]
            fam = R8[r8]
            ext = 'none'
            for k in range(i - 1, max(-1, i - 8), -1):
                m2, o2 = split(ins[k][1])
                if m2 == 'xor' and o2 == [fam, fam]:
                    ext = 'xor'
                    break
                if fam in regs_in(ins[k][1]) and not (m2 == 'push'):
                    break
        elif mn in ('movzx', 'movsx') and ops[0] in FAM:
            fam = ops[0]
            ext = mn
        else:
            continue
        # follow fam (and one register copy) to the first masking op
        cur = {fam}
        copy = None
        hit = None
        for k in range(i + 1, min(n, i + 9)):
            m2, o2 = split(ins[k][1])
            if not o2:
                if m2.startswith('call'):
                    break
                continue
            d = REGOF.get(o2[0])
            if m2 == 'mov' and len(o2) == 2 and o2[0] in FAM and REGOF.get(o2[1]) in cur and o2[1] in FAM:
                cur.add(o2[0])
                copy = o2[0]
                continue
            if m2 in OPS and d in cur and len(o2) == 2 and num(o2[1]) is not None:
                hit = (k, m2, o2[0], num(o2[1]) & 0xffffffff)
                break
            if d in cur and m2 not in ('cmp', 'test', 'push') and not (m2 == 'mov' and o2[0].startswith(('dword', 'byte', 'word'))):
                cur.discard(d)  # redefined: follow the remaining copy, if any
                if not cur:
                    break
                continue
            if m2.startswith('call'):
                break
        if hit is None:
            continue
        k, op, dst, imm = hit
        w = 8 if dst in R8 else 32
        mask8 = imm & 0xff if op in ('and', 'test') else imm
        # consumer: compares of the result register before it is redefined
        dfam = REGOF[dst]
        ncmp = 0
        cw = None
        cons = None
        for j in range(k + 1, min(n, k + 40)):
            m2, o2 = split(ins[j][1])
            if m2.startswith('call') or m2 in ('ret', 'jmp') and not o2:
                break
            if not o2:
                continue
            if m2 == 'cmp' and REGOF.get(o2[0]) == dfam:
                ncmp += 1
                cw = cw or ('cmp8' if o2[0] in R8 else 'cmp32')
                continue
            if m2 == 'mov' and len(o2) == 2 and REGOF.get(o2[1]) == dfam and cons is None and ncmp == 0:
                cons = 'store' if '[' in o2[0] else 'copy'
                continue
            if REGOF.get(o2[0]) == dfam and m2 not in ('cmp', 'test', 'push'):
                break
            if m2.startswith('j') and ncmp == 0 and cons is None:
                continue
        if cw:
            cons = '%s%s' % (cw, ('x%d' % ncmp) if ncmp > 1 else '')
        cons = cons or 'other'
        # `and al, imm8` before an int compare is VC6's short encoding of `and eax, imm8sx` (the int form
        # allocated to eax), not a byte expression: the expression width is the compare's.
        ew = 8 if cons.startswith('cmp8') or (w == 8 and not cons.startswith('cmp32')) else 32
        shape = '%s/%s%s%d' % (ext, 'copy+' if copy else '', op, ew)
        out.append(dict(off=off, key='%s %#x' % (op, mask8), shape=shape, cons=cons, raw='%s%d' % (op, w)))
    return out


def kshape(s):
    """comparison key: load kind (mov8 with or without xor counts as one), copy, op and expression width"""
    ext, rest = s['shape'].split('/')
    return ('movzx' if ext == 'movzx' else 'movsx' if ext == 'movsx' else 'mov8') + '/' + rest


def listing_lines(cod):
    """/FAsc listing -> {sym: {offset: line}}"""
    res = {}
    cur = None
    line = 0
    pend = None
    for l in cod.split('\n'):
        l = l.rstrip('\r')
        m = re.match(r'(\S+)\s+PROC\b', l)
        if m:
            cur = res.setdefault(m.group(1), {})
            line = 0
            continue
        if re.match(r'\S+\s+ENDP\b', l):
            cur = None
            continue
        if cur is None:
            continue
        m = re.match(r'; (\d+)\s*:', l)
        if m:
            line = int(m.group(1))
            continue
        m = re.match(r'  ([0-9a-f]{5})\t', l)
        if m:
            cur[int(m.group(1), 16)] = line
    return res


def compile_listing(unit, pfx):
    cmd = fe.compile_cmd(unit)
    if not cmd:
        return None, None, 'unit not in compile_commands'
    tag = 'ms_%s_%d' % (os.path.basename(unit).replace('.', '_'), os.getpid())
    obj = '%s/%s.obj' % (fe.SCR, tag)
    asm = '%s/%s.cod' % (fe.SCR, tag)
    out = []
    for t in cmd:
        if t.startswith('/Fo'):
            t = '/Fo' + obj
        elif t.startswith('/Fd') or t.startswith('--repro-root') or t == '/W4':
            continue
        out.append(t)
    out.insert(-1, '/FAsc')
    out.insert(-1, '/Fa' + asm)
    env = dict(os.environ, VC6_PREFIX='%s/.opensmacx/wine/worker-%s' % (fe.MAIN, pfx))
    p = subprocess.run(out, cwd=fe.SCR, env=env, capture_output=True, text=True)
    if not os.path.exists(obj):
        return None, None, (p.stdout + p.stderr)[-800:]
    c = fe.Coff(open(obj, 'rb').read())
    lines = listing_lines(open(asm, errors='replace').read()) if os.path.exists(asm) else {}
    for f in (obj, asm):
        os.path.exists(f) and os.remove(f)
    return c, lines, None


def scan_unit(unit, addrs, pfx):
    text = open(fe.R + '/' + unit, encoding='latin-1').read()
    src = text.split('\n')
    c, lines, err = compile_listing(unit, pfx)
    if c is None:
        return [dict(error=err, unit=unit)]
    res = []
    for addr in addrs:
        r = fe.evaluate(c, text, addr)
        if 'error' in r or r['exact']:
            continue
        rows = r['rows']
        img = [(o[0], o[1]) for _, o, _c in rows if o is not None]
        ours = [(c_[0], c_[1]) for _, _o, c_ in rows if c_ is not None]
        ln = lines.get(r['sym'], {})
        # image offset -> nearest following aligned ours offset
        i2o = {}
        last = None
        for k_, o, c_ in reversed(rows):
            if c_ is not None:
                last = c_[0]
            if o is not None:
                i2o[o[0]] = last

        def line_of(off):
            best = 0
            for o_ in sorted(ln):
                if o_ > off:
                    break
                best = ln[o_]
            return best
        si, so = sites(img), sites(ours)
        for s in si:
            oo = i2o.get(s['off'])
            s['line'] = line_of(oo) if oo is not None else 0
            s['at'] = '%08X' % (r['lo'] + s['off'])
        for s in so:
            s['line'] = line_of(s['off'])
            s['at'] = '+%x' % s['off']
        # pair each image site with the ours site of the same key nearest to its aligned position
        idx_i = {s['off']: n_ for n_, s in enumerate(si)}
        oi = {}  # image offset -> ours offset of the aligned (or next aligned) row
        for o_, oo in i2o.items():
            oi[o_] = oo
        free = list(so)
        pairs = []
        for s in si:
            tgt = oi.get(s['off'])
            cand = [t for t in free if t['key'] == s['key'] and tgt is not None and abs(t['off'] - tgt) <= 24]
            if cand:
                t = min(cand, key=lambda t: abs(t['off'] - tgt))
                free.remove(t)
                pairs.append((s, t))
            else:
                pairs.append((s, None))
        pairs += [(None, t) for t in free]
        diffs = []
        for a_, b_ in pairs:
            if a_ is not None and b_ is not None and (kshape(a_), a_['cons']) == (kshape(b_), b_['cons']):
                continue
            diffs.append(dict(key=(a_ or b_)['key'], img=[a_] if a_ else [], ours=[b_] if b_ else []))
        if diffs:
            res.append(dict(unit=unit, addr='%08X' % addr, fn=r['sym'], diff=r['diff'], keys=diffs,
                            src={s['line']: src[s['line'] - 1].strip()[:90] for d in diffs for s in d['img'] + d['ours']
                                 if 0 < s['line'] <= len(src)}))
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('units', nargs='*')
    ap.add_argument('--addr')
    ap.add_argument('--from', dest='frm')
    ap.add_argument('--json')
    ap.add_argument('--all', action='store_true', help='also shape changes that keep op width and extension')
    ap.add_argument('--jobs', type=int, default=int(os.environ.get('FE_JOBS', '5')))
    ap.add_argument('--pfx-base', type=int, default=int(os.environ.get('FE_PFX_BASE', '21')))
    a = ap.parse_args()
    work = collections.OrderedDict()
    if a.frm:
        for x in json.load(open(a.frm)):
            if not x.get('exact') and x.get('diff', -1) > 0 and (not a.units or x['unit'] in a.units
                                                                 or os.path.basename(x['unit']) in a.units):
                work.setdefault(x['unit'], []).append(int(x['addr'], 16))
    else:
        cc = json.load(open(fe.MAIN + '/build/compile_commands.json'))
        units = [e['file'][len(fe.MAIN) + 1:] for e in cc if e['file'].startswith((fe.MAIN + '/game/', fe.MAIN + '/libs/'))]
        units = [u for u in units if '/vendor/' not in u and u.endswith('.cpp')]
        if a.units:
            units = [u for u in units if u in a.units or os.path.basename(u) in a.units]
        want = {int(x, 16) for x in a.addr.split(',')} if a.addr else None
        for u in units:
            t = open(fe.R + '/' + u, encoding='latin-1').read()
            ad = [int(m.group(1), 16) for m in MARK.finditer(t) if want is None or int(m.group(1), 16) in want]
            if ad:
                work[u] = ad
    units = list(work)
    if not units:
        print('nothing to scan')
        return
    fe.compile_cmd(units[0])

    def lane(k):
        r = []
        for i in range(k, len(units), a.jobs):
            r += scan_unit(units[i], work[units[i]], a.pfx_base + k)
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
        json.dump(res, open(a.json, 'w'), indent=0)
    nk = 0
    for x in sorted(res, key=lambda x: (x['unit'], x['addr'])):
        ks = x['keys']
        if not a.all:
            # keep keys whose width or extension differs (the inline/local question), not consumer-only moves
            def wx(s):
                return kshape(s), s['cons']
            # a pair whose shape differs, or an image site with no partner (ours reads it another way); ours-only
            # sites are listed only with --all (an alignment gap moves them as often as a real extra read)
            ks = [k for k in ks if k['img'] and ({wx(s) for s in k['img']} != {wx(s) for s in k['ours']})]
        if not ks:
            continue
        print('%s %-40s %s diff=%d' % (x['addr'], x['fn'][:40], x['unit'], x['diff']))
        for k in ks:
            nk += 1
            for side in ('img', 'ours'):
                for s in k[side]:
                    print('    %-4s %-10s %-9s %-22s %-9s L%-5d %s' % (side, k['key'], s['at'], s['shape'], s['cons'],
                                                                   s['line'], x['src'].get(s['line'], '')))
    print('functions=%d keys=%d' % (len({(x['unit'], x['addr']) for x in res}), nk))


if __name__ == '__main__':
    main()
