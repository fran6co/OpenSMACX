#!/usr/bin/env python3
"""reloadmodel.py: where VC6 puts the loads of split pieces (w2b r69; BACKEND 57, 22, 86).

passmodel.py decides which pieces get registers. This module is the step after it: given the pieces of the
final allocation, where does each reload go, and which reloads reach the code.

    reloadmodel.py trace SCRATCH UNIT 0xADDR [--src ALT.cpp] [--tag T]   traced compile (lane VC6TRACE_LANE)
    reloadmodel.py joins LOG [--block B,..] [--final]                    every edge-reload decision, per epoch
    reloadmodel.py check LOG [LOG ..] [--show N]                         the placement rules against the emitted code

A trace adds hooks inside the edge-reload routine 0x10711a56 (SP3 0x10720e94; the same code shifted by 0xF43E)
and on the return of every reload creator, so each created load tuple is known and the final emission walk
(vc6trace.emission) says whether it reached the code and where:

  eje  routine entry: join block B (RPO number +0x6c)
  ejs  per predecessor edge of B (every B with two or more predecessors; a single-predecessor block returns at
       once): P, whether P has a second successor (a critical edge), and whether the set live into B that P does
       not deliver is empty
  ejb  a new edge block made on the edge (case 2 of BACKEND 57)
  ejr  the edge retargeted to an edge block made earlier for the same B with an equal set
  rl*  return of each reload creator: the created load tuple. Creators (return address in the reload hook):
       11d57 edge reload of a piece, 11d13 edge reload of a constant/address, 249e1 first-use reload made by the
       rebuild 0x10724868, 17af3 and 17c34 the initial build's reloads (after a call, at a block end)

Rules (measured by `check`, see BACKEND 87):
  R1  the loads of one (B, P) decision are created in ascending piece id;
  R2  P with one successor gets the loads at its end; a critical edge gets a new block, or the block made for an
      earlier critical predecessor of the same B when the created set is equal (equality is taken on the set at
      creation, including pieces that end without a register);
  R3  a created load reaches the code iff its piece still exists at the end (not deleted by a later re-split)
      and ends with a register;
  R4  a piece whose range starts inside a block (after a marker) gets a first-use load in front of its first
      reference; a piece live into a join with two or more predecessors gets edge loads on every predecessor that
      does not deliver it; a block with one predecessor never gets edge loads (the routine returns at once).
Emitted order inside one edge block can still differ from creation order: the scheduler issues each block on
its own, and the cross-jumper merges equal tails (BACKEND 57.1), so `check` compares sets and reports order
separately.
"""
import sys, os, re, json, argparse, subprocess, collections
H = os.path.dirname(os.path.abspath(__file__))
TR = os.path.join(os.path.dirname(H), 'vc6trace')
sys.path.insert(0, TR)
import vc6trace as T  # noqa: E402

SP3_DELTA = 0xF43E   # 0x10711a56 -> 0x10720e94, same code
HOOKS = [
    ('eje', 0x11a56, '-', 'edx [edx+6c]'),
    ('ejs', 0x11ab1, '-', 'edi [edi+6c] [esi+8] [[esi+8]+6c] [[[esi+8]+c]] [ebp]'),
    ('ejb', 0x11b30, '-', 'eax ebp [ebp+6c]'),
    ('ejr', 0x11c64, '-', 'ebp ebx'),
    ('rle', 0x11d57, '-', 'eax'),
    ('rlc', 0x11d13, '-', 'eax'),
    ('rlf', 0x249e1, '-', 'eax'),
    ('rlp', 0x17af3, '-', 'eax'),
    ('rlq', 0x17c34, '-', 'eax'),
]
SP3_ADDR = {0x249e1: 0x3f751, 0x17af3: 0x2b86a, 0x17c34: 0x2b9ab}   # read from both DLLs (same call sequence)
KIND = {0x11d57: 'edge', 0x11d13: 'edge-const', 0x249e1: 'first-use', 0x17af3: 'call', 0x17c34: 'block-end',
        0x21195: 'edge', 0x21151: 'edge-const', 0x3f751: 'first-use', 0x2b86a: 'call', 0x2b9ab: 'block-end'}
