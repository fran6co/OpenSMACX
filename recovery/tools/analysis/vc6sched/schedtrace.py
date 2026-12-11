#!/usr/bin/env python3
"""schedtrace.py: dump VC6's scheduler windows for EVERY function of a unit in one traced compile.

  uv run python schedtrace.py <scratch> <unit> [<unit> ...] [--src ALT.cpp] [--jobs N] [--out DIR]

<scratch> holds the traced toolchain (vc6trace/build.sh <scratch> <lane>). Lanes: FE_PFX_BASE..+FE_JOBS-1
(one compile per lane at a time). Per unit it writes <out>/<unit-tag>.json.gz (the listing stays in <out>/work/<unit-tag>/u.asm):
  {unit, build, cpu, ptab, funcs: {decorated name: [window, ...]}}
  window = {nodes: [{n, pos, h, load, prio, early, cyc, t, op, lat, off, text, line}], edges: [[a, b, lat, kind]],
            rules: [[a, b, kind, rule-rva, resource]]}
`off` is the node's final offset in the function (None: tuple deleted or not emitted), `cyc` the issue cycle,
`n` the node pointer (edges use it; the window's entry/exit dummies appear only in edges).
The hooks are vc6trace's (BACKEND 10/19, vc6trace README "Scheduler dependence edges"), ungated: the fn hook
only marks where the next function's records start. Diagnostic only: the object is not used."""
import sys, os, re, json, gzip, argparse, subprocess, collections
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'vc6trace'))
import vc6trace as VT

HOOKS = [
    ('fnm', 0x58355, '-', '[[eax]+18]:s'),
    ('swin', 0x3a715, '-', 'ecx'),
    ('siss', 0x3c255, '-', 'esi edi [esi+2c] [esi+34] [esi+30] [esi+1c] [[esi+1c]+4] [esi+38] [[esi+1c]+8] ebx'),
    ('spair', 0x3c1e5, '-', 'esi [esp+10] eax [M+9f248]'),     # slot test result (ax < 0: refused) for node esi in slot k
    ('srel', 0x3c10c, '-', 'ecx [ecx+8] [ecx+c] [ecx+14] [ecx+10]'),   # edge released at its producer's issue: final latency, soft byte (+0x16)
    ('ssoft', 0x3c1f9, '-', 'esi eax'),                        # 0x1073c4ad: 1 = waits for a soft predecessor
    ('ptab', 0x3c17b, '1', '[M+99278]:f30 [M+99224] M+991d0:60'),   # common cycle loop, after the active CPU table is selected
    ('slat', 0x3b6c8, '-', 'edx eax [eax+c] [eax+14] [eax+10]'),
    ('shgt', 0x3b6eb, '-', 'edx esi [edx+36] [edx+1c] [edx+38]'),
    ('sedge', 0x3b21f, '-', 'ecx edx [esp+4] [esp]-M ebx-M ebp-M [[ebx]+18]:s [[ebp]+18]:s [[[edi+14]]+18]:s [[[[esi]+14]]+18]:s'),
    ('em', 0x3f36a, '-', 'esi [esi+4] [esi+8] [esi+10] [[esi+18]+28]'),
    ('emz', 0x3f35d, '-', 'esi eax'), ('emz', 0x3f31c, '-', 'esi eax'), ('emz', 0x3f336, '-', 'esi eax'), ('emz', 0x3f34d, '-', 'esi eax'),
]


# SP3 (Jackal units) back end: the same code at other addresses (c2match.py; data addresses are unchanged)
SP3 = {0x58355: 0x68269, 0x3a715: 0x3825e, 0x3c255: 0x3981f, 0x3b6c8: 0x38c92, 0x3b6eb: 0x38cb5, 0x3b21f: 0x389c3,
       0x3f36a: 0x3cd75, 0x3f35d: 0x3cd68, 0x3f31c: 0x3cd27, 0x3f336: 0x3cd41, 0x3f34d: 0x3cd58,
       0x3c1e5: 0x397af, 0x3c1f9: 0x397c3, 0x3c17b: 0x39745, 0x3c10c: 0x396d6}


