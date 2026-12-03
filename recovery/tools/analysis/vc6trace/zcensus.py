"""zcensus.py (w7f r13): per SP3 (or given) unit, every tuple each scheduler window walks (kind, opcode, flags), whether it is a
scheduled node, and its emitted size; lists the tuples that count toward the 81 cap and emit no bytes.
  uv run python zcensus.py OUT.json [unit ...]          trace (default: every SP3 unit)
  uv run python zcensus.py --summary OUT.json            the census: (kind, opcode, node or not, size 0 / not emitted)
Lanes: ZCENSUS_LANES (comma list, required); per-lane scratch .opensmacx/work/vc6trace/l<lane> with the traced copies."""
import sys, os, re, json, subprocess, collections
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'vc6sched'))
import vc6trace as VT, schedtrace as ST
SP3 = {0x58355: 0x68269, 0x3a715: 0x3825e, 0x3a72e: 0x38277, 0x3a767: 0x382b0, 0x3c255: 0x3981f,
       0x3f36a: 0x3cd75, 0x3f35d: 0x3cd68, 0x3f31c: 0x3cd27, 0x3f336: 0x3cd41, 0x3f34d: 0x3cd58}
HOOKS = [('fnm', 0x58355, '-', '[[eax]+18]:s'), ('swin', 0x3a715, '-', 'ecx'),
         ('swk', 0x3a72e, '-', 'eax [eax+4] [eax+8] esi'), ('swe', 0x3a767, '-', 'eax esi'),
         ('siss', 0x3c255, '-', 'esi [esi+1c]'),
         ('em', 0x3f36a, '-', 'esi [esi+4] [esi+8]'),
         ('emz', 0x3f35d, '-', 'esi eax'), ('emz', 0x3f31c, '-', 'esi eax'), ('emz', 0x3f336, '-', 'esi eax'), ('emz', 0x3f34d, '-', 'esi eax')]
LANES = [int(x) for x in os.environ.get('ZCENSUS_LANES', '').split(',') if x]
def trace(unit, lane):
    S = '%s/.opensmacx/work/vc6trace/l%d' % (VT.MAIN, lane)
    tag = re.sub(r'\W', '_', unit); work = os.path.join(os.path.dirname(os.path.abspath(OUT)), 'zwork', tag); os.makedirs(work, exist_ok=True)
    obj, asm, log, cfg = work + '/u.obj', work + '/u.asm', work + '/u.log', work + '/u.cfg'
    cmd = VT.unit_command(unit, VT.ROOT + '/' + unit, obj, asm); build = VT.unit_command.build
    TS = S + '/sp3' if build == 'sp3' else S
    with open(cfg, 'w') as f:
        for n, rva, fl, ex in HOOKS: f.write('b %x %s %s %s\n' % (SP3[rva] if build == 'sp3' else rva, n, fl, ex))
    if os.path.exists(log): os.remove(log)
    subprocess.run([HERE + '/run.sh', TS, cfg] + cmd, cwd=work, capture_output=True, text=True, env=dict(os.environ, VC6TRACE_LANE=str(lane)))
    if not os.path.exists(log): return unit, None
    out = collections.defaultdict(list)   # fn -> windows: [{tuples: [(t, kind, op, flags)], nodes: set(t), end: (t, esi)}]
    size = {}
    for fn, ev in ST.split_funcs(VT.parse(log)):
        wins = []; cur = None; sz = {}
        for name, v in ev:
            if name == 'swin': cur = dict(tuples=[], nodes=[], end=None); wins.append(cur)
            elif name == 'swk' and cur is not None: cur['tuples'].append((v[0], (v[2] or 0) & 0xff, v[1] or 0, ((v[2] or 0) >> 8) & 0xff, v[3]))
            elif name == 'swe' and cur is not None: cur['end'] = (v[0], v[1])
            elif name == 'siss' and cur is not None: cur['nodes'].append(v[1])
            elif name == 'em': sz[v[0]] = None
            elif name == 'emz': sz[v[0]] = (v[1] or 0) & 0xff
        out[fn] = [dict(tuples=w['tuples'], nodes=w['nodes'], end=w['end'], sizes={t: sz.get(t, 'gone') for t, *_ in w['tuples']}) for w in wins]
    return unit, out
def summary(path):
    d = json.load(open(path))
    cnt = collections.Counter(); ex = {}
    for u, fns in d.items():
        for fn, ws in (fns or {}).items():
            for wi, w in enumerate(ws):
                nodes = set(w['nodes']); sizes = w['sizes']
                for t, kind, op, fl, idx in w['tuples']:
                    s = sizes.get(str(t), sizes.get(t))
                    if s in (0, None, 'gone'):
                        key = (kind, op, 'node' if t in nodes else 'nonnode', 'size0' if s == 0 else 'noemit' if s == 'gone' else 'em-nosize')
                        cnt[key] += 1; ex.setdefault(key, '%s %s w%d' % (u.split('/')[-1], fn[:40], wi))
    for k, n in cnt.most_common(): print('kind %02x op %3x %-7s %-9s %5d  e.g. %s' % (k[0], k[1], k[2], k[3], n, ex[k]))
OUT = None
if __name__ == '__main__':
    if sys.argv[1] == '--summary': summary(sys.argv[2]); sys.exit(0)
    if not LANES: sys.exit('set ZCENSUS_LANES to your own lanes, e.g. 6,7,8,9')
    OUT = sys.argv[1]; units = sys.argv[2:]
    if not units:
        cc = json.load(open(VT.MAIN + '/build/compile_commands.json'))
        units = [e['file'][len(VT.MAIN) + 1:] for e in cc if '--compiler=vc6sp3' in e['command'] and e['file'].startswith(VT.MAIN + '/src/')]
    res = {}
    def job(k):
        r = []
        for i in range(k, len(units), len(LANES)):
            u, o = trace(units[i], LANES[k]); r.append((u, o)); print(u, 'ok' if o else 'FAIL', flush=True)
        return r
    with ThreadPoolExecutor(len(LANES)) as ex:
        for r in ex.map(job, range(len(LANES))):
            for u, o in r: res[u] = o
    json.dump(res, open(sys.argv[1], 'w'))
