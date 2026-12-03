#!/usr/bin/env python3
"""macstruct.py [unit ...] [--census TSV] [--addr A[,A]] [--out TXT] [--json J] [--show ADDR]

Mac-twin structure comparison (w2b r48, 2026-12-03). For every open function (the census TSV:
address, symbol, file, fe_rows, rung, ...; or `--addr`), the Mac twin (CodeWarrior, PowerPC,
`.opensmacx/witness/mac/acx/Alien Crossfire`, read with maccalldiff's readers) is set against
three x86 views: the pinned image, our unit as built (/Ob2) and our unit at /Od /Ob0 with every
helper the Mac twin does not call expanded into its callees (maccalldiff.expand; "src", the calls
our source spells: /Od keeps VC6 from cross-jumping our own arms). CodeWarrior neither cross-jumps tails nor reorders calls, so its call sequence and
branch structure read close to the source; VC6 cross-jumps identical arm tails, so an arm the
source writes twice shows once in the image. Lead kinds, most concrete first:

  DUP       the Mac has a run of calls twice, as two arms (a conditional branch into the second copy
            and an unconditional `b` from the end of the first copy past the second), where our source
            calls the run once. With `img=1` the image also has the run once (VC6 cross-jumped the
            arms): write both arms (draw_status's elevation label, battle_report's three arms).
  ORDER     two calls the image and ours (as built) issue in a different order; `=mac` when the Mac
            order agrees with the image (then it is a source order, not a scheduling or layout fact).
  LOOP-IV   an image loop whose latch differs in kind from ours (count up to a constant, count down
            to zero, compare against a register/memory bound, compare against a relocated address =
            a pointer induction variable). The Mac loop with the same calls is printed with its
            induction register's step and bound: it usually names the original's counter.
  LOOP-N    the image and ours have a different number of natural loops (back edges to a dominating
            header, as rungs counts them; an out-of-line arm jumping back to its join is not one); the
            Mac count is shown.
  RECOMP    the Mac calls a function more often than our source does (outside DUP runs): a value the
            original recomputes where ours reuses a local. `+` when the image also calls it more
            often than ours does.

Score: DUP 10 (+4 with img=1), ORDER=mac 8, ORDER 3, LOOP-IV 6 (+2 with a Mac IV), LOOP-N 4,
RECOMP+ 5, RECOMP 2; functions are ranked by their best lead, then the total. Limits: only calls
anchor the alignment (runtime calls the Mac links statically are invisible on its side, and
non-call recomputations are not seen); the Mac twin is the 2003 source and the image decides.

Lanes: FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1 (one compile as built and one /Od compile per unit)."""
import argparse, bisect, collections, difflib, json, os, re, struct, sys
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
T = os.path.dirname(H)
sys.path.insert(0, T)
sys.path.insert(0, H)
import fe  # noqa: E402
import callees  # noqa: E402
import maccalldiff as MD  # noqa: E402
from witness.pef import Pef, demangle  # noqa: E402
from witness import w1  # noqa: E402
from witness.w1 import msvc_name, norm  # noqa: E402

R = fe.R
CENSUS = os.path.join(fe.MAIN, '.opensmacx/work/census/census.tsv')
_PPC = None
_COND = {'beq', 'bne', 'blt', 'ble', 'bgt', 'bge', 'bso', 'bns', 'bdnz', 'bdz', 'bc', 'bnl', 'bng'}


def ppc():
    global _PPC
    if _PPC is None:
        import capstone
        _PPC = capstone.Cs(capstone.CS_ARCH_PPC, capstone.CS_MODE_32 | capstone.CS_MODE_BIG_ENDIAN)
    return _PPC


