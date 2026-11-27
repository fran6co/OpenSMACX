#!/usr/bin/env python3
"""slotorder.py extract CORPUS --out SLOTS.pkl [--all]      per-function frame slots and their units (exact only by default)
   slotorder.py eval SLOTS.pkl [--split train|test|all] [--keys K,..] [--dump N]
   slotorder.py show SLOTS.pkl 0xADDR                             one function: slots and their units
   slotorder.py leads SLOTS.pkl CORPUS 0xADDR [..]               non-exact functions: founder pairs whose image order is
                                                                  the reverse of ours, with the count key of each

The frame-slot ORDER question (MATCHING_GUIDE 2.7b, "Frame slot offsets"): packsim.py groups memory units into
slots well (89.5%); this tool asks which key orders the slots' offsets.  For every function of the corpus
(corpus.py) it reads our /FAsc listing (names of every frame operand: `_x$[ebp]`, block-locals `_i$123[ebp]`,
front-end temporaries `$T123[ebp]`, anonymous optimizer temporaries `-28+[ebp]`) aligned to the normalised rows
(numeric offsets), and per unit (named symbol, or one anonymous web of a slot) records:

  frame accesses per instruction with loop depth and block; loads into / stores from a callee-saved register and
  the references of that register web outside the frame (register-resident references); address-taken (lea);
  first / last reference; parameter home or local; EH record slots (left out of the order).

Count key (probes `probes/s_slotcount.spec`, MATCHING_GUIDE 2.7b "Slot order count"): the default `rmw` counts
every frame access once and a read-modify-write access (`inc/add/or [m], ..`) twice; VC6 counts after CSE and
dead-store elimination (a dead store, a second CSE'd read and an empty test add nothing) but BEFORE tail merging
(two `x++` sites merged into one `inc` count 2 + 2), and a use served from a register the home was loaded into
does not count.  The listing cannot see merged copies, so a slot whose image rank is higher than its listing count
says is the first place to look for a source statement the original repeated in arms (mergescan.py).

eval compares the image's offset order of slot pairs (the slot nearer ebp is "first") with candidate keys of the
slot (founder key = max over occupants, total = sum) and prints pairwise accuracy on train / held-out
(unit crc32 % 5 == 0), whole-function agreement, and per-kind breakdowns.  Screen only."""
import sys, os, re, zlib, pickle, argparse, collections
from multiprocessing import Pool
H = os.path.dirname(os.path.abspath(__file__))
A = os.path.dirname(H)
sys.path.insert(0, os.path.dirname(A))
sys.path.insert(0, A)
sys.path.insert(0, H)

FRAME = re.compile(r'\[ebp ([-+]) (0x[0-9a-f]+|\d+)\]')
NAMED = re.compile(r'(__\$EHRec\$|_\w+?\$\d*|\$T\d+|tv\d+|-?\d+\+)\[ebp')
CS = ('esi', 'edi', 'ebx')


def test(unit):
    return zlib.crc32(unit.encode()) % 5 == 0


def frame_off(t):
    m = FRAME.search(t)
    if not m:
        return None
    v = int(m.group(2), 0)
    return -v if m.group(1) == '-' else v