def listing(asm):
    """{symbol: dict(offs=[...], text={off: txt}, line={off: n})} for every PROC of a /FAsc listing"""
    out = {}; cur = None; ln = 0; last = None
    for l in open(asm, errors='replace'):
        if cur is None:
            if ' PROC' in l and not l.startswith(';'):
                cur = dict(offs=[], text={}, line={}); out[l.split(' PROC')[0].strip()] = cur
            continue
        if ' ENDP' in l: cur = None; continue
        if cur.get('done'): continue
        # EH unwind funclets: their own segment (text$x), offsets from 0 again; not the function's tuples (w7f r12)
        if re.match(r'\S+\s+ENDS\b', l): cur['done'] = True; continue
        k = re.match(r'; (\d+)\s+:', l)
        if k: ln = int(k.group(1)); continue
        k = re.match(r'  ([0-9a-f]{5})\t[^\t]*(?:\t(.*))?', l)
        if k and k.group(2) and re.match(r'\s*D[DBW]\s', k.group(2)): continue
        if k:
            last = int(k.group(1), 16); cur['offs'].append(last); cur['line'][last] = ln
            if k.group(2): cur['text'][last] = re.sub(r'\s+', ' ', k.group(2)).strip()
            continue
        k = re.match(r'\t[0-9a-f ]+\t(.*)', l)
        if k and last is not None and last not in cur['text']: cur['text'][last] = re.sub(r'\s+', ' ', k.group(1)).strip()
    return out


def split_funcs(ev):
    """events -> [(name, events)] split at each fn marker"""
    out = []; cur = None
    for name, v in ev:
        if name == 'fnm':
            cur = (v[0] if v and isinstance(v[0], str) else '?', []); out.append(cur); continue
        if cur is not None: cur[1].append((name, v))
    return out


def emission(ev, lst):
    walk = []; walks = [walk]
    for name, v in ev:
        if name == 'em':
            k = (v[2] or 0) & 0xff
            if k == 0x19: walk = []; walks.append(walk)
            walk.append(dict(t=v[0], op=v[1] or 0, kind=k, real=((v[2] or 0) >> 8) & 1, size=None))
        elif name == 'emz' and walk and walk[-1]['t'] == v[0]: walk[-1]['size'] = (v[1] or 0) & 0xff
    walk = max(walks, key=lambda w: sum(x['real'] for x in w))
    offs = lst['offs'] if lst else []
    # a real tuple of encoded size 0 emits no bytes (SP3 x87 opcode 0x162, w7f r12): it takes no listed instruction
    reals = [w for w in walk if w['real'] and w['size'] != 0]
    if offs and len(offs) == len(reals):
        for w, o in zip(reals, offs): w['off'] = o
    elif offs:
        sz = [b - a for a, b in zip(offs, offs[1:])] + [None]; j = 0
        for w in reals:
            if j >= len(offs): w['off'] = None; continue
            w['off'] = offs[j]; tot = sz[j] or 0; j += 1
            while w['size'] and tot < w['size'] and j < len(offs) and sz[j] is not None:
                tot += sz[j]; j += 1
    else:
        return {}
    return {w['t']: w for w in reals if w.get('off') is not None}


def windows(ev, tmap, lst):
    wins = []; cur = None
    for name, v in ev:
        # a record whose stack operands were unreadable arrives short: pad it (vc6trace schedsec, w3 r119)
        if len(v) < 12: v = list(v) + [None] * (12 - len(v))
        if name == 'swin':
            cur = dict(nodes=[], edges=[], rules=[], hg={}); wins.append(cur)
        elif cur is None: continue
        elif name == 'sedge':
            try: res = VT.edge_res(v)
            except (IndexError, TypeError): res = ''
            cur['rules'].append([v[0], v[1], v[2] or 0, v[3], res])
        elif name == 'slat': cur['edges'].append([v[0], v[2], (v[3] or 0) & 0xffff, v[4] or 0, ((v[3] or 0) >> 16) & 0xff])
        elif name == 'spair': cur.setdefault('tests', []).append([v[0], v[1], (v[2] or 0) & 0xffff, v[3]])
        elif name == 'srel': cur.setdefault('rel', []).append([v[1], v[2], (v[3] or 0) & 0xffff, v[4] or 0, ((v[3] or 0) >> 16) & 0xff])
        elif name == 'ssoft': cur.setdefault('tests', []).append([v[0], -1, v[1] or 0, None])
        elif name == 'shgt': cur['hg'][v[0]] = dict(h=(v[1] or 0) & 0xffff, pos=(v[2] or 0) & 0xffff, t=v[3], lat=(v[4] or 0) & 0xff)
        elif name == 'siss':
            hp = v[3] or 0; h = hp & 0xffff; pr = VT.s32(v[2]) or 0
            t = v[5]; w = tmap.get(t); op = v[6]
            off = w['off'] if w and w['op'] == op else None
            f38 = v[7] or 0
            cur['nodes'].append(dict(n=v[0], cyc=v[1], prio=pr, h=h, pos=hp >> 16, early=v[4], t=t, op=op, flags=(f38 >> 16) & 0xff,
                                     ucls=(f38 >> 8) & 0xff, tw=((v[8] or 0) >> 16) & 0xffff, unit=(v[9] or 0) & 0xffff,
                                     load=(pr - (h << 13)) >> 16, lat=cur['hg'].get(v[0], {}).get('lat'),
                                     off=off, text=lst['text'].get(off) if off is not None else None,
                                     line=lst['line'].get(off) if off is not None else None))
    out = []
    for w in wins:
        if len(w['nodes']) < 2: continue
        del w['hg']; out.append(w)
    return out


