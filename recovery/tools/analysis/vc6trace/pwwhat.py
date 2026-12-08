#!/usr/bin/env python3
"""pwwhat.py PKL TRIGGER WEB LO HI [--mark PTR,...] [--nomark PTR,...] [--drop-ref bN,...] [--reg LABEL=REG[@bN,..] ...]
[--want KIND:bN,...]: per-web placer + run_start replay for WEB at TRIGGER's re-split of a vc6alloc/pwlog.py pickle,
with extra markers carrying WEB in the listed blocks (edge block record pointers or b<num>), existing markers
removed, the web's references in blocks removed, or registers given to other webs' operands. Prints the pieces and
the run starts (mem = the use goes to memory; exit/new = it starts a piece) and the placer's markers.
--want searches instead: one extra marker in each block of LO..HI (edge blocks included), then the predecessor
edges of each block together, and prints every set whose run starts include all the wanted ones."""
import sys, os, pickle, collections, argparse
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../vc6alloc'))
import pwlog, passmodel as PM, resplit

REGN = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 5: 'esp', 6: 'ebp', 7: 'esi', 8: 'edi'}


def load(pkl, trig, web):
    d = pickle.load(open(pkl, 'rb'))
    si = next(i for i, s in enumerate(d['serves']) if s['name'] == trig and s['split'])
    s, stm, succ, order, T0, num = pwlog.inputs(d, si)
    call = next((c for c in s['pw'] if c['web'] == web), None)
    wid = call['wid'] if call else int(web.rsplit('#', 1)[1], 16)
    cls = set(call['cls']) if call else {'eax', 'ecx', 'edx', 'ebx'}
    return dict(s=s, stm=stm, succ=succ, order=order, T0=T0, num=num, call=call, wid=wid, cls=cls, mkn=s.get('mkn', {}))