# ---------------------------------------------------------------- natural loops
def dominating_edges(flow, entry):
    """flow: [(addr, next_addr, targets, falls_through, kind)] in address order, kind 'jmp' for an
    unconditional direct jump, 'jt' for an indirect one (jump table). -> set of (src_addr, target)
    back edges, counted as rungs.loopset does: the target block dominates the source block, or the
    loop is entered by a `jmp` to its test from at most two blocks above the body (so the body
    head does not dominate the latch). A backward jump from an out-of-line arm to its join is not
    a loop; jump-table targets are successors of the table's block."""
    if not flow:
        return set()
    addrs = [f[0] for f in flow]
    inside = set(addrs)
    leaders = {entry}
    for a, nx, ts, ft, kd in flow:
        for t in ts:
            if t in inside:
                leaders.add(t)
        if ts or not ft or kd:
            leaders.add(nx)
    starts = sorted(x for x in leaders if x in inside)
    bid = {a: max(bisect.bisect_right(starts, a) - 1, 0) for a in addrs}
    nb = len(starts)
    succ = [set() for _ in range(nb)]
    jt = set()
    jmps = []
    for k, (a, nx, ts, ft, kd) in enumerate(flow):
        if not (k + 1 == len(flow) or flow[k + 1][0] in leaders):
            continue
        x = bid[a]
        for t in ts:
            if t in bid:
                succ[x].add(bid[t])
                if kd == 'jmp' and bid[t] > x + 1:
                    jmps.append((x, bid[t]))
        if ft and nx in bid:
            succ[x].add(bid[nx])
        if kd == 'jt':
            jt.add(x)
    e = bid.get(entry, 0)
    has = set(y for v in succ for y in v)
    orphans = [y for y in range(nb) if y != e and y not in has]
    for x in jt:
        succ[x].update(orphans)
    pred = [set() for _ in range(nb)]
    for x in range(nb):
        for y in succ[x]:
            pred[y].add(x)
    full = set(range(nb))
    dom = [set(full) for _ in range(nb)]
    dom[e] = {e}
    changed = True
    while changed:
        changed = False
        for x in range(nb):
            if x == e:
                continue
            ps = [dom[q] for q in pred[x]]
            nd = (set.intersection(*ps) if ps else set()) | {x}
            if nd != dom[x]:
                dom[x] = nd
                changed = True
    mid = lambda j, i: any(q < j < t <= i and q >= j - 2 for q, t in jmps)
    out = set()
    for a, nx, ts, ft, kd in flow:
        if kd == 'jt':
            continue
        for t in ts:
            if t in bid and t <= a and (bid[t] in dom[bid[a]] or mid(bid[t], bid[a])):
                out.add((a, t))
    return out


# ---------------------------------------------------------------- Mac side
def mac_insns(mac, tw):
    return list(ppc().disasm(bytes(mac.code[tw[0]:tw[0] + tw[1]]), tw[0]))


def mac_branches(ins):
    """[(pc, target, conditional)] of the twin's local branches (no bl/blr/bctr)"""
    out = []
    for i in ins:
        m = i.mnemonic.rstrip('+-')
        if not m.startswith('b') or m in ('bl', 'bla') or m.endswith(('lr', 'ctr', 'lrl', 'ctrl')) \
                or (m.endswith('l') and m[:-1] in _COND):
            continue
        ops = i.op_str.split(',')
        try:
            t = int(ops[-1].strip(), 16)
        except ValueError:
            continue
        out.append((i.address, t, m != 'b'))
    return out


def mac_loops(ins, mc):
    """[(head, latch, calls, iv)] from back edges; iv = 'rN step K bound B' when the latch compares
    an `addi rN,rN,K` register"""
    out = []
    byaddr = {i.address: i for i in ins}
    mbr = mac_branches(ins)
    bt = {}
    for pc, t, c in mbr:
        bt[pc] = (t, c)
    flow = []
    for i in ins:
        m = i.mnemonic.rstrip('+-')
        if i.address in bt:
            t, c = bt[i.address]
            flow.append((i.address, i.address + 4, [t], c, '' if c else 'jmp'))
        else:
            flow.append((i.address, i.address + 4, [], m not in ('blr', 'bctr'), 'jt' if m == 'bctr' else ''))
    nat = dominating_edges(flow, ins[0].address) if ins else set()
    for pc, t, _ in mbr:
        if t >= pc or (pc, t) not in nat:
            continue
        calls = [n for p, n in mc if t <= p <= pc]
        iv = ''
        cmp = None
        for back in range(1, 6):
            i = byaddr.get(pc - 4 * back)
            if i is not None and i.mnemonic.startswith('cmp'):
                cmp = i
                break
        if cmp is not None:
            ops = [o.strip() for o in cmp.op_str.split(',')]
            regs = [o for o in ops if re.fullmatch(r'r\d+', o)]
            reg = regs[0] if regs else None
            bound = ops[-1]
            step = None
            others = []
            for a in range(t, pc + 4, 4):
                i = byaddr.get(a)
                if i is not None and i.mnemonic == 'addi':
                    o = [x.strip() for x in i.op_str.split(',')]
                    if len(o) == 3 and o[0] == o[1]:
                        if o[0] == reg:
                            step = o[2]
                        else:
                            others.append('%s+=%s' % (o[0], o[2]))
            if reg:
                iv = '%s step %s %s %s' % (reg, step or '?', cmp.mnemonic, bound)
                if others:
                    iv += ' (also ' + ' '.join(others[:3]) + ')'
        out.append(dict(head=t, latch=pc, calls=calls, iv=iv))
    return out


