# vsflags.py LOG [PASS ...] : per re-split, the displaced webs (starved?, registers left), their byte flag / kind
# (the commit's two visit sets, BACKEND 92: byte-flagged non-constants -> byte class set; flagged constants -> 0x10725131;
# the rest -> the trigger's class set), and the partition kinds.
import sys, os
sys.path.insert(0, '/home/fran6co/code/OpenSMACX/recovery/tools/analysis/vc6alloc')
import resplit
log = sys.argv[1]; want = set(int(x) for x in sys.argv[2:])
passes, served = resplit.collect(log)
for k in range(len(passes)):
    if want and (k + 1) not in want: continue
    trig = [s for s in served[k] if s.get('split')]
    if not trig: continue
    t = trig[-1]
    disp = t.get('displaced', []); wf = t.get('wflags', {})
    print('== re-split after pass %d: %s -> %s' % (k + 1, t['name'], t['out']))
    sets = {'byte': [], 'flagged-const': [], 'class': []}
    for lb, starved, regs in disp:
        f, kind = wf.get(lb, (0, 0))
        if not starved: continue
        if f & 0x80 and kind != 0xd: sets['byte'].append(lb)
        elif f & 0x80: sets['flagged-const'].append(lb)
        else: sets['class'].append(lb)
    for lb, starved, regs in disp:
        f, kind = wf.get(lb, (0, 0))
        print('   %-28s starved=%d left=%-20s flag=%02x kind=%02x' % (lb, starved, ' '.join(regs) if regs else '-', f, kind))
    for n, s in sets.items(): print('   set %-14s %d: %s' % (n, len(s), ' '.join(s)))
    for i, P in enumerate(t.get('parts', []), 1):
        print('   partition %d: %s' % (i, 'per-web' if not P['visit'] and not P['ev'] else 'region (%d blocks)' % P['visit']))