def extract_fn(f, unit):
    import features
    import candset
    if not f.get('cod'):
        return None
    code = features.side_code(f, 'ours')
    if code is None or len(code.ins) < 3 or not getattr(code, 'frame_ebp', False):
        return None
    cins = {off: (ln, tx) for off, ln, tx in f['cod'][0]}
    n = len(code.ins)
    acc = {}  # i -> (name, off, kind) kind r/w/rw/lea
    eh = any('fs:[0]' in t for _, t, _ in code.ins[:20])
    for i, (off, t, g) in enumerate(code.ins):
        if i in code.skip:
            continue
        o = frame_off(t)
        if o is None:
            continue
        lt = cins.get(off, (0, ''))[1]
        m = NAMED.search(lt)
        nm = m.group(1) if m else '?'
        if nm.endswith('+'):
            nm = 'T'  # anonymous: split into webs below
        mn = candset.mnem(t)
        ops = candset.ops(t)
        if mn == 'lea':
            k = 'lea'
        elif mn in ('push', 'cmp', 'test') or (ops and not FRAME.search(ops[0])):
            k = 'r'
        elif mn in ('mov', 'movsx', 'movzx') or mn.startswith('set') or mn == 'fstp' or mn == 'fistp':
            k = 'w'
        elif mn.startswith('f') and mn.endswith('p') is False and mn in ('fst', 'fist'):
            k = 'w'
        elif mn.startswith('f'):
            k = 'r'
        else:
            k = 'rw'
        acc[i] = (nm, o, k)
    if not acc:
        return None
    # anonymous temporaries: one unit per reaching-definition web of the slot
    anon_by_slot = collections.defaultdict(list)
    for i, (nm, o, k) in acc.items():
        if nm == 'T':
            anon_by_slot[o].append(i)
    names = {i: acc[i][0] for i in acc}
    for o, idx in anon_by_slot.items():
        S = set(idx)
        defs = [i for i in idx if acc[i][2] in ('w', 'rw')]
        # reaching defs over the instruction CFG, restricted to this slot's anonymous accesses
        IN = {}
        reach = collections.defaultdict(set)
        for d in defs:
            work = list(code.isucc[d])
            seen = set()
            while work:
                x = work.pop()
                if x in seen:
                    continue
                seen.add(x)
                if x in S:
                    reach[x].add(d)
                    if acc[x][2] == 'w':
                        continue
                if x in acc and acc[x][1] == o and acc[x][2] == 'w' and x not in S:
                    continue
                work.extend(code.isucc[x])
        parent = {i: i for i in idx}

        def find(x):
            while parent[x] != x:
                parent[x] = parent[parent[x]]
                x = parent[x]
            return x
        for x in idx:
            for d in reach.get(x, ()):
                if acc[x][2] != 'w':
                    parent[find(d)] = find(x)
        for x in idx:
            names[x] = 'T%d@%x' % (o, code.ins[find(x)][0])
    # callee-saved webs attached to a frame unit
    feats = features.analyse(f, 'ours') or dict(units=[])
    regref = collections.defaultdict(list)  # unit -> list of (i, depth) register references
    attach = collections.defaultdict(set)
    for u in feats['units']:
        if u['reg'] not in CS:
            continue
        refs = set(u['refs'])
        hit = set()
        for i in refs:
            if i in acc:
                t = code.ins[i][1]
                if re.match(r'mov %s, dword ptr \[ebp' % u['reg'], t) or re.match(r'mov dword ptr \[ebp [-+] \w+\], %s$' % u['reg'], t):
                    hit.add(names[i])
        for nm in hit:
            attach[nm].add(u['reg'])
            for i in refs:
                if i not in acc:
                    regref[nm].append((i, code.depth[code.bof[i]]))
    units = collections.OrderedDict()
    for i in sorted(acc):
        nm = names[i]
        o, k = acc[i][1], acc[i][2]
        u = units.setdefault(nm, dict(name=nm, slots=collections.Counter(), acc=[], lea=False))
        u['slots'][o] += 1
        u['acc'].append((i, code.depth[code.bof[i]], k, code.bof[i]))
        if k == 'lea':
            u['lea'] = True
    out = []
    for nm, u in units.items():
        o = u['slots'].most_common(1)[0][0]
        ac = u['acc']
        rr = regref.get(nm, [])
        out.append(dict(name=nm, slot=o, n=len(ac), lea=u['lea'] or len(u['slots']) > 1, nslots=len(u['slots']),
                        width=max([4] + [8 for t in [code.ins[i][1] for i, _, _, _ in ac] if 'qword' in t]),
                        texts=[code.ins[i][1] for i, _, _, _ in ac],
                        cs=[bool(re.match(r'mov (esi|edi|ebx), dword ptr \[ebp|mov dword ptr \[ebp [-+] \w+\], (esi|edi|ebx)$', code.ins[i][1])) for i, _, _, _ in ac],
                        depths=[d for _, d, _, _ in ac], kinds=[k for _, _, k, _ in ac], blocks=[b for _, _, _, b in ac],
                        idx=[i for i, _, _, _ in ac],
                        first=min(i for i, _, _, _ in ac), last=max(i for i, _, _, _ in ac),
                        reg=sorted(attach.get(nm, ())), nreg=len(rr), regdepths=[d for _, d in rr],
                        regfirst=min([i for i, _ in rr] or [None] or [0]) if rr else None,
                        regidx=sorted(i for i, _ in rr),
                        kind=('eh' if nm == '__$EHRec$' else 'T' if nm.startswith('T') and '@' in nm else
                              '$T' if nm.startswith('$T') else 'tv' if nm.startswith('tv') else
                              'param' if o > 0 else 'blk' if re.search(r'\$\d+$', nm) else 'local')))
    lines = {}
    for i, (off, t, g) in enumerate(code.ins):
        if off in cins:
            lines[i] = cins[off][0]
    return dict(unit=unit, sym=f['sym'], exact=f['exact'], eh=eh, n=n, units=out, ncalls=sum(1 for _, t, _ in code.ins if t.startswith('call')),
                lines=lines, nblocks=len(code.starts))


def do_file(args):
    path, all_ = args
    d = pickle.load(open(path, 'rb'))
    unit = os.path.basename(path)[:-4].replace('__', '/')
    out = {}
    for addr, f in d.items():
        if not all_ and not f['exact']:
            continue
        try:
            r = extract_fn(f, unit)
        except Exception as e:
            if os.environ.get('SO_DEBUG'):
                import traceback
                traceback.print_exc()
            continue
        if r:
            out[addr] = r
    return out


