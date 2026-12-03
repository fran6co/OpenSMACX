#!/usr/bin/env python3
"""availtrace.py: why each register is missing from a served piece's available set (w4 r88).

  uv run python availtrace.py SCRATCH UNIT ADDR [--src ALT.cpp] [--piece RE] [--all] [--json OUT] [--keep]
  uv run python availtrace.py --log LOG UNIT ADDR ...      re-read a kept log
  --line-offset N   print source lines as traced line + N (world_rivers 2851, control_turn 4279 in r88's tree)

One compile of UNIT through the traced back end (../vc6trace, lane VC6TRACE_LANE), hooks active only for the
function at ADDR. Besides tracecorpus's hooks it logs every operation of the C2 bit-set helpers while the
function is compiled, and a context record at each site of the allocator that changes an available set:

  helpers      0x107018fc add, 0x107023f9 remove, 0x10702b18 subtract, 0x10702b67 intersect, 0x10702ac8 copy
               (ecx = the set changed, edx = element or other set, [esp] = the call site)
  weight pass  0x1431d, walking each block backwards:
               aB 0x143bc  block start: busy = copy of the block's live-out register set (+0x24)
               aH 0x14753  an operand that is a piece decided in an earlier pass: its register joins busy and is
                           removed from every live candidate (0x14790, or 0x14834 sparing the copy partner)
               aF 0x14b95  an operand that is a physical register (a fixed-register tuple): removed from every live
                           candidate (0x149b8, or 0x149f6 sparing the copy partner); joins busy (0x149de)
               aK 0x14a09  an operand that is a register set (opcode 0xa, a call's clobbers): subtracted (0x14a11)
               aL 0x148e2  a candidate becomes live: busy is subtracted from its set (0x148ec)
  insert trim  0x158c6     byte use (intersect {eax ecx edx ebx}), frame pointer (remove ebp), flag6
  commit       aC 0x16a0d  the served piece's register removed from each conflicting piece (0x16a14)

Every set is followed through those operations with, per register, why it is absent (or present, for the
busy and live-out sets, so a subtraction can name what put the register there). For each served piece the
registers of its class missing from the available set it was scored with get a cause:

  holder  <piece> (pass N) [at line L, opcode X]   commit, or a decided piece's operand, or via busy / live-out
  fixed   opcode X, block B, line L                a physical register operand or a register-set operand
  trim    byte | frame | flag6                    0x158c6
  ?       nothing logged removed it                 (calibration failure: report the call site)

Lines are the tuple's line field + 1 (absolute or function-relative as the unit traces; see deltasearch.line_offset)."""
import sys, os, re, json, argparse, collections, subprocess
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import tracecorpus as TC
VT = TC.VT

