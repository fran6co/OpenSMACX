#!/usr/bin/env python3
"""implied5.py: which single change to the scheduler's input makes sched5 reproduce the image's order.

  uv run python implied5.py <scratch> <unit> <0xADDR> [--src ALT.cpp] [--window N]

Compiles the unit with sched5's dump hooks, labels every second-pass node with its instruction (our object's
code, which follows the second pass's issue order), aligns the image's instructions for the same function
to those nodes, and for each second-pass window whose real order differs from the image's tries single
changes and keeps those for which the simulated order equals the image's:
  - one node's priority set to each value between its neighbours' (in steps that cross every other priority)
  - one node's original position moved
  - one node's earliest cycle lowered or raised
It prints the window, the first differing instruction, and every change that works. The changes are
hypotheses about the compiler's input. Check them with whatif5.py, then look for the source shape.
Second-pass windows only: first-pass windows act through register assignment, not the instruction order."""
import sys, os, re, argparse, difflib
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import sched5, run5, vc5trace
sys.path.insert(0, os.path.join(run5.R, 'recovery', 'tools'))
import fe
from match_recovery.pe_coff import Coff


def norm(t):
    t = re.sub(r'0x[0-9a-f]{5,}', 'R', t)
    return t


def loose(t):
    # x87 stack slots and esp offsets move with the schedule itself (fxch placement, deferred `add esp`)
    t = re.sub(r'st\(\d\)', 'st', t)
    return re.sub(r'esp \+ 0x[0-9a-f]+', 'esp+N', t)


