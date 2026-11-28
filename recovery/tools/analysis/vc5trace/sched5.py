#!/usr/bin/env python3
"""sched5.py: replay VC5's list scheduler (both passes) from a node dump and compare it with the real issue order.

  uv run python sched5.py dump <scratch> <unit> <0xADDR> [--src ALT.cpp]   compile with the dump hooks -> <scratch>/trace/s5.log
  uv run python sched5.py check <log>                                      simulate every window, report the first mismatch
  uv run python sched5.py show <log> <window>                              the simulated issue order of one window

The dump logs, per scheduling window: every node (opcode, unit code, priority, original position, predecessor
counts, earliest cycle, successor edges with latency and kind) as the height pass leaves it, the window's
head and end nodes, and the real issue events (node, cycle, slot). The model (BACKEND5.md section 8) is
re-implemented from the rules read in the compiler; it is checked against the real events, so a
mismatch names the first rule that is wrong or missing. It contains no compiler code."""
import sys, os, re, json, argparse
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

NSUCC = 96


def cfg():
    ex = ['esi', '[esi+20]', '[esi+24]', '[esi+2c]', '[esi+30]', '[esi+34]', '[esi+36]', '[esi+38]', '[esi+1c]',
          '[[esi+1c]+4]', '[[esi+1c]+8]', '[[49c050]+8]']
    e = '[esi+c]'
    for _ in range(NSUCC):
        ex += [e, '[%s+c]' % e, '[%s+14]' % e]
        e = '[%s]' % e
    ex.append('[esi]')   # next node in the window's list
    return ('b 3bfe4 node - ' + ' '.join(ex) + '\n'
            'b 3c94d win - ecx [ecx] [ecx+4] [[ecx+4]+20] [[ecx+4]+24] [[ecx+4]+2c] [[ecx+4]+36] [[ecx+4]+30] [49b7dc] [49c018]\n'
            'b 3cf49 rel - [ecx+c] [[ecx+c]+20] [[ecx+c]+24]\n'
            'b 3ca68 rdy - ecx\n'
            'b 3d138 dl1 - ecx\n'
            'b 3d140 dl2 - eax\n'
            'b 3cbcc iss - esi edi ebp\n'
            'b 3cb56 tab 1a [49c0e0]:d44 49c020:30 [49c068] [49c0a8] [49b7dc] [48d020] [497064] [49c018]\n')


def parse(path):
    ev = []
    for l in open(path, errors='replace'):
        if not l.startswith('B '): continue
        name = l.split()[1]; rest = l.split(' esp=', 1)[1]
        vals = []
        for m in re.finditer(r' (\S+?)=([0-9a-f?]+)(?:\{([^}]*)\})?', ' ' + rest.split(' ', 1)[1] if ' ' in rest else ''):
            vals.append((m.group(2), m.group(3)))
        ev.append((name, vals))
    return ev


def h(v): return None if v in ('?', None) else int(v, 16)


