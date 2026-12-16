"""pwlog.py: the re-split's statement records and the per-web placer (BACKEND 75.5, 102.18; 0x1072561a/0x1072588b)
of one function, for passmodel.perweb_rule (w3i r26).

    uv run python pwlog.py trace LANE UNIT 0xADDR TAG [--src ALT.cpp] [--retrace] [--to-pass N] [--min-free-gb G] [--raw] [--memory-operands]
                                                                 -> l<LANE>/trace/TAG.log.gz (streamed, raw file freed as read;
                                                                 --to-pass keeps weight passes 1..N; the compile is killed
                                                                 under G GB free, default 4; --raw: old plain TAG.log), TAG.pw.pkl
    uv run python pwlog.py check TAG.pw.pkl [--show N]          perweb_rule against every traced placer call
    uv run python pwlog.py runs TAG.pw.pkl TRIGGER WEB [LO HI]   passmodel.run_start on WEB at TRIGGER's re-split: its
                                                                 pieces, the uses that start a run and the edge reloads
    uv run python pwlog.py blame TAG.pw.pkl TRIGGER WEB [LO HI]  the rule on WEB at TRIGGER's re-split (also a web the
                                                                 trace put through the region rule): which statement and
                                                                 holder took each register from its free set, and the cuts

Hooks (RTM rva; SP3 through the +0x1ad13 placer / +0x1adb8 splitter deltas):
  so  0x23fa3  the splitter's statement walk (backward, per block): every statement's opcode, flag bytes, marker
               set and its source/destination operand nodes (kind, flags, width, candidate, candidate kind, register)
  sbx 0x23dd1  the splitter's next block: block, number, [b+0x24] (the placer's taken-at-entry set), successors
  pd/pb/pu/pdef/pm*/pe   the per-web placer's own decisions (ground truth for the model)
The pickle: dict(serves=[dict(k, name, out, split, stm={bnum: [stmt]}, blocks=[(bnum, T, succs)], pw=[calls])])."""
import sys, os, re, pickle, json, types, collections
HERE = os.path.dirname(os.path.abspath(__file__)); W = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(HERE))))
MAIN = os.environ.get('OPENSMACX_MAIN', '/home/fran6co/code/OpenSMACX')
sys.path.insert(0, HERE + '/../vc6trace'); sys.path.insert(0, HERE)
import vc6trace as T
import resplit


def nodes(r, n=2):
    out = []; p = '[%s]' % r
    for i in range(n):
        out += ['[%s]' % p, '[%s+8]' % p]; p = '[%s+4]' % p
    return ' '.join(out)


NODE = ['%s', '[%s+8]', '[%s+10]', '[[%s+14]+4]', '[%s+18]', '[[%s+18]+4]', '[[[%s+18]+10]+1c]', '[[[%s+18]+8]+1c]',
        '[[%s+18]+1c]', '[[[%s+14]]]', '[[[%s+14]]+8]']
NN = 5


def oplist(head):
    out = []; p = head
    for i in range(NN):
        out += [x.replace('%s', p) for x in NODE]; p = '[%s]' % p
    return ' '.join(out)


MEMORY_FIELDS = ('opcode', 'base', 'displacement', 'operand_28', 'operand_2c')
SPILL_FIELDS = ('reference', 'type_word')


def memory_operands(head):
    out = []; p = head
    for i in range(NN):
        out += ['[%s+%x]' % (p, offset) for offset in (4, 0x20, 0x24, 0x28, 0x2c, 0xc, 0xa)]
        p = '[%s]' % p
    return p, ' '.join(out)


def statement_memory_hook(hook):
    """Append memory slots without changing the legacy statement payload."""
    source_tail, source = memory_operands('[edi+18]')
    dest_tail, dest = memory_operands('[edi+1c]')
    return 'stx ' + hook.split(' ', 1)[1] + ' ' + ' '.join((source_tail, dest_tail, source, dest))


NSUCC = 64   # successor list nodes read per block: 5 truncated goody_box's switch blocks (b53: 5 of its cases; ef r87);
# 16 truncated base_build's b1560 switch (bf2): its cases b1561-b1742 had no predecessor in the records, so a web
# live across the switch (_l_84#133, [333-1741]) was dead at the pass-2 walk markers in b1124 and kept its id


