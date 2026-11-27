#!/usr/bin/env python3
"""unitset.py CORPUS_DIR [--addr A,..] [--json OUT] [-v]
Candidate-set differences of the non-exact functions (v2 of apply.py's CANDSET class):

 1. units of both listings (features.analyse);
 2. matching in three passes: (a) aligned references with a compatible kind (apply.match_units' size test
    relaxed to "most of the smaller unit's references align"), (b) the same canonical role (slot, `this`, constant,
    `lea:this+K`) on both sides, (c) the same first-definition source line and kind;
 3. every unit left on one side (>= 3 references) is a candidate-set difference, with its kind, its definition
    text, our source line (image units: through the alignment of their references), and what the other side does
    at the aligned places (`other`: the registers/slots/immediates our instructions use where the image's unit is
    referenced), which separates "ours keeps it in memory", "ours recomputes it", "ours holds it in a unit of
    another shape" (split/merged webs);
 4. per function the class CANDSET-REAL when a one-side unit survives all passes.
"""
import sys, os, re, json, pickle, argparse, collections
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import features
import apply as ap_

CANON = re.compile(r'@\d+$')


def canon(u):
    r = CANON.sub('', u['role'])
    r = re.sub(r'\{[^}]*\}', '', r)
    return r


def kindof(u):
    r = u['role']
    if r == 'this':
        return 'this'
    if u['kind'] == 'const':
        return 'const'
    if r.startswith('init#'):
        return 'init'
    if r.startswith('lea:this'):
        return 'lea:this'
    if r.startswith('lea:['):
        return 'lea:slot'
    if r.startswith('lea:'):
        return 'lea:idx'
    if r.startswith('wb['):
        return 'wb'
    if r.startswith('['):
        return 'slot'
    if r.startswith('ret'):
        return 'ret'
    if re.match(r'(dword|word|byte)ptr', r):
        return 'load'
    return 'var'


def align_maps(rows):
    i2o, o2i = {}, {}
    for k, o, c in rows:
        if o is not None and c is not None:
            i2o[o[0]] = c[0]
            o2i[c[0]] = o[0]
    return i2o, o2i


def norm_def(u, texts):
    r = canon(u)
    r = re.sub(r'\b(e[a-d]x|esi|edi|ebx|ebp)\b', 'R', r)
    m = re.search(r'\{(\w+)\}', u['role'])
    if m and m.group(1) != '?':
        return kindof(u) + ':' + m.group(1)
    return kindof(u) + ':' + r


def match(fi, fo, rows, lst=None):
    i2o, o2i = align_maps(rows)
    oidx = {off: j for j, off in enumerate(fo['offs'])}
    owner = collections.defaultdict(list)
    for q, u in enumerate(fo['units']):
        for i in u['refs']:
            owner[i].append(q)
    m = {}
    used = set()
    cand = []
    for p, u in enumerate(fi['units']):
        cnt = collections.Counter()
        for i in u['refs']:
            off = i2o.get(fi['offs'][i])
            j = oidx.get(off) if off is not None else None
            if j is None:
                continue
            for q in owner.get(j, ()):
                cnt[q] += 1
        for q, n in cnt.items():
            v = fo['units'][q]
            if n * 2 >= min(u['nrefs'], v['nrefs']):
                cand.append((-n, p, q))
    for n, p, q in sorted(cand):
        if p in m or q in used:
            continue
        m[p] = q
        used.add(q)
    # (b) canonical role
    byrole = collections.defaultdict(list)
    for q, v in enumerate(fo['units']):
        if q not in used:
            byrole[canon(v)].append(q)
    for p, u in enumerate(fi['units']):
        if p in m:
            continue
        c = canon(u)
        if kindof(u) in ('var', 'load', 'ret', 'init'):
            continue
        for q in byrole.get(c, ()):
            if q not in used:
                m[p] = q
                used.add(q)
                break
    # (c) same kind and normalised definition, overlapping source lines
    if lst is not None:
        olines = {}
        for q, v in enumerate(fo['units']):
            olines[q] = {lst[fo['offs'][i]][0] for i in v['refs'] if fo['offs'][i] in lst}
        for p, u in enumerate(fi['units']):
            if p in m:
                continue
            ln, lns = src_line_of_image_unit(u, fi, rows, lst)
            k = norm_def(u, fi['texts'])
            best = None
            for q, v in enumerate(fo['units']):
                if q in used or norm_def(v, fo['texts']) != k:
                    continue
                ov = len(set(lns) & olines[q])
                if ov and (best is None or ov > best[0]):
                    best = (ov, q)
            if best:
                m[p] = best[1]
                used.add(best[1])
    return m


def src_line_of_image_unit(u, fi, rows, lst):
    i2o, o2i = align_maps(rows)
    ls = collections.Counter()
    for i in u['refs']:
        off = i2o.get(fi['offs'][i])
        if off is not None and off in lst:
            ls[lst[off][0]] += 1
    if not ls:
        return None, []
    return min(ls), sorted(ls)