def dup_runs(mc, src, mbr, ins):
    """if/else pairs in the Mac twin whose two arms make the same calls (a conditional branch into
    the else arm, an unconditional `b` from the end of the then arm past it) where our source does
    not spell the run twice in a row. Arms are compared by `bl` target, so two overloads of one
    name (Texture::draw_trans 0x26E4B0 / 0x26CE4C) are not a duplicate."""
    out = []
    blt = {}
    for i in ins:
        if i.mnemonic == 'bl':
            try:
                blt[i.address] = int(i.op_str.split(',')[-1].strip(), 16)
            except ValueError:
                pass
    conds = [(p, t) for p, t, c in mbr if c]
    amap = {}
    sm = difflib.SequenceMatcher(None, [x for _, x in mc], src, autojunk=False)
    for b in sm.get_matching_blocks():
        for q in range(b.size):
            amap[b.a + q] = b.b + q
    for p, j, cond in mbr:
        if cond or j <= p:
            continue
        e = p + 4
        heads = [cp for cp, ct in conds if ct == e and cp < p]
        if not heads:
            continue
        c0 = max(heads)
        arm1 = [n for a, n in mc if c0 < a < p]
        arm2 = [n for a, n in mc if e <= a < j]
        if not arm1 or arm1 != arm2:
            continue
        if [blt.get(a) for a, n in mc if c0 < a < p] != [blt.get(a) for a, n in mc if e <= a < j]:
            continue
        k = len(arm1)
        # our source between the aligned calls just outside the pair: does it spell the run twice?
        before = [q for q, (a, _) in enumerate(mc) if a <= c0]
        after = [q for q, (a, _) in enumerate(mc) if a >= j]
        lo_s = max((amap[q] for q in before if q in amap), default=-1)
        hi_s = min((amap[q] for q in after if q in amap), default=len(src))
        win = src[lo_s + 1:hi_s]
        if sum(1 for q in range(len(win)) if win[q:q + k] == arm1) >= 2:
            continue
        first = min(a for a, n in mc if c0 < a < p)
        second = min(a for a, n in mc if e <= a < j)
        out.append(dict(run=arm1, mac_pc='0x%X' % first, second='0x%X' % second, arms=True))
    return out