TUP = '[esp+14] [[esp+14]+4] [[esp+14]+10] [[esp+28]+6c]'
SETV = '[[ecx]] [[ecx]+8]'
OTHV = '[[edx]] [[edx]+8]'
MINE = [
    ('gA', 0x018fc, '-', 'ecx edx [esp]'),
    ('gD', 0x023f9, '-', 'ecx edx [esp] ' + SETV),
    ('gS', 0x02b18, '-', 'ecx edx [esp] ' + SETV + ' ' + OTHV),
    ('gI', 0x02b67, '-', 'ecx edx [esp] ' + SETV + ' ' + OTHV),
    ('gC', 0x02ac8, '-', 'ecx edx [esp] ' + SETV + ' ' + OTHV),
    ('aB', 0x143bc, '-', '[esp+28] [[esp+28]+6c] [ebp+24] [esp+20]'),
    ('aH', 0x14753, '-', 'esi ebp [ebp+1c] ' + TUP),
    ('aF', 0x14b95, '-', 'esi [esi+1c] ' + TUP),
    ('aK', 0x14a09, '-', 'edx [edx+14] ' + TUP),
    ('aL', 0x148e2, '-', 'esi [esi+20] ' + TUP),
    ('aT', 0x158c6, '-', 'ecx [ecx+20] [ecx+4]'),
    ('aC', 0x16a0d, '-', 'esi ebx [esp+24] [esi+20]'),
    # range analysis 0x159af: the tuple being walked, and the byte-register pressure test at a tuple (0x164b6: the
    # count reached 3; 0x1653a: the tuple is flagged +0x12 & 2). Counters: total, busy at block start minus esi/edi/ebp
    # ([esp+1c]), [esp+38], byte needs [esp+24], [esp+34]; the physical registers live there ([esp+3c])
    ('aR', 0x161e1, '-', 'ebp [ebp+4] [ebp+10] [[esp+48]+6c] [esp+30] [[esp+70]+24]'),
    ('aP', 0x164b6, '-', '[esp+2c] [[esp+2c]+4] [[esp+2c]+10] [[esp+48]+6c] [esp+58] [esp+1c] [esp+38] [esp+24] [esp+34] [[[esp+3c]]] [[[esp+3c]]+8] [esp+30]'),
    ('aQ', 0x1653a, '-', '[esp+2c] [[esp+2c]+4] [[esp+2c]+10] [[esp+48]+6c] [esp+58] [esp+1c] [esp+38] [esp+24] [esp+34] [[[esp+3c]]] [[[esp+3c]]+8] [esp+30]'),
    # what makes up the count: byte-sized candidates live ([esp+38]: + at a definition, - at the last use), byte
    # registers defined at the tuple ([esp+34]) and byte registers used / freed at it ([esp+24])
    # the end-of-tuple decision 0x16151: demand = [esp+64] + max([esp+14], [esp+28]) against the register count
    # [esp+90] (equal: the split path 0x1630b), then the gate [esp+50] (the piece is live) and [esp+54] + [esp+38]
    # (byte-sized values present), then count = [esp+58] + max([esp+24], [esp+34]) == 3 -> the cut
    ('aG', 0x16151, '-', '[esp+30] [esp+2c] [[esp+2c]+4] [[esp+2c]+10] [[esp+48]+6c] [esp+14] [esp+28] [esp+64] [esp+90] '
                         '[esp+24] [esp+34] [esp+58] [esp+38] [esp+54] [esp+50] [esp+1c]'),
    ('bD', 0x15ea9, '-', 'esi'), ('bU', 0x15aef, '-', 'esi'), ('bE', 0x160b2, '-', 'esi'), ('bR', 0x1613e, '-', 'esi'),
    ('bu1', 0x15cb3, '-', 'esi'), ('bu2', 0x15d27, '-', 'edi'), ('bu3', 0x15e5a, '-', 'esi'), ('bu4', 0x162ed, '-', 'edi'),
    # re-split walk 0x1074d2e5 (called by the region partition 0x107251e5): the tuple being walked
    ('aX', 0x4d456, '-', 'edi [edi+4] [edi+10] [esp+18] [esp+1c]'),
    # the register set of a call operand (opcode 0xa): registers of mask 0x1079901c the call does not keep
    ('aZ', 0x1fcd1, '-', 'ecx'),
    # 0x1071715c (from the no-register path 0x1071700b): a piece of benefit <= 0 whose preferred register (ebx, a
    # register descriptor of its preference list) is still free is kept in that register: its set is cleared
    # (0x10702a4a) and given that one register
    ('gK', 0x02a4a, '-', 'ecx [esp] ' + SETV),
    ('aV', 0x171ba, '-', 'ebx [ebx+1c] [esp+14]'),
]
RANGES = [(0x1071431d, 0x10714c76, 'weights'), (0x107158c6, 0x10715922, 'trim'), (0x107159af, 0x10716715, 'range'),
          (0x107169c9, 0x10716f55, 'commit'), (0x1074d2e5, 0x1074d560, 'split'), (0x1071fcd1, 0x1071fd5b, 'callset'),
          (0x107251e5, 0x1072561a, 'region'), (0x1072561a, 0x10725a00, 'spill'), (0x1071715c, 0x10717220, 'prefonly'),
          (0x1074cf61, 0x1074d2e5, 'pressnb')]
