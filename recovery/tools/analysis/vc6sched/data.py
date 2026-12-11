"""data.py: load the traced corpus (schedtrace.py output) joined with fe exactness (feall.json).

Window record (prepared): nodes in original-position order with
  i (index), n, pos, h, load, prio, early, cyc, seq (issue index), op, flags, lat, off, text, line, cls
  preds / succs: [(j, lat, kind)] among real nodes; entry: latency from the entry dummy (None = no edge)
  reach: bitmask of nodes reachable from i (transitive successors)
Held-out split: crc32(unit) % 5 == 0 (as vc6alloc)."""
import os, re, json, gzip, zlib, glob, collections

SCR = os.path.dirname(os.path.abspath(__file__))


def heldout(unit): return zlib.crc32(unit.encode()) % 5 == 0


REG8 = {'al', 'bl', 'cl', 'dl', 'ah', 'bh', 'ch', 'dh'}
REG16 = {'ax', 'bx', 'cx', 'dx', 'si', 'di', 'bp', 'sp'}
REG32 = {'eax', 'ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp', 'esp'}


def opsig(text):
    """instruction class: mnemonic + operand kinds (r8 r16 r a=eax/al m i)"""
    if not text: return '?'
    t = re.sub(r';.*', '', text).strip()
    p = t.split(None, 1)
    mn = p[0]
    if mn in ('rep', 'repe', 'repne', 'lock') and len(p) > 1:
        q = p[1].split(None, 1); mn = mn + ' ' + q[0]; p = [mn] + q[1:]
    if len(p) == 1: return mn
    kinds = []
    for o in re.split(r',(?![^\[]*\])', p[1]):
        o = o.strip()
        if '[' in o or 'PTR' in o: kinds.append('m')
        elif o in ('eax', 'al', 'ax'): kinds.append('a' + ('8' if o == 'al' else '16' if o == 'ax' else ''))
        elif o in REG32: kinds.append('r')
        elif o in REG8: kinds.append('r8')
        elif o in REG16: kinds.append('r16')
        elif o.startswith('SHORT') or o.startswith('$L') or o.startswith('OFFSET') or re.match(r'^-?[0-9]', o) or o.startswith('?') or o.startswith('_'):
            kinds.append('i')
        else: kinds.append('x')
    return mn + ' ' + ','.join(kinds)


def prep(w):
    nodes = sorted(w['nodes'], key=lambda x: x['pos'])
    idx = {x['n']: i for i, x in enumerate(nodes)}
    order = sorted(range(len(nodes)), key=lambda i: (nodes[i]['cyc'], w['nodes'].index(nodes[i])))
    for k, i in enumerate(order): nodes[i]['seq'] = k
    for i, x in enumerate(nodes):
        x['i'] = i; x['preds'] = []; x['succs'] = []; x['entry'] = None; x['cls'] = opsig(x['text'])
    # the replay graph: every edge as released at its producer's issue (final latency and soft byte, edges the
    # post-height pass 0x1073ba00 added included); the height-pass graph only when no release was logged
    rel = w.get('rel') or [e[:4] + [0] for e in w['edges']]
    seen = set()
    for a, b, lat, kind, soft in rel:
        if a in idx and b in idx:
            soft &= 0x1f
            nodes[idx[a]]['succs'].append((idx[b], lat, kind, soft)); nodes[idx[b]]['preds'].append((idx[a], lat, kind, soft))
    for e in w['edges']:
        a, b, lat = e[:3]
        if b in idx and a not in idx: nodes[idx[b]]['entry'] = lat
    for i in range(len(nodes) - 1, -1, -1):
        r = 0
        for j, _, _, soft in nodes[i]['succs']:
            if not soft: r |= (1 << j) | nodes[j]['reach']
        nodes[i]['reach'] = r
    return dict(nodes=nodes, rules=w.get('rules', []), edges=w['edges'])


def indep(nodes, i, j):
    return not (nodes[i]['reach'] >> j) & 1 and not (nodes[j]['reach'] >> i) & 1


def load_exact(feall):
    ex = {}
    for x in json.load(open(feall)):
        ex[(x['unit'], x['sym'])] = x
    return ex


def traces(cdir):
    for path in sorted(glob.glob(os.path.join(cdir, '*.json.gz'))):
        yield loadj(path)


def corpus(cdir, feall, want='exact', *, with_machine=False):
    """yield (unit, sym, feinfo, [prepared windows]) for functions with a marker; want = exact | nonexact | all"""
    fe = load_exact(feall)
    for d in traces(cdir):
        u = d['unit']
        for sym, ws in d['funcs'].items():
            info = fe.get((u, sym))
            if info is None: info = fe.get((u, sym[:40]))   # fe's census cuts symbols at 40 characters (772 of them)
            if info is None: continue
            if want == 'exact' and not info['exact']: continue
            if want == 'nonexact' and info['exact']: continue
            row = (u, sym, info, [prep(w) for w in ws])
            yield (*row, d.get('cpu'), d.get('ptab')) if with_machine else row


def ptab(cdir):
    for path in sorted(glob.glob(cdir + '/*.json.gz')):
        d = loadj(path)
        if d.get('ptab'): return d['ptab']


def loadj(path):
    with gzip.open(path, 'rt') as f: return json.load(f)
