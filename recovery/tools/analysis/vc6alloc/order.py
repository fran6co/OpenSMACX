#!/usr/bin/env python3
"""order.py FEATURES.pkl [--model M,..] [--split S] [--fit] [--dump N]
Serving-order labels read from exact listings under first-free assignment (rule 2/4e):
  a unit U in register k could take every lower register j (not excluded for it); so for each j < k some
  interfering unit holding regs[j] was served before U.  When exactly one interfering unit holds regs[j], that
  unit was certainly served first: a labelled pair (earlier, later).
Prints, per priority model, the fraction of labelled pairs it orders right (the clean metric of a priority
function, free of cascades), split by the kinds of the two units.  --fit trains a pairwise logistic model on
feature differences (train split) and reports it on the test split with its weights: a screen for which
mechanistic terms the hand model lacks, not a model to ship."""
import sys, os, math, random, argparse, collections, pickle
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import model


def labelled(f):
    U = f['units']
    regs = f['regs']
    out = []
    for i, u in enumerate(U):
        if u['fixed'] or u['reg'] not in regs:
            continue
        k = regs.index(u['reg'])
        for j in range(k):
            r = regs[j]
            if r in u['excl'] or (u['byte'] and r != 'ebx'):
                continue
            if r == 'ebx' and u['reg'] == 'ebp':
                continue  # 4j (ebx left to a byte unit) makes this one ambiguous
            hold = [x for x in f['inter'][i] if U[x]['reg'] == r]
            if len(hold) == 1 and not U[hold[0]]['fixed']:
                out.append((hold[0], i))
    return out


def feats(f, u):
    blocks = f['blocks']
    dmax = max([blocks[b]['depth'] for b in u['refb']] or [0])
    w2 = sum(k * 2 ** blocks[b]['depth'] for b, k in u['refb'].items())
    return dict(score=u['_s'], refs=u['nrefs'], w2=w2, lg=math.log1p(max(u['_s'], 0)), live=u['nlive'] / 10.0,
                nb=(len(u['refb']) + len(u['liveb'])) / 4.0, liveb=len(u['liveb']) / 4.0, dmax=dmax, xcall=int(u['xcall']),
                first=u['first'] / 10.0, firstb=u['firstb'] / 4.0, defs=u['ndefs'], const=int(u['kind'] == 'const'),
                this=int(u['kind'] == 'this'), slot=int(u['kind'] == 'slot'), leaidx=int(u['kind'] == 'lea:idx'),
                leathis=int(u['kind'] == 'lea:this'), ret=int(u['kind'] == 'ret'),
                param=int(u['kind'] == 'slot' and u['role'].startswith('[') and not u['role'].startswith('[-')),
                per=(u['_s'] / max(1, len(u['refb']) + len(u['liveb']))))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('features')
    ap.add_argument('--model', default='rule4,rule4b,candset,candset+constw=0.5')
    ap.add_argument('--split', default='all')
    ap.add_argument('--fit', action='store_true')
    ap.add_argument('--dump', type=int, default=0)
    a = ap.parse_args()
    F, addrs = model.load(a.features, a.split)
    for name in a.model.split(','):
        P = model.params(name)
        ok = tot = 0
        byk = collections.defaultdict(lambda: [0, 0])
        bad = []
        for ad in addrs:
            f = F[ad]
            model.prep(f, P)
            for e, l in labelled(f):
                U = f['units']
                h = model.better(U[e], U[l], P)
                ok += h
                tot += 1
                k = (U[e]['kind'], U[l]['kind'])
                byk[k][0] += h
                byk[k][1] += 1
                if not h:
                    bad.append((ad, e, l))
        print('%-40s pairs %5d/%5d %5.1f%%' % (name, ok, tot, 100.0 * ok / max(1, tot)))
        for k, v in sorted(byk.items(), key=lambda kv: -kv[1][1])[:14]:
            print('     %-22s %5.1f%% of %d' % ('%s>%s' % k, 100.0 * v[0] / v[1], v[1]))
        random.seed(1)
        for ad, e, l in random.sample(bad, min(a.dump, len(bad))):
            f = F[ad]
            U = f['units']
            print('  BAD %08X %-40s earlier %s %s(%.1f r%d L%d) later %s %s(%.1f r%d L%d)' % (
                ad, f['sym'][:40], U[e]['reg'], U[e]['role'][:20], U[e]['_s'], U[e]['nrefs'], U[e]['nlive'],
                U[l]['reg'], U[l]['role'][:20], U[l]['_s'], U[l]['nrefs'], U[l]['nlive']))
    if a.fit:
        Fall = pickle.load(open(a.features, 'rb'))
        P = model.params('candset+constw=0.5')
        data = {'train': [], 'test': []}
        for ad, f in Fall.items():
            if f.get('asm'):
                continue
            model.prep(f, P)
            sp = 'test' if model.held_out(f['unit']) else 'train'
            for e, l in labelled(f):
                fe_, fl = feats(f, f['units'][e]), feats(f, f['units'][l])
                x = {k: fe_[k] - fl[k] for k in fe_}
                # both orientations
                data[sp].append((x, 1))
                data[sp].append(({k: -v for k, v in x.items()}, 0))
        keys = sorted(data['train'][0][0])
        sd = {k: math.sqrt(sum(x[k] ** 2 for x, y in data['train']) / len(data['train'])) or 1 for k in keys}
        w = {k: 0.0 for k in keys}
        random.seed(0)
        tr = data['train'][:]
        for ep in range(30):
            random.shuffle(tr)
            lr = 0.05 / (1 + ep)
            for x, y in tr:
                z = sum(w[k] * x[k] / sd[k] for k in keys)
                p = 1 / (1 + math.exp(-max(-30, min(30, z))))
                g = y - p
                for k in keys:
                    w[k] += lr * (g * x[k] / sd[k] - 1e-4 * w[k])
        for sp in ('train', 'test'):
            ok = sum((sum(w[k] * x[k] / sd[k] for k in keys) > 0) == (y == 1) for x, y in data[sp])
            print('fit %s %d/%d %.1f%%' % (sp, ok, len(data[sp]), 100.0 * ok / len(data[sp])))
        for k in sorted(keys, key=lambda k: -abs(w[k])):
            print('   %-8s %+.3f (per unit %+.3f)' % (k, w[k], w[k] / sd[k]))


if __name__ == '__main__':
    main()