# call sites (return addresses) -> what the operation means
RA = {
    0x10714795: 'opH', 0x10714839: 'opH', 0x10714761: 'busyH',
    0x107149bd: 'opF', 0x107149fb: 'opF', 0x107149e3: 'busyF',
    0x10714a16: 'opK', 0x107148f1: 'live',
    0x107143cc: 'busyB', 0x1071455f: 'busyDef', 0x1071468d: 'busyDef',
    0x107158f2: 'trim byte', 0x1071590a: 'trim frame', 0x1071591a: 'trim flag6',
    0x10716a19: 'commit',
}
CLASS_REGS = {0: [1, 2, 3, 7, 8, 4, 6]}


def hooks():
    out = []
    for n, rva, fl, ex in TC.HOOKS:
        if n == 'pick':
            ex = ex + ' [ecx+20]'
        out.append((n, rva, fl, ex))
    return out + MINE


def trace(S, unit, addr, lane, src=None, keep=True, tag=None):
    work = S + '/trace'
    os.makedirs(work, exist_ok=True)
    srcp = os.path.abspath(src) if src else VT.ROOT + '/' + unit
    name = VT.decorated(open(srcp, errors='replace').read(), int(addr, 16)) if addr.lower().startswith('0x') else addr
    tag = tag or 'av_%s_%s%s' % (os.path.basename(unit).split('.')[0], addr, '_alt' if src else '')
    obj, lst, cfg, log = ['%s/%s.%s' % (work, tag, e) for e in ('obj', 'asm', 'cfg', 'log')]
    for f in (log, obj):
        os.path.exists(f) and os.remove(f)
    with open(cfg, 'w') as f:
        f.write('fn %s\n' % name)
        for n, rva, fl, ex in hooks():
            f.write('b %x %s %s %s\n' % (rva, n, fl, ex))
    cmd = VT.unit_command(unit, srcp, obj, lst)
    env = dict(os.environ, VC6TRACE_LANE=str(lane))
    p = subprocess.run([VT.HERE + '/run.sh', S, cfg] + cmd, cwd=work, capture_output=True, text=True, env=env)
    if not os.path.exists(log):
        sys.exit('no log: ' + (p.stdout + p.stderr)[-600:])
    return log, name


def bits(base, word):
    """the register bits of a set from its first chunk (base 0) or an empty set"""
    if base is None or word is None or base != 0:
        return 0
    return word & 0x1fe