# ---------------------------------------------------------------- evaluation

SLOTSEL = os.environ.get('SO_SEL', 'all')  # all | nolea (address-taken slots left out) | lea (only them)


def slots_of(fn, keep_eh=False, sel=None):
    """-> {offset: [units]} for local slots (negative), EH record left out"""
    sel = sel or SLOTSEL
    S = collections.defaultdict(list)
    for u in fn['units']:
        if u['slot'] >= 0 or (u['kind'] == 'eh' and not keep_eh):
            continue
        S[u['slot']].append(u)
    if sel != 'all' and not keep_eh:
        for o in list(S):
            if any(u['lea'] for u in S[o]) == (sel == 'nolea'):
                S.pop(o)
    if fn['eh']:
        for o in (-4, -8, -12, -16):
            if o in S and all(x['kind'] == 'eh' or x['name'].startswith('__$') for x in S[o]):
                S.pop(o)
    return S


def W(depths, base=2.0):
    return sum(base ** min(d, 8) for d in depths)


def stores_from_cs(u):
    return 0


KEYS = {
    'frame': lambda u: u['n'],
    'frame_w2': lambda u: W(u['depths']),
    'frame_w4': lambda u: W(u['depths'], 4),
    'src': lambda u: u['n'] + u['nreg'],
    'src_w2': lambda u: W(u['depths']) + W(u['regdepths']),
    'mem_only': lambda u: u['n'] if not u['reg'] else 0,
    'frame_nolea': lambda u: u['n'] - u['kinds'].count('lea'),
    'neg_reg': lambda u: u['n'] - (0.5 * u['n'] if u['reg'] else 0),
    'noncs': lambda u: u['n'] - sum(u['cs']),
    'noncsL': lambda u: u['n'] - sum(1 for c, k in zip(u['cs'], u['kinds']) if c and k == 'r'),
    'noncsS': lambda u: u['n'] - sum(1 for c, k in zip(u['cs'], u['kinds']) if c and k != 'r'),
    'n-reg': lambda u: u['n'] - (1 if u['reg'] else 0),
    'n-half': lambda u: u['n'] - 0.5 * sum(u['cs']),
    'rmw': lambda u: u['n'] + u['kinds'].count('rw'),
    'rmw_r': lambda u: u['n'] + u['kinds'].count('rw') + sum(1 for t in u['texts'] if re.match(r'(add|sub|and|or|xor|cmp|test|imul|adc|sbb) \w+, dword ptr \[ebp', t)),
    'first': lambda u: -u['first'],
    'last': lambda u: -u['last'],
    'n+reg/2': lambda u: u['n'] + u['nreg'] / 2.0,
    'frame+regw2': lambda u: u['n'] + W(u['regdepths']),
}


def unit_key(name):
    """'frame', 'frame-reg', 'phase:frame', etc."""
    if name.startswith('phase:'):  # units with a callee-saved part after pure memory units
        k = KEYS[name[6:]]
        return lambda u: (0 if u['reg'] else 1, k(u))
    return lambda u: (KEYS[name](u),)


def slot_key(units, uk, agg):
    vals = sorted((uk(u) for u in units), reverse=True)
    if agg == 'founder':
        return vals[0]
    if agg == 'total':
        return tuple(sum(v[k] for v in vals) for k in range(len(vals[0])))
    raise ValueError(agg)


def tie_key(units, tie):
    if tie == 'last':
        return -min(u['last'] for u in units)  # wrong sign fixed below
    return 0


def pairs_eval(F, keyname, agg='founder', tie='last', show=None):
    uk = unit_key(keyname)
    ok = tot = fok = fn_n = 0
    for addr, fn in F.items():
        S = slots_of(fn)
        if len(S) < 2:
            continue
        offs = sorted(S, reverse=True)  # nearest ebp first
        def k(o):
            founder = max(S[o], key=lambda u: (uk(u), -u['last']))
            base = slot_key(S[o], uk, agg)
            # tie: earlier last reference (of the founder) first
            return base + ((-founder['last'],) if tie == 'last' else (founder['last'],) if tie == 'lastrev' else
                           (-founder['first'],) if tie == 'first' else ())
        ks = [k(o) for o in offs]
        good = True
        for a in range(len(offs)):
            for b in range(a + 1, len(offs)):
                tot += 1
                if ks[a] > ks[b]:
                    ok += 1
                else:
                    good = False
        fn_n += 1
        fok += good
    return ok, tot, fok, fn_n


