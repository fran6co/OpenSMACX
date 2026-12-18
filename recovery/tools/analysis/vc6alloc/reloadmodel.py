#!/usr/bin/env python3
"""reloadmodel.py: where VC6 puts the loads of split pieces (w2b r69; BACKEND 57, 22, 86).

passmodel.py decides which pieces get registers. This module is the step after it: given the pieces of the
final allocation, where does each reload go, and which reloads reach the code.

    reloadmodel.py trace SCRATCH UNIT 0xADDR [--src ALT.cpp] [--tag T] [--slim]   traced compile (lane VC6TRACE_LANE)
    reloadmodel.py joins LOG [--block B,..] [--final]                    every edge-reload decision, per epoch
    reloadmodel.py check LOG [LOG ..] [--show N]                         the placement rules against the emitted code
    reloadmodel.py fates LOG TRACE.pkl [LOG TRACE.pkl ..] [--show N]     R3: each load's piece to the end, with passmodel
    reloadmodel.py tuples LOG [--name N,..]                              R5: each load TUPLE to stack.c, by what deletes it
    reloadmodel.py phantoms LOG [NAME ..]                                counted stack references with no instruction, by cause

`trace --slim` streams the log through vc6trace's filter (VC6TRACE_STREAM / VC6TRACE_KEEP) and keeps only the events
this module reads: about 2-4 MB gzipped (LOG.gz; give the plain LOG path to the other commands) instead of several GB.

A trace adds hooks inside the edge-reload routine 0x10711a56 (SP3 0x10720e94; the same code shifted by 0xF43E)
and on the return of every reload creator, so each created load tuple is known and the final emission walk
(vc6trace.emission) says whether it reached the code and where:

  eje  routine entry: join block B (RPO number +0x6c)
  ejs  per predecessor edge of B (every B with two or more predecessors; a single-predecessor block returns at
       once): P, whether P has a second successor (a critical edge), and whether the set live into B that P does
       not deliver is empty
  ejb  a new edge block made on the edge (case 2 of BACKEND 57)
  ejr  the edge retargeted to the edge block made last for the same B
  tdel every tuple deletion 0x107020fe (unlink and free): the tuple, its opcode and the caller
  lvis 0x1072459a, inside the re-split's backward flag walk 0x107244da: a destination operand of a web of the current
       batch, with the walk's set of webs that have a piece below this point (BACKEND 102.27 names the routine; its
       deletion of load tuples is R5)
  rl*  return of each reload creator: the created load tuple. Creators (return address in the reload hook):
       11d57 edge reload of a piece, 11d13 initial edge load (including named locals), 249e1 first-use reload made by the
       rebuild 0x10724868, 17af3 and 17c34 the initial build's reloads (after a call, at a block end)

Rules (measured by `check` and `fates`, see BACKEND 90):
  R1  the loads of one (B, P) decision are created in ascending piece id;
  R2  P with one successor gets the loads at its end; a critical edge gets a new block, or is retargeted to the
      edge block made LAST for the same B in this call when its set equals the load tuples already in that
      block (0x10711bb1: the routine keeps one block in ebx; a new block replaces it, so A, B, A makes three);
  R3  a load whose piece instance survives to the end reaches the code unless the cross-jumper deletes its copy;
      every surviving served piece ends with a register (a piece left without one is re-split away). A load of
      an instance that a later re-split deletes is usually dropped, but 8% are kept and carry a successor's
      register (inherited);
  R5  (fb2, 2026-12-16; code read at 0x107245a4-0x107245c4, 0x10715583, 0x10724dc7; measured by `tuples`) the frame
      packer's count is a TUPLE fact (stack.c 0x34af8 counts every operand of every tuple still in the stream), and a
      load tuple does not belong to the piece instance that made it. A re-split re-points its operand to whichever
      new piece covers it. A load tuple (op 0x163) leaves the stream before stack.c in four ways only:
        a. 0x107244da, at every later re-split whose batch holds the load's web: walking the block backward from its
           available-out set, the load is deleted when no piece of the web is live right below it (no later use in the
           block before a marker or definition, and the web not available out of the block);
        b. 0x10724dc7: the owning web is revisited without a register; its flagged (edge) reloads become markers;
        c. 0x10715583 (`drop`): the owning piece is sent to memory, all its 0x163 / 0x164 tuples go;
        d. the initial build's own cleanup (0x107177c3).
      Every other load reaches stack.c and counts once if its symbol is a frame symbol, whether or not the final code
      has it. After stack.c a counted tuple can still vanish: its whole block goes (a tail equal to a sibling's, so
      N predecessor tails of one join that load the same piece count N and emit 1), the load is folded into its user
      (0x1073f6xx), or it is deleted as a self-move (0x107271f6). `phantoms` lists these by cause.
      enemy_strategy: 3819 of 3819 visits of rule a agree (1814 deleted, 2005 kept); base_build 4895 of 4895.
  R4  (open) a piece whose range starts inside a block gets a first-use load in front of its first reference; a
      piece live into a join with two or more predecessors gets edge loads on every predecessor that does not
      deliver it.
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
    ('tdel', 0x20fe, '-', 'ecx [ecx+4] [ecx+10] [esp]-M'),
    ('lvis', 0x2459a, '-', 'ecx [ecx+4] edi [esp+14] [esp+10] [esi+c] [esi+10] [[esp+24]+6c] edx [edx+1c]'),
]
# the events this module reads (trace --slim)
KEEP = 'fn,class,new,del,pick,resplit,reload,rle,rlc,rlf,rlp,rlq,eje,ejs,ejb,ejr,stkref,em,emz,tdel,lvis,drop'
DELETER = {0x245c4: 're-split: no piece of the web below the load (0x107244da)',
           0x24e5c: 'reload-site placer: unserved web, edge reload becomes a marker (0x10724dc7)',
           0x155c2: 'drop: the owning piece is sent to memory (0x10715583)',
           0x177c8: 'initial build (0x107177c3)'}
AFTER = {0x271fd: 'deleted as a self-move (0x107271f6: the load had become a register copy onto itself)', 0x3f6b5: 'folded into its user',
         0x3f61b: 'folded into its user', 0x3f624: 'folded into its user'}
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
    if a.slim:
        env.update(VC6TRACE_STREAM='1', VC6TRACE_KEEP=KEEP)
    p = subprocess.run(cmd, capture_output=True, text=True, env=env)
    log = os.path.join(S, 'trace', tag + '.log')
    if not T.log_path(log):
        sys.exit('no log\n' + p.stdout[-800:] + p.stderr[-800:])
    if 'no mapped address' in p.stderr:
        sys.stderr.write(p.stderr.splitlines()[0] + '\n')
    print(log)


def emitted(w, L):
    """the created tuple is in the final emission walk as a load of the piece's own home. Tuple memory is reused
    after a deletion, so a pointer alone is not proof: the listed instruction must read the piece's symbol."""
    if not w or L['kind'] == 'edge-const':
        return False
    t = w.get('text', '')
    nm = L.get('name')
    if not nm:
        # a constant or address piece is rematerialised: mov reg, imm / OFFSET, xor reg, reg for 0 (op 0x34), or
        # lea of an address. A memory read is not: a load with no name (id 0) matched any `mov reg, [m]` at a reused
        # tuple address, so ordinary loads and dropped pieces read as reloads (w7i r27; 0x4EEB3A in base_terraform)
        if w.get('op') not in (LOAD_OP, 0x34):
            return False
        if re.match(r'xor ([a-z]+), \1$', t) or re.match(r'lea [a-z]+, ', t):
            return True
        return bool(re.match(r'mov [a-z]+, ', t)) and 'PTR' not in t
    if w.get('op') != LOAD_OP or not re.match(r'mov [a-z]+, (?:DWORD|WORD|BYTE) PTR ', t):
        return False
    if L['kind'] == 'edge-local':
        return bool(re.search(r' PTR ' + re.escape(nm) + r'\$\[e(?:bp|sp)(?:[+-]\d+)?\]$', t))
    if nm and nm.startswith('_'):
        return nm + '$' in t                      # a named local or parameter: _x$[ebp]
    if nm and nm.startswith('?'):
        return nm in t                            # a global: its decorated name
    if nm and nm.startswith('tmp'):
        return bool(re.search(r'PTR -?\d+\+\[ebp\]$', t))   # a compiler temporary's home has no name
    return False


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
    # piece instances: a candidate id is recycled after a deletion, so a load belongs to the instance the
    # latest `new` of its id made (vc6trace new / del, BACKEND 21); `pick` number k is passmodel's served[k]
    alive = {}; ninst = 0; dead = {}; ipicks = collections.defaultdict(list); npick = 0; pickids = []
    for i, (n, v) in enumerate(ev):
        if n == 'new':
            ninst += 1; alive[v[0]] = ninst
        elif n == 'del':
            j = alive.pop(v[0], None)
            if j is not None: dead[j] = i
        elif n == 'pick':
            if len(v) > 11 and v[11] in alive: ipicks[alive[v[11]]].append(npick)
            pickids.append(v[11] if len(v) > 11 else None)
            npick += 1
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
            pend = dict(kind=KIND.get(ret, 'other %x' % (ret or 0)), ret=ret, piece=v[4], id=v[5], name=v[2] or None, inst=alive.get(v[5]),
                        anchor=v[7], epoch=epoch, dec=cur if ret in (0x11d57, 0x11d13, 0x21195, 0x21151) else None, i=i)
            # Before the first split, 11d13 also loads named frame locals.
            # ECX identifies the symbol, but EDX is the shared placeholder,
            # not a piece. Keep the name for emitted()'s listing check.
            if (pend['kind'] == 'edge-const' and epoch == 0 and not pend['id']
                    and ((v[3] or 0) & 0xffff) == 4 and isinstance(v[2], str) and v[2].startswith('_')):
                pend.update(kind='edge-local', inst=None, piece=None)
        elif n in RET and pend is not None:
            pend['tup'] = v[0]
            loads.append(pend)
            if pend['dec'] is not None:
                pend['dec']['loads'].append(pend)
            pend = None
    # Only a pick of the same live instance can supply a missing name.
    # VC6 recycles candidate ids even within a single resplit.
    # (pick = vc6trace cand(ecx): 0 ptr .. 10 name, 11 id)
    picks = [(i, v) for i, (n, v) in enumerate(ev) if n == 'pick']
    for L in loads:
        if L['kind'] == 'edge-const' or not L['id']:
            L['name'] = None if L['kind'] == 'edge-const' else L['name']
            continue
        for pick in ipicks.get(L['inst'], ()):
            i, v = picks[pick]
            if i > L['i'] and isinstance(v[10], str) and v[10]:
                L['name'] = L['name'] or v[10]
                break
    last = {}
    for k, L in enumerate(loads):
        last[L.get('tup')] = k   # tuple memory is reused: only the latest load created at an address can be the emitted one
    for k, L in enumerate(loads):
        w = tmap.get(L['tup']) if last.get(L.get('tup')) == k else None
        L['emitted'] = emitted(w, L)
        L['off'] = w['off'] if L['emitted'] else None
        L['text'] = w.get('text') if L['emitted'] else None
        L['eblk'] = w.get('blk') if L['emitted'] else None
    for L in loads:
        j = L['inst']
        L['deleted'] = j in dead
        L['picks'] = ipicks.get(j, []) if j is not None else []
    return dict(fn=fn, decisions=decisions, loads=loads, tmap=tmap, lst=lst, npick=npick, pickids=pickids)


