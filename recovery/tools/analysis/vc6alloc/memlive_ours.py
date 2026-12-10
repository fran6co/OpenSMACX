#!/usr/bin/env python3
"""memlive_ours.py: per-symbol memory liveness of our compile from its /FAsc listing, compared with the image.

    uv run python memlive_ours.py LISTING.asm FEFILE IMG_LO IMG_HI [names...]

The listing names every frame reference (`_w$[ebp]`, `$T123[ebp]`), so each symbol's memory-live
instructions come straight from backward dataflow over the listing's CFG (labels, jcc/jmp, DD jump tables).
The .fe alignment maps our offsets to image addresses; the image side splits each slot into def-use webs
(memlive.py).  For each name it prints its image slot/webs and the aligned instructions where one side is
memory-live and the other is not, so the first symbol whose memory range differs can be found."""
import re, sys, collections
import memlive

INS = re.compile(r'^  ([0-9a-f]{5})\t[0-9a-f ]+\t\s*(\w+)\t?\s*(.*)$')
REF = re.compile(r'(\$T\d+|_\w+\$\d*)\[ebp')
RMW = memlive.RMW


def parse_listing(path, proc_prefix='?base_build@@'):
    lines = open(path, encoding='latin-1').read().replace('\r', '').split('\n')
    s = next(i for i, l in enumerate(lines) if l.startswith(proc_prefix) and 'PROC' in l)
    e = next(i for i in range(s, len(lines)) if lines[i].startswith(proc_prefix) and 'ENDP' in lines[i])
    ins = []; labels = {}; tables = collections.defaultdict(list); cur_label = None; pending = []
    split_off = None
    for l in lines[s:e]:
        m = re.match(r'^  ([0-9a-f]{5})\t[0-9a-f ]+$', l)
        if m:
            split_off = m.group(1); continue
        m = re.match(r'^\t[0-9a-f ]+\t\s*(\w+)\t?\s*(.*)$', l)
        if m and split_off:
            l = '  %s\t00\t %s\t %s' % (split_off, m.group(1), m.group(2))
        split_off = None
        m = re.match(r'^(\$L[\w$]+):', l)
        if m:
            pending.append(m.group(1)); cur_label = m.group(1); continue
        m = INS.match(l)
        if not m:
            continue
        off, mn, op = int(m.group(1), 16), m.group(2), m.group(3).split(';')[0].strip()
        if mn == 'DD':
            tables[cur_label].append(op.strip()); continue
        if mn == 'DB':
            continue
        for p in pending:
            labels[p] = off
        pending = []
        ins.append([off, mn, op])
    offs = [i[0] for i in ins]
    nxt = {a: offs[k + 1] if k + 1 < len(offs) else None for k, a in enumerate(offs)}
    succ = {}
    for a, mn, op in ins:
        sx = []
        t = re.search(r'(\$L[\w$]+)', op)
        if mn == 'jmp':
            m = re.search(r'DWORD PTR (\$L[\w$]+)\[', op)
            if m:
                sx += [labels[x] for x in tables[m.group(1)]]
            elif t:
                sx.append(labels[t.group(1)])
        elif mn.startswith('j') and t:
            sx += [labels[t.group(1)], nxt[a]]
        elif mn.startswith('ret'):
            pass
        else:
            sx.append(nxt[a])
        succ[a] = [x for x in sx if x is not None]
    return ins, succ


def name_access(ins):
    acc = {}
    for a, mn, op in ins:
        first = op.split(',')[0]
        for m in REF.finditer(op):
            nm = m.group(1)
            dest = m.start() < len(first)
            if mn == 'mov' and dest:
                u, d = False, True
            elif mn in RMW and dest:
                u, d = True, True
            elif mn.startswith('set') or mn in ('fstp', 'fistp', 'pop'):
                u, d = False, True
            else:
                u, d = True, False
            pu, pd = acc.get(a, {}).get(nm, (False, False))
            acc.setdefault(a, {})[nm] = (pu or u, pd or d)
    return acc