def trace_unit(S, unit, src, outdir, lane):
    tag = re.sub(r'\W', '_', unit)
    work = os.path.join(outdir, 'work', tag); os.makedirs(work, exist_ok=True)
    obj, asm, log, cfg = work + '/u.obj', work + '/u.asm', work + '/u.log', work + '/u.cfg'
    src = os.path.abspath(src) if src else VT.ROOT + '/' + unit
    try:
        cmd, build = VT.unit_command(unit, src, obj, asm, with_build=True)
    except SystemExit as e:
        return unit, 'skip: %s' % e
    cpu = next((arg[-1] for arg in reversed(cmd)
                if arg.upper() in ('/G3', '/G4', '/G5', '/G6', '-G3', '-G4', '-G5', '-G6')), '5')
    TS = S if build == 'rtm' else S + '/sp3'
    if build == 'sp3' and not os.path.exists(TS + '/vc6t/BIN/C2REAL.DLL'): return unit, 'skip: no traced SP3 copy in ' + TS
    with open(cfg, 'w') as f:
        for n, rva, fl, ex in HOOKS: f.write('b %x %s %s %s\n' % (SP3[rva] if build == 'sp3' else rva, n, fl, ex))
    if os.path.exists(log): os.remove(log)
    env = dict(os.environ, VC6TRACE_LANE=str(lane))
    p = subprocess.run([os.path.join(os.path.dirname(HERE), 'vc6trace', 'run.sh'), TS, cfg] + cmd, cwd=work, capture_output=True, text=True, env=env)
    if p.returncode or not os.path.exists(log) or not os.path.exists(asm): return unit, 'fail: %s' % (p.stdout + p.stderr)[-400:]
    ev = VT.parse(log); L = listing(asm); funcs = {}
    ptab = [v for n, v in ev if n == 'ptab']
    for name, fev in split_funcs(ev):
        if name not in L: continue
        tmap = emission(fev, L[name])
        ws = windows(fev, tmap, L[name])
        if ws: funcs[name] = ws
    with gzip.open(os.path.join(outdir, tag + '.json.gz'), 'wt') as f:
        json.dump(dict(unit=unit, build=build, cpu=cpu, funcs=funcs, ptab=ptab[0] if ptab else None),
                  f, separators=(',', ':'))
    for x in (log, obj) if not os.environ.get('VC6SCHED_KEEP') else ():
        if os.path.exists(x): os.remove(x)
    return unit, 'ok %d functions' % len(funcs)


if __name__ == '__main__':
    ap = argparse.ArgumentParser(); ap.add_argument('scratch'); ap.add_argument('units', nargs='+')
    ap.add_argument('--src'); ap.add_argument('--out', default=None)
    ap.add_argument('--jobs', type=int, default=int(os.environ.get('FE_JOBS', '1')))
    a = ap.parse_args(); S = os.path.abspath(a.scratch); outdir = os.path.abspath(a.out or S + '/corpus'); os.makedirs(outdir, exist_ok=True)
    base = int(os.environ.get('FE_PFX_BASE', '18'))
    units = a.units
    if units == ['ALL']:
        cc = json.load(open(VT.MAIN + '/build/compile_commands.json'))
        units = [e['file'][len(VT.MAIN) + 1:] for e in cc if e['file'].startswith(VT.MAIN + '/src/') and ('--compiler=' not in e['command'] or '--compiler=vc6sp3' in e['command'])]
    def lanejob(k):
        r = []
        for i in range(k, len(units), a.jobs):
            r.append(trace_unit(S, units[i], a.src, outdir, base + k)); print(*r[-1], flush=True)
        return r
    with ThreadPoolExecutor(a.jobs) as ex: list(ex.map(lanejob, range(a.jobs)))
