#!/usr/bin/env python3
"""slotmodel.py: frame-slot assignment of one function, predicted from stack.c's inputs (SLOTS.md, "The whole
assignment", r-w4 2026-12-02), and the inverse against the image.

    uv run python slotmodel.py trace  S UNIT 0xADDR [--src ALT.cpp] [--json OUT]   # trace + predict + check ours
    uv run python slotmodel.py check  S UNIT 0xADDR,0xADDR,...                     # validation: predicted == ours
    uv run python slotmodel.py inverse S UNIT 0xADDR [--src ALT.cpp] [--fe FE_ALL] [--max-delta N]

S is a vc6trace scratch directory (build.sh).  `trace` runs vc6trace.py with four extra hooks that log each
memory symbol's interference set as the packer sees it (the sparse bit set at [0x1079f204][index], after an
"interferes with everything" fill for flag-4 symbols), the frame total and the sort call; then it replays the
packer:

  1. parameter (kind 5) symbols each open a home slot (size rounded up to 4);
  2. every other symbol, in walk order (size ascending, count descending, first reference), tries the parameter
     home slots oldest first (size <= slot size, no interference), unless the function keeps every parameter
     home private (flags 0x40 / 0x600000); then the local slots newest to oldest (size <= 2 * slot size, no
     interference); the slot grows to the symbol size and adds the symbol's count; else it opens a slot;
  3. total = sum of local slot sizes; if a parameter home was shared and total >= 0x70, every slot is dropped
     and the locals are packed again without parameter homes;
  4. total > 0x80: the local slots are re-sorted by count*1000/size (0x10750f58, density.py's quicksort);
  5. ebp frame: offsets are handed out in slot order, each slot below the previous one (cursor -= size, then
     aligned down: 1-byte slot not at all, 2-byte to 2, otherwise to 4); a member smaller than its slot sits at
     the slot's high end (slot offset + slot size - member size, aligned the same way).

and compares the predicted offset of every local with the one the compiler gave (the `slotb` events).

`inverse` maps every listing-named local to the image offset it has on fe-aligned rows (as offb.py), then
searches count changes (one symbol, then two) under which the replay gives the image's offsets, and reports,
for every pair the image puts in one slot that interferes in ours, that the source must shorten a live range
(a role split / reuse), and for every pair it separates that ours shares, the walk-order change that splits it.
"""
import sys, os, re, json, time, subprocess, collections, itertools, argparse

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../../..'))
TRACE = os.path.join(HERE, '../vc6trace/vc6trace.py')

NODES = 12  # sparse-set nodes dumped per symbol (32 symbols each)


def _chain(head):
    out, e = [], head
    for _ in range(NODES):
        out.append(e + ':c')
        e = '[%s+4]' % e
    return ' '.join(out)


def hooks():
    hp = '[[ebp*4+[M+9f204]]]'
    hq = '[[edi*4+[M+9f204]]]'
    return [
        'sintf 26af0 - esi ebp [esi+20] [esi+34] [esi+4] [[esi]+18]:s ' + _chain(hp),   # non-parameter, after the flag-4 fill
        'sintp 26b2c - ebp edi [ebp+20] [ebp+34] [ebp+4] [[ebp]+18]:s ' + _chain(hq),   # parameter home, after the fill
        'stot 26c60 - [esp+10] [esp+18] [esp+1c] [M+9f21c] [M+9f224] [M+ac104]',
        'sqs 26d36 - ecx edx',
        'sflg 26ab0 - [[esp+20]+34] [esp+1c]',
    ]


def run_trace(S, unit, addr, src=None, tag=None):
    cmd = ['uv', 'run', 'python', TRACE, S, unit, addr]
    if src:
        cmd += ['--src', src]
    if tag:
        cmd += ['--tag', tag]
    for h in hooks():
        cmd += ['--hook', h]
    t0 = time.time()
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=os.path.dirname(TRACE))
    out = r.stdout
    m = re.search(r'listing: (\S+)\s+raw log: (\S+)', out)
    if m:
        return out, m.group(1), m.group(2)
    # vc6trace's report can fail after the raw log is complete (slotpack.check_one does the same): the
    # packer events are in the log, so use it
    base = '%s/trace/%s' % (S, tag or '%s_%s' % (os.path.basename(unit).split('.')[0], re.sub(r'\W', '', addr)[:24]))
    if 'Traceback' in r.stderr and os.path.exists(base + '.log') and os.path.getmtime(base + '.log') >= t0:
        return out, base + '.asm', base + '.log'
    sys.exit('trace failed:\n' + out[-2000:] + '\n' + r.stderr[-2000:])


def _bits(dumps):
    s = set()
    for d in dumps:
        bs = bytes.fromhex(d)
        if len(bs) < 12:
            break
        base = int.from_bytes(bs[0:4], 'little'); bits = int.from_bytes(bs[8:12], 'little')
        for i in range(32):
            if bits >> i & 1:
                s.add(base + i)
        if int.from_bytes(bs[4:8], 'little') == 0:
            break
    return s