class Model:
    def __init__(s):
        s.names = {}             # candidate ptr -> label (latest)
        s.served = []            # pick records
        s.npass = 0
        s.ctx = None             # latest context record
        s.absent = collections.defaultdict(dict)    # set -> reg -> cause
        s.present = collections.defaultdict(dict)   # set -> reg -> cause (why it is in the set)
        s.known = {}             # set -> bits after the last operation
        s.unk = collections.Counter()
        s.marks = collections.defaultdict(lambda: collections.defaultdict(list))   # (reg) -> block -> [holder ptr]
        s.cur = None
        s.byptr = {}             # ptr -> latest served record
        s.last = {}              # context kind -> latest values
        s.flags = {}             # candidate ptr -> flags dword (+4)
        s.cblocks = {}           # candidate ptr -> pass -> blocks of its range (weight pass updates)
        s.curblk = None
        s.decided = set()        # candidate ptrs given a register so far
        s.blive, s.bdef, s.buse = [], [], []
        s.gates = []             # one record per tuple of every range analysis (aG)   # range analysis: byte-sized candidates live, defined / used at the tuple

    def holder(s, ptr):
        r = s.byptr.get(ptr)
        if r is None:
            return dict(kind='holder', piece=s.names.get(ptr, '%x' % (ptr or 0)), npass=None)
        return dict(kind='holder', piece=r['label'], npass=r['npass'], reg=r.get('reg'))

    def line(s, ln):
        return (ln & 0xffff) + 1 if ln is not None else None

    def tup(s, v):
        tp, op, ln, blk = v
        return dict(opcode=op, line=s.line(ln), block=(blk or 0) & 0xffff if blk is not None else None)

    def cause(s, kind, ra, reg=None):
        c = s.ctx or (None, [])
        k, v = c
        if kind == 'site':
            fn = next((n for lo, hi, n in RANGES if lo <= ra < hi), None)
            if (ra == 0x107164db or fn == 'pressnb') and k in ('aP', 'aQ'):
                via = 'byte-register pressure 3 at a tuple' if k == 'aP' else 'tuple flagged +0x12&2'
                if fn == 'pressnb':
                    via += ' (0x1074cf61: pushed onto a live neighbour while range-analysing %s)' % s.names.get(v[11], '%x' % (v[11] or 0))
                d = dict(kind='pressure', via=via,
                         total=v[4], busy0=v[5], c38=v[6], byte=v[7], c34=v[8], live=bits(v[9], v[10]))
                d.update(s.tup(v[0:4]))
                blk = d['block']
                d['holders'] = {VT.REGS[r]: s.holder(s.marks[r][blk][-1]).get('piece') if s.marks[r].get(blk) else None
                                for r in VT.ORDER if d['live'] >> r & 1}
                d['bytelive'] = list(s.blive)
                d['bytedef'] = list(s.bdef)
                d['byteuse'] = list(s.buse)
                return d
            if fn == 'range' and s.last.get('aR'):
                w = s.last['aR']
                d = dict(kind='fixed', via='range analysis 0x159af (site %x)' % ra)
                d.update(s.tup(w[0:4]))
                return d
            if fn == 'split' and s.last.get('aX'):
                w = s.last['aX']
                d = dict(kind='fixed', via='re-split walk 0x4d2e5 (site %x)' % ra, opcode=w[1], line=s.line(w[2]), block=None)
                return d
            if fn == 'prefonly' and k == 'aV':
                return dict(kind='prefonly', reg=VT.REGS.get(v[1], v[1]))
            if fn == 'callset':
                return dict(kind='callset')
        if kind in ('opH', 'busyH') and k == 'aH':
            h = s.holder(v[0])
            h.update(s.tup(v[3:7]), via='operand')
            return h
        if kind in ('opF', 'busyF') and k == 'aF':
            d = dict(kind='fixed', via='register operand', reg=VT.REGS.get(v[1], v[1]))
            d.update(s.tup(v[2:6]))
            return d
        if kind == 'opK' and k == 'aK':
            d = dict(kind='fixed', via='register-set operand')
            d.update(s.tup(v[2:6]))
            return d
        if kind == 'commit' and k == 'aC':
            h = s.holder(v[2])
            h.update(via='commit', npass=s.npass)
            return h
        if kind.startswith('trim'):
            return dict(kind='trim', via=kind.split()[1])
        if kind == 'mark' or k == 'mark':
            h = s.holder(v[0])
            h.update(via='marked', block=(v[1] or 0) & 0xffff)
            return h
        return dict(kind='site', ra='%x' % ra, ctx=k)

    def op(s, name, v):
        S_, x, ra = v[0], v[1], v[2]
        kind = RA.get(ra, 'site')
        if name == 'gA':
            if x is not None and 1 <= x <= 8:
                s.present[S_][x] = s.cause(kind, ra, x)
                s.absent[S_].pop(x, None)
                s.known[S_] = s.known.get(S_, 0) | (1 << x)
            return
        if name == 'gK':
            ra = v[1]
            before = bits(v[2], v[3])
            for r in range(1, 9):
                if before >> r & 1:
                    s.absent[S_][r] = s.cause(RA.get(ra, 'site'), ra)
                    s.present[S_].pop(r, None)
            s.known[S_] = 0
            return
        before = bits(v[3], v[4])
        if name == 'gD':
            if x is not None and 1 <= x <= 8 and before >> x & 1:
                s.absent[S_][x] = s.cause(kind, ra, x)
                s.present[S_].pop(x, None)
            s.known[S_] = before & ~(1 << (x or 0))
            return
        other = bits(v[5], v[6])
        if name == 'gS':
            for r in range(1, 9):
                if before >> r & 1 and other >> r & 1:
                    why = s.present[x].get(r) if x in s.present else None
                    c = s.cause(kind, ra, r)
                    if why and (kind == 'live' or c.get('kind') == 'site'):
                        c = dict(why, via='%s via %s' % (why.get('via', ''), kind))
                    s.absent[S_][r] = c
                    s.present[S_].pop(r, None)
            s.known[S_] = before & ~other
        elif name == 'gI':
            for r in range(1, 9):
                if before >> r & 1 and not other >> r & 1:
                    why = s.absent[x].get(r) if x in s.absent else None
                    s.absent[S_][r] = why or s.cause(kind, ra, r)
                    s.present[S_].pop(r, None)
            s.known[S_] = before & other
        elif name == 'gC':
            s.absent[S_] = {}
            s.present[S_] = {}
            for r in range(1, 9):
                if other >> r & 1:
                    if r in s.present.get(x, {}):
                        s.present[S_][r] = s.present[x][r]
                    elif kind == 'busyB' and s.ctx and s.ctx[0] == 'aB':
                        s.present[S_][r] = s.liveout(r, (s.ctx[1][1] or 0) & 0xffff)
                else:
                    if r in s.absent.get(x, {}):
                        s.absent[S_][r] = s.absent[x][r]
                    else:
                        s.absent[S_][r] = dict(kind='copy', ra='%x' % ra, src='%x' % (x or 0))
            s.known[S_] = other

    def liveout(s, r, blk):
        hs = s.marks[r].get(blk, [])
        if hs:
            h = s.holder(hs[-1])
            h.update(via='live-out of block %d' % blk)
            return h
        return dict(kind='liveout', block=blk)