def succs(p, n):
    out = []
    for i in range(n):
        out.append('[%s+c]' % p); p = '[%s]' % p
    return ' '.join(out)


HOOKS = [
    'st 23fa3 - edi [edi+4] [edi+8] [edi+10] ' + nodes('[edi+14]', 4) + ' '
    + oplist('[edi+18]') + ' ' + oplist('[edi+1c]'),
    'sb 23dd1 - ecx [ecx+8] [[[ecx+8]+8]+8] [[[[ecx+8]+8]+4]+8] [[[[[ecx+8]+8]+4]+4]+8] [[[[[[ecx+8]+8]+4]+4]+4]+8] [[[[[[[ecx+8]+8]+4]+4]+4]+4]+8] [[[[[[[[ecx+8]+8]+4]+4]+4]+4]+4]+8] [[ecx+8]+6c] ' + nodes('[[ecx+8]+24]') + ' ' + succs('[[ecx+8]+c]', NSUCC),
    'pd 2561a - ' + nodes('edx') + ' [ecx+1c] ' + T.cand('ecx'),
    'pb 2588b - [ecx+1c] edx [[edx+6c]] [esp+8] ' + nodes('[esp+4]') + ' [edx+6c]',
    'pu 25941 - ebp ' + nodes('esi'),
    'pm1 2597b - ebp', 'pm2 25c44 - ebp', 'pm3 25b6d - ebp', 'pm4 25764 - esi [esi+6c]', 'pm5 25810 - esi [esi+6c]',
    'pmg 25c26 - [ebp+c]', 'pmx 2592d - ebp', 'pmh 25717 - [[esi+20]+c] [esi+6c]', 'pmi 25751 - [[esi+20]+c] [esi+6c]',
    'pdef 25baf - ebp', 'pe 258c9 - ebx [ebx+6c] ' + nodes('esi'),
]
SP3D = {}
for h in HOOKS:
    rva = int(h.split()[1], 16)
    SP3D[rva] = rva + (0x1ad13 if 0x2561a <= rva < 0x25c60 else 0x1adb8)


def regs(vals):
    return resplit._regs(vals)


def run(lane, unit, addr, tag, src=None, retrace=False, memory=False):
    S = MAIN + '/.opensmacx/work/vc6trace/l%s' % lane
    work = S + '/trace'; log = work + '/' + tag + '.log'
    if retrace or not T.log_path(log):
        os.environ['VC6TRACE_LANE'] = str(lane)
        mp = dict(json.load(open(HERE + '/../vc6trace/sp3_map.json')))
        mp.setdefault('hooks', {}); mp['hooks'].update({'%x' % k: '%x' % v for k, v in SP3D.items()})
        mpath = work + '/' + tag + '.sp3map.json'; json.dump(mp, open(mpath, 'w'))
        os.environ['VC6TRACE_SP3_MAP'] = mpath
        a = types.SimpleNamespace(file=None, unit=unit, func=addr, refs=False, sp3=False, flags='', src=src,
                                  walk_forward=memory)
        extra = []
        mine = {h.split()[0] for h in HOOKS}
        selected = [statement_memory_hook(h) if memory and h.startswith('st ') else h for h in HOOKS]
        for h in [h for h in resplit.MARKER_HOOKS if h.split()[0] not in mine] + selected:
            n, rva, fl, ex = (h.split(' ', 3) + [''])[:4]; extra.append((n, int(rva, 16), fl, ex))
        cwd = os.getcwd(); os.chdir(W)
        try:
            T.run_trace(a, S, work, os.path.abspath(src) if src else None, tag, extra)
            if memory and T.forwarding_audit_failed(T.report.forwarding):
                raise ValueError('forwarding runtime calibration failed; inspect the retained trace')
        finally: os.chdir(cwd)
    return T.log_path(log) or log