def parse_log(path):
    syms = collections.OrderedDict(); totals = []; qs = []; offs = {}; flags = None
    sys.path.insert(0, os.path.dirname(TRACE))
    import vc6trace as V
    for l in V.open_log(path):   # plain or stream-mode .gz
        if not l.startswith('B '):
            continue
        name = l.split()[1]
        if name in ('sintf', 'sintp'):
            kv = re.findall(r'(\[[^=]*\]|[a-z]{3})=(\S+)', l)
            vals = [v for k, v in kv][8:]          # skip the register snapshot
            sym = int(vals[0], 16); idx = int(vals[1], 16); size = int(vals[2], 16); cnt = int(vals[3], 16)
            kw = int(vals[4], 16); nm = re.search(r'"([^"]*)"', l).group(1)
            dumps = [d.replace(' ', '') for d in re.findall(r'\{([0-9a-f ]*)\}', l)]
            syms[idx] = dict(idx=idx, sym=sym, name=nm or 'sym%x' % idx, size=size, count=cnt, kind=kw & 0xff,
                             flag4=bool(kw >> 16 & 4), intf=_bits(dumps) - {idx})
        elif name == 'stot':
            v = [int(x, 16) for x in re.findall(r'\]=([0-9a-f]+)', l)]
            totals.append(v)
        elif name == 'sqs':
            v = [int(x, 16) for x in re.findall(r'\b(?:ecx|edx)=([0-9a-f]+)', l)[-2:]]
            qs.append(v)
        elif name == 'sflg':
            v = [int(x, 16) for x in re.findall(r'\]=([0-9a-f]+)', l)]
            flags = v
        elif name == 'slotb':
            m = re.search(r' eax=([0-9a-f]+) .*\[esp\+28\]=([0-9a-f]+) esi=([0-9a-f]+) \[edi\+18\]=\S*"([^"]*)"', l)
            if m:
                off = int(m.group(1), 16); off = off - (1 << 32) if off >> 31 else off
                offs[int(m.group(3), 16)] = (-off, m.group(4))
    return dict(syms=list(syms.values()), totals=totals, qs=qs, offs=offs, flags=flags)


def carriers(log, asm, fsym):
    """Each counted stack reference (stack.c, hook stkref with the tuple) classified by what became of its tuple:
    kept   the tuple is emitted (an instruction names the symbol);
    folded the tuple is gone but its block is emitted: a load the late peephole folded into its user
           (`mov r,[x]; cmp r,2` -> `cmp [x],2`), or the load and store of `x++` combined into `inc x` (two
           counts, one instruction);
    gone   the tuple's whole block is gone: a copy that cross-jumping deleted (an arm of an expanded min/max/
           range/wrap or ?: storing the symbol, the identical tail of two arms, a duplicated loop test).  These
           count with no instruction;
    rmw    a read-modify-write instruction (`inc x`, `add x, r`) counts twice for one instruction.
    -> {name: [(block, line, class)]}"""
    sys.path.insert(0, os.path.dirname(TRACE))
    import vc6trace as V
    ev = V.parse(log); lt = {}
    lst = dict(lines=V.listing_lines(asm, fsym, lt), text=lt)
    tmap, _ = V.emission(ev, lst)
    eblk = {w['blk'] for w in tmap.values()}
    res = collections.OrderedDict(); last = 0; prev = None
    for n, v in ev:
        if n != 'stkref' or len(v) < 6:
            continue
        nm = v[1] if isinstance(v[1], str) and v[1] else 'sym%x' % (v[4] or 0)
        # the tuple's own block field (+0x10) is in the emission walk's numbering; [[esp+10]+6c] is stack.c's
        b = ((v[6] if len(v) > 6 and v[6] is not None else v[3]) or 0) & 0xffff; w = tmap.get(v[5])
        if w is not None and w.get('off') is not None:
            last = lst['lines'].get(w['off'], (0, ''))[0]
            m = re.match(r'(\w+)\s+(?:DWORD|WORD|BYTE) PTR (\S+)', w.get('text', ''))
            # the second count of one read-modify-write instruction (`inc x`): same tuple, counted twice
            cls = 'rmw' if (nm, v[5]) == prev and m and m.group(1) in V.RMW else 'kept'
        else:
            cls = 'folded' if b in eblk else 'gone'
        prev = (nm, v[5])
        res.setdefault(nm, []).append((b, last, cls))
    # listed references, weighted like stack.c (a read-modify-write instruction is two); names whose listing
    # spelling is ambiguous (two block-scope symbols `_x$1`, `_x$2`) are left out
    carriers.listed = {}
    for nm in res:
        sfx = set(); n = 0
        for o, t in lt.items():
            for mm in re.finditer(re.escape(nm) + r'\$(\d*)\[', t):
                sfx.add(mm.group(1)); n += 1
                op = re.match(r'(\w+)\s+(?:DWORD|WORD|BYTE) PTR (\S+)', t)
                if op and op.group(1) in V.RMW and nm + '$' in op.group(2):
                    n += 1
        if len(sfx) == 1:
            carriers.listed[nm] = n
    return res


def lastrefs(log, asm, fsym):
    """{symbol pointer: (block, line)} of each symbol's last counted reference in stack.c's walk (block order).
    Among symbols of one size and count, the walk order is the order in which each reaches its final count,
    i.e. the order of these last references (w6, Console::go_to: 0x35188 moves a symbol ahead only when its
    count becomes strictly greater, so the earlier finisher stays ahead)."""
    sys.path.insert(0, os.path.dirname(TRACE))
    import vc6trace as V
    ev = V.parse(log); lt = {}
    lst = dict(lines=V.listing_lines(asm, fsym, lt), text=lt)
    tmap, _ = V.emission(ev, lst)
    last = 0; res = {}
    for n, v in ev:
        if n != 'stkref' or len(v) < 6:
            continue
        w = tmap.get(v[5])
        if w is not None and w.get('off') is not None:
            last = lst['lines'].get(w['off'], (0, ''))[0]
        res[v[0]] = ((v[3] or 0) & 0xffff, last, w is not None)
    return res


