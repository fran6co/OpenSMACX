#!/usr/bin/env python3
"""apply.py CORPUS_DIR [--addr A,..] [--model M] [--json OUT] [--max-diff N] [-v]
The predictor applied to the non-exact functions of a corpus (corpus.py):

 1. units of both listings (features.analyse), matched image <-> ours by their aligned references;
 2. model check: the simulation of OUR units must give our registers (`ours ok a/b`), and of the image's units the
    image's registers (`image ok a/b`); a function whose own sides the model does not reproduce is reported as
    MODEL-MISS (the lead is the model's, not the source's);
 3. disputes: matched interfering pairs the image serves in one order and ours in the other (serving order from
    first-free labels, as pairs.py), with our model scores; the GAP is how much weight the image's earlier unit
    lacks in ours (score units: one reference in block b weighs n_b * 2^depth(b));
 4. levers: for the lagging unit, the blocks of its live range in ours where ONE added reference closes the gap
    (heaviest first), with our source lines; and for the leading unit, the blocks where it is referenced that
    carry enough weight that removing one reference closes it; plus candidate-set differences (units on one side).
Lead classes: ORDER (a pure serving-order swap, model reproduces both sides), CANDSET (a unit present on one
side only), MODEL-MISS.  Rank: ORDER with the smallest gap first."""
import sys, os, re, json, math, pickle, argparse, collections
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import features
import model
import order as pairsmod


def name_unit(u, f, side, cod_lst, offs):
    """a source-level name for a unit of OUR listing: slot name, this, or the variable stored/loaded at its refs"""
    if u['role'] == 'this':
        return 'this'
    m = re.search(r'\{(\w+)\}', u['role'])
    if m and m.group(1) != '?':
        return m.group(1)
    if side != 'ours' or not cod_lst:
        return None
    names = collections.Counter()
    for i in u['refs']:
        t = cod_lst.get(offs[i], (None, ''))[1]
        for v in re.findall(r'_(\w+?)\$(?:\d+)?\[', t):
            names[v] += 1
    return names.most_common(1)[0][0] if names else None


def match_units(fi, fo, rows):
    """image unit index -> our unit index by aligned references"""
    i2o = {}
    for k, o, c in rows:
        if o is not None and c is not None:
            i2o[o[0]] = c[0]
    oidx = {off: j for j, off in enumerate(fo['offs'])}
    ref_owner = collections.defaultdict(list)
    for q, u in enumerate(fo['units']):
        for i in u['refs']:
            ref_owner[i].append(q)
    out = {}
    for p, u in enumerate(fi['units']):
        cnt = collections.Counter()
        for i in u['refs']:
            off = i2o.get(fi['offs'][i])
            j = oidx.get(off) if off is not None else None
            if j is None:
                continue
            for q in ref_owner.get(j, ()):
                cnt[q] += 1
        if cnt:
            q, n = cnt.most_common(1)[0]
            v = fo['units'][q]
            # the same unit on both sides: most references aligned and a similar size (a whole web matched to a
            # piece of it is a candidate-set difference, not an order dispute)
            if n * 2 >= min(len(u['refs']), len(v['refs'])) and max(u['nrefs'], v['nrefs']) <= 2 * min(u['nrefs'], v['nrefs']) + 1 \
                    and max(u['nlive'], v['nlive']) <= 2 * min(u['nlive'], v['nlive']) + 4:
                out[p] = q
    return out


def serve_order(f):
    """set of (earlier, later) pairs certain from first-free"""
    return set(pairsmod.labelled(f))


def drops(fo, y, P):
    """blocks where the lagging unit y (ours) is referenced, heaviest first: removing one reference there lowers it
    by that weight"""
    nbk = fo['_nbk']
    u = fo['units'][y]
    out = []
    for b, k in u['refb'].items():
        bl = fo['blocks'][b]
        w = nbk.get(b, 1) * P['dbase'] ** bl['depth'] * (0.5 if bl['case'] and P['case'] else 1)
        if u['kind'] == 'const':
            w *= P['constw']
        out.append((w, b, bl['depth'], k, bl['lines']))
    out.sort(key=lambda t: -t[0])
    return out[:4]


def levers(fo, x, gap, P):
    """blocks where one more reference of unit x (ours) adds > gap"""
    nbk = fo['_nbk']
    out = []
    u = fo['units'][x]
    for b in sorted(set(u['refb']) | set(u['liveb'])):
        bl = fo['blocks'][b]
        # a new reference in a block x is only live through also removes the 4b penalty there
        w = (nbk.get(b, 0) + (0 if b in u['refb'] else 1)) * P['dbase'] ** bl['depth'] * (0.5 if bl['case'] and P['case'] else 1)
        if b not in u['refb'] and P['pen']:
            w += P['pen'] * nbk.get(b, 0) * P['dbase'] ** bl['depth']
        if u['kind'] == 'const':
            w *= P['constw']
        out.append((w, b, bl['depth'], bl['lines']))
    out.sort(key=lambda t: -t[0])
    return [t for t in out if t[0] > gap][:6], (out[0][0] if out else 0)


