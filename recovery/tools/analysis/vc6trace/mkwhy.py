#!/usr/bin/env python3
"""mkwhy.py: why a block gets (or does not get) a re-split marker (gt2 r29; BACKEND 61.6, 75.4).

    uv run python mkwhy.py hooks > mk.hooks
    VC6TRACE_LANE=<lane> uv run python hooktrace.py UNIT FN mk.hooks --tag T [--src ALT.cpp] [--scratch S]
    uv run python mkwhy.py web    LOG EPOCH WEBID [--st] [--off N]   per-web fallback placer, one web
    uv run python mkwhy.py region LOG EPOCH B,B,... [--off N]         region partition: regions and boundary markers

EPOCH counts `resplit` events (0x207e6) before the placer runs: the partition of weight pass k runs at epoch k-1
in this count (the resplit hook fires at the end of the re-split). WEBID is the hex candidate id. --off N turns the
tuple line field (function-relative) into a source line (enemy_strategy on main: 306). Needs c2proxy :Z (84b099c693).

Per-web fallback 0x1072561a (visit set < 3 webs or < 100 blocks), read from RTM C2.DLL:
  flood the web's blocks (from [web+0x28], blocks whose [b+0x48] has the web) in list order; each unvisited block
  starts a flood (id in [b+0x3c]) and successors live into it ([s+0x40]) are queued with the flood's register set R.
  0x1072588b walks a block's tuples with R:
    - every operand/destination that is a served candidate removes its register from R (0x107023f9);
    - a call (tuple flag [+0x12] & 2, web without [+6] & 2) removes the clobbered set 0x107ac190;
    - a reference of the web with R empty: single marker before the tuple (0x10725976), R restarts from the class
      minus the block's registers; outside the flood's first block the walk stops there;
    - a full definition of the web restarts R (0x10725baf);
    - an existing marker carrying the web: in the first block R is cleared, elsewhere the walk stops;
    - R empty at the block end: marker at the end (0x10725c3f); a successor already in another flood: marker at the
      end of the block (0x1072575f / 0x1072580b).
  So a block gets a marker exactly where the carried R runs out: the last register of the web's class is taken by
  a served candidate the block references (or a call), or the flood meets another flood.
Region partition 0x107251e5 (BACKEND 61.6): a block joins the region of its first predecessor IN LIST ORDER that
has one, if the block keeps a free register that region does not hold; boundary markers go at the end of each
foreign predecessor (some preds in the block's region) or at the block start (none), likewise for successors.
Edge blocks made by 0x10711a56 (any epoch, including the setup reload pass at epoch 0) are put at the FRONT of
the join's predecessor list, so they decide which region a join (a loop latch) takes."""
import re, sys, argparse

N = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 5: 'esp', 6: 'ebp', 7: 'esi', 8: 'edi'}
HOOKS = '''207e6 resplit - esi
2561a pw - [ecx+1c]
25678 fb1 - [edx+6c] [[esp]]:Z
2567d fr1 - eax
257c8 fb2 - [edx+6c] [[esp]]:Z
257cd fr2 - eax
25976 mR - [ebx+6c] [ebp+4] [ebp+10]
25b68 mC - [ebx+6c] [ebp+4] [ebp+10]
25c3f mE - [ebx+6c]
25c21 mEm - [ebx+6c]
2575f mB1 - [esi+6c]
25714 mB1m - [esi+6c]
2580b mB2 - [esi+6c]
2574e mB2m - [esi+6c]
2592d mX - [ebx+6c] [ebp+10] [esp+2c]
25bb9 dR - [[esp+20]+6c] [ebp+10]
25a77 st - [ebx+6c] [ebp+4] [ebp+10] [esi]:Z
251e5 gc - ecx
2536b gf - [ebx+6c] [[ebx+4c]]:Z [ebp]:Z
25311 gx - [ebx+6c] [[esi+4]]:Z [ebp]:Z [[[esp+28]+8]+6c]
2531b gj - [ebx+6c] edi
253f1 gn - [ebx+6c] eax
254fb rp - [ebx+6c]
25583 rs - [ebx+6c]
25556 fp - [ebx+6c] [esi+6c] [esi+38]
255dd fs - [ebx+6c] [esi+6c] [esi+38]
2543d r0 - [ebx+6c]
'''


def kv(ln):
    return dict(re.findall(r'(\[[^ ]*\]|e[a-z]{2})=([0-9a-f?]+\{[^}]*\}|\S+)', ln))


def blk(x):
    return int(x, 16) & 0xffff if x not in ('?', None) else -1