def label(L):
    if L['kind'] == 'edge-local':
        return L['name']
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
    # one call of 0x10711a56 per (epoch, B) keeps ONE edge block in ebx: the block made last. A later critical
    # predecessor is retargeted to it when its set equals the load tuples (op 0x163) already in that block
    # (0x10711bb1 .. 0x10711bea); otherwise a new block is made and replaces it in ebx. So a set equal to an
    # earlier block but not to the last one gets a block of its own (A, B, A -> three blocks).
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
                c['R2 new blocks with no piece id to compare'] += 1
                made[key].append(None)
                continue
            if made[key] and made[key][-1] is not None:
                c['R2 later new blocks'] += 1
                ok = s != made[key][-1]
                c['R2 later new block differs from the last block'] += ok
                c['R2 later new block equals an earlier, not the last'] += ok and s in made[key]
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
    print('R2 retargets: %s create no loads, %s follow a block made for the same B' % (
        pct('R2 retarget without loads', 'R2 retargets'), pct('R2 retarget after a block for B', 'R2 retargets')))
    print('R2 a later new edge block differs from the LAST block made for B: %s (%d of them equal an earlier block)' % (
        pct('R2 later new block differs from the last block', 'R2 later new blocks'), tot['R2 later new block equals an earlier, not the last'])
        + ' (%d blocks contain loads with id 0: not compared)' % tot['R2 new blocks with no piece id to compare'])
    print('emitted order inside a decision = creation order: %s groups' % pct('order kept', 'order groups'))
    print('loads made / emitted: ' + ', '.join('%s %d/%d' % (k[6:], tot[k], tot['emitted ' + k[6:]]) for k in sorted(tot) if k.startswith('loads ')))
    for k, v in exs.items():
        for x in v[:a.show]:
            print('  %s: %s' % (k, x))