def opnodes(v, memory=None, spill=False):
    out = []
    for i in range(NN):
        x = v[i * len(NODE):(i + 1) * len(NODE)]
        if not x or not x[0]: break
        node, kind, fl, width, cand, ck, r2, r1, cid, sk, sb = x
        kind = (kind or 0) & 0xff; ck = (ck or 0) & 0xff if cand else None
        reg = (r2 if ck == 2 else r1 if ck == 1 else None)
        out.append(dict(kind=kind, fl=(fl or 0) & 0xffff, width=(width or 0) & 0xff, cand=cand, ck=ck,
                        reg=reg if reg and 0 < reg < 64 else None, cid=cid, set=regs([sk, sb]) if kind == 0xa else None))
        if memory is not None:
            out[-1]['node'] = node
            stride = len(MEMORY_FIELDS) + (len(SPILL_FIELDS) if spill else 0)
            fields = memory[i * stride:(i + 1) * stride]
            if kind in (5, 6):
                out[-1]['memory'] = dict(zip(MEMORY_FIELDS, fields[:len(MEMORY_FIELDS)]))
                out[-1]['memory']['flags'] = fl
            if spill:
                out[-1].update(zip(SPILL_FIELDS, fields[len(MEMORY_FIELDS):]))
                if out[-1]['type_word'] is not None:
                    out[-1]['type_word'] &= 0xffff
    return out


def operand_list_complete(values, tail):
    # Once the captured list reaches null, deeper pointer expressions are
    # unreadable. A full NN-node capture needs its explicit tail to be null.
    for i in range(NN):
        node = values[i * len(NODE)]
        if node == 0:
            return True
        if node is None:
            return False
    return tail == 0