def load(path):
    """-> (tables, windows); window = dict(head, end, nodes{addr: node}, issues[(addr, cycle, slot)])"""
    ev = parse(path); tab = None; wins = []; pend = {}; cur = None; allnodes = {}; lastdl = None
    for name, v in ev:
        if name == 'tab' and tab is None:
            raw = bytes.fromhex(v[0][1].replace(' ', '')); ut = bytes.fromhex(v[1][1].replace(' ', ''))
            ops = {}
            for i in range(len(raw) // 12):
                a, occ, pc = [int.from_bytes(raw[i * 12 + k:i * 12 + k + 4], 'little') for k in (0, 4, 8)]
                ops[i] = (occ, pc)
            units = [int.from_bytes(ut[i * 12:i * 12 + 2], 'little') for i in range(4)]
            tab = dict(ops=ops, limit=units, nunits=h(v[2][0]), width=h(v[3][0]), fpflag=h(v[4][0]),
                       chk2=h(v[5][0]), cpu=h(v[6][0]) & 0xffff, c018=h(v[7][0]) & 0xffff)
        elif name == 'node':
            g = [h(x[0]) for x in v]
            n = dict(addr=g[0], preds=g[1] & 0xffff, soft=g[2] & 0xffff, prio=g[3], early=g[4], height=g[5] & 0xffff,
                     orig=g[6] & 0xffff, flags=(g[7] >> 8) & 0xff, tuple=g[8], op=g[9] if g[8] else None,
                     typ=((g[10] or 0) >> 16) & 0xffff if g[8] else 0, pass_=2 if (g[11] or 0) >> 16 == 0x10 else 1, succ=[])
            k = 12
            for _ in range(NSUCC):
                e, s, lat = g[k], g[k + 1], g[k + 2]; k += 3
                if not e: break
                n['succ'].append((s, lat & 0xffff, (lat >> 16) & 0xff))
            n['next'] = g[12 + 3 * NSUCC]
            pend[n['addr']] = n
        elif name == 'win':
            allnodes.update(pend); pend = {}
            hd, en = h(v[1][0]), h(v[2][0])
            # the height pass runs over every window before the first is scheduled: a window's nodes are
            # its list from the head node to the end node
            nodes = {}; x = hd
            while x in allnodes and x not in nodes:
                nodes[x] = allnodes[x]
                if x == en: break
                x = allnodes[x]['next']
            # the height pass stops before the end node, so its dump (if any) is stale: take its state here
            e = dict(allnodes.get(en, {}), addr=en, preds=h(v[3][0]) & 0xffff, soft=h(v[4][0]) & 0xffff, prio=h(v[5][0]),
                     orig=h(v[6][0]) & 0xffff, early=h(v[7][0]), succ=[], op=None, tuple=None, flags=0, typ=0, pass_=0)
            nodes[en] = e
            cur = dict(head=hd, end=en, nodes=nodes, issues=[], fpflag=h(v[8][0]), depth0=h(v[9][0]) & 0xffff, delta={}); wins.append(cur)
        elif name in ('rel', 'rdy') and cur is not None:
            # predecessor counts as the scheduler finds them (the height-pass dump can be older)
            x = h(v[0][0]); seen = cur.setdefault('seen', set())
            if x in cur['nodes'] and x not in seen:
                seen.add(x)
                # a node put on the ready list before the first issue without a release is ready at the
                # start even when its height-pass counts say otherwise (a re-scheduled region)
                n = cur['nodes'][x]
                if name == 'rdy' and not cur['issues'] and n['preds'] != n['soft']:
                    n = cur['nodes'][x] = dict(n, preds=0, soft=0, initready=True)
        elif name == 'dl1' and cur is not None: lastdl = h(v[0][0])
        elif name == 'dl2' and cur is not None:
            d = h(v[0][0]) & 0xffff; cur['delta'][lastdl] = d - 0x10000 if d & 0x8000 else d
        elif name == 'iss' and cur is not None:
            cur['issues'].append((h(v[0][0]), h(v[1][0]), h(v[2][0])))
    return tab, wins


class Sim:
    def __init__(s, tab, win):
        s.t = tab; s.w = win; s.N = {a: dict(n) for a, n in win['nodes'].items()}
        for n in s.N.values(): n['issued'] = False; n['preds_'] = n['preds']; n['early_'] = n['early'] or 0
        s.pred = {a: [] for a in s.N}
        for a, n in s.N.items():
            for d, lat, kind in n['succ']:
                if d in s.pred: s.pred[d].append((a, lat, kind))
        s.busy = [0] * 4; s.fmul = 0; s.ready = []; s.out = []; s.last = None; s.depth = win.get('depth0', 0)

    def pc(s, n):
        if n['op'] is None or n['op'] >= 0x11b: return 0x300
        return s.t['ops'].get(n['op'], (0, 0x300))[1]

    def occ(s, n):
        if n['op'] is None or n['op'] >= 0x11b: return 0
        return s.t['ops'].get(n['op'], (0, 0))[0]

    def insert(s, n):
        i = 0
        while i < len(s.ready) and (s.ready[i]['prio'] > n['prio'] or (s.ready[i]['prio'] == n['prio'] and s.ready[i]['orig'] <= n['orig'])): i += 1
        s.ready.insert(i, n)

    def free(s, u): return s.busy[u] < s.t['limit'][u]

    def pair(s, a, b):
        if b['tuple'] is None or a['tuple'] is None: return False
        if (a['typ'] & 0xf000) == 0x4000:
            return s.pc(a) == 0x102 and b['op'] == 0x5f
        return s.pc(a) in (0, 0x100) and s.pc(b) in (0, 0x200)

    def cls(s, n, slot, first):
        u = n['flags'] & 7
        if n['op'] == 0x46 and s.fmul > 0: return -1
        # first pass: an x87 stack model; past depth 6 a node whose stack effect would take it over 8 waits
        if s.w.get('fpflag') and s.depth > 6 and s.depth + s.w['delta'].get(n['addr'], 0) > 8: return -1
        if u >= s.t['nunits']:
            return 0 if all(s.free(i) for i in range(s.t['nunits'])) else -1
        if slot == 0:
            return u if s.free(u) and s.free(u + 1) else -1
        return u + 1 if s.pair(first, n) else -1

    def blocked(s, n, cyc):
        if n['preds_'] == 0 or s.t['cpu'] == 3: return False
        for p, lat, kind in s.pred[n['addr']]:
            if (kind & 0x1f) < 0x10: continue
            q = s.N[p]
            if not q['issued'] and q['preds_'] == q['soft'] and q['early_'] <= cyc + 1: return True
        return False

    def after_fxch(s, n, cyc):
        # second pass (the flag at 0x49B7DC clear): right after an fxch, an integer-typed node waits while an
        # x87 node on the ready list could issue now (unit 2 nearly free, earliest within a cycle)
        if s.w.get('fpflag') or s.t['chk2'] == 0 or s.last is None or s.t['cpu'] != 2: return False
        if s.last['op'] != 0x5f: return False
        if not ((1 << ((n['typ'] or 0) >> 12)) & 0xe): return False
        if s.busy[2] > 1: return False
        for m in s.ready:
            if (m['typ'] & 0xf000) == 0x4000 and m['early_'] <= cyc + 1: return True
        return False

    def release(s, n, lat0, cyc):
        for d, lat, kind in n['succ']:
            if d not in s.N: continue
            m = s.N[d]
            m['early_'] = max(m['early_'], lat + lat0 + cyc)
            was = m['preds_'] == m['soft']
            if kind & 0x1f: m['soft'] -= 1      # a special edge counts in both the predecessor and the soft count
            m['preds_'] -= 1
            if not was and m['preds_'] == m['soft']: s.insert(m)

    def run(s, maxcyc=4000):
        head = s.N.get(s.w['head']); end = s.w['end']
        if head is None: return s.out
        head['issued'] = True; s.release(head, 0, 0)
        for n in s.N.values():
            if n.get('initready') and n not in s.ready and not n['issued']: s.insert(n)
        cyc = 0
        while s.ready and cyc < maxcyc:
            if s.ready[0]['addr'] == end: break
            issued = []
            for slot in range(s.t['width']):
                got = None
                for n in s.ready:
                    if n['addr'] == end: break
                    c = s.cls(n, slot, issued[0] if issued else None)
                    if c < 0 or s.blocked(n, cyc) or s.after_fxch(n, cyc): continue
                    lat0 = max(s.busy[c], 0) if c < 4 else 0
                    if n['early_'] > cyc + lat0: continue
                    got = (n, c, lat0); break
                if not got: break
                n, c, lat0 = got
                s.ready.remove(n); n['issued'] = True; n['flags'] = (n['flags'] & ~7) | (c & 7)
                issued.append(n); s.out.append((n['addr'], cyc, slot))
                s.release(n, lat0, cyc)
            if issued: s.last = issued[-1]
            for n in issued:
                c = n['flags'] & 7
                if n['op'] == 0x46: s.fmul = 2
                if c < 4: s.busy[c] = max(s.busy[c], 0) + s.occ(n)
                if s.w.get('fpflag'): s.depth += s.w['delta'].get(n['addr'], 0)
            cyc += 1
            s.busy = [b - 1 for b in s.busy]; s.fmul -= 1
        return s.out


def check(path, verbose=False):
    tab, wins = load(path); ok = 0; tot = 0
    for i, w in enumerate(wins):
        if not w['issues']: continue
        tot += 1
        sim = Sim(tab, w).run()
        real = w['issues']
        if [(a, c, sl) for a, c, sl in sim] == real: ok += 1; continue
        k = next((j for j in range(min(len(sim), len(real))) if sim[j] != real[j]), min(len(sim), len(real)))
        N = w['nodes']
        def d(x): n = N.get(x[0], {}); return '%x(op %s orig %s prio %x) c%d s%d' % (x[0], '%x' % n['op'] if n.get('op') is not None else '-', n.get('orig'), n.get('prio', 0), x[1], x[2])
        print('window %d (%d nodes, pass %s): first mismatch at issue %d: real %s, sim %s' % (
            i, len(N), next(iter(N.values()))['pass_'] if N else '?', k, d(real[k]) if k < len(real) else 'end', d(sim[k]) if k < len(sim) else 'end'))
    print('%d of %d windows predicted exactly' % (ok, tot))
    return ok, tot


def textmap(path, asm, sym):
    """tuple -> listing instruction text, by matching the second pass's issue order with the listing"""
    tab, wins = load(path)
    seq = [w['nodes'][a]['tuple'] for w in wins if w['issues'] and next(iter(w['nodes'].values()))['pass_'] == 2
           for a, c, sl in w['issues']]
    t = open(asm, errors='replace').read()
    m = re.search(r'^(%s)\s+PROC NEAR.*?\n(.*?)^\1\s+ENDP' % re.escape(sym), t, re.S | re.M)
    ins = []
    for l in (m.group(2).split('\n') if m else []):
        mm = re.match(r'^  [0-9a-f]{5}\t[0-9a-f ]*\t (\S+)\t?(.*)$', l)
        if mm: ins.append((mm.group(1) + ' ' + ' '.join(mm.group(2).split(';')[0].split())).strip())
    return {tp: txt for tp, txt in zip(seq, ins)}, tab, wins


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('cmd'); ap.add_argument('args', nargs='*'); ap.add_argument('--src')
    a = ap.parse_args()
    if a.cmd == 'dump':
        import run5, vc5trace
        scr, unit, addr = a.args
        src = os.path.abspath(a.src) if a.src else run5.R + '/' + unit
        sym = vc5trace.resolve(open(src, encoding='latin-1').read(), int(addr, 16))
        c = 'fn %s\nb %x fn g [[eax]+18]:s\n' % (sym, vc5trace.HOOKS['fn'][0]) + cfg()
        log, obj, asm = run5.compile(scr, c, src, unit=unit, tag='s5', fa=True)
        print(log)
    elif a.cmd == 'check':
        check(a.args[0])
    elif a.cmd == 'map':
        # sched5.py map <log> <asm> <symbol> [<window>]: every node of every window with its instruction text
        tm, tab, wins = textmap(a.args[0], a.args[1], a.args[2])
        for i, w in enumerate(wins):
            if len(a.args) > 3 and i != int(a.args[3]): continue
            real = {x: (c, sl) for x, c, sl in w['issues']}
            print('== window %d pass %s' % (i, next(iter(w['nodes'].values()))['pass_']))
            for x, n in sorted(w['nodes'].items(), key=lambda kv: real.get(kv[0], (9999, 0))):
                print('  c%-4s orig %3d prio %6x h %3d  %s' % (real.get(x, ('-',))[0], n['orig'], n['prio'] or 0, n.get('height', 0), tm.get(n['tuple'], '?')))
    elif a.cmd == 'show':
        tab, wins = load(a.args[0]); w = wins[int(a.args[1])]
        for (x, c, sl), r in zip(Sim(tab, w).run(), w['issues'] + [None] * 999):
            n = w['nodes'][x]
            print('%x op %-4s orig %3d prio %6x c%-3d s%d   real %s' % (x, '%x' % n['op'] if n['op'] is not None else '-', n['orig'], n['prio'], c, sl, '%x c%d s%d' % r if r else '-'))


if __name__ == '__main__':
    main()
