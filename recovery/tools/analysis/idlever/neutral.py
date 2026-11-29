#!/usr/bin/env python3
"""neutral.py FEALL.json [--n 12] [--per 15] [--seed 1] [--json OUT]: held-out check of the first-mention model on
byte-exact functions (the allocator's ground truth). For a random sample of fe-exact functions, every premention.py
candidate `(void)(EXPR);` is compiled and compared with the image (= with the unchanged code). The model says such a
statement emits no code and only renumbers symbols, so a changed function must differ in register choice, operand
order or instruction order only (same instruction multiset with registers masked), never in structure.
Each variant is classed: same (still exact) / perm (registers or order only) / struct (anything else) / fail.
Lane FE_PFX_BASE (one lane). Run from the worktree root."""
import sys, os, re, json, random, argparse, collections
R = os.getcwd(); sys.path.insert(0, R + '/recovery/tools'); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fe, premention
REG = re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?[sb]p)\b')
def masked(t): return REG.sub('R', t)
def classify(rows):
    a = collections.Counter(); b = collections.Counter(); n = 0
    for k, o, c in rows:
        if k == '  ': continue
        n += 1
        if o is not None: a[masked(o[1])] += 1
        if c is not None: b[masked(c[1])] += 1
    if n == 0: return 'same'
    return 'perm' if a == b else 'struct'
def main():
    ap = argparse.ArgumentParser(); ap.add_argument('feall'); ap.add_argument('--n', type=int, default=12); ap.add_argument('--per', type=int, default=15)
    ap.add_argument('--seed', type=int, default=1); ap.add_argument('--json')
    ap.add_argument('--mid', action='store_true', help='place each pre-mention at a random statement start inside the body '
                    '(premention.py --mid positions: before the first mention, past the top class) instead of the top')
    a = ap.parse_args(); pfx = int(os.environ.get('FE_PFX_BASE', '4'))
    d = [x for x in json.load(open(a.feall)) if x['exact'] and x.get('img', 0) >= 150 and '/caviar' not in x['unit']]
    random.seed(a.seed); random.shuffle(d)
    tally = collections.Counter(); out = []; done = 0
    for x in d:
        if done >= a.n: break
        unit, addr = x['unit'], x['addr']
        text = open(R + '/' + unit, encoding='latin-1').read()
        try: b, e = premention.find_function(text, addr)
        except SystemExit: continue
        cands = premention.candidates(text[b + 1:e], text[max(0, b - 600):b])
        if a.mid:
            deck = premention.mid_deck(text, b, e, cands)
            random.shuffle(deck); deck = deck[:a.per]
            cands = [k[1] + ' @' + k[0] for k, t in deck]; texts = [t for k, t in deck]
        else:
            random.shuffle(cands); cands = cands[:a.per]
            texts = [text[:b + 1] + '\n    (void)(%s);' % c + text[b + 1:] for c in cands]
        if not cands: continue
        done += 1; per = collections.Counter()
        for c, vt in zip(cands, texts):
            src = '%s/build/recovery/fe/neutral_%d.cpp' % (R, pfx)
            open(src, 'w', encoding='latin-1').write(vt)
            obj, err = fe.compile_unit(unit, src, pfx, int(addr, 16))
            if obj is None: per['fail'] += 1; continue
            r = fe.evaluate(obj, open(src, encoding='latin-1').read(), int(addr, 16))
            if 'error' in r: per['fail'] += 1; continue
            k = classify(r['rows']); per[k] += 1
            out.append(dict(unit=unit, addr=addr, expr=c, cls=k, diff=r['diff']))
        tally.update(per)
        print('%s %s %s' % (addr, unit, dict(per)), flush=True)
    print('total', dict(tally))
    if a.json: json.dump(out, open(a.json, 'w'), indent=0)
if __name__ == '__main__': main()
