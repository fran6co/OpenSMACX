#!/usr/bin/env python3
"""tracecorpus.py SCRATCH [unit ...] --out DIR [--src UNIT=ALT.cpp] [--keep]
Ground truth for vc6alloc v8: every function of each unit through the traced back end (../vc6trace, build.sh
first), ONE compile per unit with the hooks active for all functions, parsed into DIR/<unit-with-__>.pkl =
{decorated name: dict(blocks, served, walk, slots, temps, weight_passes)}:

  blocks  weight pass 1 (and later passes) per block: (pass, number, depth, n_b, {candidate label: [(weight, is
          definition, opcode, source line)]})
  served  serving order: label, kind (var/tmp/local/const/param), prio, benefit, refs, key, reg | None, avail (list),
          own (register -> count), score (register -> value), nb (neighbour notes), split, pass, mrecs (block records,
          as resplit.py's region events give them), mblocks (block
          numbers the register was marked busy in)
  walk    frame packing walk (name, size, kind); slots (offset, group, name, size)
  temps   regasg.c: per temporary needing a register (pointer register before, hint, temp id, busy = registers
          another temporary occupies at that moment) and the register
          each received, in the compiler's order
  weight_passes  every weighting epoch, including those with no picks: class, caller RVA (unknown in older logs
          and the VC5 mapping), first serve index, serve count and re-split count

Lanes FE_PFX_BASE .. +FE_JOBS-1.  The raw logs are deleted unless --keep."""
import sys, os, re, json, pickle, argparse, subprocess, collections, struct
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(H) + '/vc6trace')
sys.path.insert(0, os.path.dirname(os.path.dirname(H)))
import vc6trace as VT

EXTRA = [
    ('tneed', 0x34e4b, '-', '[M+9d710] [[M+9d710]] [ecx+18] [[ecx+18]+1c] [[ecx+18]+2c] [edx+4] [edx+10] M+9d6ec:24'),
    ('tasg', 0x35143, '-', 'ecx edx [edx+1c]'),
    # why a register was passed over: occupant (another temporary holds it) / conflict (the temporary's id is in the
    # register's conflict set at 0x1079d6c8, built from what the global allocator coloured there)
    ('tocc_rr', 0x34ed4, '-', 'edi eax'), ('tconf_rr', 0x34eec, '-', 'edi eax'),
    ('tocc_hint', 0x34fa2, '-', 'esi eax'), ('tconf_hint', 0x34fb6, '-', 'esi eax'),
    ('tocc_ff', 0x34ffc, '-', 'esi eax'), ('tconf_ff', 0x35010, '-', 'esi eax'),
]
KIND = {3: 'tmp', 4: 'local', 5: 'param', 0xd: 'const'}
# refd/refs with the tuple's source line (tuple+0x10 = line - 1; found with a #line probe)
# vc6trace's own regasg hooks (tneed / tgot, another operand layout) sit at the same addresses as EXTRA's: leave them
# out, or the second record of each event replaces the first
HOOKS = [(n, rva, fl, ex + ' [[esp+14]+10]' if n in ('refd', 'refs') else ex) for n, rva, fl, ex in VT.HOOKS
         if n not in ('tneed', 'tgot')]