def other_side(u, fsrc, fdst, rows, src_is_image):
    """what the other side's aligned instructions hold where this unit is referenced"""
    i2o, o2i = align_maps(rows)
    mp = i2o if src_is_image else o2i
    didx = {off: j for j, off in enumerate(fdst['offs'])}
    reg = u['reg']
    seen = collections.Counter()
    n = 0
    for i in u['refs']:
        t = fsrc['texts'][i]
        off = mp.get(fsrc['offs'][i])
        if off is None:
            seen['<unaligned>'] += 1
            continue
        n += 1
        t2 = fdst['texts'][didx[off]]
        # position of reg in t; take the token at the same position in t2
        a = re.split(r'([,\s\[\]+*])', t)
        b = re.split(r'([,\s\[\]+*])', t2)
        tok = None
        if len(a) == len(b):
            for x, y in zip(a, b):
                if x == reg and y != reg:
                    tok = y
                    break
                if x == reg:
                    tok = y
        if tok is None:
            tok = '~' + t2[:28]
        if re.fullmatch(r'-?(0x[0-9a-f]+|\d+)', tok or ''):
            tok = '#imm'
        seen[tok] += 1
    return seen


def analyse(f):
    fi = features.analyse(f, 'image')
    fo = features.analyse(f, 'ours')
    if not fi or not fo:
        return None
    lst = {off: (ln, tx) for off, ln, tx in f['cod'][0]} if f['cod'] else {}
    m = match(fi, fo, f['rows'], lst)
    mo = set(m.values())
    only_i, only_o = [], []
    for p, u in enumerate(fi['units']):
        if p in m or u['nrefs'] < 3:
            continue
        ln, lns = src_line_of_image_unit(u, fi, f['rows'], lst)
        only_i.append(dict(reg=u['reg'], role=u['role'], kind=kindof(u), refs=u['nrefs'], line=ln, lines=lns[:8],
                           defs=[fi['texts'][d] for d in sorted(u['refs'])[:2]], xcall=u['xcall'],
                           other=dict(other_side(u, fi, fo, f['rows'], True).most_common(4))))
    for q, u in enumerate(fo['units']):
        if q in mo or u['nrefs'] < 3:
            continue
        lns = sorted({lst[fo['offs'][i]][0] for i in u['refs'] if fo['offs'][i] in lst})
        only_o.append(dict(reg=u['reg'], role=u['role'], kind=kindof(u), refs=u['nrefs'], line=u['line'], lines=lns[:8],
                           defs=[fo['texts'][d] for d in sorted(u['refs'])[:2]], xcall=u['xcall'],
                           other=dict(other_side(u, fo, fi, f['rows'], False).most_common(4))))
    return dict(sym=f['sym'], diff=f['diff'], nunits=(len(fi['units']), len(fo['units'])), matched=len(m),
                only_i=only_i, only_o=only_o, cls='CANDSET-REAL' if (only_i or only_o) else 'SAME-SET')


def shape(d):
    """one-word reading of a one-side unit from what the other side has there"""
    o = d['other']
    tot = sum(o.values()) or 1
    top, n = max(o.items(), key=lambda t: t[1]) if o else ('', 0)
    if top == '#imm' and n * 2 >= tot:
        return 'other-side-immediate'
    if top.startswith('~') or top == '<unaligned>':
        return 'other-side-reshaped'
    if re.fullmatch(r'e[a-d]x', top):
        return 'other-side-scratch'
    if re.fullmatch(r'e(si|di|bx|bp)', top):
        return 'other-side-other-unit'
    if 'ptr' in top or top.startswith('[') or top in ('dword', 'word', 'byte'):
        return 'other-side-memory'
    return 'other-side-' + top[:10]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('corpus')
    ap.add_argument('--addr')
    ap.add_argument('--json')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    want = {int(x, 16) for x in a.addr.split(',')} if a.addr else None
    res = {}
    for fn in sorted(os.listdir(a.corpus)):
        if not fn.endswith('.pkl'):
            continue
        d = pickle.load(open(os.path.join(a.corpus, fn), 'rb'))
        unit = fn[:-4].replace('__', '/')
        for addr, f in d.items():
            if f['exact'] or (want and addr not in want):
                continue
            try:
                r = analyse(f)
            except Exception as e:
                print('ERR %08X %s' % (addr, e), file=sys.stderr)
                continue
            if r:
                r['unit'] = unit
                for x in r['only_i'] + r['only_o']:
                    x['shape'] = shape(x)
                res['%08X' % addr] = r
    cls = collections.Counter(r['cls'] for r in res.values())
    kinds = collections.Counter()
    shapes = collections.Counter()
    for r in res.values():
        for side in ('only_i', 'only_o'):
            for x in r[side]:
                kinds[(side, x['kind'])] += 1
                shapes[(side, x['shape'])] += 1
    print('functions', len(res), dict(cls))
    print('kinds', sorted(kinds.items(), key=lambda t: -t[1]))
    print('shapes', sorted(shapes.items(), key=lambda t: -t[1]))
    for addr, r in sorted(res.items(), key=lambda t: t[1]['diff']):
        if r['cls'] != 'CANDSET-REAL':
            continue
        print('%s %-24s %-40s diff %4d units %d/%d matched %d' % (addr, r['unit'][4:], r['sym'][:40], r['diff'],
                                                                   r['nunits'][0], r['nunits'][1], r['matched']))
        if a.v:
            for side in ('only_i', 'only_o'):
                for x in r[side]:
                    print('   %s %-4s %-8s %-26s refs %2d L%-5s %-22s %s | %s' % (
                        'IMG ' if side == 'only_i' else 'OURS', x['reg'], x['kind'], x['role'][:26], x['refs'],
                        x['line'], x['shape'][11:], x['other'], x['defs'][0][:40]))
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