RET = {'rle': 'edge', 'rlc': 'edge-const', 'rlf': 'first-use', 'rlp': 'call', 'rlq': 'block-end'}
LOAD_OP = 0x1      # a reload tuple is emitted as an ordinary move


def sp3_map_file(scratch):
    """vc6trace's SP3 table plus this module's hooks (the edge routine is the RTM code shifted by SP3_DELTA)"""
    base = json.load(open(os.path.join(TR, 'sp3_map.json')))
    hooks = dict(base.get('hooks', {}))
    for n, rva, fl, ex in HOOKS:
        to = SP3_ADDR.get(rva, rva + SP3_DELTA if 0x11a56 <= rva < 0x11e00 else None)
        if to is not None:
            hooks['%x' % rva] = '%x' % to
    base['hooks'] = hooks
    path = os.path.join(scratch, 'reloadmodel_sp3_map.json')
    json.dump(base, open(path, 'w'))
    return path


def cmd_trace(a):
    S = os.path.abspath(a.scratch)
    tag = a.tag or 'rm_%s_%s' % (os.path.basename(a.unit).split('.')[0], a.addr[2:].upper())
    cmd = ['uv', 'run', 'python', os.path.join(TR, 'vc6trace.py'), S, a.unit, a.addr, '--tag', tag]
    if a.src:
        cmd += ['--src', a.src]
    for n, rva, fl, ex in HOOKS:
        cmd += ['--hook', '%s %x %s %s' % (n, rva, fl, ex)]
    env = dict(os.environ, VC6TRACE_SP3_MAP=sp3_map_file(S))
    p = subprocess.run(cmd, capture_output=True, text=True, env=env)
    log = os.path.join(S, 'trace', tag + '.log')
    if not os.path.exists(log):
        sys.exit('no log\n' + p.stdout[-800:] + p.stderr[-800:])
    if 'no mapped address' in p.stderr:
        sys.stderr.write(p.stderr.splitlines()[0] + '\n')
    print(log)


def emitted(w, L):
    """the created tuple is in the final emission walk as a load of the piece's own home. Tuple memory is reused
    after a deletion, so a pointer alone is not proof: the listed instruction must read the piece's symbol."""
    if not w or w.get('op') != LOAD_OP or L['kind'] == 'edge-const':
        return False
    t = w.get('text', '')
    if not re.match(r'mov [a-z]+, (?:DWORD|WORD|BYTE) PTR ', t):
        return False
    nm = L.get('name')
    if nm and not nm.startswith('tmp'):
        return nm + '$' in t
    return bool(re.search(r'PTR -?\d+\+\[ebp\]$', t))   # a compiler temporary's home has no name


