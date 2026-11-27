#!/usr/bin/env python3
"""classes.py CORPUS_DIR [--json OUT] [-v] : which allocation decision each differing fe row of a non-exact function
belongs to.  Each `!!` row pair (image, ours) is normalised step by step and classed by the first normalisation
under which the two instructions become equal:
  scratch   eax/ecx/edx (and sub-registers) abstracted          callee   esi/edi/ebx/ebp abstracted
  regs      every register abstracted (a scratch/callee mix)     slot     frame offsets abstracted ([ebp-N], [esp+N])
  reg+slot  registers and frame offsets abstracted               other    opcode/operand shape (not allocation)
  insdel    a row present on one side only (scheduling, a different instruction count)
`!>` rows (same instruction, different local jump target) are `target`.  Per function the dominant class and the
mix; overall, how many non-exact functions are pure register/slot differences (equal instruction counts and no
`other`/`insdel` rows)."""
import sys, os, re, json, pickle, argparse, collections

SCR = r'\b(e?[abcd]x|[abcd][lh])\b'
SCRATCH = re.compile(r'\b(eax|ecx|edx|ax|cx|dx|al|cl|dl|ah|ch|dh)\b')
CALLEE = re.compile(r'\b(esi|edi|ebx|ebp|si|di|bx|bl|bh|bp)\b')
SLOT = re.compile(r'\[(ebp|esp)( [-+] (0x[0-9a-f]+|\d+))?\]')
SLOTX = re.compile(r'\[(ebp|esp|R|C)( [-+] (0x[0-9a-f]+|\d+))\]')


def norm(t, scratch=False, callee=False, slot=False):
    if slot:
        t = SLOT.sub('[FRAME]', t)
    if scratch:
        t = SCRATCH.sub('R', t)
    if callee:
        t = re.sub(r'\[ebp ([-+])', r'[EBP \1', t)  # keep frame bases out of the callee abstraction
        t = CALLEE.sub('C', t)
    if scratch and callee:
        t = t.replace('C', 'R')
    if slot:
        t = re.sub(r'\[(EBP|esp|R|C) [-+] (0x[0-9a-f]+|\d+)\]', '[FRAME]', t)
    return t


def classify(a, b):
    if a == b:
        return 'same'
    for cls, kw in (('scratch', dict(scratch=True)), ('callee', dict(callee=True)), ('regs', dict(scratch=True, callee=True)),
                    ('slot', dict(slot=True)), ('reg+slot', dict(scratch=True, callee=True, slot=True))):
        if norm(a, **kw) == norm(b, **kw):
            return cls
    return 'other'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('corpus')
    ap.add_argument('--json')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    out = []
    tot = collections.Counter()
    for fn in sorted(os.listdir(a.corpus)):
        if not fn.endswith('.pkl'):
            continue
        d = pickle.load(open(os.path.join(a.corpus, fn), 'rb'))
        for addr, f in sorted(d.items()):
            if f['exact']:
                continue
            c = collections.Counter()
            for k, o, x in f['rows']:
                if k == '  ':
                    continue
                if k == '!>':
                    c['target'] += 1
                elif o is None or x is None:
                    c['insdel'] += 1
                else:
                    c[classify(o[1], x[1])] += 1
            n = sum(c.values())
            if not n:
                continue
            alloc = sum(c[x] for x in ('scratch', 'callee', 'regs', 'slot', 'reg+slot', 'same'))
            pure = c['other'] == 0 and c['insdel'] == 0
            dom = max(c, key=lambda k: c[k])
            out.append(dict(addr='%08X' % addr, unit=fn[:-4].replace('__', '/'), sym=f['sym'], diff=f['diff'], mix=dict(c),
                            dominant=dom, pure=pure, alloc_share=alloc / n))
            tot.update(c)
    print('non-exact functions %d, differing rows %d' % (len(out), sum(tot.values())))
    print('rows by class: ' + ', '.join('%s %d' % kv for kv in tot.most_common()))
    pure = [r for r in out if r['pure']]
    print('pure register/slot functions (no other/insdel rows): %d' % len(pure))
    pc = collections.Counter()
    for r in pure:
        ks = tuple(sorted(k for k in r['mix'] if k not in ('same', 'target')))
        pc[ks] += 1
    for k, v in pc.most_common():
        print('   %3d  %s' % (v, '+'.join(k)))
    print('dominant class over all: ' + ', '.join('%s %d' % kv for kv in collections.Counter(r['dominant'] for r in out).most_common()))
    if a.v:
        for r in sorted(out, key=lambda r: r['diff']):
            print('%s %-26s %-44s diff %4d pure %d alloc %.0f%% %s' % (r['addr'], r['unit'][4:], r['sym'][:44], r['diff'],
                                                                   r['pure'], 100 * r['alloc_share'],
                                                                   ' '.join('%s:%d' % kv for kv in sorted(r['mix'].items(), key=lambda kv: -kv[1]))))
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