def membership_off(d, imgoff):
    ours_slot = {}
    for i, sl in enumerate(d['slots']):
        for m in sl['members']:
            ours_slot[m] = i
    return sum(1 for x, y in itertools.combinations(imgoff, 2)
               if (imgoff[x] == imgoff[y]) != (ours_slot.get(x) == ours_slot.get(y) and d['offs'].get(x) == d['offs'].get(y)))


def tie_moves(syms, kw, target, imgoff, steps=10):
    """greedy: move one local before another of the same size and count (a tie-order change: no count moves),
    taking the move that lowers rows off the image most; stop when no move helps"""
    S_ = {s['idx']: s for s in syms}
    cur = [s['idx'] for s in syms]
    sc = score(replay(syms, order=cur, **kw), syms, target); out = []
    for _ in range(steps):
        best = None
        loc = [i for i in cur if S_[i]['kind'] != 5]
        for a in loc:
            for b in loc:
                if a == b or S_[a]['size'] != S_[b]['size'] or S_[a]['count'] != S_[b]['count'] or cur.index(a) < cur.index(b):
                    continue
                o = list(cur); o.remove(a); o.insert(o.index(b), a)
                s2 = score(replay(syms, order=o, **kw), syms, target)
                if best is None or s2 < best[0]:
                    best = (s2, a, b, o)
        if best is None or best[0] >= sc:
            break
        sc, a, b, cur = best
        out.append((sc, a, b, membership_off(replay(syms, order=cur, **kw), imgoff)))
        if sc == 0:
            break
    return out


def carrier_line(nm, refs):
    c = collections.Counter(x[2] for x in refs)
    gone = ' '.join('L%d' % l for b, l, k in refs if k == 'gone')
    rmw = ' '.join('L%d' % l for b, l, k in refs if k == 'rmw')
    ls = getattr(carriers, 'listed', {}).get(nm)
    folded = ' '.join('L%d' % l for b, l, k in refs if k == 'folded')
    return '%-22s counted %2d listed %s (no instruction: %s) = kept %d + folded %d + gone %d%s%s' % (
        nm, len(refs), '?' if ls is None else ls, '?' if ls is None else len(refs) - ls, c['kept'], c['folded'],
        c['gone'], ('   gone after ' + gone) if gone else '', ('   folded after ' + folded) if folded and len(folded) < 120 else '')


# ---------------------------------------------------------------- the replay

def qsort_order(recs, key):
    a = list(recs)

    def qs(lo, hi):
        while lo < hi:
            mid = (lo + hi) // 2
            a[lo], a[mid] = a[mid], a[lo]
            last = lo
            for j in range(lo + 1, hi + 1):
                if key(a[j]) > key(a[lo]):
                    last += 1
                    a[last], a[j] = a[j], a[last]
            a[lo], a[last] = a[last], a[lo]
            qs(lo, last - 1)
            lo = last + 1
    qs(0, len(a) - 1)
    return a


def _key(s):
    c, z = s['count'], s['size']
    return int(c * 1000 / z) if z else 0   # C: signed idiv, truncation toward zero


def _align_down(off, size, dflt=4):
    # offsets are negative; 0x1767 aligns the magnitude up: size 1 none, size 2 to 2, else to dflt
    a = 1 if size == 1 else 2 if size == 2 else dflt
    m = -off
    m = (m + a - 1) // a * a
    return -m


def replay(syms, counts=None, share_params=True, order=None, fpo=False, base=0):
    """syms: list of symbol dicts in walk order (as traced).  counts: {idx: count} overrides; with overrides the
    walk order is re-derived (size ascending, count descending, first-reference order kept on ties: the traced
    order is the first-reference order within equal (size, count))."""
    counts = counts or {}
    S = [dict(s, count=counts.get(s['idx'], s['count'])) for s in syms]
    if order is None:
        if counts:
            pos = {s['idx']: i for i, s in enumerate(syms)}
            # stable re-sort; within equal size the insertion rule (move ahead only when strictly greater) keeps
            # the first-reference order among equal counts.  The traced order is first-reference order only
            # among equal (size, count), so ties between changed symbols use their traced position.
            # With s['last'] (lastref_order: the event-stream position of each symbol's last counted reference)
            # a tie goes to the earlier finisher, which is 0x35188's rule (w4 round 33: reproduces the traced
            # order of every local in base_ecology, battle_compute and setup_player).  A count change is taken
            # to keep the symbol's last reference.
            S.sort(key=lambda s: (s['size'], -s['count'], s.get('last', pos[s['idx']]) if s['kind'] != 5
                                  else pos[s['idx']]))
    else:
        S = [next(s for s in S if s['idx'] == i) for i in order]
    params = [s for s in S if s['kind'] == 5]
    locs = [s for s in S if s['kind'] != 5]

    def pack(with_params):
        slots = []; shared = 0; total = 0
        np_ = 0
        if with_params:
            for p in params:
                slots.append(dict(members=[p['idx']], intf=set(p['intf']), size=(p['size'] + 3) & ~3, count=0, param=True))
            np_ = len(slots)
        for s in locs:
            done = False
            if with_params and share_params:
                for sl in slots[:np_]:
                    if s['size'] <= sl['size'] and s['idx'] not in sl['intf'] and not (set(sl['members']) & s['intf']):
                        sl['members'].append(s['idx']); sl['intf'] |= s['intf']; shared += 1; done = True
                        break
            if done:
                continue
            for sl in reversed(slots[np_:]):
                if s['size'] <= 2 * sl['size'] and s['idx'] not in sl['intf'] and not (set(sl['members']) & s['intf']):
                    sl['members'].append(s['idx']); sl['intf'] |= s['intf']; sl['count'] += s['count']
                    if s['size'] > sl['size']:
                        total += s['size'] - sl['size']; sl['size'] = s['size']
                    done = True
                    break
            if not done:
                slots.append(dict(members=[s['idx']], intf=set(s['intf']), size=s['size'], count=s['count'], param=False))
                total += s['size']
        return slots, np_, shared, total

    slots, np_, shared, total = pack(True)
    undone = False
    if fpo and shared > 0 and total >= 0x70:
        slots, np_, shared, total = pack(False); undone = True
    sorted_ = False
    if total > 0x80:
        slots = slots[:np_] + qsort_order(slots[np_:], _key); sorted_ = True
    size_of = {s['idx']: s['size'] for s in S}
    offs = {}; cur = base
    for sl in slots[np_:]:
        cur = _align_down(cur - sl['size'], sl['size'])
        sl['off'] = cur
        for m in sl['members']:
            offs[m] = _align_down(cur + sl['size'] - size_of[m], size_of[m])
    for sl in slots[:np_]:
        for m in sl['members']:
            offs[m] = ('param', sl['members'][0])
    return dict(slots=slots, np=np_, shared=shared, total=total, undone=undone, sorted=sorted_, offs=offs, frame=-cur, base=base)