def analyse_fn(f, P, verbose=False):
    fi = features.analyse(f, 'image')
    fo = features.analyse(f, 'ours')
    if not fi or not fo:
        return None
    cod_lst = {off: (ln, tx) for off, ln, tx in f['cod'][0]} if f['cod'] else {}
    res = dict(sym=f['sym'], diff=f['diff'], regs_i=fi['regs'], regs_o=fo['regs'])
    # model check on each side
    for tag, g in (('image', fi), ('ours', fo)):
        pred = model.simulate(g, P)
        ok = sum(1 for u, p in zip(g['units'], pred) if not u['fixed'] and p == u['reg'])
        tot = sum(1 for u in g['units'] if not u['fixed'])
        res[tag + '_ok'] = (ok, tot)
        res[tag + '_pred'] = pred
    m = match_units(fi, fo, f['rows'])
    for p, u in enumerate(fi['units']):
        u['_name'] = None
    for q, u in enumerate(fo['units']):
        u['_name'] = name_unit(u, fo, 'ours', cod_lst, fo['offs'])
    for p, q in m.items():
        fi['units'][p]['_name'] = fo['units'][q]['_name']
    so_i = serve_order(fi)
    so_o = serve_order(fo)
    disputes = []
    for e, l in so_i:
        if e in m and l in m:
            qe, ql = m[e], m[l]
            if (ql, qe) in so_o or (fo['units'][ql]['reg'] != fo['units'][qe]['reg'] and ql in fo['inter'][qe] and
                                    fo['regs'].index(fo['units'][ql]['reg']) < fo['regs'].index(fo['units'][qe]['reg'])):
                ue, ul = fo['units'][qe], fo['units'][ql]
                gap = ul['_s'] - ue['_s']
                lv, wmax = levers(fo, qe, gap, P)
                disputes.append(dict(img=(fi['units'][e]['reg'], fi['units'][l]['reg']), ours=(ue['reg'], ul['reg']),
                                     lead=dict(role=ue['role'], name=ue['_name'], score=ue['_s'], line=ue['line'],
                                               refs=ue['nrefs'], xcall=ue['xcall']),
                                     lag=dict(role=ul['role'], name=ul['_name'], score=ul['_s'], line=ul['line'],
                                              refs=ul['nrefs'], xcall=ul['xcall']),
                                     gap=gap, levers=lv, wmax=wmax, drops=drops(fo, ql, P),
                                     model_ours=model.better(ul, ue, P),
                                     model_img=model.better(fi['units'][e], fi['units'][l], P)))
    # candidate-set differences: units on one side only (with >= 3 references)
    mo = set(m.values())
    only_i = [dict(reg=u['reg'], role=u['role'], refs=u['nrefs'], name=u['_name'], line=u['line'])
              for p, u in enumerate(fi['units']) if p not in m and u['nrefs'] >= 3]
    only_o = [dict(reg=u['reg'], role=u['role'], refs=u['nrefs'], name=u['_name'], line=u['line'])
              for q, u in enumerate(fo['units']) if q not in mo and u['nrefs'] >= 3]
    # memory homes the image keeps in a slot that ours enregisters and the reverse are read from only_*
    res.update(disputes=disputes, only_i=only_i, only_o=only_o, nunits=(len(fi['units']), len(fo['units'])))
    oi, ti = res['image_ok']
    oo, to = res['ours_ok']
    for d in disputes:
        d['explained'] = d['model_ours'] and d['model_img']
        # which side's source carries weight the listing does not show (MATCHING_GUIDE 2.7 "Tail-merged references
        # count"): the model reproduces one side's order from that side's instructions and not the other's
        d['kind'] = ('ORDER' if d['explained'] else 'HIDDEN-OURS' if d['model_img'] else
                     'HIDDEN-IMAGE' if d['model_ours'] else 'UNEXPLAINED')
    kinds = {d['kind'] for d in disputes}
    if 'ORDER' in kinds:
        res['cls'] = 'ORDER'
    elif 'HIDDEN-OURS' in kinds:
        res['cls'] = 'HIDDEN-OURS'
    elif 'HIDDEN-IMAGE' in kinds:
        res['cls'] = 'HIDDEN-IMAGE'
    elif disputes:
        res['cls'] = 'ORDER-MODEL-MISS'
    elif only_i or only_o:
        res['cls'] = 'CANDSET'
    else:
        res['cls'] = 'OTHER'
    return res