def replay(D, mark_b=(), nomark_b=(), drop=(), ovr=None):
    """-> (pieces [sorted block numbers], starts [(kind, block number)], placer markers [(kind, block number)])"""
    wid, num = D['wid'], D['num']
    stm = {b: list(v) for b, v in D['stm'].items()}
    for b in drop:
        stm[b] = [dict(st, src=[o for o in st['src'] if not (o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid)],
                       dst=[o for o in st['dst'] if not (o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid)])
                  for st in stm[b]]
    extra = set(); neg = set()
    for b in mark_b:
        sts = stm.get(b, []); ms = [st for st in sts if st['b8'] == 0x1b and not st['b9'] & 1]
        if ms: extra.add(ms[-1]['t'])
        else:
            st = dict(t=-len(extra) - 1000, b8=0x1b, b9=0, src=[], dst=[], mk=None, op=0, b12=0)
            stm[b] = sts[:-1] + [st] + sts[-1:] if sts else [st]; extra.add(st['t'])
    for b in nomark_b:
        for st in stm.get(b, []):
            if st['b8'] == 0x1b: neg.add(st['t'])
    mkn = D['mkn']
    pre = lambda st: st['t'] not in neg and (st['t'] in extra or (st['t'] not in mkn and st.get('mk') is not None
                                                                  and pwlog.has(st, wid)))
    ovr = ovr or {}
    # LABEL=REG gives every operand of LABEL that register; LABEL=REG@bN,bM only the operands in those blocks
    scoped = {lb: (r.split('@')[0], {int(x[1:]) for x in r.split('@')[1].split(',')}) for lb, r in ovr.items() if '@' in r}
    if scoped:
        for b, sts in stm.items():
            stm[b] = [dict(st, src=[dict(o, _reg=scoped[o.get('label')][0]) if o.get('label') in scoped and num[b] in scoped[o.get('label')][1] else o for o in st['src']],
                           dst=[dict(o, _reg=scoped[o.get('label')][0]) if o.get('label') in scoped and num[b] in scoped[o.get('label')][1] else o for o in st['dst']])
                      for st in sts]
    glob = {lb: r for lb, r in ovr.items() if '@' not in r}
    regof = lambda o: o.get('_reg') or glob.get(o.get('label')) or REGN.get(o.get('reg'))
    mk = PM.perweb_rule(wid, D['cls'], D['order'], stm, D['succ'], D['T0'], pre,
                        flags=((D['call'] or {}).get('wfl', 0) >> 16) & 0xff, regof=regof)
    syn = set(); k = 0
    for kind, b, t in mk:
        k += 1; st = dict(t=-100000 - k, b8=0x1b, b9=0, src=[], dst=[], mk=None, op=0, b12=0); syn.add(st['t'])
        sts = stm[b]
        if kind in ('pm1', 'pm3'):
            i = next(j for j, x in enumerate(sts) if x['t'] == t); stm[b] = sts[:i] + [st] + sts[i:]
        else:
            stm[b] = sts[:-1] + [st] + sts[-1:] if sts else [st]
    m = PM.run_start(wid, D['order'], stm, D['succ'], lambda st: st['t'] in syn or pre(st))
    comp = collections.defaultdict(set)
    for (b, io), c in m['piece'].items(): comp[c].add(num[b])
    pieces = sorted((sorted(x for x in bs if x != 65535) for bs in comp.values()), key=lambda v: v[:1])
    starts = [(kk, num[b]) for b, kk, *r in m['starts'] if kk != 'edge']
    return pieces, starts, [(kk, num[b]) for kk, b, t in mk]


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('pkl'); ap.add_argument('trig'); ap.add_argument('web')
    ap.add_argument('lo', type=int); ap.add_argument('hi', type=int)
    ap.add_argument('--mark', default=''); ap.add_argument('--nomark', default='')
    ap.add_argument('--drop-ref', default='', help='b<num>,..: remove the web references in these blocks')
    ap.add_argument('--reg', action='append', default=[], help='LABEL=REG[@bN,..]: give the operands of LABEL (in those blocks) this register')
    ap.add_argument('--want', default='', help='KIND:bN,..: search one-marker and predecessor-edge sets for these starts')
    a = ap.parse_args()
    D = load(a.pkl, a.trig, a.web); num, order = D['num'], D['order']

    def blk(x):
        if x.startswith('b'): return next(p for p in order if num[p] == int(x[1:]))
        return int(x, 16)
    ids = lambda s: [blk(x) for x in s.split(',') if x]
    ovr = dict(x.split('=', 1) for x in a.reg)
    if a.want:
        want = {(w.split(':')[0], int(w.split(':')[1][1:])) for w in a.want.split(',')}
        inr = lambda b: a.lo <= num[b] <= a.hi
        preds = collections.defaultdict(list)
        for b in order:
            for x in D['succ'].get(b, ()): preds[x].append(b)
        cands = [(b,) for b in order if inr(b) or (num[b] == 65535 and any(inr(x) for x in D['succ'].get(b, ())))]
        cands += [tuple(preds[b]) for b in order if inr(b) and len(preds[b]) > 1]
        base = set(replay(D, (), ids(a.nomark), ids(a.drop_ref), ovr)[1])
        print('base starts in range:', sorted(x for x in base if a.lo <= x[1] <= a.hi))
        for c in cands:
            pieces, starts, _ = replay(D, c, ids(a.nomark), ids(a.drop_ref), ovr)
            if want <= set(starts):
                print('  hit: marker in', ','.join('b%d' % num[b] if num[b] != 65535 else '%x' % b for b in c),
                      '| pieces', '; '.join(resplit.rng(p) for p in pieces if any(a.lo <= x <= a.hi for x in p)))
        return
    pieces, starts, mk = replay(D, ids(a.mark), ids(a.nomark), ids(a.drop_ref), ovr)
    for p in pieces:
        if any(a.lo <= b <= a.hi for b in p): print('  piece', resplit.rng(p))
    for kk, b in starts:
        if a.lo <= b <= a.hi: print('  %s b%d' % (kk, b))
    print('  markers:', ' '.join('%s@b%d' % (kk, b) for kk, b in mk if a.lo <= b <= a.hi or b == 65535))


if __name__ == '__main__':
    main()