def opts(P):
    """replay options from the traced function flags: parameter homes stay private with flag 0x40 or 0x600000
    (0x26ab0); the second argument of 0x26a52 (nonzero: offsets handed out last slot first, the esp-frame path)
    also enables the undo of parameter-home sharing"""
    f = P.get('flags') or [0, 0]
    t = P.get('totals') or [[0] * 6]
    b = t[-1][5] if len(t[-1]) > 5 else 0
    b = b - (1 << 32) if b >> 31 else b      # frame cursor before the locals (EH registration, saved esp: -12 / -16)
    return dict(share_params=not (f[0] & 0x40 or f[0] & 0x600000), fpo=bool(f[1]), base=b)


def show(d, syms, out=print):
    nm = {s['idx']: s for s in syms}
    out('total %d (0x%x)%s%s frame %d' % (d['total'], d['total'], ', parameter sharing undone' if d['undone'] else '',
                                           ', re-sorted by density' if d['sorted'] else '', d['frame']))
    for i, sl in enumerate(d['slots']):
        off = 'param' if sl.get('param') else '%d' % sl['off']
        out('  slot %-3d %-6s size %-4d count %-4d key %-6s %s' % (
            i, off, sl['size'], sl['count'], '' if sl.get('param') else _key(sl),
            ' '.join('%s(%d)' % (nm[m]['name'], nm[m]['count']) for m in sl['members'])))


def compare_ours(P, d):
    """the traced offset of every kind-4 member (slotb events) against the replay"""
    by_sym = {s['sym']: s for s in P['syms']}
    bad = []; n = 0
    for sp, (off, name) in P['offs'].items():
        s = by_sym.get(sp)
        if not s:
            continue
        n += 1
        po = d['offs'].get(s['idx'])
        if po != -off and not (isinstance(po, tuple)):
            bad.append((s['name'], -off, po))
    return n, bad


# ---------------------------------------------------------------- inverse

def listing_rows(asm, sym):
    """offset-in-function -> (instruction text, source line) from a /FAsc listing.  An encoding longer than five
    bytes (every disp32 frame access, i.e. every local below -0x80) is listed over two lines: the offset and the
    first five bytes, then a tab-led line with the remaining bytes and the text.  Reading only the first line
    left every such local unbound (w4 r67: base_terraform bound none of its 34 slots below -0x80)."""
    ins = {}; on = False; line = None; pend = None
    for l in open(asm, errors='replace'):
        if not on:
            if l.startswith(sym + ' PROC'):
                on = True
            continue
        if l.startswith(sym + ' ENDP'):
            break
        m = re.match(r'; (\d+)\s*:', l)
        if m:
            line = int(m.group(1)); pend = None; continue
        m = re.match(r'\s+([0-9a-f]{5})\t((?:[0-9a-f]{2} ?)+)\s*(.*?)\s*$', l)
        if m:
            if m.group(3):
                ins[int(m.group(1), 16)] = (m.group(3), line); pend = None
            else:
                pend = int(m.group(1), 16)
            continue
        m = re.match(r'\t(?:[0-9a-f]{2} ?)+\t+\s*(\S.*?)\s*$', l)
        if m and pend is not None:
            ins[pend] = (m.group(1), line); pend = None
    return ins