def analyze(events):
    m = Model()
    for name, v in events:
        if name == 'class':
            m.npass += 1
        elif name in ('ins', 'refd', 'refs', 'upd', 'updl', 'thru'):
            off = {'ins': 1, 'refd': 3, 'refs': 3, 'upd': 2, 'updl': 2, 'thru': 1}[name]
            c = VT.Cand(v[off:off + 13])
            VT.label(c, m.names)
            m.flags[c.ptr] = c.flags
            if name in ('upd', 'updl', 'thru'):
                m.cblocks.setdefault(c.ptr, {}).setdefault(m.npass, set()).add(m.curblk)
        elif name == 'blk':
            m.curblk = v[1] & 0xffff if v[1] is not None else -1
        elif name == 'pick':
            c = VT.Cand(v[:13])
            lab = VT.label(c, m.names)
            rec = dict(ptr=c.ptr, label=lab, npass=m.npass, set=v[13] if len(v) > 13 else None, reg=None, avail=None,
                       prio=c.prio, benefit=c.benefit, model=None, excluded={})
            m.served.append(rec)
            m.byptr[c.ptr] = rec
            m.cur = rec
        elif name == 'score' and m.cur:
            rec = m.cur
            av = (v[1] or 0) & 0x1fe
            rec['avail'] = av
            st = rec['set']
            rec['model'] = m.known.get(st)
            for r in CLASS_REGS[0]:
                if av >> r & 1:
                    continue
                rec['excluded'][VT.REGS[r]] = m.absent.get(st, {}).get(r) or dict(kind='?')
        elif name == 'assign':
            m.decided.add(v[0])
            r = m.byptr.get(v[0])
            if r is not None:
                r['reg'] = VT.REGS.get(v[2], 'reg%s' % v[2])
        elif name == 'mark':
            m.marks[v[2]][(v[1] or 0) & 0xffff].append(v[0])
            m.ctx = ('mark', v)
        elif name == 'choose':
            m.blive = []
        elif name == 'aG':
            cp, tp, op, ln, blk, c14, c28, c64, c90, c24, c34, c58, c38, c54, c50, c1c = v[:16]
            dem = (c64 or 0) + max(c14 or 0, c28 or 0)
            cnt = (c58 or 0) + max(c24 or 0, c34 or 0)
            if dem > (c90 or 0):
                gate = 'abort'
            elif dem == c90:
                gate = 'demand=regs (split path 0x1630b)'
            elif not c50:
                gate = 'piece not live here ([esp+50]=0)'
            elif not ((c54 or 0) + (c38 or 0)):
                gate = 'no byte-sized value ([esp+54]+[esp+38]=0)'
            else:
                gate = 'checked'
            m.gates.append(dict(cand=cp, label=m.names.get(cp, '%x' % (cp or 0)), npass=m.npass, opcode=op,
                                line=m.line(ln), block=(blk or 0) & 0xffff, demand=dem, regs=c90, count=cnt, gate=gate,
                                c50=c50, c54=c54, c38=c38, c1c=c1c, c24=c24, c34=c34, c58=c58,
                                flags=((m.last.get('aR') or [None, None, None])[2] or 0) >> 16,
                                bdef=list(m.bdef), buse=list(m.buse), blive=list(m.blive)))
        elif name in ('bD', 'bU', 'bE', 'bR', 'bu1', 'bu2', 'bu3', 'bu4'):
            nm = m.names.get(v[0], '%x' % (v[0] or 0)) if name in ('bD', 'bU', 'bE', 'bu1') else VT.REGS.get(v[0], v[0])
            if name == 'bD':
                m.blive.append(nm); m.bdef.append(nm)
            elif name == 'bU':
                nm in m.blive and m.blive.remove(nm); m.buse.append(nm)
            elif name in ('bE', 'bR'):
                m.bdef.append(nm)
            else:
                m.buse.append(nm)
        elif name in ('aB', 'aH', 'aF', 'aK', 'aL', 'aT', 'aC', 'aR', 'aP', 'aQ', 'aX', 'aZ', 'aV'):
            if name == 'aR':
                m.bdef, m.buse = [], []
            m.ctx = (name, v)
            m.last[name] = v
        elif name in ('gA', 'gD', 'gS', 'gI', 'gC', 'gK'):
            m.op(name, v)
    return m


