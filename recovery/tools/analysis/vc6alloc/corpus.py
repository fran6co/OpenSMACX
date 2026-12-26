#!/usr/bin/env python3
"""corpus.py [unit ...] [--out DIR] [--only-exact] [--src UNIT=ALT.cpp] : one compile per unit (object + /FAsc listing in the same run),
then every ORIGINAL marker of the unit is evaluated with fe and stored as a pickle per unit:

  DIR/<unit-with-__>.pkl = {addr: dict(sym, exact, diff, lo, rows, cod)}

rows are fe.evaluate rows (flag, image (off,text,bytes,target) | None, ours | None); cod is our /FAsc view of the
function: list of (off, line, text-with-symbolic-names) plus {label: off} and {table: [labels]} (regprio.Func shape),
so offline tools can name our frame slots and map instructions to source lines without recompiling.
Lanes: FE_PFX_BASE .. FE_PFX_BASE+FE_JOBS-1 (one unit per lane at a time)."""
import sys, os, re, json, pickle, argparse, subprocess, hashlib
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(H))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)))
import fe
import regprio
from match_recovery.pe_coff import Coff


def compile_both(unit, src, pfx, addr=None):
    """-> (Coff, cod text) from one compiler run. addr: the one function the caller reads; unless FE_SLIM=0 the
    compile may use slim.py's reduced copy of the source (same code and listing lines for that function)."""
    cmd = fe.compile_cmd(unit)
    if addr is not None and os.environ.get('FE_SLIM', '1') != '0':
        import slim
        src = slim.resolve(unit, os.path.abspath(src), pfx, addr)
    tag = hashlib.md5((src + str(pfx) + 'vc6alloc').encode()).hexdigest()[:8]
    obj = '%s/va_%s.obj' % (fe.SCR, tag)
    asm = '%s/va_%s.cod' % (fe.SCR, tag)
    out = []
    for t in cmd:
        if t.startswith('/Fo'):
            t = '/Fo' + obj
        elif t.startswith('/Fd') or t.startswith('--repro-root') or t == '/W4':
            continue
        elif t == fe.R + '/' + unit:
            t = os.path.abspath(src)
        out.append(t)
    if 'slim' in sys.modules:
        out[1:1] = sys.modules['slim'].extra(src)   # /Yu against slim's precompiled prefix
    out.insert(-1, '/FAsc')
    out.insert(-1, '/Fa' + asm)
    for f in (obj, asm):
        os.path.exists(f) and os.remove(f)
    env = dict(os.environ, VC6_PREFIX='%s/.opensmacx/wine/worker-%s' % (fe.MAIN, pfx))
    p = subprocess.run(out, cwd=fe.SCR, env=env, capture_output=True, text=True)
    if not os.path.exists(obj):
        return None, None, (p.stdout + p.stderr)[-1500:]
    c = Coff(open(obj, 'rb').read())
    t = open(asm, errors='replace').read().replace('\r', '') if os.path.exists(asm) else ''
    for f in (obj, asm):
        os.path.exists(f) and os.remove(f)
    return c, t, None


def cod_items(t, sym):
    """regprio.cod_listing's parser on an already produced listing"""
    i = t.find(sym + ' PROC')
    if i < 0:
        return None
    e = t.find(sym + ' ENDP', i)
    items = []
    pend = None
    lastoff = -1
    for l in t[i:e].split('\n'):
        m = re.match(r'; (\d+)\s*:', l)
        if m:
            items.append(('line', int(m.group(1))))
            continue
        m = re.match(r'(\$L\d+):$', l)
        if m:
            items.append(('label', m.group(1)))
            continue
        m = re.match(r'  ([0-9a-f]{5})\t([0-9a-f ]+)(?:\t+ ?(.*))?$', l)
        ins = None
        if m:
            off = int(m.group(1), 16)
            if m.group(3):
                ins = m.group(3)
            else:
                pend = off
                continue
        else:
            m = re.match(r'\t[0-9a-f ]+\t+ ?(\S.*)$', l)
            if m and pend is not None:
                off, ins, pend = pend, m.group(1), None
        if ins:
            if off < lastoff:
                break
            lastoff = off
            ins = re.sub(r'\s+', ' ', ins.split(';')[0]).strip()
            m = re.match(r'DD (\$L\d+)$', ins)
            items.append(('dd', m.group(1)) if m else ('ins', off, ins))
    return items


def do_unit(unit, pfx, outdir, only_exact, src=None):
    src = src or fe.R + '/' + unit
    text = open(src, encoding='latin-1').read()
    c, cod, err = compile_both(unit, src, pfx)
    if c is None:
        return unit, 0, err
    res = {}
    ctx = {}
    for m in re.finditer(r'// ORIGINAL: 0x([0-9A-F]{8}) [^\n]*\n((?://(?! ORIGINAL)[^\n]*\n)*)', text):
        addr = int(m.group(1), 16)
        # `// compile_context <tu>`: the body is emitted (and measured by recover measure / fe) in that unit's
        # compile, not this one's; use that compile's object and listing.
        mc = re.search(r'// compile_context (\S+)', m.group(2))
        cc_, cod_ = c, cod
        if mc and mc.group(1) != unit:
            if mc.group(1) not in ctx:
                cx, tx, _ = compile_both(mc.group(1), fe.R + '/' + mc.group(1), pfx)
                ctx[mc.group(1)] = (cx, tx)
            if ctx[mc.group(1)][0] is not None:
                cc_, cod_ = ctx[mc.group(1)]
        try:
            r = fe.evaluate(cc_, text, addr)
        except Exception as e:
            continue
        if 'error' in r or (only_exact and not r['exact']):
            continue
        items = cod_items(cod_, r['sym'])
        F = regprio.Func(items) if items else None
        res[addr] = dict(sym=r['sym'], exact=r['exact'], diff=r['diff'], lo=r['lo'], rows=r['rows'],
                         cod=(F.ins, dict(F.labels), {k: list(v) for k, v in F.tables.items()}) if F else None)
    pickle.dump(res, open(os.path.join(outdir, unit.replace('/', '__') + '.pkl'), 'wb'))
    return unit, len(res), None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('units', nargs='*')
    ap.add_argument('--out', required=True)
    ap.add_argument('--only-exact', action='store_true')
    ap.add_argument('--src', action='append', default=[], help='UNIT=ALT.cpp: compile and evaluate ALT in place of the unit')
    a = ap.parse_args()
    alt = dict(x.split('=', 1) for x in a.src)
    os.makedirs(a.out, exist_ok=True)
    cc = json.load(open(fe.MAIN + '/build/compile_commands.json'))
    allu = sorted({e['file'][len(fe.MAIN) + 1:] for e in cc if e['file'].startswith((fe.MAIN + '/game/', fe.MAIN + '/libs/'))})
    units = [u if u.startswith(('game/', 'libs/')) else 'game/' + u for u in a.units] or allu
    base = int(os.environ.get('FE_PFX_BASE', '10'))
    jobs = int(os.environ.get('FE_JOBS', '10'))
    fe.compile_cmd(units[0])
    lanes = [units[k::jobs] for k in range(jobs)]

    def lane(k):
        o = []
        for u in lanes[k]:
            o.append(do_unit(u, base + k, a.out, a.only_exact, alt.get(u)))
        return o
    tot = 0
    with ThreadPoolExecutor(jobs) as ex:
        for o in ex.map(lane, range(jobs)):
            for u, n, err in o:
                tot += n
                if err:
                    print('FAIL', u, err[:200])
    print('functions', tot)


if __name__ == '__main__':
    main()