def image_offsets(fe, asm, sym, loffs=None):
    """per listing operand name (`_name$63112`, or `-48+[ebp]` for an unnamed one, keyed '@-48'): Counter of
    image offsets on fe-aligned rows with the same mnemonic, and the source lines"""
    ins = listing_rows(asm, sym)
    img = collections.defaultdict(collections.Counter); lines = collections.defaultdict(set)
    FL = open(fe).read().split('\n')
    st = re.compile(r'\s*[0-9a-f]+\s+mov dword ptr \[ebp [-+] [^]]+\], [a-z]+\s*$')
    def _store(l):
        if not l.startswith('!!') or '|' not in l:
            return False
        a, b = l[2:].split('|', 1)
        return bool(st.match(a)) and bool(st.match(b))
    run = set(j for j, l in enumerate(FL) if _store(l) and
              ((j > 0 and _store(FL[j - 1])) or (j + 1 < len(FL) and _store(FL[j + 1]))))
    for j, l in enumerate(FL):
        if '|' not in l:
            continue
        if j in run:
            # a run of differing register stores to the frame (entry zero inits `mov [ebp-x],edi`, paired stores
            # before a jmp) is aligned by position, and the two compilers order such runs by different slots:
            # order_veh t1's entry run paired the image's flag_68 (-0x68) with our flag_74 and flag_6c (-0x6c)
            # with our flag_68 (sk r103).  The run's symbols bind through their other rows.
            continue
        a, b = l[2:].split('|', 1)
        ra = re.findall(r'ebp ([-+]) (0x[0-9a-f]+|[0-9]+)\]', a); rb = re.findall(r'ebp ([-+]) (0x[0-9a-f]+|[0-9]+)\]', b)
        mo = re.match(r'\s*([0-9a-f]+)\s', b)
        if len(ra) == 1 and len(rb) == 1 and mo:
            ia = int(ra[0][1], 0) * (-1 if ra[0][0] == '-' else 1)
            oa = re.sub(r'ebp [-+] (?:0x[0-9a-f]+|[0-9]+)', 'S', a).split()[1:2]
            ob = re.sub(r'ebp [-+] (?:0x[0-9a-f]+|[0-9]+)', 'S', b).split()[1:2]
            if oa != ob:
                continue
            ib0 = int(rb[0][1], 0) * (-1 if rb[0][0] == '-' else 1)
            if l.startswith('!') and (ia > 0) != (ib0 > 0):
                # a differing row that pairs a parameter home with a local home is an fe misalignment far more
                # often than a local living in a dead parameter's home (order_veh t1: image `mov ecx,[ebp+8]`
                # veh_id against our `mov ecx,[ebp-0x88]` zoc_x2 bound zoc_x2 to +8; sk r103).  A real shared
                # parameter home still binds through the equal rows.
                continue
            t, ln = ins.get(int(mo.group(1), 16), ('', None))
            nm = re.findall(r'(\$?\w+\$\d*)\[ebp|(-?\d+)\+\[ebp\]', t)   # N+[ebp]: a temporary in a parameter's home
            if len(nm) == 1:
                k = nm[0][0] or '@' + nm[0][1]
                ib = int(rb[0][1], 0) * (-1 if rb[0][0] == '-' else 1)
                home = (loffs or {}).get(k, int(nm[0][1]) if nm[0][1] else ib)
                img[k][ia - (ib - home)] += 1; lines[k].add(ln)   # a field access: the image's base of the symbol
                ma = re.match(r'\s*([0-9a-f]+)\s', a)
                if ma:
                    ROWS[k].append((int(ma.group(1), 16), ia - (ib - home), ln))
    return img, lines


ROWS = collections.defaultdict(list)    # listing name -> [(image address, image home, our line)] of its fe-aligned rows


def fe_stack_rows(fe):
    """[(image address, image offset, our side text)] of every image row naming one [ebp +- n] operand"""
    out = []
    for l in open(fe):
        if '|' not in l:
            continue
        a, b = l[2:].split('|', 1)
        ra = re.findall(r'ebp ([-+]) (0x[0-9a-f]+|[0-9]+)\]', a); ma = re.match(r'\s*([0-9a-f]+)\s', a)
        if len(ra) == 1 and ma:
            out.append((int(ma.group(1), 16), int(ra[0][1], 0) * (-1 if ra[0][0] == '-' else 1), b.strip()))
    return out


def two_homes(fe, names, nm_of):
    """One of our symbols voted to two image homes: a split (the homes serve disjoint image address runs) or
    an image-only memory variable (the homes interleave, so both are live at once; the minority home is another
    variable that the image keeps in memory where ours keeps it in a register, and the diff alignment paired
    its rows with ours).  w1 r82: control_turn's sym0 (-0x24/-0x2C) is the second kind."""
    rows = fe_stack_rows(fe)
    for i, ks in names.items():
        rs = sorted(r[:2] for k in ks for r in ROWS.get(k, ()) if r[3:4] in ((), (i,)))
        homes = collections.Counter(h for _, h in rs)
        if len(homes) < 2:
            continue
        major = homes.most_common(1)[0][0]
        lo, hi = rs[0][0], rs[-1][0]
        # judge on every image reference of the voted homes inside the symbol's window, not only the aligned
        # rows: the alignment pairs few rows, which made control_turn's interleaved homes look disjoint
        seq = [o for a, o, _ in rows if lo <= a <= hi and o in homes]
        runs = [h for j, h in enumerate(seq) if j == 0 or seq[j - 1] != h]
        if len(runs) == len(homes):
            print('  %s: SPLIT candidate, homes in disjoint image runs %s' % (nm_of(i), ', '.join(
                '%d @%x-%x' % (h, min(a for a, x in rs if x == h), max(a for a, x in rs if x == h)) for h in runs)))
            continue
        for h in homes:
            if h == major:
                continue
            own = [(a, t) for a, o, t in rows if o == h and lo <= a <= hi]
            reg = [(a, t) for a, t in own if not re.search(r'ebp [-+]', t)]
            print('  %s: INTERLEAVED %d/%d in %x-%x -> image keeps another variable in memory at %d (%d image refs there,'
                  ' %d where ours has no frame operand: ours holds it in a register)' % (
                      nm_of(i), major, h, lo, hi, h, len(own), len(reg)))
            for a, t in reg[:4]:
                print('      %x  ours: %s' % (a, t or '(nothing)'))


