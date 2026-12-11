"""model.py: VC6 /G5 list-scheduler replay and order predictors.

Predictors (each returns the predicted emission order of a prepared window's nodes):
  position   original tuple order (pre-scheduling order, i.e. the code generator's / source order)
  priority   sort by (priority desc, position): priority = load*65536 + height*8192 (BACKEND 10/19), no readiness
  list       dependence-respecting list schedule, one instruction per step, highest priority ready first
  replay     approximate cycle loop: two instructions per cycle, no pairing or unit limits (a baseline)
  replay_g5  the exact /G5 cycle loop read from C2.DLL (0x1073bf95 / 0x1073c17b / 0x1073c3e5 / 0x1073c59c): unit
             occupancy, U/V pairing classes per opcode, soft (folded) edges; see README. For a /G6 unit use
             G5.for_unit(unit): the same loop with ordinary pairing refused"""
import json, os, re, collections

HERE = os.path.dirname(os.path.abspath(__file__))


def key(x): return (-x['prio'], x['pos'])


def p_position(nodes, **k): return sorted(range(len(nodes)), key=lambda i: nodes[i]['pos'])


def p_priority(nodes, **k): return sorted(range(len(nodes)), key=lambda i: key(nodes[i]))


def p_list(nodes, **k):
    npred = [len(x['preds']) for x in nodes]; ready = [i for i in range(len(nodes)) if not npred[i]]; out = []
    while ready:
        ready.sort(key=lambda i: key(nodes[i])); i = ready.pop(0); out.append(i)
        for j, *_ in nodes[i]['succs']:
            npred[j] -= 1
            if not npred[j]: ready.append(j)
    return out


def replay(nodes, pairing=None, width=2, scan_past=True, same_cycle_ready=True):
    """-> list of (i, cycle) in issue order. Each cycle: the best (priority, position) ready node whose earliest
    cycle has come issues first; its successors over latency-0 edges become ready at once; then the best such node
    the pairing table accepts after the first issues beside it."""
    n = len(nodes); npred = [len(x['preds']) for x in nodes]
    early = [0 if x['entry'] is None else x['entry'] for x in nodes]
    ready = [i for i in range(n) if not npred[i]]; out = []; cyc = 0; guard = 0

    def issue(i):
        ready.remove(i); out.append((i, cyc))
        for j, lat, *_ in nodes[i]['succs']:
            early[j] = max(early[j], cyc + lat); npred[j] -= 1
            if not npred[j]: ready.append(j)
    while len(out) < n and guard < 10000:
        guard += 1
        el = sorted([i for i in ready if early[i] <= cyc], key=lambda i: key(nodes[i]))
        if el:
            first = el[0]; before = set(ready); issue(first); k = 1
            el = sorted([i for i in ready if early[i] <= cyc and (same_cycle_ready or i in before)], key=lambda i: key(nodes[i]))
            for i in el:
                if k >= width: break
                if pairing is None or pairing(nodes[first], nodes[i]): issue(i); k += 1
                elif not scan_past: break
        cyc += 1
    return out


def p_replay(nodes, pairing=None, **k):
    return [i for i, c in replay(nodes, pairing, **k)]