def load(log):
    """events of one traced function -> dict(decisions, loads, pieces, tmap)"""
    ev = T.parse(log)
    asm = log[:-4] + '.asm'
    fn = next((v[0] for n, v in ev if n == 'fn'), None)
    lt = {}
    try:
        lst = dict(lines=T.listing_lines(asm, fn, lt), text=lt) if fn else {}
    except OSError:
        lst = {}
    tmap, labs = T.emission(ev, lst)
    decisions = []
    loads = []
    epoch = 0
    cur = None
    pend = None
    for i, (n, v) in enumerate(ev):
        if n == 'resplit':
            epoch += 1
        elif n == 'eje':
            cur = None
        elif n == 'ejs':
            B = (v[1] or 0) & 0xffff; P = (v[3] or 0) & 0xffff
            cur = dict(epoch=epoch, B=B, P=P, pptr=v[2], crit=bool(v[4]), empty=not v[5], act=None, made=None, loads=[], i=i)
            decisions.append(cur)
        elif n == 'ejb' and cur is not None:
            cur['act'] = 'new block'; cur['made'] = v[0]
        elif n == 'ejr' and cur is not None:
            cur['act'] = 'retarget'
        elif n == 'reload':
            # vc6trace reload hook: ret sym name kind edx [edx+1c] [edx+40] [esp+4] [[esp+4]+4] [[esp+4]+10] [ecx+1c]
            ret = v[0]
            pend = dict(kind=KIND.get(ret, 'other %x' % (ret or 0)), ret=ret, piece=v[4], id=v[5], name=v[2] or None,
                        anchor=v[7], epoch=epoch, dec=cur if ret in (0x11d57, 0x11d13, 0x21195, 0x21151) else None, i=i)
        elif n in RET and pend is not None:
            pend['tup'] = v[0]
            loads.append(pend)
            if pend['dec'] is not None:
                pend['dec']['loads'].append(pend)
            pend = None
    # piece names and fates from the candidate ids: the last pick of an id after the load was made
    # (pick = vc6trace cand(ecx): 0 ptr .. 10 name, 11 id)
    picks = collections.defaultdict(list)
    for i, (n, v) in enumerate(ev):
        if n == 'pick' and len(v) > 11:
            picks[v[11]].append((i, v))
    for L in loads:
        if L['kind'] == 'edge-const' or not L['id']:
            L['name'] = None if L['kind'] == 'edge-const' else L['name']
            continue
        for i, v in picks.get(L['id'], []):
            if i > L['i'] and isinstance(v[10], str) and v[10]:
                L['name'] = L['name'] or v[10]
                break
    for L in loads:
        w = tmap.get(L['tup'])
        L['emitted'] = emitted(w, L)
        L['off'] = w['off'] if L['emitted'] else None
        L['text'] = w.get('text') if L['emitted'] else None
        L['eblk'] = w.get('blk') if L['emitted'] else None
    return dict(fn=fn, decisions=decisions, loads=loads, tmap=tmap, lst=lst)


def label(L):
    return '%s#%x' % (L['name'] or ('const' if L['kind'] == 'edge-const' else '?'), L['id'] or 0)


def cmd_joins(a):
    D = load(a.log)
    want = set(int(x) for x in a.block.split(',')) if a.block else None
    made = {}
    for d in D['decisions']:
        if d['made']:
            made[d['made']] = 'E(P%d->B%d, epoch %d)' % (d['P'], d['B'], d['epoch']) if d['P'] != 0xffff else 'E(edge->B%d, epoch %d)' % (d['B'], d['epoch'])
    for d in D['decisions']:
        if want is not None and d['B'] not in want:
            continue
        if not d['loads'] and want is None:
            continue
        if a.final and not any(L['emitted'] for L in d['loads']):
            continue
        place = d['act'] or ('end of P' if not d['crit'] else 'edge block')
        print('epoch %d  B%d <- P%s  %s  %s  %s' % (d['epoch'], d['B'], d['P'] if d['P'] != 0xffff else made.get(d['pptr'], '(edge block)'),
              'critical' if d['crit'] else 'one successor', place,
              ' '.join(label(L) + ('@%x' % L['off'] if L['emitted'] else '') for L in d['loads']) or '(nothing)'))