def parse(log):
    names = {}; serves = []; cur = None; blk = None; pwc = None; bnum = {}
    split_snapshots = []; snapshot = None; snapshot_block = None
    nl = len(NODE) * NN; nm = len(MEMORY_FIELDS) * NN
    live = []; curp = None; m1 = None; memory_capture = False; spill_capture = False; forwarding = []; forwarding_context = []
    entry_flags = {}; entry_open = False
    flag_offsets = dict(refd=3, refs=3, upd=2, updl=2, thru=1, ins=1)
    for name, v in T.parse(log):
        if name.startswith('wf'):
            forwarding.append((name, v))
            forwarding_context.append(dict(npass=len(live), serve=len(serves) - 1))
        if name == 'new': T.newgen(v, names)
        if name == 'class':
            entry_open = True
            entry_flags[len(live) + 1] = {}
            snapshot = None; snapshot_block = None
        elif name == 'pick':
            entry_open = False
            snapshot = None; snapshot_block = None
        elif name == 'resplit':
            snapshot = dict(npass=len(live), serve=len(serves) - 1,
                            stm={}, blocks=[], markers=set())
            split_snapshots.append(snapshot)
            snapshot_block = None
        elif name == 'mb' and snapshot is not None and v[1]:
            snapshot['markers'].add(v[0])
        if entry_open and name in flag_offsets:
            candidate = T.Cand(v[flag_offsets[name]:])
            if candidate.ptr is not None and candidate.num is not None:
                entry_flags[len(live)][T.label(candidate, names)] = candidate.flags
        if name == 'class': live.append(collections.defaultdict(lambda: dict(live=set(), livein=set())))
        elif name == 'blk' and live: curp = v[0]
        elif name in ('upd', 'updl', 'thru') and live:
            lb = T.label(T.Cand(v[1:] if name == 'thru' else v[2:]), names); d = live[-1][lb]; d['live'].add(curp)
            if name != 'upd': d['livein'].add(curp)
        if name == 'm1': m1 = v[2]
        elif name == 'me': m1 = None
        elif name == 'mc' and cur is not None: cur.setdefault('mkn', {})[v[0]] = m1
        if name in ('refd', 'refs'): T.label(T.Cand(v[3:]), names)
        elif name == 'ins': T.label(T.Cand(v[1:]), names)
        elif name == 'pick':
            cur = dict(name=T.label(T.Cand(v), names), out='?', stm={}, blocks=[], pw=[], split=False, k=len(live) - 1); serves.append(cur)
        elif cur is None and snapshot is None: continue
        elif name == 'assign':
            if cur is not None and names.get(v[0]) == cur['name']: cur['out'] = T.REGS.get(v[2], v[2])
        elif name == 'resplit':
            if cur is not None: cur['split'] = True
        elif name == 'sb':
            b = (v[8] or 0) & 0xffff; bnum[v[1]] = b
            succ = [x for x in v[13:13 + NSUCC] if x]
            holder = cur if cur is not None else snapshot
            holder['blocks'].append((b, v[1], regs(v[9:13]), succ)); blk = holder['stm'].setdefault((b, v[1]), [])
            if snapshot is not None:
                if snapshot is not holder:
                    snapshot['blocks'].append((b, v[1], regs(v[9:13]), list(succ)))
                snapshot_block = snapshot['stm'].setdefault((b, v[1]), [])
        elif name in ('st', 'stm', 'stx') and blk is not None:
            t, op, b8, b10 = v[0:4]
            meta = 12 + 2 * nl
            if name in ('stm', 'stx'):
                spill = name == 'stx'
                count = nm + (len(SPILL_FIELDS) * NN if spill else 0)
                if len(v) != meta + 2 + 2 * count:
                    raise ValueError('incomplete memory statement snapshot')
                memory_capture = True
                spill_capture |= spill
                src = opnodes(v[12:12 + nl], v[meta + 2:meta + 2 + count], spill=spill)
                dst = opnodes(v[12 + nl:meta], v[meta + 2 + count:], spill=spill)
            else:
                src = opnodes(v[12:12 + nl]); dst = opnodes(v[12 + nl:meta])
            for o in src + dst:
                o['label'] = names.get(o['cand']) if o['cand'] else None
            blk.insert(0, dict(t=t, op=(op or 0) & 0xffff, b8=(b8 or 0) & 0xff, b9=((b8 or 0) >> 8) & 0xff,
                               b12=((b10 or 0) >> 16) & 0xff, mk=[(v[4], v[5]), (v[6], v[7]), (v[8], v[9]), (v[10], v[11])] if ((b8 or 0) & 0xff) == 0x1b else None,
                               src=src, dst=dst))
            if name in ('stm', 'stx'):
                lists_complete = (operand_list_complete(v[12:12 + nl], v[meta]) and
                                  operand_list_complete(v[12 + nl:meta], v[meta + 1]))
                blk[0]['memory_complete'] = (lists_complete and
                    all(None not in o['memory'].values() for o in src + dst if 'memory' in o))
                if name == 'stx':
                    blk[0]['spill_complete'] = (lists_complete and
                        all(o[key] is not None for o in src + dst for key in SPILL_FIELDS))
            if snapshot_block is not None and snapshot_block is not blk:
                snapshot_block.insert(0, blk[0])
        elif name == 'pd' and cur is not None:
            c_ = T.Cand(v[5:]); pwc = dict(cls=regs(v[0:4]), wid=v[4], web=T.label(c_, names), wfl=c_.flags or 0, blocks=[]); cur['pw'].append(pwc)
        elif pwc is not None:
            if name == 'pb':
                pwc['blocks'].append(dict(b=(v[8] or 0) & 0xffff, ptr=v[1], flag=v[3], S=regs(v[4:8]), ev=[]))
            elif pwc['blocks']:
                B = pwc['blocks'][-1]
                if name == 'pu': B['ev'].append(('use', v[0], regs(v[1:5])))
                elif name in ('pm1', 'pm2', 'pm3', 'pmg', 'pmx', 'pdef', 'pmh', 'pmi'): B['ev'].append((name, v[0]))
                elif name in ('pm4', 'pm5'): B['ev'].append((name, (v[1] or 0) & 0xffff))
                elif name == 'pe': B['ev'].append(('end', regs(v[2:6])))
    result = dict(serves=serves, live=[{lb: dict(d) for lb, d in L.items()} for L in live], entry_flags=entry_flags,
                  split_snapshots=split_snapshots)
    if memory_capture:
        result['memory_capture'] = 'operand-slots-v2' if spill_capture else 'operand-slots-v1'
        result['forwarding_events'] = forwarding
        result['forwarding_context'] = forwarding_context
    return result


def validate_memory_capture(data):
    if not data.get('memory_capture'):
        raise ValueError('log has no memory operand snapshots; use a fresh tag with --memory-operands')
    T.report(data['forwarding_events'], False)
    if T.forwarding_audit_failed(T.report.forwarding):
        raise ValueError('forwarding runtime calibration failed; inspect the retained trace')
    data['forwarding_audit'] = dict(T.report.forwarding)