LINE_OFF = 0


def L(x):
    return x + LINE_OFF if isinstance(x, int) else x


def fmt_cause(c):
    k = c.get('kind')
    c = dict(c, line=L(c.get('line')))
    if k == 'holder':
        s = 'holder %s (pass %s%s) %s' % (c.get('piece'), c.get('npass'), ', ' + c['reg'] if c.get('reg') else '', c.get('via', ''))
        if c.get('line') is not None:
            s += ' at line %s op %s block %s' % (c['line'], '%x' % c['opcode'] if c.get('opcode') is not None else '?', c.get('block'))
        return s
    if k == 'fixed':
        return 'fixed %s: opcode %s block %s line %s%s' % (c.get('via'), '%x' % c['opcode'] if c.get('opcode') is not None else '?',
                                                           c.get('block'), c.get('line'), ' (' + c['reg'] + ')' if c.get('reg') else '')
    if k == 'pressure':
        return 'fixed %s: opcode %s block %s line %s (count %s = busy %s + %s + max(byte %s, %s); live %s)' % (
            c.get('via'), '%x' % c['opcode'] if c.get('opcode') is not None else '?', c.get('block'), c.get('line'), c.get('total'),
            c.get('busy0'), c.get('c38'), c.get('byte'), c.get('c34'),
            ' '.join('%s=%s' % (r, h) for r, h in (c.get('holders') or {}).items()) or '-') + (
            '; byte-sized live: %s; defined here: %s; used here: %s' % (', '.join(c.get('bytelive') or ['-']),
            ', '.join(c.get('bytedef') or ['-']), ', '.join(c.get('byteuse') or ['-'])))
    if k == 'prefonly':
        return 'benefit <= 0, kept only in its preferred register %s (0x1071715c)' % c.get('reg')
    if k == 'callset':
        return 'call clobbers (set built by 0x1071fcd1, subtracted outside a known site)'
    if k == 'trim':
        return 'trim ' + c.get('via', '')
    if k == 'liveout':
        return 'live-out of block %s, no marked holder' % c.get('block')
    if k == 'copy':
        return 'absent from the set it was copied from (site %s)' % c.get('ra')
    if k == 'site':
        return 'unclassified site %s (context %s)' % (c.get('ra'), c.get('ctx'))
    return '?'