def fates(D, tr):
    """R3 against passmodel: each load's piece instance (latest `new` of its id before the load) is followed to the
    end. The k-th `pick` of the reloadmodel trace is served[k] of the tracecorpus trace of the same source (the two
    compiles are the same; checked by id). served_pieces' (id, epoch) is the SERVING pass, not the pass that created
    the piece (a piece made by re-split e can be served several passes later), so the join goes through the pick."""
    import passmodel as P
    S = tr['served']
    if len(S) != D['npick'] or any(s['num'] != v for s, v in zip(S, D.get('pickids', ()))):
        raise ValueError('the traces disagree (%d picks vs %d served)' % (D['npick'], len(S)))
    fate = {p['i']: p['fate'] for p in P.served_pieces(tr)}
    sib = collections.defaultdict(list)
    for d in D['decisions']:
        for L in d['loads']:
            L['B'] = d['B']
    for L in D['loads']:
        sib[(L['inst'], L.get('B'))].append(L)
    c = collections.Counter(); ex = collections.defaultdict(list)
    for L in D['loads']:
        if L['kind'] == 'edge-const' or not L['id']:
            continue
        if L['deleted']:
            k = 'piece deleted by a later re-split, load ' + ('kept (inherited)' if L['emitted'] else 'dropped')
        elif not L['picks']:
            k = 'piece never served, load ' + ('emitted' if L['emitted'] else 'dropped')
        else:
            f = fate.get(L['picks'][-1])
            reg = f in P.ORDER
            c['passmodel fate agrees with the trace'] += reg == bool(S[L['picks'][-1]]['reg'])
            if not reg:
                k = 'piece ends without a register (%s), load %s' % (f, 'emitted' if L['emitted'] else 'dropped')
            elif L['emitted']:
                k = 'piece ends with a register, load emitted'
            else:
                key = L['name'] or L['id']
                if L['kind'] == 'edge' and any(x is not L and x['emitted'] for x in sib[(L['inst'], L.get('B'))]):
                    k = 'piece ends with a register, load dropped: a load of it into the same join was emitted (cross-jump)'
                elif L['kind'] == 'edge' and any(x['emitted'] and (x['name'] or x['id']) == key and x['epoch'] == L['epoch'] and x['kind'] == 'edge' for x in D['loads']):
                    k = 'piece ends with a register, load dropped: an edge load of the same name was emitted in the same epoch'
                else:
                    k = 'piece ends with a register, load dropped: other (%s)' % L['kind']
                    ex['other'].append((L['kind'], L['epoch'], label(L), L.get('B')))
        c[k] += 1
    return c, ex