# ---------------------------------------------------------------- x86 side
def x86_view(ins, lo, hi, callname, relocated=None):
    """calls [(addr, name)] and loops [(head, latch, calls, kind)] of one x86 body"""
    calls = []
    for i in ins:
        if i.mnemonic == 'call':
            n = callname(i)
            if n:
                calls.append((i.address, n))
    loops = []
    flow = []
    for i in ins:
        m = i.mnemonic
        t = None
        if m.startswith('j') and not (m == 'jmp' and i.bytes[0] == 0xFF):
            try:
                t = int(i.op_str, 16)
            except ValueError:
                t = None
        stop = m in ('ret', 'retn', 'jmp')
        kd = ('jmp' if t is not None else 'jt') if m == 'jmp' else ''
        flow.append((i.address, i.address + i.size, [t] if t is not None else [], not stop, kd))
    nat = dominating_edges(flow, ins[0].address) if ins else set()
    for k, i in enumerate(ins):
        if not i.mnemonic.startswith('j') or i.mnemonic == 'jmp' and i.bytes[0] == 0xFF:
            continue
        try:
            t = int(i.op_str, 16)
        except ValueError:
            continue
        if not lo <= t < i.address or (i.address, t) not in nat:
            continue
        kind = 'other'
        prev = ins[k - 1] if k else None
        if prev is not None:
            if prev.mnemonic in ('dec', 'sub') and i.mnemonic in ('jne', 'jg', 'jge', 'jns'):
                kind = 'down'
            elif prev.mnemonic == 'cmp':
                op = prev.op_str.split(', ')[-1]
                if re.fullmatch(r'-?0x[0-9a-f]+|-?\d+', op):
                    v = int(op, 16) if 'x' in op else int(op)
                    rel = relocated(prev) if relocated else v >= 0x400000
                    kind = 'ptr' if rel else 'const'
                elif op.startswith('dword ptr') or op.startswith('word') or op.startswith('byte'):
                    kind = 'mem'
                else:
                    kind = 'reg'
            elif prev.mnemonic == 'test':
                kind = 'test'
        loops.append(dict(head=t, latch=i.address, kind=kind,
                          calls=[n for a, n in calls if t <= a <= i.address]))
    # a reload-only header just above the loop's real header is that loop (rungs.loopset, +r)
    last = {}
    for l_ in loops:
        last[l_['head']] = max(last.get(l_['head'], 0), l_['latch'])
    movs = ('mov', 'lea', 'movsx', 'movzx', 'xor')
    for h in sorted(last):
        nxt = [g for g in last if h < g <= last[h]]
        if not nxt:
            continue
        g = min(nxt)
        if all(i.mnemonic in movs for i in ins if h <= i.address < g):
            for l_ in loops:
                if l_['head'] == h:
                    l_['head'] = g
            last[g] = max(last[g], last.pop(h))
    return calls, loops


def image_view(lo, hi):
    a2s, imp = callees.addr2sym(), callees.iat()
    ins = list(fe.md.disasm(fe.imgbytes(lo, hi), lo))

    def name(i):
        b = i.bytes
        if b[0] == 0xE8:
            t = int(i.op_str, 16)
            return None if lo <= t < hi else MD.nm(a2s.get(t, 'sub_%x' % t))
        if b[0] == 0xFF and b[1] == 0x15:
            slot = struct.unpack_from('<I', b, 2)[0]
            return MD.nm(imp.get(slot, a2s.get(slot, 'iat_%x' % slot)))
        return None
    return x86_view(ins, lo, hi, name)


def ours_view(c, sym):
    s = c.function(sym)
    sec = c.sections[s.section - 1]
    rm = {r[0]: r for r in sec.relocations}
    body = fe.dis(sec.data, 0, sec.relocations, selfsec=s.section, syms=c.symbols)
    end = body[-1][0] + body[-1][2] if body else len(sec.data)
    ins = list(fe.md.disasm(sec.data[:end], 0))

    def name(i):
        b = i.bytes
        at = i.address + (1 if b[0] == 0xE8 else 2)
        if at in rm and (b[0] == 0xE8 or (b[0] == 0xFF and b[1] == 0x15)):
            sy = c.symbols.get(rm[at][1])
            if sy and sy.name == sym:
                return None
            return MD.nm(callees.shared_name(callees.norm_ours(sy.name))) if sy else None
        return None
    def relocated(i):
        return (i.address + i.size - 4) in rm   # the immediate itself is relocated
    return x86_view(ins, 0, end, name, relocated)