def liveness(ins, succ, acc, key):
    addrs = [i[0] for i in ins]
    pred = collections.defaultdict(list)
    for a in addrs:
        for s in succ.get(a, ()):
            pred[s].append(a)
    lin = {a: False for a in addrs}
    work = list(reversed(addrs)); inq = set(addrs)
    while work:
        a = work.pop(); inq.discard(a)
        out = any(lin.get(s) for s in succ.get(a, ()))
        u, d = acc.get(a, {}).get(key, (False, False))
        v = u or (out and not d)
        if v != lin[a]:
            lin[a] = v
            for p in pred[a]:
                if p not in inq:
                    work.append(p); inq.add(p)
    return lin


def parse_fe(path):
    pairs = []
    for l in open(path):
        m = re.match(r'^(?:!!|  ) ([0-9a-f]+) .*\|\s*([0-9a-f]+) ', l)
        if m:
            pairs.append((int(m.group(1), 16), int(m.group(2), 16)))
    return pairs


def main():
    lst, fe, lo, hi = sys.argv[1], sys.argv[2], int(sys.argv[3], 16), int(sys.argv[4], 16)
    names = sys.argv[5:]
    ins, succ = parse_listing(lst)
    acc = name_access(ins)
    pairs = parse_fe(fe)
    o2i = {o: i for i, o in pairs}
    i2o = {i: o for i, o in pairs}
    iins, isucc = memlive.image_insns(lo, hi)
    slots = sorted({int(m.group(2), 0) * (1 if m.group(1) == '+' else -1)
                    for _, _, op in iins for m in memlive.SLOT.finditer(op)})
    iacc, ilive, _ = memlive.analyse(iins, isucc, slots)
    webcache = {}
    for nm in names:
        lin = liveness(ins, succ, acc, nm)
        refs = sorted(a for a in acc if nm in acc[a])
        # image slot(s) of the aligned refs
        cand = collections.Counter()
        for r in refs:
            ia = o2i.get(r)
            if ia is None:
                continue
            for sl in iacc.get(ia, {}):
                cand[sl] += 1
        print('== %s: %d refs, %d live; image slots %s' % (nm, len(refs), sum(lin.values()),
                                                         ', '.join('%d:%d' % kv for kv in cand.most_common(4))))
        if not cand:
            continue
        sl = cand.most_common(1)[0][0]
        if sl not in webcache:
            webcache[sl] = memlive.web_live(iins, isucc, iacc, ilive, sl)
        g, wl = webcache[sl]
        # webs touched by aligned refs
        mine = set()
        for r in refs:
            ia = o2i.get(r)
            if ia is None:
                continue
            for root, (ds, us) in g.items():
                if ia in ds or ia in us:
                    mine.add(root)
        ilv = set().union(*[wl[r] for r in mine]) if mine else set()
        olv = {o2i[a] for a, v in lin.items() if v and a in o2i}
        only_o = sorted(olv - ilv); only_i = sorted(ilv - olv)
        print('   webs %s; image-live %d, ours-live(aligned) %d; ours-only %d, image-only %d' % (
            ' '.join('%x' % r for r in sorted(mine)), len(ilv), len(olv), len(only_o), len(only_i)))
        for tag, xs in (('ours-only', only_o), ('image-only', only_i)):
            # runs of consecutive aligned image addresses
            iaddrs = [i[0] for i in iins]; pos = {a: k for k, a in enumerate(iaddrs)}
            runs = []
            for x in xs:
                if runs and pos[x] == pos[runs[-1][1]] + 1:
                    runs[-1][1] = x
                else:
                    runs.append([x, x])
            print('   %s runs: %s' % (tag, ' '.join('%x-%x' % (a, b) for a, b in runs[:12]) + (' ...' if len(runs) > 12 else '')))


if __name__ == '__main__' and sys.argv[1] != 'walk':
    main()