def tuples(D, ev):
    """R5: every load tuple from its creation to stack.c. -> rows (one per reload record with a tuple), counters"""
    first_stk = next((i for i, (n, v) in enumerate(ev) if n == 'stkref'), len(ev))
    dels = collections.defaultdict(list); vis = collections.defaultdict(list); stk = collections.defaultdict(list)
    c = collections.Counter(); ep = 0; epi = []
    for i, (n, v) in enumerate(ev):
        if n == 'resplit': ep += 1
        epi.append(ep)
        if n == 'tdel': dels[v[0]].append((i, v[3] or 0))
        elif n == 'stkref' and len(v) > 5: stk[v[5]].append(i)
        elif n == 'lvis' and v[1] == 0x163:
            live = bool((v[2] or 0) & (v[3] or 0))
            nx = ev[i + 1] if i + 1 < len(ev) else ('', [])
            gone = nx[0] == 'tdel' and nx[1][0] == v[0] and nx[1][3] == 0x245c4
            c['rule a visits'] += 1; c['rule a agrees'] += live != gone
            vis[v[0]].append((i, live, v[9]))
    if not dels:
        sys.exit('no tdel events: trace with this version of reloadmodel.py (RTM back end only; no SP3 addresses yet)')
    rows = []
    for L in D['loads']:
        if 'tup' not in L: continue
        t = L['tup']
        d = next((x for x in dels.get(t, []) if x[0] > L['i']), None)
        before = d is not None and d[0] < first_stk
        seen = [x for x in vis.get(t, []) if L['i'] < x[0] < (d[0] if before else first_stk)]
        counted = sum(1 for i in stk.get(t, []) if d is None or i < d[0])
        if before:
            fate = 'deleted, ' + DELETER.get(d[1], 'caller %x' % d[1])
        else:
            fate = 'reaches stack.c, ' + ('kept by %d later re-split(s) of its web' % len(seen) if seen else 'its web is in no later batch')
            fate += '; counted' if counted else '; no count (not a frame symbol)'
        dc = L['dec'] or {}
        rows.append(dict(L=L, fate=fate, counted=counted, deleted_epoch=epi[d[0]] if before else None,
                         B=dc.get('B'), P=dc.get('P'), owners=[x[2] for x in seen]))
    return rows, c