def gates_report(m):
    """per analysed piece, its tuples of count >= 3: the gate outcome, and the piece's register"""
    reg = {}
    for r in m.served:
        reg.setdefault(r['label'], r.get('reg'))
    summ = collections.Counter()
    for g in m.gates:
        if g['count'] < 3 and not g['flags'] & 2:
            continue
        r = reg.get(g['label'])
        byte = r in ('eax', 'ecx', 'edx', 'ebx')
        outcome = g['gate'] if g['gate'] != 'checked' else ('cut (flag 2)' if g['flags'] & 2 else 'cut' if g['count'] == 3 else 'count %d' % g['count'])
        summ[(outcome, 'byte reg' if byte else (r or '-'))] += 1
        print('pass %-3s %-24s -> %-5s line %-5s op %-3x blk %-4s count %d (1c %s 38 %s 24 %s 34 %s) demand %s/%s 50=%s 54=%s: %s%s' % (
            g['npass'], g['label'], r or '-', L(g['line']), g['opcode'] or 0, g['block'], g['count'], g['c1c'], g['c38'], g['c24'], g['c34'],
            g['demand'], g['regs'], g['c50'], g['c54'], outcome,
            '  <-- byte register kept' if byte and outcome.startswith('cut') is False and g['count'] >= 3 else ''))
    print('\nsummary (outcome, register):')
    for k, n in sorted(summ.items(), key=lambda x: -x[1]):
        print('  %5d  %s / %s' % (n, k[0], k[1]))


def events_of(log, fname=None):
    ev = []
    on = fname is None
    for name, v in VT.parse(log):
        if name == 'fn':
            on = fname is None or v[0] == fname
            continue
        if on:
            ev.append((name, v))
    return ev


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('scratch', nargs='?')
    ap.add_argument('unit')
    ap.add_argument('addr')
    ap.add_argument('--src')
    ap.add_argument('--log')
    ap.add_argument('--piece')
    ap.add_argument('--all', action='store_true', help='also pieces whose available set is the whole class')
    ap.add_argument('--json')
    ap.add_argument('--gates', action='store_true', help='range-analysis tuples whose byte count reaches 3, and the gate that let them through or stopped them')
    ap.add_argument('--line-offset', type=int, default=0, help='add to the traced lines (deltasearch.line_offset)')
    a = ap.parse_args()
    global LINE_OFF
    LINE_OFF = a.line_offset
    if a.log:
        log = a.log
    else:
        lane = os.environ.get('VC6TRACE_LANE')
        if not lane:
            sys.exit('set VC6TRACE_LANE')
        log, _ = trace(os.path.abspath(a.scratch), a.unit, a.addr, lane, a.src)
    m = analyze(events_of(log))
    if a.gates:
        gates_report(m)
        return
    tot = unk = mism = 0
    rows = []
    for r in m.served:
        if r['avail'] is None:
            continue
        if a.piece and not re.search(a.piece, r['label']):
            continue
        ex = r['excluded']
        tot += len(ex)
        unk += sum(1 for c in ex.values() if c.get('kind') in ('?', 'site', 'copy', 'liveout', 'callset'))
        if r['model'] is not None and r['model'] != r['avail']:
            mism += 1
        rows.append(r)
        if not ex and not a.all:
            continue
        print('pass %-3d %-28s -> %-6s avail [%s]%s' % (r['npass'], r['label'], r['reg'] or '-',
              ' '.join(VT.REGS[x] for x in VT.ORDER if r['avail'] >> x & 1),
              '' if r['model'] in (None, r['avail']) else '  (model %s)' % ' '.join(VT.REGS[x] for x in VT.ORDER if r['model'] >> x & 1)))
        for reg in ('eax', 'ecx', 'edx', 'esi', 'edi', 'ebx', 'ebp'):
            if reg in ex:
                print('    %-4s %s' % (reg, fmt_cause(ex[reg])))
    print('\n%d served pieces, %d excluded registers, %d without a named cause, %d sets the model got wrong' % (len(rows), tot, unk, mism))
    if a.json:
        json.dump(rows, open(a.json, 'w'), indent=1, default=str)


if __name__ == '__main__':
    main()