def listing_offsets(asm, sym):
    """full listing name (`_name$63112`) -> our frame offset, from the `name$N = off` lines before PROC"""
    pre = {}
    for l in open(asm, errors='replace'):
        m = re.match(r'(\S+\$\d*) = (-?\d+)', l)
        if m:
            pre[m.group(1)] = int(m.group(2))
        if l.startswith(sym + ' PROC'):
            return pre
        if re.match(r'\S+\s+PROC', l):
            pre = {}
    return {}


def lastref_order(log, syms):
    """set s['last'] = event-stream position of each local's last counted reference (stack.c's walk order), if
    that order reproduces the traced walk order (parameters first, in traced order; locals by size, count
    descending, then earlier last reference).  Returns whether it did; the replay's tie order follows it."""
    sys.path.insert(0, os.path.dirname(TRACE))
    import vc6trace as V
    lr = {}
    for q, (n, v) in enumerate(V.parse(log)):
        if n == 'stkref' and len(v) > 6:
            lr[v[0]] = q
    pos = {s['idx']: i for i, s in enumerate(syms)}
    key = lambda s: (s['kind'] != 5, s['size'], -s['count'], lr.get(s['sym'], 1 << 30) if s['kind'] != 5 else pos[s['idx']])
    if [s['idx'] for s in sorted(syms, key=key)] != [s['idx'] for s in syms]:
        return False
    for s in syms:
        if s['kind'] != 5:
            s['last'] = lr.get(s['sym'], 1 << 30)
    return True


def symlines(log, asm, fsym):
    """{symbol pointer: set of listing lines of its emitted counted references} (to tell apart two block-scope
    symbols of one name that share our slot)"""
    sys.path.insert(0, os.path.dirname(TRACE))
    import vc6trace as V
    ev = V.parse(log); lt = {}
    lst = dict(lines=V.listing_lines(asm, fsym, lt), text=lt)
    tmap, _ = V.emission(ev, lst)
    res = collections.defaultdict(set)
    for n, v in ev:
        if n != 'stkref' or len(v) < 6:
            continue
        w = tmap.get(v[5])
        if w is not None and w.get('off') is not None:
            res[v[0]].add(lst['lines'].get(w['off'], (0, ''))[0])
    return res


def bind(img, lines, loffs, syms, d, slines=None):
    """listing names -> trace symbol index, by (name, our offset); an unnamed operand -> the first unnamed member
    of our slot at that offset.  Two symbols of one name at one offset (block-scope `y` of two loops packed
    together) are told apart by the source lines of their references (slines, from symlines): binding them by
    listing order swapped base_ecology's two y's (w4 round 33) and invented 34 of its 36 residue rows."""
    by = collections.defaultdict(list)
    for s in syms:
        by[(s['name'], d['offs'].get(s['idx']))].append(s['idx'])
    target = {}; tl = {}
    used = collections.Counter()
    for k in sorted(img, key=lambda k: (k.startswith('@'), k)):
        if k.startswith('@'):
            off = int(k[1:])
            c = [s['idx'] for s in syms if s['name'].startswith('sym') and d['offs'].get(s['idx']) == off]
        else:
            base = k.split('$')[0]; off = loffs.get(k)
            c = by.get((base, off), [])
        if not c:
            continue
        if len(c) > 1 and slines and k.startswith('@') and ROWS.get(k):
            # an unnamed operand names our slot, not a symbol: two compiler temporaries packed into one slot
            # share its `-32+[ebp]` key.  Give each aligned row to the member whose counted references include
            # its listing line.  Binding the whole key to the first member made config_game's sym8, syma, symb
            # and symc each look like one temporary with two image homes (w1 r82): the second home belonged
            # to the slot's other temporary.
            sp = {s['idx']: s['sym'] for s in syms}
            for j, (adr, h, ln) in enumerate(ROWS[k]):
                hit = [x for x in c if ln in slines.get(sp[x], ())]
                x = hit[0] if len(hit) == 1 else None
                ROWS[k][j] = (adr, h, ln, x)
                if x is not None:
                    target.setdefault(x, collections.Counter())[h] += 1; tl.setdefault(x, set()).add(ln)
            continue
        if len(c) > 1 and slines and not k.startswith('@'):
            sp = {s['idx']: s['sym'] for s in syms}
            i = max(c, key=lambda j: len(slines.get(sp[j], set()) & lines[k]))
        else:
            i = c[min(used[(k.split('$')[0], off)], len(c) - 1)] if not k.startswith('@') else c[0]
        used[(k.split('$')[0], off)] += 1
        target.setdefault(i, collections.Counter()).update(img[k]); tl.setdefault(i, set()).update(lines[k])
    return target, tl


def param_homes(asm, sym):
    """name -> positive frame offset of each parameter home, from the listing's `name$ = N` lines"""
    pre = {}
    for l in open(asm, errors='replace'):
        m = re.match(r'(\S+)\$ = (-?\d+)', l)
        if m:
            pre[m.group(1)] = int(m.group(2))
        if l.startswith(sym + ' PROC'):
            return {k: v for k, v in pre.items() if v > 0}
        if re.match(r'\S+\s+PROC', l):
            pre = {}
    return {}