def cmd_tuples(a):
    D = load(a.log); ev = T.parse(a.log)
    rows, c = tuples(D, ev)
    print('rule a (0x107244da deletes a load exactly when no piece of its web is below it): %d of %d visits' % (c['rule a agrees'], c['rule a visits']))
    tot = collections.Counter((r['L']['kind'], r['fate']) for r in rows)
    for k in sorted(tot):
        print('%6d  %-10s %s' % (tot[k], k[0], k[1]))
    want = set(a.name.split(',')) if a.name else ()
    for r in rows:
        L = r['L']
        if L['name'] in want:
            print('  %-22s %-10s made epoch %-3d %-14s %s%s%s' % (label(L), L['kind'], L['epoch'],
                  ('B%s<-P%s' % (r['B'], r['P'])) if r['B'] is not None else '', r['fate'],
                  ' (epoch %d)' % r['deleted_epoch'] if r['deleted_epoch'] is not None else '',
                  ' @%x' % L['off'] if L['emitted'] else ''))


def cmd_phantoms(a):
    """every counted stack reference whose tuple is not in the final code, by what removed it after stack.c"""
    D = load(a.log); ev = T.parse(a.log)
    lines = D['lst'].get('lines', {}); want = set(a.names)
    bytup = collections.defaultdict(list); dels = collections.defaultdict(list)
    for L in D['loads']:
        if 'tup' in L: bytup[L['tup']].append(L)
    for i, (n, v) in enumerate(ev):
        if n == 'tdel': dels[v[0]].append((i, v[3] or 0))
    if not dels:
        sys.exit('no tdel events: trace with this version of reloadmodel.py (RTM back end only; no SP3 addresses yet)')
    c = collections.Counter(); tot = collections.Counter(); ph = collections.Counter(); last = None
    for i, (n, v) in enumerate(ev):
        if n != 'stkref' or len(v) < 6: continue
        nm = v[1] if isinstance(v[1], str) and v[1] else 'sym%x' % (v[4] or 0)
        tot[nm] += 1
        t = v[5]; w = D['tmap'].get(t)
        d = next((x for x in dels.get(t, []) if x[0] > i), None)
        if w is not None and w.get('off') is not None and d is None:
            last = w; continue
        Ls = [L for L in bytup.get(t, []) if L['i'] < i and not any(L['i'] < x[0] < i for x in dels.get(t, []))]
        L = Ls[-1] if Ls else None
        how = AFTER.get(d[1], 'deleted by %x' % d[1]) if d else 'its block is gone (not in the emission walk, never deleted singly: a twin tail, BACKEND 9.3)'
        if L:
            dc = L['dec'] or {}
            kind = '%s reload, epoch %d, %s%s' % (L['kind'], L['epoch'], label(L), (' B%s<-P%s' % (dc.get('B'), dc.get('P'))) if dc else '')
        else:
            kind = 'ordinary tuple (opcode %x)' % (v[2] or 0)
        c[(how, kind.split(',')[0].split(' (')[0])] += 1; ph[nm] += 1
        if not want or nm in want:
            print('%-18s b%-5d %-58s %-52s after @%x L%s' % (nm, (v[3] or 0) & 0xffff, how, kind, last['off'] if last else 0,
                  lines.get(last['off'], ('?',))[0] if last else '?'))
    print()
    for k in sorted(c):
        print('%5d  %s: %s' % (c[k], k[1], k[0]))
    for nm in sorted(want):
        print('%s: counted %d, %d without an instruction' % (nm, tot[nm], ph[nm]))