def structured(ev):
    """events of one function -> dict"""
    names = {}
    blocks = []
    served = []
    cur = None
    refs = collections.OrderedDict()
    npass = 0
    weight_passes = []
    marks = collections.defaultdict(set)
    walk = []
    slots = []
    temps = []
    pend = None
    clines = collections.defaultdict(list)
    for name, v in ev:
        if name == 'new': VT.newgen(v, names)
        if name == 'class':
            npass += 1
            weight_passes.append(dict(npass=npass, register_class=v[0],
                                      caller_rva=v[1] if len(v) > 1 else None,
                                      first_serve=len(served), serves=0, resplits=0))
        elif name in ('refd', 'refs'):
            c = VT.Cand(v[3:16])
            ln = v[16] + 1 if len(v) > 16 and v[16] is not None else None
            refs.setdefault(VT.label(c, names), []).append((v[0], name == 'refd', v[2], ln))
            if ln is not None:
                clines[c.ptr].append((ln, name == 'refd'))
        elif name in ('pen164', 'pen163'):
            c = VT.Cand(v[1:])
            refs.setdefault(VT.label(c, names), []).append((-v[0], False, 0x164 if name == 'pen164' else 0x163, None))
        elif name == 'blk':
            num = v[1] & 0xffff if v[1] is not None else -1
            depth = (v[1] >> 16) & 0xff if v[1] is not None else -1
            blocks.append(dict(npass=npass, num=num, depth=depth, nb=v[2], factor=v[3], refs=dict(refs), upd=[]))
            refs = collections.OrderedDict()
        elif name in ('upd', 'updl'):
            c = VT.Cand(v[2:])
            blocks[-1]['upd'].append((VT.label(c, names), '+', v[0], v[1]))
        elif name == 'thru':
            c = VT.Cand(v[1:])
            blocks[-1]['upd'].append((VT.label(c, names), '-', v[0], 0))
        elif name == 'ins':
            VT.label(VT.Cand(v[1:]), names)
        elif name == 'pick':
            c = VT.Cand(v)
            kind = (c.symkind or 0) & 0xff
            lab = VT.label(c, names)
            cur = dict(ptr=c.ptr, label=lab, name=lab.split('#')[0], kind=KIND.get(kind, 'var' if isinstance(c.name, str) and c.name else 'sym'),
                       prio=c.prio, benefit=c.benefit, refs=c.refs, key=c.key or 0, reg=None, out='?', avail=[], own={}, score={},
                       nb=[], split=False, npass=npass, num=c.num)
            if kind in (4, 5) and isinstance(c.name, str) and c.name:
                cur['kind'] = 'param' if kind == 5 else 'var'
            served.append(cur)
            if weight_passes:
                weight_passes[-1]['serves'] += 1
        elif name == 'mark':
            marks[v[0]].add(((v[1] or 0) & 0xffff, v[2], v[3] if len(v) > 3 else None))
        elif name == 'score' and cur:
            avail = v[1] or 0
            cur['avail'] = [VT.REGS[r] for r in VT.ORDER if avail >> r & 1]
            own = [(v[i], v[i + 1]) for i in (3, 5, 7) if v[i] is not None and v[i + 1] is not None]
            cur['own'] = {VT.REGS.get(r, str(r)): VT.s32(w) for r, w in own}
            if isinstance(v[2], str):
                b = bytes.fromhex(v[2].replace(' ', ''))
                vals = struct.unpack('<%di' % (len(b) // 4), b)
                cur['score'] = {VT.REGS[r]: vals[r] for r in VT.ORDER if r < len(vals) and vals[r]}
        elif name == 'nbpref' and cur:
            cur['nb'].append(('pref', names.get(v[0], '%x' % v[0]), VT.REGS.get(v[1], v[1]), VT.s32(v[2])))
        elif name == 'nbone' and cur:
            cur['nb'].append(('one', names.get(v[0], '%x' % v[0]), VT.REGS.get(v[1], v[1]), VT.s32(v[2])))
        elif name == 'skip' and cur:
            cur['out'] = 'skip'
        elif name == 'nolive' and cur:
            cur['out'] = 'nolive'
        elif name == 'chkr' and cur and v[0]:
            cur['out'] = 'deferred'
        elif name == 'assign':
            for s in reversed(served):
                if s['ptr'] == v[0]:
                    s['reg'] = VT.REGS.get(v[2], 'reg%s' % v[2])
                    s['out'] = 'reg'
                    break
        elif name == 'resplit':
            if weight_passes:
                weight_passes[-1]['resplits'] += 1
            if cur:
                cur['split'] = True
        elif name == 'slotsym':
            walk.append((v[1] if isinstance(v[1], str) and v[1] else 'sym%x' % (v[4] or 0), v[2], (v[3] or 0) & 0xff))
        elif name == 'slot':
            slots.append((VT.s32(v[0]), v[1], v[3] if isinstance(v[3], str) and v[3] else 'sym%x' % (v[5] or 0), v[4]))
        elif name == 'slotb':
            slots.append((-VT.s32(v[0]), v[1], v[3] if isinstance(v[3], str) and v[3] else 'sym%x' % (v[5] or 0), v[4]))
        elif name == 'tneed':
            busy = []
            if len(v) > 7 and isinstance(v[7], str):
                b = bytes.fromhex(v[7].replace(' ', ''))
                occ = struct.unpack('<%dI' % (len(b) // 4), b) if b else ()
                busy = [VT.REGS[r] for r in VT.ORDER if r < len(occ) and occ[r]]
            pend = dict(ptr=VT.REGS.get(v[1], v[1]), temp=v[3], hint=v[4], op=v[5], reg=None, tries=[], busy=busy,
                        line=(v[6] + 1) if len(v) > 6 and v[6] is not None else None)
            temps.append(pend)
        elif name.startswith('tocc_') or name.startswith('tconf_'):
            if pend is not None:
                kind = name.split('_')[1]
                r = VT.REGS.get(v[0], v[0])
                if name.startswith('tocc_'):
                    if v[1]:
                        pend['tries'].append((kind, r, 'occ'))
                else:
                    pend['tries'].append((kind, r, 'conf' if v[1] else 'ok'))
        elif name == 'tasg':
            if pend is not None and pend['reg'] is None:
                pend['reg'] = VT.REGS.get(v[0], v[0])
            else:
                temps.append(dict(ptr=None, temp=v[2], hint=None, op=None, reg=VT.REGS.get(v[0], v[0]), direct=True))
    for s in served:
        s['mblocks'] = sorted({m[0] for m in marks.get(s['ptr'], ())})
        # block records (the pseudo blocks numbered 65535 are several; passmodel's region model needs them apart)
        s['mrecs'] = sorted({m[2] for m in marks.get(s['ptr'], ()) if m[2]})
        s['lines'] = clines.get(s['ptr'], [])
    return dict(blocks=blocks, served=served, walk=walk, slots=slots, temps=temps,
                weight_passes=weight_passes)


def trace_unit(S, unit, lane, outdir, src=None, keep=False):
    work = S + '/trace'
    os.makedirs(work, exist_ok=True)
    tag = 'all_' + re.sub(r'\W', '_', unit) + ('_alt' if src else '')
    obj, lst, cfg, log = ['%s/%s.%s' % (work, tag, e) for e in ('obj', 'asm', 'cfg', 'log')]
    for f in (log, obj):
        os.path.exists(f) and os.remove(f)
    with open(cfg, 'w') as f:
        for n, rva, fl, ex in list(HOOKS) + EXTRA:
            f.write('b %x %s %s %s\n' % (rva, n, fl, ex))
    cmd = VT.unit_command(unit, os.path.abspath(src) if src else VT.ROOT + '/' + unit, obj, lst)
    env = dict(os.environ, VC6TRACE_LANE=str(lane))
    p = subprocess.run([VT.HERE + '/run.sh', S, cfg] + cmd, cwd=work, capture_output=True, text=True, env=env)
    if not os.path.exists(log):
        return unit, 'no log: ' + (p.stdout + p.stderr)[-300:]
    fns = {}
    cur = None
    evs = []
    for name, v in VT.parse(log):
        if name == 'fn':
            if cur is not None:
                fns[cur] = structured(evs)
            cur = v[0]
            evs = []
        else:
            evs.append((name, v))
    if cur is not None:
        fns[cur] = structured(evs)
    out = '%s/%s%s.pkl' % (outdir, unit.replace('/', '__'), '')
    pickle.dump(fns, open(out, 'wb'))
    if not keep:
        for f in (log, obj, lst, cfg, cfg + '.run'):
            os.path.exists(f) and os.remove(f)
    return unit, '%d functions' % len(fns)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('scratch')
    ap.add_argument('units', nargs='*')
    ap.add_argument('--out', required=True)
    ap.add_argument('--src', action='append', default=[])
    ap.add_argument('--keep', action='store_true')
    a = ap.parse_args()
    S = os.path.abspath(a.scratch)
    os.makedirs(a.out, exist_ok=True)
    alt = dict(x.split('=', 1) for x in a.src)
    units = a.units
    if not units:
        cc = json.load(open(VT.MAIN + '/build/compile_commands.json'))
        units = sorted(e['file'][len(VT.MAIN) + 1:] for e in cc if e['file'].endswith('.cpp') and '/src/' in e['file'])
    base = int(os.environ.get('FE_PFX_BASE', '10'))
    jobs = int(os.environ.get('FE_JOBS', '8'))
    free = list(range(base, base + jobs))

    def run(u):
        lane = free.pop()
        try:
            return trace_unit(S, u, lane, a.out, alt.get(u), a.keep)
        except Exception as e:
            return u, 'error %r' % e
        finally:
            free.append(lane)
    with ThreadPoolExecutor(jobs) as ex:
        for u, msg in ex.map(run, units):
            print(u, msg, flush=True)


if __name__ == '__main__':
    main()
