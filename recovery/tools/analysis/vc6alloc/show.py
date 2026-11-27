#!/usr/bin/env python3
"""show.py FEATURES.pkl CORPUS_DIR ADDR [--model M] [--asm]: one function's units, prediction and listing"""
import sys, os, pickle, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import model
ap = argparse.ArgumentParser()
ap.add_argument('features'); ap.add_argument('corpus'); ap.add_argument('addr')
ap.add_argument('--model', default='candset'); ap.add_argument('--asm', action='store_true')
a = ap.parse_args()
F = pickle.load(open(a.features, 'rb'))
ad = int(a.addr, 16)
f = F[ad]
P = model.params(a.model)
pred = model.simulate(f, P)
print('%08X %s %s regs %s insns %d' % (ad, f['unit'], f['sym'], f['regs'], f['ninsn']))
for k, (u, p) in enumerate(zip(f['units'], pred)):
    print('%2d %-4s pred %-4s %s %-30s refs %2d live %3d-%-3d score %6.1f x%d b%d first %d/%d line %s inter %s' % (
        k, u['reg'], p, '  ' if p == u['reg'] else '!!', u['role'][:30], u['nrefs'], u['lo'], u['hi'], u['_s'], u['xcall'],
        u['byte'], u['firstb'], u['first'], u['line'], f['inter'][k]))
if a.asm:
    d = pickle.load(open(os.path.join(a.corpus, f['unit'].replace('/', '__') + '.pkl'), 'rb'))[ad]
    ins = [x for k, x, c in d['rows'] if x is not None]
    for i, x in enumerate(ins):
        print('   %3d %4x %s' % (i, x[0], x[1]))