def inputs(d, si):
    """serve si's re-split: (serve, stm, succ, order, T0, num) keyed by block record"""
    s = d['serves'][si]; stm = {}; succ = {}; order = []; T0 = {}; num = {}
    for b, ptr, T, sc in s['blocks']:
        if ptr in stm: continue
        order.append(ptr); num[ptr] = b; T0[ptr] = set(T); stm[ptr] = s['stm'].get((b, ptr), []); succ[ptr] = list(sc)
    return s, stm, succ, order, T0, num


def has(st, w):
    return any(k is not None and bits is not None and k == w & ~0x1f and bits >> (w & 0x1f) & 1 for k, bits in st['mk'] or ())


def check(d, show=5):
    import passmodel as PM
    c = collections.Counter(); shown = 0
    for si, s in enumerate(d['serves']):
        if not s['pw']: continue
        s, stm, succ, order, T0, num = inputs(d, si)
        mkn = s.get('mkn', {})
        for call in s['pw']:
            wid = call['wid']
            # markers this call made or merged into are not "earlier" ones (they exist only after its walk)
            own = {e[1] for B in call['blocks'] for e in B['ev'] if e[0] in ('pmg', 'pmh', 'pmi')}
            for B in call['blocks']:
                sts = stm.get(B['ptr'], []); pos = {st['t']: i for i, st in enumerate(sts)}
                for e in B['ev']:
                    i = pos.get(e[1]) if e[0] in ('pm1', 'pm3') else (len(sts) - 1 if e[0] in ('pm2', 'pm4', 'pm5') else None)
                    while i is not None and i > 0 and sts[i - 1]['b8'] == 0x1b: own.add(sts[i - 1]['t']); i -= 1
            own -= {e[1] for B in call['blocks'] for e in B['ev'] if e[0] == 'pmx'}
            carries = lambda st: mkn.get(st['t'], -1) != wid and st['t'] not in own and has(st, wid)
            tr = []
            got = PM.perweb_rule(wid, call['cls'], order, stm, succ, T0, carries, flags=(call.get('wfl', 0) >> 16) & 0xff, trace=tr)
            KIND = {'pm2': 'pm2', 'pmg': 'pm2', 'pm4': 'pm4', 'pmh': 'pm4', 'pm5': 'pm5', 'pmi': 'pm5'}
            want = [(e[0], B['ptr'], e[1]) if e[0] in ('pm1', 'pm3') else (KIND[e[0]], B['ptr'], None)
                    for B in call['blocks'] for e in B['ev'] if e[0] in ('pm1', 'pm3') or e[0] in KIND]
            walk_ok = tr == [(B['ptr'], B['flag'], frozenset(B['S'])) for B in call['blocks']]
            ok = sorted(map(str, got)) == sorted(map(str, want))
            c['calls'] += 1; c['ok'] += ok; c['walk'] += walk_ok
            if not ok and shown < show:
                shown += 1
                print('  serve %d %s: web %s: traced only %s, modelled only %s' % (si, s['name'], call['web'],
                      [(k, num.get(b)) for k, b, t in want if (k, b, t) not in got][:5], [(k, num.get(b)) for k, b, t in got if (k, b, t) not in want][:5]))
    return c


def blame(d, trig, web, lo=0, hi=1 << 30):
    import passmodel as PM
    si = next(i for i, s in enumerate(d['serves']) if s['name'] == trig and s['split'])
    s, stm, succ, order, T0, num = inputs(d, si)
    call = next((c for c in s['pw'] if c['web'] == web), None)
    wid = call['wid'] if call else T.label_id(web)
    cls = set(call['cls']) if call else {'eax', 'ecx', 'edx', 'ebx', 'esi', 'edi'}
    mkn = s.get('mkn', {})
    why = []
    out = PM.perweb_rule(wid, cls, order, stm, succ, T0, lambda st: st['t'] not in mkn and has(st, wid),
                         flags=((call or {}).get('wfl', 0) >> 16) & 0xff, why=why)
    print('%s at %s (serve %d, %s), class %s: %d markers' % (web, trig, si, 'traced per-web' if call else 'what-if', sorted(cls), len(out)))
    for b, t, r, h in why:
        if lo <= num[b] <= hi: print('  b%d %x takes %s (%s)' % (num[b], t, r, h))
    for k, b, t in out:
        if lo <= num[b] <= hi: print('  %s b%d' % (k, num[b]))