def resolve_params(d, syms, homes):
    nm = {s['idx']: s['name'] for s in syms}
    for idx, o in list(d['offs'].items()):
        if isinstance(o, tuple):
            h = homes.get(nm[o[1]])
            d['offs'][idx] = h if h is not None else o
    return d


def score(d, syms, target):
    """rows (weighted by the image's row count) whose predicted offset differs from the image's"""
    bad = 0
    for idx, off in d['offs'].items():
        t = target.get(idx)
        if not t:
            continue
        for o, c in t.items():
            if o != off:
                bad += c
    return bad


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('mode', choices=['trace', 'check', 'inverse'])
    ap.add_argument('S'); ap.add_argument('unit'); ap.add_argument('addr')
    ap.add_argument('--src'); ap.add_argument('--json'); ap.add_argument('--fe')
    ap.add_argument('--max-delta', type=int, default=6); ap.add_argument('--pairs', type=int, default=14)
    a = ap.parse_args()
    if a.mode == 'check':
        ok = 0; addrs = a.addr.split(',')
        for ad in addrs:
            out, asm, log = run_trace(a.S, a.unit, ad, a.src)
            P = parse_log(log); kw = opts(P); d = replay(P['syms'], **kw)
            n, bad = compare_ours(P, d)
            tot = P['totals'][-1][0] if P['totals'] else None
            fl = 'total ok' if tot == d['total'] else 'total %s vs %s' % (tot, d['total'])
            print('%s syms %d locals-checked %d mismatched %d sorted=%s undone=%s %s %s' % (
                ad, len(P['syms']), n, len(bad), d['sorted'], d['undone'], fl, bad[:4]))
            ok += not bad and tot == d['total']
        print('reproduced %d of %d' % (ok, len(addrs)))
        return
    tag = (os.path.splitext(os.path.basename(a.src))[0] + '_' + a.addr) if a.src else None
    out, asm, log = run_trace(a.S, a.unit, a.addr, a.src, tag)
    P = parse_log(log); syms = P['syms']; kw = opts(P); d = replay(syms, **kw)
    show(d, syms)
    n, bad = compare_ours(P, d)
    print('ours: %d locals checked, %d mismatched %s; traced totals %s, sort call %s' % (n, len(bad), bad[:6], P['totals'], P['qs']))
    if a.json:
        json.dump(dict(syms=[dict(s, intf=sorted(s['intf'])) for s in syms], totals=P['totals']), open(a.json, 'w'))
    if a.mode != 'inverse':
        return
    fe = a.fe
    if not fe:
        fe = log.replace('.log', '.fe')
        r = subprocess.run(['uv', 'run', 'python', os.path.join(ROOT, 'recovery/tools/fe.py'), a.unit, a.addr, '--all'] +
                           (['--src', a.src] if a.src else []), capture_output=True, text=True, cwd=ROOT)
        open(fe, 'w').write(r.stdout)
    fsym = re.search(r'^FE \S+ (\S+)', open(fe).read(), re.M).group(1)
    # fe.py prints the symbol cut to 40 characters: take the listing's full PROC name with that prefix
    procs = [m.group(1) for m in re.finditer(r'^(\S+)\s+PROC', open(asm, errors='replace').read(), re.M)]
    full = [p for p in procs if p.startswith(fsym)]
    if fsym not in procs and len(full) == 1:
        fsym = full[0]
    print(re.search(r'^FE .*', open(fe).read(), re.M).group(0))
    img, lines = image_offsets(fe, asm, fsym, listing_offsets(asm, fsym))
    homes = param_homes(asm, fsym)
    print('tie order: %s' % ('last counted reference (0x35188)' if lastref_order(log, syms)
                             else 'traced position (last-reference order does not reproduce the trace)'))
    _replay = replay

    def replay2(*x, **k):
        return resolve_params(_replay(*x, **k), syms, homes)
    globals()['replay'] = replay2
    d = replay2(syms, **kw)
    S_ = {s['idx']: s for s in syms}
    target, lines = bind(img, lines, listing_offsets(asm, fsym), syms, d, symlines(log, asm, fsym))
    nm = lambda i: S_[i]['name'] + ('#%d' % i if sum(1 for s in syms if s['name'] == S_[i]['name']) > 1 else '')
    print('\nimage offsets of our symbols (fe rows):')
    for s in syms:
        t = target.get(s['idx'])
        if t:
            po = d['offs'].get(s['idx'])
            flag = '' if (len(t) == 1 and po in t) else '  <-'
            print('  %-24s ours %-6s image %s%s' % (nm(s['idx']), po, dict(t.most_common()), flag))
    base = score(d, syms, target)
    print('replay rows off the image: %d' % base)
    lo_ = listing_offsets(asm, fsym)
    names = collections.defaultdict(list)
    for k in img:
        for s in syms:
            if (not k.startswith('@') and s['name'] == k.split('$')[0] and d['offs'].get(s['idx']) == lo_.get(k)) or (
                    k.startswith('@') and s['name'].startswith('sym') and d['offs'].get(s['idx']) == int(k[1:])):
                names[s['idx']].append(k)
                if not k.startswith('@'):
                    break
    multi = {i: ks for i, ks in names.items() if len(target.get(i, ())) > 1}
    if multi:
        print('\ntwo image homes:')
        two_homes(fe, multi, nm)
    imgoff = {k: v.most_common(1)[0][0] for k, v in target.items()}
    by_io = collections.defaultdict(list)
    for k, o in imgoff.items():
        by_io[o].append(k)
    print('\nmembership:')
    for o, ks in sorted(by_io.items()):
        for x, y in itertools.combinations(ks, 2):
            sx, sy = S_[x], S_[y]
            if (sy['idx'] in sx['intf'] or sx['idx'] in sy['intf']) and sx['size'] == sy['size']:
                print('  image shares %d: %s and %s INTERFERE in ours -> a live range must end before the other starts (role reuse / split)' % (o, nm(x), nm(y)))
    ours_slot = {}
    for i, sl in enumerate(d['slots']):
        for m in sl['members']:
            ours_slot[m] = i
    for x, y in itertools.combinations(imgoff, 2):
        sx, sy = S_[x], S_[y]
        if imgoff[x] != imgoff[y] and ours_slot.get(x) == ours_slot.get(y) and sx['size'] == sy['size']:
            print('  image separates %s (%d) and %s (%d); ours shares them' % (nm(x), imgoff[x], nm(y), imgoff[y]))
    moff = sum(1 for x, y in itertools.combinations(imgoff, 2)
               if (imgoff[x] == imgoff[y]) != (ours_slot.get(x) == ours_slot.get(y) and d['offs'].get(x) == d['offs'].get(y)))
    print('membership pairs off: %d (of %d bound symbols)' % (moff, len(imgoff)))
    cand = [s for s in syms if s['kind'] != 5]
    res = []
    rng = [r for r in range(-a.max_delta, a.max_delta + 1) if r]
    for s in cand:
        for r in rng:
            if s['count'] + r < 1:
                continue
            dd = replay(syms, {s['idx']: s['count'] + r}, **kw)
            res.append((score(dd, syms, target), ((s['idx'], r),)))
    res.sort(key=lambda x: (x[0], len(x[1]), sum(abs(r) for _, r in x[1])))
    best1 = res[:a.pairs]
    fmt = lambda ch: ' '.join('%s%+d' % (nm(i), r) for i, r in ch)
    print('\nsingle count changes (rows off, from %d):' % base)
    for sc, ch in best1[:8]:
        print('  %4d  %s' % (sc, fmt(ch)))
    mis = [s['idx'] for s in cand if target.get(s['idx']) and d['offs'].get(s['idx']) not in target[s['idx']]]
    pool = set(mis) | {c[0] for _, ch in best1 for c in ch}
    pool = [s for s in cand if s['idx'] in pool][:24]
    res2 = []
    small = [r for r in rng if abs(r) <= 4]
    for s1, s2 in itertools.combinations(pool, 2):
        for r1 in small:
            for r2 in small:
                if s1['count'] + r1 < 1 or s2['count'] + r2 < 1:
                    continue
                dd = replay(syms, {s1['idx']: s1['count'] + r1, s2['idx']: s2['count'] + r2}, **kw)
                res2.append((score(dd, syms, target), ((s1['idx'], r1), (s2['idx'], r2))))
    res2.sort(key=lambda x: (x[0], sum(abs(r) for _, r in x[1])))
    print('pair count changes:')
    for sc, ch in res2[:8]:
        print('  %4d  %s   lines %s' % (sc, fmt(ch), ' | '.join(','.join(str(x) for x in sorted(l for l in lines.get(i, ()) if l)[:8]) for i, _ in ch)))
    # what would carry each suggested change: a -1 removes one counted reference (prefer a `gone` copy: no
    # instruction changes), a +1 adds one (a `gone` copy too: a statement duplicated in two arms that
    # cross-jumping merges, an expanded min/max/range/?: storing the symbol, an rmw `x += ...` for `x = x + ...`
    # is the same count).  An emitted reference changes the instructions as well.
    try:
        car = carriers(log, asm, fsym)
    except Exception as e:      # an older trace without the tuple field
        car = {}; print('carriers: %s' % e)
    # third mode: tie-order moves (same counts, another order among equal (size, count))
    tm = tie_moves(syms, kw, target, imgoff)
    try:
        lr = lastrefs(log, asm, fsym)
    except Exception:
        lr = {}
    print('\ntie-order moves (same counts; walk order among equal size and count follows the last counted reference):')
    for sc, a, b, mo in tm:
        la, lb = lr.get(S_[a]['sym']), lr.get(S_[b]['sym'])
        site = lambda t: 'last ref b%d after L%d%s' % (t[0], t[1], '' if t[2] else ' (tuple not emitted)') if t else 'last ref ?'
        print('  %4d rows, membership %2d: move %s (%s) before %s (%s); count %d' % (
            sc, mo, nm(a), site(la), nm(b), site(lb), S_[a]['count']))
    best_c = min([best1[0][0]] + ([res2[0][0]] if res2 else [])) if best1 else base
    best_t = tm[-1][0] if tm else base
    mem_t = tm[-1][3] if tm else moff
    kind = 'none' if base == 0 else 'tie-order' if best_t < best_c and best_t <= base // 2 else 'count' if best_c < base and best_c <= best_t else 'membership'
    print('RESIDUE rows %d membership %d | best count change %d | tie-order %d after %d moves (membership %d) | class %s' % (
        base, moff, best_c, best_t, len(tm), mem_t, kind))
    if car:
        named = []
        for _, ch in best1[:4] + res2[:6]:
            for i, r in ch:
                if S_[i]['name'] not in named:
                    named.append(S_[i]['name'])
        print('\ncarriers of the suggested symbols (SLOTS.md "Counted but not emitted"):')
        for n_ in named:
            if n_ in car:
                print('  ' + carrier_line(n_, car[n_]))


if __name__ == '__main__':
    main()