def order_leads(iseq, oseq, mseq):
    """pairs (a, b): the image issues a before b where ours issues b before a"""
    A = [x for _, x in iseq]
    B = [x for _, x in oseq]
    out = []
    sm = difflib.SequenceMatcher(None, A, B, autojunk=False)
    ops = sm.get_opcodes()
    for t, i1, i2, j1, j2 in ops:
        if t == 'replace' and collections.Counter(A[i1:i2]) == collections.Counter(B[j1:j2]):
            out.append((A[i1:i2], B[j1:j2], iseq[i1][0]))
    dels = [(i1, A[i1:i2]) for t, i1, i2, j1, j2 in ops if t == 'delete']
    ins_ = [(j1, B[j1:j2]) for t, i1, i2, j1, j2 in ops if t == 'insert']
    for i1, run in dels:
        for j1, run2 in ins_:
            if run == run2 and abs(i1 - j1) <= 8:
                out.append((run, run2, iseq[i1][0]))
    res = []
    M = [x for _, x in mseq]
    for img_run, our_run, at in out:
        names = list(dict.fromkeys(img_run))
        if len(names) < 2 and len(img_run) < 2:
            continue   # a single call moved: a block-layout fact, not an order one
        mac_order = [n for n in M if n in names]
        agree = None
        if len(names) >= 2 and all(n in M for n in names):
            # Mac relative order of the first occurrences
            firsts = sorted(names, key=M.index)
            agree = firsts == names[:len(firsts)]
        elif len(names) == 1:
            agree = None
        res.append(dict(image=img_run, ours=our_run, at='0x%X' % at, mac=agree, mac_seq=mac_order[:6]))
    return res


def match_loops(il, ol):
    """pair image loops with ours by call multiset, then by order"""
    used = set()
    pairs = []
    for k, a in enumerate(il):
        best, bj = -1, None
        for j, b in enumerate(ol):
            if j in used:
                continue
            sc = sum((collections.Counter(a['calls']) & collections.Counter(b['calls'])).values()) * 4 \
                - abs(len(a['calls']) - len(b['calls'])) - abs(j - k)
            if sc > best:
                best, bj = sc, j
        if bj is not None:
            used.add(bj)
            pairs.append((a, ol[bj]))
    return pairs


# ---------------------------------------------------------------- driver
def compile_od(unit, pfx):
    """our unit at /Od /Ob0: no cross-jumping, no CSE and no inline expansion, so its call order and
    counts are the calls the source spells (witness.w1.compile_ob0 keeps /Og, which merges arms)"""
    import subprocess
    cmd = fe.compile_cmd(unit)
    if not cmd:
        return None, 'unit not in compile_commands'
    scr = os.path.join(fe.SCR, 'macstruct')
    os.makedirs(scr, exist_ok=True)
    obj = os.path.join(scr, re.sub(r'[^a-z0-9]', '_', unit.lower()) + '.obj')
    out = []
    for t in cmd:
        if t.startswith('/Fo'):
            t = '/Fo' + obj
        elif t.startswith('/Fd') or t.startswith('--repro-root') or t == '/W4' or t in ('/Og', '/Ot', '/Ox', '/O1', '/O2', '/Oi'):
            continue
        elif t.startswith('/Ob'):
            t = '/Ob0'
        out.append(t)
    out.insert(1, '/Od')
    env = dict(os.environ, VC6_PREFIX=f'{fe.MAIN}/.opensmacx/wine/worker-{pfx}')
    if os.path.exists(obj):
        os.remove(obj)
    p = subprocess.run(out, cwd=scr, env=env, capture_output=True, text=True, stdin=subprocess.DEVNULL)
    if not os.path.exists(obj):
        return None, (p.stdout + p.stderr)[-800:]
    return fe.Coff(open(obj, 'rb').read()), None