def walk_once(stm):
    """a block's statements from one walk: a re-split of more than 32 webs walks every block once per batch, and
    `stm` holds every copy"""
    out = {}
    for b, sts in stm.items():
        cut = [i for i, st in enumerate(sts) if i and st['t'] == sts[0]['t']]
        out[b] = sts[:cut[0]] if cut else sts
    return out


def runs(d, trig, web, lo=0, hi=1 << 30):
    """passmodel.run_start at TRIGGER's re-split. The markers come from resplit.collect's `mk` (the statement
    records keep 4 set words, and the first batch's walk sees markers before their sets are built)."""
    import passmodel as PM
    si = next(i for i, s in enumerate(d['serves']) if s['name'] == trig and s['split'])
    x = next(x for L in d['col'][1] for x in L if x.get('split') and x['name'] == trig)
    mk = {(m[3], T.label_id(m[0])) for m in x.get('mk', []) if '#' in m[0]}
    s, stm, succ, order, T0, num = inputs(d, si); stm = walk_once(stm)
    wid = T.label_id(web)
    m = PM.run_start(wid, order, stm, succ, lambda st: (st['t'], wid) in mk)
    comp = collections.defaultdict(set)
    for (b, io), c in m['piece'].items(): comp[c].add(num[b])
    print('%s at %s (serve %d):' % (web, trig, si))
    for c, bs in sorted(comp.items(), key=lambda kv: min(kv[1])):
        if any(lo <= b <= hi for b in bs): print('  piece', resplit.rng(sorted(b for b in bs if b != 65535)) + (' +edge blocks' if 65535 in bs else ''))
    for b, k, *r in m['starts']:
        if lo <= num[b] <= hi: print('  %s b%d%s' % (k, num[b], ' -> b%d' % num[r[0]] if k == 'edge' else ''))
    return m


if __name__ == '__main__':
    cmd = sys.argv[1]
    if cmd == 'trace':
        lane, unit, addr, tag = sys.argv[2:6]
        src = sys.argv[sys.argv.index('--src') + 1] if '--src' in sys.argv else None
        # Stream mode by default: the raw log is tailed into <tag>.log.gz and freed as it is read (vc6trace
        # stream_compile); --to-pass N keeps weight passes 1..N only; --raw keeps the old plain log.
        if '--raw' not in sys.argv: os.environ['VC6TRACE_STREAM'] = '1'
        if '--to-pass' in sys.argv: os.environ['VC6TRACE_TO_PASS'] = sys.argv[sys.argv.index('--to-pass') + 1]
        if '--min-free-gb' in sys.argv: os.environ['VC6TRACE_MIN_FREE_GB'] = sys.argv[sys.argv.index('--min-free-gb') + 1]
        memory = '--memory-operands' in sys.argv
        log = run(lane, unit, addr, tag, src, '--retrace' in sys.argv, memory=memory)
        d = parse(log)
        if memory:
            validate_memory_capture(d)
        d['col'] = resplit.collect(log, order=True)
        pickle.dump(d, open(re.sub(r'\.log(\.gz)?$', '', log) + '.pw.pkl', 'wb'))
        print('%s: %d serves, %d re-splits, %d per-web placer calls' % (log, len(d['serves']), sum(s['split'] for s in d['serves']), sum(len(s['pw']) for s in d['serves'])))
    elif cmd == 'check':
        c = check(pickle.load(open(sys.argv[2], 'rb')), int(sys.argv[sys.argv.index('--show') + 1]) if '--show' in sys.argv else 5)
        print('per-web placer calls: %d of %d exact (walk %d)' % (c['ok'], c['calls'], c['walk']))
    elif cmd == 'runs':
        x = sys.argv[5:7]
        runs(pickle.load(open(sys.argv[2], 'rb')), sys.argv[3], sys.argv[4], *(map(int, x) if len(x) == 2 else ()))
    elif cmd == 'blame':
        x = sys.argv[5:7]
        blame(pickle.load(open(sys.argv[2], 'rb')), sys.argv[3], sys.argv[4], *(map(int, x) if len(x) == 2 else ()))
