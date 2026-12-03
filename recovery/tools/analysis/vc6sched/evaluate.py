#!/usr/bin/env python3
"""evaluate.py <corpus dir> <feall.json> [--show N] [--json OUT]

Order accuracy of the predictors in model.py on the exact corpus (our listing == image, so the traced emission
order is the image's order). Independent pairs = two emitted instructions of one window with no dependence path
between them. Reports, train vs held-out (crc32(unit) % 5 == 0): pairwise accuracy, per-window and per-function
all-right rates, and the replay's cycle agreement with the traced issue cycles.
The model has no fitted parameters (the /G5 tables are read from the traced compile); its rules were read from
C2.DLL and debugged on mismatching windows of both splits, so held-out is a consistency check, not a blind test."""
import sys, os, argparse, collections, json
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import data, model


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('cdir'); ap.add_argument('feall');     ap.add_argument('--show', type=int, default=0); ap.add_argument('--json')
    a = ap.parse_args()
    fns = list(data.corpus(a.cdir, a.feall, 'exact'))
    M = model.G5(data.ptab(a.cdir))
    preds = collections.OrderedDict([('position', model.p_position), ('priority', model.p_priority), ('list', model.p_list),
                                     ('replay-nopair', lambda n: model.p_replay(n, None)), ('g5', lambda n: [i for i, c, u in model.replay_g5(n, MU[0])])])
    MU = [M]
    st = {(p, h): collections.Counter() for p in preds for h in (0, 1)}
    issue_eq = collections.Counter(); bad = []
    for u, s, info, ws in fns:
        MU[0] = M.for_unit(u)
        h = int(data.heldout(u)); fok = {p: True for p in preds}; any_pair = False
        for w in ws:
            nodes = w['nodes']; em = [x['i'] for x in sorted(nodes, key=lambda x: x['seq']) if x['off'] is not None]
            truth = [x['i'] for x in sorted([x for x in nodes if x['off'] is not None], key=lambda x: x['off'])]
            issue_eq[(h, em == truth)] += 1
            rank_t = {i: k for k, i in enumerate(truth)}
            pairs = [(i, j) for k, i in enumerate(truth) for j in truth[k + 1:] if data.indep(nodes, i, j)]
            if not pairs: continue
            any_pair = True
            for p, f in preds.items():
                o = [i for i in f(nodes) if i in rank_t]; r = {i: k for k, i in enumerate(o)}
                c = st[(p, h)]; good = sum(r[i] < r[j] for i, j in pairs)
                c['pairs'] += len(pairs); c['good'] += good; c['win'] += 1; c['winok'] += good == len(pairs)
                if good != len(pairs):
                    fok[p] = False
                    if p == 'g5' and len(bad) < 100000: bad.append((u, s, w, o, truth))
            if True:
                rc = model.replay_g5(nodes, MU[0]); c = st[('g5', h)]
                c['cyc_n'] += len(rc); c['cyc_ok'] += sum(nodes[i]['cyc'] == cy for i, cy, u in rc)
                c['wcyc'] += 1; c['wcyc_ok'] += all(nodes[i]['cyc'] == cy for i, cy, u in rc)
        if any_pair:
            for p in preds:
                st[(p, h)]['fn'] += 1; st[(p, h)]['fnok'] += fok[p]
    print('issue order == emitted order (windows): train %d/%d, held-out %d/%d' % (
        issue_eq[(0, True)], issue_eq[(0, True)] + issue_eq[(0, False)], issue_eq[(1, True)], issue_eq[(1, True)] + issue_eq[(1, False)]))
    print('functions: %d exact traced (%d held out)' % (len(fns), sum(data.heldout(u) for u, *_ in fns)))
    print('| predictor | split | independent pairs | pairwise acc | windows all-right | functions all-right |')
    print('| --- | --- | --- | --- | --- | --- |')
    res = {}
    for p in preds:
        for h in (0, 1):
            c = st[(p, h)]
            res['%s/%s' % (p, 'held' if h else 'train')] = dict(c)
            print('| %s | %s | %d | %.4f | %.4f (%d/%d) | %.4f (%d/%d) |' % (p, 'held-out' if h else 'train', c['pairs'], c['good'] / max(1, c['pairs']),
                  c['winok'] / max(1, c['win']), c['winok'], c['win'], c['fnok'] / max(1, c['fn']), c['fnok'], c['fn']))
    for h in (0, 1):
        c = st[('g5', h)]; print('g5 replay: issue cycle agreement %s: nodes %.4f, windows %.4f' % ('held-out' if h else 'train', c['cyc_ok'] / max(1, c['cyc_n']), c['wcyc_ok'] / max(1, c['wcyc'])))
    if a.json: json.dump(res, open(a.json, 'w'), indent=1)
    for u, s, w, o, truth in bad[:a.show]:
        nodes = w['nodes']
        print('\n%s %s' % (u, s))
        for i in truth: x = nodes[i]; print('   %-4s pos %-3d h %-2d ld %d cyc %-3d e %-3s op %-4s %-12s %s' % ('*' if o.index(i) != truth.index(i) else '', x['pos'], x['h'], x['load'], x['cyc'], x['early'], x['op'], x['cls'], x['text']))
        print('   predicted: %s' % ' '.join('%d' % nodes[i]['pos'] for i in o))


if __name__ == '__main__':
    main()