def load(path, split):
    F = pickle.load(open(path, 'rb'))
    if split == 'all':
        return F
    return {a: f for a, f in F.items() if test(f['unit']) == (split == 'test')}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cmd')
    ap.add_argument('path')
    ap.add_argument('addr', nargs='?')
    ap.add_argument('rest', nargs='*')
    ap.add_argument('--out')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--split', default='both')
    ap.add_argument('--keys', default='frame,rmw,frame_w2,src,noncs')
    ap.add_argument('--agg', default='founder,total')
    ap.add_argument('--tie', default='last')
    ap.add_argument('--jobs', type=int, default=12)
    a = ap.parse_args()
    if a.cmd == 'extract':
        files = sorted(os.path.join(a.path, x) for x in os.listdir(a.path) if x.endswith('.pkl'))
        res = {}
        with Pool(a.jobs) as p:
            for o in p.imap_unordered(do_file, [(f, a.all) for f in files]):
                res.update(o)
        pickle.dump(res, open(a.out, 'wb'))
        print('functions', len(res), 'units', sum(len(r['units']) for r in res.values()))
        return
    if a.cmd == 'eval':
        splits = ['train', 'test'] if a.split == 'both' else [a.split]
        Fs = {s: load(a.path, s) for s in splits}
        for kn in a.keys.split(','):
            for agg in a.agg.split(','):
                for tie in a.tie.split(','):
                    row = []
                    for s in splits:
                        ok, tot, fok, fn = pairs_eval(Fs[s], kn, agg, tie)
                        row.append('%s pairs %5.1f%% (%d) fns %5.1f%% (%d)' % (s, 100.0 * ok / max(tot, 1), tot, 100.0 * fok / max(fn, 1), fn))
                    print('%-22s %-8s %-6s %s' % (kn, agg, tie, '   '.join(row)))
        return
    if a.cmd == 'leads':
        F = pickle.load(open(a.path, 'rb'))
        K = KEYS['rmw']
        for x in a.rest:
            addr = int(x, 16)
            fn = F[addr]
            d = pickle.load(open(os.path.join(a.addr, fn['unit'].replace('/', '__') + '.pkl'), 'rb'))
            im = image_slots(d[addr], fn)
            U = [u for u in fn['units'] if u['slot'] < 0 and not u['lea'] and im.get(u['name']) is not None and u['kind'] != 'eh']
            bys = collections.defaultdict(list)
            for u in U:
                bys[u['slot']].append(u)
            fo = [max(v, key=lambda u: (K(u), -u['last'])) for v in bys.values()]
            print('== %s %s rows %d; units %d, %d in another image slot' % (
                hex(addr), fn['sym'], d[addr]['diff'], len(U), sum(1 for u in U if im[u['name']] != u['slot'])))
            for p_ in fo:
                for q in fo:
                    if p_['slot'] > q['slot'] and im[p_['name']] < im[q['name']]:
                        ln = lambda u: max(fn['lines'].get(k, 0) for k in u['idx'])
                        print('   ours %s %s(k=%d, last L%d) before %s %s(k=%d, last L%d); image %s / %s' % (
                            hex(p_['slot']), p_['name'], K(p_), ln(p_), hex(q['slot']), q['name'], K(q), ln(q),
                            hex(im[p_['name']]), hex(im[q['name']])))
        return
    if a.cmd == 'show':
        F = pickle.load(open(a.path, 'rb'))
        fn = F[int(a.addr, 16)]
        S = slots_of(fn, keep_eh=True)
        print(fn['sym'], 'eh' if fn['eh'] else '', 'exact' if fn['exact'] else 'NONEXACT')
        for o in sorted(S, reverse=True):
            print('%6s' % hex(o))
            for u in sorted(S[o], key=lambda u: -u['n']):
                ln = sorted({fn['lines'].get(i, 0) for i in u['idx']})
                print('      %-18s %-5s n=%-3d w2=%-6g reg=%-8s nreg=%-3d first=%-4d last=%-4d L%s' % (
                    u['name'], u['kind'], u['n'], W(u['depths']), ','.join(u['reg']), u['nreg'], u['first'], u['last'], ln[:8]))
        return



def image_slots(f, fn):
    """our unit name -> image slot by vote over aligned rows (non-exact functions)"""
    ours_to_img = collections.defaultdict(collections.Counter)
    offs = {}
    for k, o, c in f['rows']:
        if o is None or c is None:
            continue
        a, b = frame_off(o[1]), frame_off(c[1])
        if a is not None and b is not None:
            ours_to_img[c[0]][a] += 1
    import features
    code = features.side_code(f, 'ours')
    out = {}
    for u in fn['units']:
        v = collections.Counter()
        for i in u['idx']:
            v.update(ours_to_img.get(code.ins[i][0], {}))
        out[u['name']] = v.most_common(1)[0][0] if v else None
    return out


if __name__ == '__main__':
    main()