def frame_table(path, proc_prefix='?base_build@@'):
    lines = open(path, encoding='latin-1').read().replace('\r', '').split('\n')
    s = next(i for i, l in enumerate(lines) if l.startswith(proc_prefix) and 'PROC' in l)
    tab = {}
    k = s - 1
    while k > 0 and not lines[k].startswith('_TEXT\tSEGMENT') and not 'SEGMENT' in lines[k]:
        m = re.match(r'^(\S+) = (-?\d+)$', lines[k])
        if m:
            tab[m.group(1)] = int(m.group(2))
        k -= 1
    return tab


def to_slots(ins, tab):
    """rewrite listing operands into `[ebp - 0x..]` form; return (ins', names[addr][off] = set(names))"""
    names = collections.defaultdict(lambda: collections.defaultdict(set))
    out = []
    for a, mn, op in ins:
        def rep(m):
            nm, rest = m.group(1), m.group(2)
            if nm.endswith('+'):
                off = int(nm[:-1]); label = '@%d' % off
            else:
                off = tab.get(nm)
                label = nm
                if off is None:
                    return m.group(0)
            if rest:
                return '[ebp %s %#x%s]' % ('-' if off < 0 else '+', abs(off), rest)
            names[a][off].add(label)
            return '[ebp %s %#x]' % ('-' if off < 0 else '+', abs(off))
        op2 = re.sub(r'(-?\d+\+|\$T\d+|_\w+\$\d*)\[ebp([^\]]*)\]', rep, op)
        op2 = op2.replace('DWORD PTR', 'dword ptr').replace('WORD PTR', 'word ptr').replace('BYTE PTR', 'byte ptr')
        out.append([a, mn, op2])
    return out, names


def compare(lst, fe, lo, hi, oslots=None, islots=None, quiet=False):
    ins, succ = parse_listing(lst)
    tab = frame_table(lst)
    sins, names = to_slots(ins, tab)
    oslots_all = sorted({int(m.group(2), 0) * (1 if m.group(1) == '+' else -1)
                         for _, _, op in sins for m in memlive.SLOT.finditer(op)})
    oacc, olive, _ = memlive.analyse(sins, succ, oslots or oslots_all)
    pairs = parse_fe(fe)
    o2i = {o: i for i, o in pairs}
    iins, isucc = memlive.image_insns(lo, hi)
    islots_all = sorted({int(m.group(2), 0) * (1 if m.group(1) == '+' else -1)
                         for _, _, op in iins for m in memlive.SLOT.finditer(op)})
    iacc, ilive, _ = memlive.analyse(iins, isucc, islots or islots_all)
    return dict(ins=sins, succ=succ, names=names, oacc=oacc, olive=olive, o2i=o2i,
                iins=iins, isucc=isucc, iacc=iacc, ilive=ilive)


def webs_both(C, oslot, islot):
    og, ow = memlive.web_live(C['ins'], C['succ'], C['oacc'], C['olive'], oslot)
    ig, iw = memlive.web_live(C['iins'], C['isucc'], C['iacc'], C['ilive'], islot)
    return og, ow, ig, iw


def per_symbol(C, tab, walk, show=12):
    o2i = C['o2i']; aligned = set(o2i.values())
    iaddrs = [i[0] for i in C['iins']]; pos = {a: k for k, a in enumerate(iaddrs)}
    owc, iwc = {}, {}
    rows = []
    for nm in walk:
        off = tab.get(nm + '$')
        if off is None:
            continue
        if off not in owc:
            owc[off] = memlive.web_live(C['ins'], C['succ'], C['oacc'], C['olive'], off)
        og, ow = owc[off]
        lab = nm + '$'
        mine = [r for r, (ds, us) in og.items() if any(lab in C['names'][a].get(off, ()) for a in ds | us)]
        refs = sorted(set().union(*[og[r][0] | og[r][1] for r in mine])) if mine else []
        olv = {o2i[a] for a in set().union(*[ow[r] for r in mine]) if a in o2i} if mine else set()
        cand = collections.Counter(sl for r in refs if r in o2i for sl in C['iacc'].get(o2i[r], {}))
        if not cand:
            rows.append((nm, off, None, len(refs), 0, 0, '', '')); continue
        isl = cand.most_common(1)[0][0]
        if isl not in iwc:
            iwc[isl] = memlive.web_live(C['iins'], C['isucc'], C['iacc'], C['ilive'], isl)
        ig, iw = iwc[isl]
        imine = [r for r, (ds, us) in ig.items() if any(o2i.get(x) in ds | us for x in refs)]
        ilv = set().union(*[iw[r] for r in imine]) & aligned if imine else set()

        def runs(xs):
            rr = []
            for x in sorted(xs, key=pos.get):
                if rr and pos[x] <= pos[rr[-1][1]] + 3:
                    rr[-1][1] = x
                else:
                    rr.append([x, x])
            return rr
        oo, io = runs(olv - ilv), runs(ilv - olv)
        rows.append((nm, off, isl, len(refs), len(olv - ilv), len(ilv - olv),
                     ' '.join('%x-%x' % tuple(r) for r in oo[:show]), ' '.join('%x-%x' % tuple(r) for r in io[:show])))
    return rows