def cmd_fates(a):
    import pickle
    tot = collections.Counter(); exs = []
    pk = {}
    for log, pkl in zip(a.pairs[::2], a.pairs[1::2]):
        D = load(log)
        if pkl not in pk:
            pk[pkl] = pickle.load(open(pkl, 'rb'))
        c, ex = fates(D, pk[pkl][D['fn']])
        tot.update(c)
        exs += [(os.path.basename(log),) + x for x in ex['other']]
    for k in sorted(tot):
        print('%6d  %s' % (tot[k], k))
    for x in exs[:a.show]:
        print('  other: %s' % (x,))


def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd')
    t = sp.add_parser('trace'); t.add_argument('scratch'); t.add_argument('unit'); t.add_argument('addr'); t.add_argument('--src'); t.add_argument('--tag'); t.add_argument('--slim', action='store_true', help='stream the log and keep only the events this module reads')
    j = sp.add_parser('joins'); j.add_argument('log'); j.add_argument('--block'); j.add_argument('--final', action='store_true')
    c = sp.add_parser('check'); c.add_argument('logs', nargs='+'); c.add_argument('--show', type=int, default=5)
    f = sp.add_parser('fates'); f.add_argument('pairs', nargs='+', help='LOG TRACE.pkl [LOG TRACE.pkl ..] (tracecorpus pickles of the same source)'); f.add_argument('--show', type=int, default=0)
    u = sp.add_parser('tuples'); u.add_argument('log'); u.add_argument('--name', help='list every load of these names (_x,_y)')
    q = sp.add_parser('phantoms'); q.add_argument('log'); q.add_argument('names', nargs='*')
    a = ap.parse_args()
    if a.cmd == 'trace':
        cmd_trace(a)
    elif a.cmd == 'joins':
        cmd_joins(a)
    elif a.cmd == 'check':
        cmd_check(a)
    elif a.cmd == 'fates':
        cmd_fates(a)
    elif a.cmd == 'tuples':
        cmd_tuples(a)
    elif a.cmd == 'phantoms':
        cmd_phantoms(a)
    else:
        ap.print_help()


if __name__ == '__main__':
    main()