def check(D):
    """R1 (creation order), R2 (placement), emitted-order agreement; returns counters and examples"""
    c = collections.Counter(); ex = collections.defaultdict(list)
    for d in D['decisions']:
        ids = [L['id'] for L in d['loads']]
        if len(ids) > 1:
            ok = ids == sorted(ids)
            c['R1 groups'] += 1; c['R1 ascending'] += ok
            if not ok: ex['R1'].append((d['B'], d['P'], ids))
        if d['loads']:
            c['R2 decisions'] += 1
            exp = 'end of P' if not d['crit'] else ('new block', 'retarget')
            got = d['act'] or 'end of P'
            ok = got == exp if isinstance(exp, str) else got in exp
            c['R2 placement'] += ok
            if not ok: ex['R2'].append((d['epoch'], d['B'], d['P'], d['crit'], got))
        # loads of one decision that are emitted in one block (one may be moved into another block later:
        # synch's this#50 is emitted after the join's first test)
        byb = collections.Counter(L['eblk'] for L in d['loads'] if L['emitted'])
        em = [L for L in d['loads'] if L['emitted'] and byb and L['eblk'] == byb.most_common(1)[0][0]]
        if len(em) > 1:
            c['order groups'] += 1
            ok = [L['off'] for L in em] == sorted(L['off'] for L in em)
            c['order kept'] += ok
            if not ok: ex['order'].append((d['B'], [label(L) for L in sorted(em, key=lambda L: L['off'])]))
    # a retargeted edge creates no loads (it reuses the block made for an earlier critical predecessor of the
    # same B in the same epoch); a new edge block's created set differs from every block made before it for B
    made = collections.defaultdict(list)
    for d in D['decisions']:
        key = (d['epoch'], d['B'])
        s = tuple(sorted(L['id'] for L in d['loads']))
        if d['act'] == 'retarget':
            c['R2 retargets'] += 1
            c['R2 retarget without loads'] += not d['loads']
            c['R2 retarget after a block for B'] += bool(made[key])
            if d['loads'] or not made[key]: ex['retarget'].append((d['epoch'], d['B'], d['P'], s))
        elif d['act'] == 'new block':
            if any(not L['id'] for L in d['loads']):
                c['R2 new blocks with constants (no id to compare)'] += 1
                made[key].append(None)
                continue
            c['R2 new edge blocks'] += 1
            ok = s not in made[key]
            c['R2 new block distinct set'] += ok
            if not ok: ex['newblock'].append((d['epoch'], d['B'], s))
            made[key].append(s)
    for L in D['loads']:
        c['loads ' + L['kind']] += 1
        c['emitted ' + L['kind']] += L['emitted']
    return c, ex


def cmd_check(a):
    tot = collections.Counter(); exs = collections.defaultdict(list)
    for log in a.logs:
        D = load(log)
        c, ex = check(D)
        tot.update(c)
        for k, v in ex.items():
            exs[k] += [(os.path.basename(log),) + tuple(x) for x in v]
    def pct(x, y): return '%d of %d' % (tot[x], tot[y])
    print('R1 loads of one decision in ascending piece id: %s groups' % pct('R1 ascending', 'R1 groups'))
    print('R2 placement (one successor: end of P; critical: new block or retarget): %s decisions' % pct('R2 placement', 'R2 decisions'))
    print('R2 retargets: %s create no loads, %s follow a block made for the same B; new edge blocks with a set not made before: %s' % (
        pct('R2 retarget without loads', 'R2 retargets'), pct('R2 retarget after a block for B', 'R2 retargets'),
        pct('R2 new block distinct set', 'R2 new edge blocks')) + ' (%d more hold constants, id 0)' % tot['R2 new blocks with constants (no id to compare)'])
    print('emitted order inside a decision = creation order: %s groups' % pct('order kept', 'order groups'))
    print('loads made / emitted: ' + ', '.join('%s %d/%d' % (k[6:], tot[k], tot['emitted ' + k[6:]]) for k in sorted(tot) if k.startswith('loads ')))
    for k, v in exs.items():
        for x in v[:a.show]:
            print('  %s: %s' % (k, x))


def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd')
    t = sp.add_parser('trace'); t.add_argument('scratch'); t.add_argument('unit'); t.add_argument('addr'); t.add_argument('--src'); t.add_argument('--tag')
    j = sp.add_parser('joins'); j.add_argument('log'); j.add_argument('--block'); j.add_argument('--final', action='store_true')
    c = sp.add_parser('check'); c.add_argument('logs', nargs='+'); c.add_argument('--show', type=int, default=5)
    a = ap.parse_args()
    if a.cmd == 'trace':
        cmd_trace(a)
    elif a.cmd == 'joins':
        cmd_joins(a)
    elif a.cmd == 'check':
        cmd_check(a)
    else:
        ap.print_help()


if __name__ == '__main__':
    main()