def run_walk(lst, fe, slotjson, lo=0x4f81a0, hi=0x4fffb8):
    import json
    d = json.load(open(slotjson))
    walk = [s['name'] for s in d['syms'] if s['kind'] != 5]
    tab = frame_table(lst)
    C = compare(lst, fe, lo, hi)
    for k, r in enumerate(per_symbol(C, tab, walk)):
        print('%3d %-12s ours %5s img %5s refs %3d  ours-only %4d image-only %4d' % ((k,) + r[:6]))
        if r[4] or r[5]:
            print('      ours-only  ' + r[6]); print('      image-only ' + r[7])
    return C


if __name__ == '__main__' and len(sys.argv) > 1 and sys.argv[1] == 'walk':
    run_walk(sys.argv[2], sys.argv[3], sys.argv[4])


def image_slot_report(C, islot, tab):
    """each image web of `islot`: its refs, the ours instruction/slot/name each aligned ref maps to"""
    i2o = {i: o for o, i in C['o2i'].items()}
    ig, iw = memlive.web_live(C['iins'], C['isucc'], C['iacc'], C['ilive'], islot)
    inv = collections.defaultdict(list)
    for k, v in tab.items():
        inv[v].append(k)
    for r, (ds, us) in sorted(ig.items()):
        tags = collections.Counter()
        for a in sorted(ds | us):
            o = i2o.get(a)
            if o is None:
                tags['unaligned'] += 1; continue
            offs = C['oacc'].get(o, {})
            if not offs:
                tags['ours-reg'] += 1; continue
            for off in offs:
                nm = ','.join(sorted(C['names'][o].get(off, ()))) or '?'
                tags['%d %s' % (off, nm)] += 1
        live = iw[r]
        print('  web %x defs %d uses %d live %d (%s..%s): %s' % (
            r, len(ds), len(us), len(live), '%x' % min(live) if live else '-', '%x' % max(live) if live else '-',
            '; '.join('%s x%d' % kv for kv in tags.most_common())))


def sym_ranges(ins, succ, acc, live, names_at, slot_names):
    """per symbol label: (live-in set, live-out-at-defs set) on one side.  slot_names: {slot: [label,...]}.
    Webs without a label become '<slot>@<root>'."""
    out = {}
    for sl in sorted({s for a in acc for s in acc[a]}):
        g, wl = memlive.web_live(ins, succ, acc, live, sl)
        for r, (ds, us) in g.items():
            labs = collections.Counter(l for a in ds | us for l in names_at(a, sl))
            lab = labs.most_common(1)[0][0] if labs else '%d@%x' % (sl, r)
            lv = wl[r]
            dl = set()
            for d in ds:
                for s in succ.get(d, ()):
                    if s in lv:
                        dl.add(d)
            e = out.setdefault(lab, [set(), set(), set()])
            e[0] |= lv; e[1] |= ds; e[2] |= dl
    return out


def interferes(a, b, succ):
    la, da, _ = a; lb, db, _ = b
    if la & lb:
        return True
    for d in da:
        if any(s in lb for s in succ.get(d, ())):
            return True
    for d in db:
        if any(s in la for s in succ.get(d, ())):
            return True
    return False