def fmt(addr, unit, r):
    out = ['%08X %-28s %-44s diff %4d  %-16s image ok %d/%d ours ok %d/%d units %d/%d regs %s/%s' % (
        addr, unit[4:], r['sym'][:44], r['diff'], r['cls'], r['image_ok'][0], r['image_ok'][1], r['ours_ok'][0],
        r['ours_ok'][1], r['nunits'][0], r['nunits'][1], len(r['regs_i']), len(r['regs_o']))]
    for d in sorted(r['disputes'], key=lambda d: (d['kind'] == 'UNEXPLAINED', not d['explained'], d['gap']))[:6]:
        L, G = d['lead'], d['lag']
        out.append('   ORDER image serves %s(%s, L%s) before %s(%s); ours %s %.1f < %s %.1f: gap %.1f%s%s' % (
            L['name'] or L['role'][:24], d['img'][0], L['line'], G['name'] or G['role'][:24], d['img'][1],
            L['name'] or L['role'][:20], L['score'], G['name'] or G['role'][:20], G['score'], d['gap'],
            '' if d['model_ours'] else ' [model mis-orders ours]', '' if d['model_img'] else ' [model mis-orders image]'))
        if d['kind'] == 'HIDDEN-OURS':
            out.append('      HIDDEN-OURS: our listing ranks %s first but our compile serves %s first: our source has references '
                       'of %s that leave no instruction (merged copies of a statement in several arms, or a goto/join), '
                       'or fewer of %s: write the shared statement once after the join (say_orders), mergescan.py' % (
                           L['name'] or L['role'][:20], G['name'] or G['role'][:20], G['name'] or G['role'][:20],
                           L['name'] or L['role'][:20]))
        elif d['kind'] == 'HIDDEN-IMAGE':
            out.append('      HIDDEN-IMAGE: the image serves %s first against its own counts: the original wrote statements '
                       'naming %s in several arms that VC6 cross-jumped (popp): write the merged statement out per arm' % (
                           L['name'] or L['role'][:20], L['name'] or L['role'][:20]))
        for w, b, dep, lines in (d['levers'][:3] if d['explained'] else ()):
            out.append('      +1 ref of %s in block %d (depth %d, weight %.1f) lines %s' % (
                L['name'] or L['role'][:20], b, dep, w, ','.join(map(str, lines[:8]))))
        if d['explained'] and not d['levers'] and d['wmax'] > 0:
            out.append('      no single reference closes it: %d refs of %s in its heaviest block (weight %.1f)' % (
                math.floor(d['gap'] / d['wmax']) + 1, L['name'] or L['role'][:20], d['wmax']))
        if d['explained']:
            for w, b, dep, k, lines in d['drops'][:2]:
                out.append('      or -%d ref(s) of %s: block %d (depth %d, weight %.1f, %d refs) lines %s' % (
                    math.floor(d['gap'] / w) + 1, G['name'] or G['role'][:20], b, dep, w, k, ','.join(map(str, lines[:8]))))
    for u in r['only_i'][:4]:
        out.append('   CANDSET image only %-4s %-30s refs %d (name %s)' % (u['reg'], u['role'][:30], u['refs'], u['name']))
    for u in r['only_o'][:4]:
        out.append('   CANDSET ours only  %-4s %-30s refs %d (name %s, L%s)' % (u['reg'], u['role'][:30], u['refs'], u['name'], u['line']))
    return '\n'.join(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('corpus')
    ap.add_argument('--addr', default='')
    ap.add_argument('--model', default=model.DEFAULT)
    ap.add_argument('--json')
    ap.add_argument('--max-diff', type=int, default=100000)
    a = ap.parse_args()
    P = model.params(a.model)
    want = {int(x, 16) for x in a.addr.split(',') if x}
    allr = []
    for fn in sorted(os.listdir(a.corpus)):
        if not fn.endswith('.pkl'):
            continue
        d = pickle.load(open(os.path.join(a.corpus, fn), 'rb'))
        unit = fn[:-4].replace('__', '/')
        for addr, f in sorted(d.items()):
            if f['exact'] or (want and addr not in want) or f['diff'] > a.max_diff:
                continue
            try:
                r = analyse_fn(f, P)
            except Exception as e:
                print('ERR %08X %s %r' % (addr, f['sym'], e))
                continue
            if r is None:
                continue
            allr.append((addr, unit, r))
    order = {'ORDER': 0, 'HIDDEN-OURS': 1, 'HIDDEN-IMAGE': 2, 'CANDSET': 3, 'ORDER-MODEL-MISS': 4, 'OTHER': 5}
    allr.sort(key=lambda t: (order[t[2]['cls']], min([d['gap'] for d in t[2]['disputes'] if d['explained']] or [1e9]), t[2]['diff']))
    cnt = collections.Counter(r['cls'] for _, _, r in allr)
    mi = [sum(r['image_ok'][k] for _, _, r in allr) for k in (0, 1)]
    mo = [sum(r['ours_ok'][k] for _, _, r in allr) for k in (0, 1)]
    print('non-exact functions %d  classes %s  model reproduces image units %d/%d, our units %d/%d' % (
        len(allr), dict(cnt), mi[0], mi[1], mo[0], mo[1]))
    for addr, unit, r in allr:
        print(fmt(addr, unit, r))
    if a.json:
        json.dump([dict(addr='%08X' % ad, unit=u, **{k: v for k, v in r.items() if not k.endswith('_pred')}) for ad, u, r in allr],
                  open(a.json, 'w'), indent=1, default=str)


if __name__ == '__main__':
    main()