def ours_ins(obj, sym):
    c = Coff(open(obj, 'rb').read()); s = c.function(sym); sec = c.sections[s.section - 1]
    return [norm(x[1]) for x in fe.dis(sec.data, 0, sec.relocations, selfsec=s.section, syms=c.symbols)]


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('scratch'); ap.add_argument('unit'); ap.add_argument('addr')
    ap.add_argument('--src'); ap.add_argument('--window', type=int)
    ap.add_argument('--fix', action='append', default=[], help='node,field,value (hex): applied before the search (a second change)')
    a = ap.parse_args()
    src = os.path.abspath(a.src) if a.src else run5.R + '/' + a.unit
    text = open(src, encoding='latin-1').read(); addr = int(a.addr, 16)
    sym = vc5trace.resolve(text, addr)
    cfg = 'fn %s\nb %x fn g [[eax]+18]:s\n' % (sym, vc5trace.HOOKS['fn'][0]) + sched5.cfg()
    log, obj, asm = run5.compile(a.scratch, cfg, src, unit=a.unit, tag='s5', fa=True)
    tab, wins = sched5.load(log)
    ours = ours_ins(obj, sym)
    _, lo, hi = fe.ident(text, addr)
    img = [norm(x[1]) for x in fe.imgdis(lo, hi)]
    # second-pass windows in order; their issue order concatenated is our code
    p2 = [(i, w) for i, w in enumerate(wins) if w['issues'] and next(iter(w['nodes'].values()))['pass_'] == 2]
    seq = [(i, x) for i, w in p2 for x, c, sl in w['issues']]
    if len(seq) != len(ours):
        print('note: %d second-pass nodes, %d instructions in our code; alignment by position may drift' % (len(seq), len(ours)))
    lab = {}
    for (i, x), t in zip(seq, ours): lab[(i, x)] = t
    # align image to ours
    sm = difflib.SequenceMatcher(None, ours, img, autojunk=False)
    for i, w in p2:
        if a.window is not None and i != a.window: continue
        nodes = [x for x, c, sl in w['issues']]
        texts = [lab.get((i, x)) for x in nodes]
        # find this window's span in ours
        start = sum(len(ww['issues']) for j, ww in p2 if j < i); end = start + len(nodes)
        # image span: map via opcodes of the matcher
        ispan = []
        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if i2 <= start or i1 >= end: continue
            ispan.append((tag, max(i1, start), min(i2, end), j1, j2))
        if all(t == 'equal' for t, *_ in ispan): continue
        j_lo = min(j1 + (max(i1, start) - i1) if t == 'equal' else j1 for t, i1, i2, j1, j2 in [(t, i1, i2, j1, j2) for t, i1, i2, j1, j2 in sm.get_opcodes() if not (i2 <= start or i1 >= end)])
        j_hi = max(j2 - (i2 - min(i2, end)) if t == 'equal' else j2 for t, i1, i2, j1, j2 in [(t, i1, i2, j1, j2) for t, i1, i2, j1, j2 in sm.get_opcodes() if not (i2 <= start or i1 >= end)])
        target_txt = img[j_lo:j_hi]
        # fxch is inserted around the schedule; compare the other instructions only
        fx = lambda t: t is None or t.startswith('fxch')
        keep = [k for k, t in enumerate(texts) if not fx(t)]
        nodes = [nodes[k] for k in keep]; texts = [texts[k] for k in keep]
        target_txt = [loose(t) for t in target_txt if not fx(t)]
        texts = [loose(t) for t in texts]
        if sorted(target_txt) != sorted(texts):
            print('window %d: the image block is not a reordering of ours (%d vs %d instructions); not a scheduling-only difference' % (i, len(target_txt), len(texts)))
            continue
        # target node order: assign image texts to nodes, first unused node with that text in our order
        pool = list(zip(nodes, texts)); target = []
        for t in target_txt:
            k = next(k for k, (x, tt) in enumerate(pool) if tt == t); target.append(pool.pop(k)[0])
        d = next((k for k in range(len(nodes)) if nodes[k] != target[k]), None)
        if d is None: continue      # the difference was only in fxch placement or operand slots
        print('window %d (%d nodes): first difference at %d: ours %s / image %s' % (i, len(nodes), d, texts[d], target_txt[d]))
        if os.environ.get('IMPLIED_SHOW'):
            T = dict(zip(nodes, texts))
            for k in range(len(nodes)): print('   %2d  %x %-34s | %x %-34s' % (k, nodes[k], T[nodes[k]], target[k], T[target[k]]))
        hits = []
        N = {x: dict(n) for x, n in w['nodes'].items()}
        for f in a.fix:
            fx_n, fx_f, fx_v = f.split(','); fx_n = int(fx_n, 16)
            if fx_n in N: N[fx_n][fx_f] = int(fx_v, 16)
        w = dict(w, nodes=N); prios = sorted(set(n['prio'] for n in N.values() if n['prio'])); keepset = set(nodes); best = []
        def trial(mut, desc):
            ww = dict(w, nodes={x: dict(n) for x, n in N.items()}); mut(ww['nodes'])
            out = [x for x, c, sl in sched5.Sim(tab, ww).run() if x in keepset]
            if out == target: hits.append(desc)
            pre = next((k for k in range(min(len(out), len(target))) if out[k] != target[k]), len(target))
            best.append((pre, sum(1 for k in range(min(len(out), len(target))) if out[k] == target[k]), desc))
        for x in nodes:
            n = N[x]
            for p in sorted(set([q + 1 for q in prios] + [q - 1 for q in prios])):
                if p <= 0 or p == n['prio']: continue
                trial(lambda NN, x=x, p=p: NN[x].__setitem__('prio', p), 'priority of %x (%s) %x -> %x' % (x, lab.get((i, x)), n['prio'], p))
            for e in range(0, 12):
                if e == (n['early'] or 0): continue
                trial(lambda NN, x=x, e=e: NN[x].__setitem__('early', e), 'earliest of %x (%s) %d -> %d' % (x, lab.get((i, x)), n['early'] or 0, e))
            for o in range(0, len(nodes) + 2):
                if o == n['orig']: continue
                trial(lambda NN, x=x, o=o: NN[x].__setitem__('orig', o), 'position of %x (%s) %d -> %d' % (x, lab.get((i, x)), n['orig'], o))
        # collapse priority ranges
        print('  %d single changes reproduce the image order' % len(hits))
        if not hits:
            best.sort(reverse=True)
            print('  closest (agreeing prefix, positions equal, change):')
            for b in best[:8]: print('    %3d %3d  %s' % b)
        seen = set()
        for hdesc in hits:
            key = hdesc.split(' -> ')[0]
            if key in seen: continue
            seen.add(key); vals = [hh.split(' -> ')[1] for hh in hits if hh.startswith(key)]
            print('   ', key, '->', vals[0], '..', vals[-1], '(%d values)' % len(vals))


if __name__ == '__main__':
    main()