def regs(z):
    m = re.search(r'\{([^}]*)\}', z or '')
    return '{' + ' '.join(N.get(int(x, 16), x) for x in m.group(1).split()) + '}' if m else '?'


def events(log):
    e = 0
    for ln in open(log, errors='replace'):
        t = ln.split()
        if len(t) < 2 or t[0] != 'B':
            continue
        if t[1] == 'resplit':
            e += 1; continue
        yield e, t[1], kv(ln)


def cmd_web(a):
    on = False
    L = lambda d, k='[ebp+10]': int(d[k], 16) + a.off
    for e, k, d in events(a.log):
        if k == 'pw':
            on = e == a.epoch and d.get('[ecx+1c]') == a.web.lower()
            if on: print('== web #%s, epoch %d' % (a.web, e))
            continue
        if not on: continue
        if k in ('fb1', 'fb2'): print('%s b%d, R in %s' % ('flood start' if k == 'fb1' else 'flood next ', blk(d['[edx+6c]']), regs(d['[[esp]]'])))
        elif k in ('fr1', 'fr2'): print('    -> %s' % ('R left at the block end, carried on' if d['eax'] != '0' else 'stopped'))
        elif k == 'st' and a.st: print('    b%d op %s L%d  R %s' % (blk(d['[ebx+6c]']), d['[ebp+4]'], L(d), regs(d['[esi]'])))
        elif k == 'mR': print('  MARKER b%d before op %s L%d: a reference of the web with R empty' % (blk(d['[ebx+6c]']), d['[ebp+4]'], L(d)))
        elif k == 'mC': print('  MARKER b%d at op %s L%d: a call takes the rest of R' % (blk(d['[ebx+6c]']), d['[ebp+4]'], L(d)))
        elif k in ('mE', 'mEm'): print('  MARKER end of b%d: R empty at the block end%s' % (blk(d['[ebx+6c]']), ' (merged)' if k == 'mEm' else ''))
        elif k.startswith('mB'): print('  MARKER end of b%d: a successor is in another flood%s' % (blk(d['[esi+6c]']), ' (merged)' if k.endswith('m') else ''))
        elif k == 'mX': print('  existing marker with the web in b%d L%d%s' % (blk(d['[ebx+6c]']), L(d), ' (first block: R cleared)' if d['[esp+2c]'] != '0' else ''))
        elif k == 'dR': print('  full definition in b%d L%d: R restarts' % (blk(d['[[esp+20]+6c]']), L(d)))


def cmd_region(a):
    want = set(int(x) for x in a.blocks.split(','))
    g = 0
    for e, k, d in events(a.log):
        if e != a.epoch: continue
        if k == 'gc': g += 1; print('== partition %d (class %s)' % (g, d.get('ecx'))); continue
        b = blk(d.get('[ebx+6c]'))
        if k == 'gf' and b in want: print('b%d held %s free %s' % (b, regs(d['[[ebx+4c]]']), regs(d['[ebp]'])))
        elif k == 'gx' and b in want: print('    first predecessor with a region: b%d, region holds %s, free left %s' % (blk(d['[[[esp+28]+8]+6c]']), regs(d['[[esi+4]]']), regs(d['[ebp]'])))
        elif k == 'gj' and b in want: print('    -> joins region %d' % int(d['edi'], 16))
        elif k == 'gn' and b in want: print('    -> opens region %d' % int(d['eax'], 16))
        elif k in ('fp', 'fs'):
            o = blk(d['[esi+6c]'])
            if b in want or o in want:
                print('MARKER at %s of b%d: b%d (region %s) is a foreign %s of b%d' % ('the end' if k == 'fp' else 'the start', o, o,
                      int(d['[esi+38]'], 16), 'predecessor' if k == 'fp' else 'successor', b))
        elif k == 'r0' and b in want: print('MARKER at start and end of b%d: no region (no free register)' % b)


def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd', required=True)
    sp.add_parser('hooks')
    p = sp.add_parser('web'); p.add_argument('log'); p.add_argument('epoch', type=int); p.add_argument('web')
    p.add_argument('--st', action='store_true'); p.add_argument('--off', type=int, default=0)
    p = sp.add_parser('region'); p.add_argument('log'); p.add_argument('epoch', type=int); p.add_argument('blocks')
    p.add_argument('--off', type=int, default=0)
    a = ap.parse_args()
    if a.cmd == 'hooks': sys.stdout.write(HOOKS)
    elif a.cmd == 'web': cmd_web(a)
    else: cmd_region(a)


if __name__ == '__main__':
    main()