class G5:
    """the /G5 machine model as the scheduler reads it: per-opcode table (latency, unit occupancy, pairing class)
    and the unit limits, both dumped from the traced compile (schedtrace.py `ptab`); nothing is copied into the repo"""
    def __init__(s, ptab):
        raw = bytes.fromhex(ptab[0].replace(' ', ''))
        s.tab = [tuple(int.from_bytes(raw[i * 12 + k:i * 12 + k + 4], 'little') for k in (0, 4, 8)) for i in range(len(raw) // 12)]
        s.nunits = ptab[1] & 0xffff
        u = bytes.fromhex(ptab[2].replace(' ', ''))
        s.limit = [int.from_bytes(u[i * 12:i * 12 + 2], 'little') for i in range(len(u) // 12)]

    def for_unit(s, unit, cpu=None):
        """Use the captured CPU target, or the compilation database for legacy traces."""
        if cpu is not None and cpu not in ('5', '6'):
            raise ValueError(f"{unit}: scheduler replay does not support /G{cpu}")
        is_g6 = cpu == '6' if cpu is not None else unit in g6_units()
        if not is_g6:
            return s
        import copy
        m = copy.copy(s); m.pair = lambda a, b: False; m.g6 = True
        return m

    def pcls(s, op): return s.tab[op][2] if op is not None and op < len(s.tab) else 0x300

    def occ(s, op): return s.tab[op][1] if op is not None and op < len(s.tab) else 0

    def ucls(s, op): return s.pcls(op) & 7

    def pair(s, a, b):
        """0x1073c59c: may b issue in the second slot beside a"""
        if b.get('t') is None: return False
        if (a.get('tw') or 0) & 0xf000 == 0x4000: return s.pcls(a['op']) == 0x102 and b['op'] == 0x5f
        return s.pcls(a['op']) in (0, 0x100) and s.pcls(b['op']) in (0, 0x200)


_G6 = None


def g6_units():
    """units compiled /G6 (compile_commands.json): movie_media_decoder_g6.cpp"""
    global _G6
    if _G6 is None:
        _G6 = set()
        p = os.path.join(os.environ.get('OPENSMACX_MAIN', '/home/fran6co/code/OpenSMACX'), 'build/compile_commands.json')
        try:
            for c in json.load(open(p)):
                cmd = c.get('command') or ' '.join(c.get('arguments', []))
                if re.search(r'[/-]G6\b', cmd):
                    f = os.path.relpath(c['file'], os.path.dirname(os.path.dirname(p)))
                    _G6.add(f)
        except OSError:
            pass
    return _G6


def replay_g5(nodes, m, pairfn=None, keyfn=key, log=None):
    """exact replay of 0x1073bf95 / 0x1073c17b for /G5 -> [(i, cycle, unit)]. A node is ready when its hard
    predecessors have issued (soft edges, byte +0x16 & 0x1f set by 0x1073ba00: folded address arithmetic, do not
    hold it); 0x1073c4ad still holds it while a soft predecessor of class >= 0x10 is ready and due by next cycle."""
    n = len(nodes); hard = [sum(1 for p in x['preds'] if not p[3]) for x in nodes]; soft = [sum(1 for p in x['preds'] if p[3]) for x in nodes]
    early = [0] * n; issued = [False] * n
    ready = [i for i in range(n) if not hard[i]]; out = []; cyc = 0; cnt = [0] * max(4, m.nunits)
    pairfn = pairfn or m.pair

    def waits(i):
        if not soft[i]: return False
        for j, lat, kind, s in nodes[i]['preds']:
            if s >= 0x10 and not issued[j] and not hard[j] and early[j] <= cyc + 1: return True
        return False
    while len(out) < n and cyc < 20000:
        ready.sort(key=lambda i: keyfn(nodes[i])); slots = []
        k = 0
        while k < 2:
            got = None
            for i in ready:
                c = m.ucls(nodes[i]['op'])
                if c >= m.nunits:
                    u = 0 if all(cnt[q] < m.limit[q] for q in range(m.nunits)) else -1
                elif k == 0:
                    u = c if cnt[c] < m.limit[c] and cnt[c + 1] < m.limit[c + 1] else -1
                else:
                    u = c + 1 if pairfn(nodes[slots[0][0]], nodes[i]) else -1
                if u < 0 or waits(i): continue
                ebp = max(0, cnt[u])
                if early[i] > cyc + ebp: continue
                got = (i, u, ebp); break
            if got is None: break
            i, u, ebp = got; slots.append((i, u)); ready.remove(i); out.append((i, cyc, u)); issued[i] = True
            for j, lat, kind, s in nodes[i]['succs']:
                early[j] = max(early[j], cyc + lat + ebp)
                if s: soft[j] -= 1
                else:
                    hard[j] -= 1
                    if not hard[j] and not issued[j]: ready.append(j)
            ready.sort(key=lambda i: keyfn(nodes[i])); k += 1
        for i, u in slots:
            if cnt[u] < 0: cnt[u] = 0
            cnt[u] += m.occ(nodes[i]['op'])
        for q in range(len(cnt)): cnt[q] -= 1
        cyc += 1
    return out


def heights(nodes, hedges, extra=(), drop=()):
    """recompute heights over the height-pass graph (BACKEND 10: h = 1 + max(h(successor) + latency), exit = 0);
    extra: [(i, j, lat)] edges to add, drop: {(i, j)} edges to leave out -> list of heights"""
    idx = {x['n']: x['i'] for x in nodes}
    succ = collections.defaultdict(list)
    for e in hedges:
        a, b, lat = e[:3]
        if a in idx:
            j = idx.get(b)
            if j is not None and (idx[a], j) in drop: continue
            succ[idx[a]].append((j, lat))
    for i, j, lat in extra: succ[i].append((j, lat))
    h = [0] * len(nodes)
    for i in range(len(nodes) - 1, -1, -1):
        h[i] = 1 + max([(h[j] if j is not None else 0) + lat for j, lat in succ[i]] or [0])
    return h