def census_rows(path):
    rows = []
    for ln in open(path, encoding='latin-1').read().splitlines()[1:]:
        f = ln.split('\t')
        if len(f) < 5:
            continue
        rows.append(dict(addr=f[0], sym=f[1], unit=f[2], rows=int(f[3]) if f[3].isdigit() else None,
                         rung=f[4]))
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('units', nargs='*')
    ap.add_argument('--census', default=CENSUS)
    ap.add_argument('--addr')
    ap.add_argument('--out')
    ap.add_argument('--json')
    ap.add_argument('--mac', default=MD.MAC)
    ap.add_argument('--show')
    a = ap.parse_args()

    mac = Pef(a.mac)
    mac_by = collections.defaultdict(list)
    for f in mac.functions:
        mac_by[norm(demangle(f[2]))].append(f)
    texts, where = MD.sources()
    mac_names = set(mac_by)

    want = {int(x, 16) for x in (a.addr or a.show or '').split(',') if x}
    rows = census_rows(a.census)
    have = {int(r['addr'], 16) for r in rows}
    for ad in want - have:
        f = where.get(ad)
        if f:
            rows.append(dict(addr='0x%08X' % ad, sym='', unit=os.path.relpath(f, R), rows=None, rung=''))
    work = collections.defaultdict(list)
    for r in rows:
        ad = int(r['addr'], 16)
        if want and ad not in want:
            continue
        if a.units and r['unit'] not in a.units and os.path.basename(r['unit']) not in a.units:
            continue
        work[r['unit']].append(r)
    units = sorted(work)
    jobs = int(os.environ.get('FE_JOBS', '5'))
    base = int(fe.PFX)

    def do_unit(unit, pfx):
        c, e1 = fe.compile_unit(unit, R + '/' + unit, pfx)
        c0, e0 = compile_od(unit, pfx)
        if c0 is None:   # one retry: a transient wine failure must not drop the unit silently
            c0, e0 = compile_od(unit, pfx)
        if c is None:
            c, e1 = fe.compile_unit(unit, R + '/' + unit, pfx)
        for tag, x, e in (('as built', c, e1), ('/Od', c0, e0)):
            if x is None:
                print('macstruct: %s: %s compile failed: %s' % (unit, tag, (e or '')[-300:]), file=sys.stderr)
        out = []
        for r in work[unit]:
            ad = int(r['addr'], 16)
            f = where.get(ad)
            idn = f and fe.ident(texts[f], ad)
            if not idn:
                continue
            sym, lo, hi = idn
            twins = mac_by.get(norm(msvc_name(sym)))
            if not twins or c0 is None:
                continue
            direct = w1._raw_calls(c0, sym)
            if direct is None:
                print('macstruct: %s %s: no /Od body for %s' % (unit, r['addr'], sym), file=sys.stderr)
                continue
            best = None
            for tw in twins:
                mc = [(pc, norm(x)) for pc, x in MD.mac_calls_pc(mac, tw)]
                sc = sum((collections.Counter(x for _, x in mc) & collections.Counter(MD.nm(x) for x in direct)).values())
                if best is None or sc > best[0]:
                    best = (sc, tw, mc)
            _, tw, mc = best
            M = collections.Counter(x for _, x in mc)
            src = MD.expand(c0, sym, set(M), 4)
            S = collections.Counter(src)
            # the Mac twin links the C runtime statically and names none of it: align only on
            # callees that exist as Mac functions
            src_m = [x for x in src if x in M or x in mac_names]
            ins = mac_insns(mac, tw)
            mbr = mac_branches(ins)
            mloops = mac_loops(ins, mc)
            iseq, iloops = image_view(lo, hi)
            oseq, oloops = ([], [])
            if c is not None:
                try:
                    oseq, oloops = ours_view(c, sym)
                except Exception:
                    pass
            I = collections.Counter(x for _, x in iseq)
            O = collections.Counter(x for _, x in oseq)
            leads = []
            dupnames = collections.Counter()
            for d in dup_runs(mc, src_m, mbr, ins):
                n0 = d['run'][0]
                if not all(S[x] < M[x] for x in set(d['run'])):
                    continue   # our source already spells as many of these calls as the Mac twin
                img1 = all(I[n] <= O[n] for n in set(d['run'])) and bool(O)
                sc = (10 if d['arms'] else 5) + (4 if img1 and d['arms'] else 0)
                for n in d['run']:
                    dupnames[n] += 1
                leads.append(dict(kind='DUP', score=sc, text='%s mac %s/%s%s%s' % (
                    '+'.join(x[:24] for x in d['run'][:4]), d['mac_pc'], d['second'],
                    ' arms' if d['arms'] else '', ' img=1' if img1 else ''), callee=n0))
            if c is not None and oseq:
                for o in order_leads(iseq, oseq, mc):
                    sc = 8 if o['mac'] else 3
                    leads.append(dict(kind='ORDER' + ('=mac' if o['mac'] else ''), score=sc,
                                      text='image %s | ours %s at %s' % (
                                          ','.join(x[:20] for x in o['image'][:4]),
                                          ','.join(x[:20] for x in o['ours'][:4]), o['at'])))
                nh = lambda ls: len(set(l_['head'] for l_ in ls))   # loops = distinct headers, as rungs
                if nh(iloops) != nh(oloops):
                    leads.append(dict(kind='LOOP-N', score=4, text='image %d ours %d mac %d' % (
                        nh(iloops), nh(oloops), nh(mloops))))
                known = {'const', 'down', 'ptr', 'reg', 'mem'}
                for il, ol in match_loops(iloops, oloops):
                    if il['kind'] != ol['kind'] and il['kind'] in known and ol['kind'] in known:
                        ml = None
                        for m in mloops:
                            if collections.Counter(m['calls']) == collections.Counter(il['calls']):
                                ml = m
                                break
                        leads.append(dict(kind='LOOP-IV', score=6 + (2 if ml and ml['iv'] else 0),
                                          text='image 0x%X %s | ours %s | mac %s' % (
                                              il['latch'], il['kind'], ol['kind'],
                                              (ml['iv'] or 'loop 0x%X' % ml['latch']) if ml else '-')))
            for k in sorted(set(M) | set(S)):
                extra = M[k] - S[k] - dupnames[k]
                if extra > 0 and (k in S or k in I):
                    plus = I[k] > O[k]
                    leads.append(dict(kind='RECOMP' + ('+' if plus else ''), score=5 if plus else 2,
                                      text='%s mac %d src %d img %d ours %d' % (k[:40], M[k], S[k], I[k], O[k])))
            if not leads:
                continue
            leads.sort(key=lambda l: -l['score'])
            out.append(dict(unit=unit, addr='0x%08X' % ad, sym=sym, rows=r.get('rows'), rung=r.get('rung'),
                            mac=tw[2], mac_off='0x%X' % tw[0], best=leads[0]['score'],
                            total=sum(l['score'] for l in leads), leads=leads,
                            loops=dict(image=len(set(l_['head'] for l_ in iloops)), ours=len(set(l_['head'] for l_ in oloops)), mac=len(set(l_['head'] for l_ in mloops)))))
            if a.show:
                print('== %s %s mac %s @0x%X' % (out[-1]['addr'], sym, tw[2], tw[0]))
                for m in mloops:
                    print('   mac loop 0x%X-0x%X %s calls %s' % (m['head'], m['latch'], m['iv'], ','.join(m['calls'][:6])))
                for l_ in iloops:
                    print('   img loop 0x%X-0x%X %s calls %s' % (l_['head'], l_['latch'], l_['kind'], ','.join(l_['calls'][:6])))
                for l_ in oloops:
                    print('   our loop 0x%X-0x%X %s calls %s' % (l_['head'], l_['latch'], l_['kind'], ','.join(l_['calls'][:6])))
        return out

    def lane(i):
        res = []
        for k in range(i, len(units), jobs):
            try:
                res += do_unit(units[k], base + i)
            except Exception as e:  # one unit's failure must not lose the run
                print('macstruct: %s: %s' % (units[k], e), file=sys.stderr)
        return res

    if units:
        fe.compile_cmd(units[0])   # fill fe's compile database once: its lazy load is not thread safe
        callees.addr2sym(), callees.iat()
    report = []
    with ThreadPoolExecutor(jobs) as ex:
        for o in ex.map(lane, range(min(jobs, max(1, len(units))))):
            report += o
    report.sort(key=lambda r: (-r['best'], -r['total'], r['rows'] or 0))
    if a.json:
        json.dump(report, open(a.json, 'w'), indent=1)
    lines = []
    for r in report:
        lines.append('%3d %3d %s %-44s rows %-5s %-12s %s' % (
            r['best'], r['total'], r['addr'], msvc_name(r['sym'])[:44], r['rows'], r['rung'], r['unit']))
        for l in r['leads']:
            lines.append('        %-10s %2d  %s' % (l['kind'], l['score'], l['text']))
    lines.append('MACSTRUCT: %d functions with leads' % len(report))
    text = '\n'.join(lines) + '\n'
    if a.out:
        open(a.out, 'w').write(text)
    sys.stdout.write(text)


if __name__ == '__main__':
    main()
