#!/usr/bin/env python3
"""vc6trace.py: dump the VC6 back end's own register-allocation decisions for one function.

  uv run python vc6trace.py <scratch> <unit> <0xADDR | decorated-name> [--src ALT] [--raw] [--refs] [--keep]
  uv run python vc6trace.py <scratch> --file probe.cpp <decorated-name-substring> [--flags "/Og /Ot ..."]
  ... --diff ALT.cpp [--decisions] [--ndiff N]   first decisions that differ between two source texts (A = unit or --src, B = ALT)
  ... --explain                                  fe alignment against the image: first register / slot disagreement, the
                                                 candidate of ours involved, what held the image's register, and the margin

<scratch> must hold the traced toolchain copy made by build.sh. The unit is compiled once (lane
VC6TRACE_LANE, default 18) with the project's flags through the proxy C2.DLL; hooks are active only while
the back end compiles the named function. Output, in the compiler's order: per register class the blocks
(number, loop depth, n_b), each candidate's reference weights, the block-end priority updates, then the
serving order with priority / benefit / references / tie key and the register each candidate received.
See README.md for the meaning of every column and NOTES.md for the back-end facts behind the hooks."""
import sys, os, re, json, subprocess, argparse, collections
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(HERE))))
MAIN = os.environ.get('OPENSMACX_MAIN', '/home/fran6co/code/OpenSMACX')

# name -> (rva, flags, expressions). Addresses are relative to the C2.DLL image base (VC6 RTM, 12.00.8168).
CAND = '[%s+c] [%s+3c] [%s+24] [%s+40] [%s+4] [%s+10] [%s] [[%s]+1c] [[%s]+4] [[[%s]]+18]:s [%s+1c] [[[%s]+28]+18]'
def cand(r): return r + ' ' + CAND.replace('%s', r)
HOOKS = [
    ('fn',     0x58355, 'g',  '[[eax]+18]:s'),            # function IL read: activate on the name
    ('class',  0x1431d, '-',  'edx'),                      # weight pass entry, edx = register class
    ('blk',    0x14465, '-',  '[esp+28] [[esp+28]+6c] esi [esp+24]'),   # block end: n_b before the depth factor
    ('refd',   0x1486c, '-',  'eax [esp+14] [[esp+14]+4] ' + cand('esi')),  # reference in a destination list
    ('refs',   0x14ad3, '-',  'edi [esp+14] [[esp+14]+4] ' + cand('esi')),  # reference in a source list
    ('pen164', 0x14586, '-',  'eax ' + cand('esi')),
    ('pen163', 0x14715, '-',  'eax ' + cand('esi')),
    ('upd',    0x14c06, '-',  'esi [eax+18] ' + cand('eax')),   # block end, referenced candidate: priority += n*sum
    ('updl',   0x14c25, '-',  'esi [eax+18] ' + cand('eax')),   # same, candidate live into the block
    ('thru',   0x14c53, '-',  'esi ' + cand('eax')),            # live through, not referenced: priority -= n
    ('ins',    0x15922, '-',  'edx ' + cand('ecx')),            # sorted insertion (ecx) into the list at edx
    ('pick',   0x208a2, '-',  cand('ecx')),                     # next candidate served
    ('skip',   0x2087f, '-',  'esi'),                           # benefit <= 0: not enregistered here
    ('chk',    0x2096d, '-',  'esi'),
    ('chkr',   0x20972, '-',  'eax'),
    ('nolive', 0x2099c, '-',  'esi'),
    ('choose', 0x159af, '-',  'edx [esp+4] [esp+14]'),
    ('chosen', 0x2090a, '-',  'eax esi'),
    ('pref',   0x14f83, '-',  'ecx [ecx+4] [ecx+1c] edx [edx+4] [edx+1c]'),   # copy preference between two of {candidate, register}
    ('score',  0x16771, '-',  'ebx [[[ebx+20]]+8] M+9d868:24 [[[ebx+34]+4]+1c] [[ebx+34]+8] [[[[ebx+34]]+4]+1c] [[[ebx+34]]+8] [[[[[ebx+34]]]+4]+1c] [[[[ebx+34]]]+8]'),
    ('nbpref', 0x167b7, '-',  'ebp edi [esi+8]'),              # an unserved neighbour prefers register edi
    ('nbone',  0x16823, '-',  'ebp esi [esp+1c]'),             # an unserved neighbour has only register esi left
    ('mark',   0x168d5, '-',  'ebx [esi+6c] edi'),              # the chosen register marked busy at the end of block esi
    ('mark',   0x168f4, '-',  'ebx [esi+6c] edi'),              # ... inside the block
    ('mark',   0x1690c, '-',  'ebx [esi+6c] edi'),              # ... at the block entry
    ('assign', 0x168b3, '-',  'ebx edx [edx+1c]'),              # the register descriptor stored in the candidate
    ('commit', 0x20930, '-',  'eax esi'),
    ('slot',   0x26e8e, '-',  'ebp [esp+28] esi [[esi]+18]:s [[esi]+10] [esi+1c]'),   # frame offset given to a symbol of slot group [esp+28]
    ('slotb',  0x26df1, '-',  'eax [esp+28] esi [edi+18]:s [esi+20] [esi+1c]'),   # same for an ebp frame (groups taken in ascending index)
    ('slotsym', 0x26adc, '-', 'esi [[esi]+18]:s [esi+20] [esi+4] [esi+1c] [esi+34] [esi+38]'),   # packing walk: next memory symbol offered to the groups
    ('stkref', 0x34b5d, '-', 'ecx [[ecx]+18]:s [ebx+4] [[esp+10]+6c] [ecx+1c]'),   # stack.c: one counted reference to a stack symbol
    ('stkref', 0x34bff, '-', 'ecx [[ecx]+18]:s [ebx+4] [[esp+10]+6c] [ecx+1c]'),   # same, destination operands
    ('sjoin',  0x26ff6, '-', 'ebx esi'),                        # the symbol joins local slot esi (scan newest to oldest)
    ('sjoin',  0x26c05, '-', '[esp+14] edi'),                   # ... or shares parameter home slot edi
    ('snew',   0x27088, '-', 'ebx [M+9f224]'),                  # ... or opens slot number [count]
    ('sconf',  0x15b4b, '-', 'esi [[esi+10]+1c]'),              # range analysis: an already served neighbour overlaps at a statement
    ('sconf',  0x15eb2, '-', 'esi [edi+1c]'),
    ('inl',    0x2d81a, '-', '[[edi]+18]:s [edi+6d] [esp+48] [M+9f234]'),   # /Ob budget test: callee, size word, budget left, running total
    ('inlbig', 0x2d318, '-', ''),                               # callee larger than the budget left (expanded only when size <= 40)
    ('inlno',  0x2d322, '-', ''),                               # not expanded at this test
    ('tneed',  0x34e4b, '-', '[ecx+18] [[ecx+18]+1c] [[ecx+18]+2c] [M+9d710]-M-adff4 M+9d6ec:24 [edx+4]'),   # regasg: a temporary needs a register
    ('tgot',   0x35143, '-', 'ecx edx [M+9d710]-M-adff4'),      # regasg: register given
    ('xjb',    0x40166, '-', 'ebp [ebp+4] edi [edi+4] [ebp+12]'),   # cross-jump, two jumps to one label: ebp's copy deleted
    ('xja',    0x3d551, '-', 'ebp [ebp+4] edi [edi+4]'),        # cross-jump against the fall-through copy
    ('swin',   0x3a715, '-', 'ecx'),                            # scheduler: a new window starts
    ('srdy',   0x3c14c, '-', 'ecx [ecx+2c] [ecx+34] [ecx+30] [[ecx+1c]+4]'),   # scheduler: node enters the ready list
    ('resplit',0x207e6, '-',  'esi'),
]
REGS = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 5: 'esp', 6: 'ebp', 7: 'esi', 8: 'edi',
        9: 'ax', 10: 'cx', 11: 'dx', 12: 'bx', 13: 'sp', 14: 'bp', 15: 'si', 16: 'di', 17: 'al', 18: 'cl', 19: 'dl', 20: 'bl'}
ORDER = [1, 2, 3, 7, 8, 4, 6]
def write_cfg(path, name, extra=()):
    with open(path, 'w') as f:
        f.write('fn %s\n' % name)
        for n, rva, fl, ex in list(HOOKS) + list(extra): f.write('b %x %s %s %s\n' % (rva, n, fl, ex))
def parse(logpath):
    ev = []
    for l in open(logpath, errors='replace'):
        if not l.startswith('B '): continue
        p = l.split(' ', 11); name = p[1]; rest = l.split(' esp=', 1)[1].split(' ', 1)
        vals = []
        for m in re.finditer(r' (\S+?)=([0-9a-f?]+)(?:"([^"]*)"|\{([^}]*)\})?', ' ' + (rest[1] if len(rest) > 1 else '')):
            vals.append(m.group(3) if m.group(3) is not None else m.group(4) if m.group(4) is not None else (None if m.group(2) == '?' else int(m.group(2), 16)))
        ev.append((name, vals))
    return ev
def s32(v): return v - (1 << 32) if v is not None and v & 0x80000000 else v
class Cand:
    def __init__(s, v):
        s.ptr, s.prio, s.benefit, s.refs, s.key, s.flags, s.reg, s.sym, s.symno, s.symkind, s.name, s.num, s.cval = (list(v) + [None] * 13)[:13]
        s.prio = s32(s.prio); s.benefit = s32(s.benefit)
def label(c, names):
    n = c.name if isinstance(c.name, str) and c.name else None
    kind = (c.symkind or 0) >> 0 & 0xff if c.symkind is not None else None
    kind = (c.symkind or 0) & 0xff
    if kind == 0xd: n = 'const %s' % ('?' if c.cval is None else '%d' % s32(c.cval) if s32(c.cval) < 4096 else '0x%x' % c.cval)
    elif n is None: n = {3: 'tmp', 4: 'local', 5: 'param'}.get(kind, 'sym') + '%s' % ('%x' % c.symno if c.symno is not None else '?')
    n = '%s#%x' % (n, c.num or 0)
    names[c.ptr] = n
    return n
def report(ev, show_refs):
    names = {}; out = []; cls = None; block_refs = []; prefs = []; npass = 0
    slots = []; walk = []; inl = []; temps = []; xj = []; sched = []; members = []; stk = collections.OrderedDict(); cblocks = {}; busy = collections.defaultdict(lambda: collections.defaultdict(set)); curblk = None; pend = []
    served = []; cur = None
    for name, v in ev:
        if name == 'fn': out.append('FUNCTION %s' % v[0])
        elif name == 'class':
            cls = v[0]; npass += 1; out.append('\n== register class %d: weight pass %d ==' % (cls, npass))
            if prefs: out.append('  copy preferences recorded: ' + '; '.join(prefs)); prefs = []
        elif name in ('refd', 'refs'):
            c = Cand(v[3:]); block_refs.append((label(c, names), v[0], v[2], name, c))
        elif name in ('pen164', 'pen163'):
            c = Cand(v[1:]); block_refs.append((label(c, names), -v[0], 0x164 if name == 'pen164' else 0x163, name, c))
        elif name == 'blk':
            num = v[1] & 0xffff if v[1] is not None else -1; depth = (v[1] >> 16) & 0xff if v[1] is not None else -1
            out.append(' block %d (%x) depth %d: n_b=%d x factor %d' % (num, v[0], depth, v[2], v[3]))
            curblk = num
            per = collections.OrderedDict()
            for n, w, op, kind, c in block_refs: per.setdefault(n, []).append((w, op, kind))
            for n, l in per.items():
                out.append('    %-28s refs %d  w %s' % (n, len(l), ' '.join(('%d' % w) + ('d' if k == 'refd' else '') + ('@%x' % op if show_refs else '') for w, op, k in l)))
            block_refs = []
        elif name in ('upd', 'updl'):
            c = Cand(v[2:]); cblocks.setdefault(c.ptr, {}).setdefault(npass, set()).add(curblk); out.append('    + %-26s priority %d + %d*%d = %d%s' % (label(c, names), c.prio, v[0], v[1], c.prio + v[0] * v[1], ' (live in)' if name == 'updl' else ''))
        elif name == 'thru':
            c = Cand(v[1:]); cblocks.setdefault(c.ptr, {}).setdefault(npass, set()).add(curblk); out.append('    - %-26s priority %d - %d = %d (live through)' % (label(c, names), c.prio, v[0], c.prio - v[0]))
        elif name == 'ins':
            c = Cand(v[1:]); label(c, names)
        elif name == 'pick':
            c = Cand(v); cur = dict(c=c, name=label(c, names), out='?', cls=cls, npass=npass); served.append(cur)
        elif name == 'pref':
            def side(p, k, n): return names.get(p, 'cand#%x' % (n or 0)) if (k or 0) & 0xff == 2 else REGS.get(n, 'reg%s' % n)
            prefs.append('%s ~ %s' % (side(v[0], v[1], v[2]), side(v[3], v[4], v[5])))
        elif name == 'mark':
            busy[v[2]][(v[1] or 0) & 0xffff].add(v[0])
        elif name == 'score' and cur:
            avail = v[1] or 0; sc = v[2]
            hist = cblocks.get(cur['c'].ptr, {}); mine = hist[max(hist)] if hist else set(); bl = []
            for r in ORDER:
                if avail >> r & 1: continue
                who = collections.OrderedDict()
                for b in sorted(mine):
                    for h in busy[r].get(b, ()):
                        if h != cur['c'].ptr: who.setdefault(names.get(h, '%x' % h), []).append(b)
                if who: bl.append('%s: %s' % (REGS[r], ', '.join('%s (blocks %s)' % (n, ' '.join(map(str, bs[:6])) + ('..' if len(bs) > 6 else '')) for n, bs in who.items())))
            cur['blocked'] = '; '.join(bl)
            cur['avail'] = ' '.join(REGS[r] for r in ORDER if avail >> r & 1)
            own = [(v[i], v[i + 1]) for i in (3, 5, 7) if v[i] is not None and v[i + 1] is not None]
            cur['own'] = ' '.join('%s:%d' % (REGS.get(r, r), s32(w)) for r, w in own)
            cur['score'] = sc
        elif name == 'nbpref' and cur: cur.setdefault('nb', []).append('%s wants %s +%d' % (names.get(v[0], '%x' % v[0]), REGS.get(v[1], v[1]), s32(v[2])))
        elif name == 'nbone' and cur: cur.setdefault('nb', []).append('%s has only %s +100*%d' % (names.get(v[0], '%x' % v[0]), REGS.get(v[1], v[1]), s32(v[2])))
        elif name == 'skip' and cur: cur['out'] = 'not served (benefit <= 0)'
        elif name == 'nolive' and cur: cur['out'] = 'no live range'
        elif name == 'chkr' and cur and v[0]: cur['out'] = 'deferred (pre-check %x)' % v[0]
        elif name == 'assign':
            for s in reversed(served):
                if s['c'].ptr == v[0]: s['out'] = REGS.get(v[2], 'reg%s' % v[2]); break
        elif name == 'chosen' and cur:
            if cur['out'] == '?': cur['out'] = 'no register (choose returned %x)' % (v[0] or 0)
        elif name == 'resplit' and cur: cur['split'] = True
        elif name == 'slot': slots.append(v[:6])
        elif name == 'sconf' and cur:
            cur.setdefault('sconf', collections.OrderedDict()).setdefault(REGS.get(v[1], v[1]), collections.OrderedDict())[names.get(v[0], '%x' % v[0])] = 1
        elif name == 'inl':
            inl.append(dict(callee=v[0], size=s32((v[1] or 0) & 0xffff | (0xffff0000 if (v[1] or 0) & 0x8000 else 0)), budget=s32(v[2]), total=v[3], why=''))
        elif name == 'inlbig' and inl: inl[-1]['why'] = 'larger than the budget left'
        elif name == 'inlno' and inl: inl[-1]['why'] += ' not expanded'
        elif name == 'tneed':
            occ = v[4] if isinstance(v[4], str) else ''
            import struct as _s
            b = bytes.fromhex(occ.replace(' ', '')); o = _s.unpack('<%dI' % (len(b) // 4), b) if b else ()
            temps.append(dict(ent=v[0], id=v[1], hint=v[2], ptr=s32(v[3]) // 4 if v[3] is not None else None, busy=' '.join(REGS[r] for r in ORDER if r < len(o) and o[r]), op=v[5], reg=None, ptr2=None))
        elif name == 'tgot':
            for t in reversed(temps):
                if t['ent'] == v[1] and t['reg'] is None: t['reg'] = v[0]; t['ptr2'] = s32(v[2]) // 4 if v[2] is not None else None; break
        elif name in ('xja', 'xjb'): xj.append((name, v))
        elif name == 'swin': sched.append(collections.OrderedDict())
        elif name == 'srdy' and sched and v[0] not in sched[-1]:
            sched[-1][v[0]] = ((v[2] or 0) >> 16, v[4] or 0, (v[2] or 0) & 0xffff, v[1] or 0, v[3] or 0)
        elif name in ('sjoin', 'snew'): members.append((v[1], v[0], name == 'snew'))
        elif name == 'stkref':
            nm = v[1] if isinstance(v[1], str) and v[1] else 'sym%x' % (v[4] or 0)
            stk.setdefault((v[0], nm), []).append(((v[3] or 0) & 0xffff, v[2]))
        elif name == 'slotsym': walk.append([v[1] if isinstance(v[1], str) and v[1] else 'sym%x' % (v[4] or 0), v[2], (v[3] or 0) & 0xff, v[0], False, v[5], v[6]])
        elif name == 'slotnew':
            for w in reversed(walk):
                if w[3] == v[0]: w[4] = True; break
        elif name == 'slotb': slots.append([(-s32(v[0])) & 0xffffffff] + v[1:6])
    marks = {'weights': len(out)}
    if walk:
        out.append('\n== frame packing walk (order = size ascending, then reference count descending, then first reference; each symbol joins the newest slot it fits, else opens one) ==')
        out.append('  ' + ' '.join('%s[size %s, refs %s]' % (w[0] + ('(param)' if w[2] == 5 else ''), w[1], w[5]) for w in walk))
    marks['inl'] = len(out)
    if inl:
        out.append('\n== inline budget tests, in order (expanded = the running total grew by the size before the next test) ==')
        for i, e in enumerate(inl):
            nxt = inl[i + 1]['total'] if i + 1 < len(inl) else None
            res = '?' if nxt is None else ('expanded' if nxt is not None and e['total'] is not None and nxt >= e['total'] + max(e['size'], 0) and e['size'] > 0 and 'not expanded' not in e['why'] else 'no')
            out.append('  callee %-36s size %5d  budget left %6d  total %6s  %s %s' % (e['callee'] if isinstance(e['callee'], str) and e['callee'].startswith('?') and not e['callee'].startswith('??_C') else '(name not read)', e['size'], e['budget'], e['total'], res, e['why']))
    marks['temps'] = len(out)
    if temps:
        RR = ['eax', 'ecx', 'edx', 'esi', 'edi', 'ebx', 'ebp']
        out.append('\n== temporaries (regasg), in order: id, defining opcode, hint, round-robin pointer before -> after, register (path) ==')
        for t in temps:
            hint = t['hint']
            p1 = RR[t['ptr']] if t['ptr'] is not None and 0 <= t['ptr'] < 7 else t['ptr']; p2 = RR[t['ptr2']] if t['ptr2'] is not None and 0 <= t['ptr2'] < 7 else t['ptr2']
            reg = REGS.get(t['reg'], t['reg'])
            hr = REGS.get((hint - 0x107ac730) // 0x54) if hint and 0x107ac730 <= hint < 0x107ac730 + 0x54 * 21 else None
            path = 'hint' if hr and hr == reg and t['ptr'] == t['ptr2'] else ('round robin' if t['ptr'] != t['ptr2'] else 'first fit / other')
            out.append('  t%-5x op %-4x hint %-4s rr %s -> %s  -> %s (%s)' % (t['id'] or 0, t['op'] or 0, hr or ('?' if hint else '-'), p1, p2, reg, path if t['reg'] is not None else 'no direct assignment'))
    marks['xj'] = len(out)
    if xj:
        out.append('\n== cross-jump merges, in order (tuple addresses; the copy ending at the first jump is deleted) ==')
        for k, v in xj:
            out.append('  %s jump %x (op %x) deleted copy; surviving run follows tuple %x (op %x)' % ('two jumps to one label:' if k == 'xjb' else 'against the fall-through copy:', v[0], v[1] or 0, v[2] or 0, v[3] or 0))
    marks['sched'] = len(out)
    if show_refs and any(len(w) > 1 for w in sched):
        out.append('\n== scheduler windows (--refs): instructions in the order they first became ready: original position, opcode, height, priority, earliest cycle ==')
        for w in sched:
            if len(w) > 1: out.append('  ' + '  '.join('#%d op%x h%d p%x @%d' % x for x in w.values()))
    marks['stk'] = len(out)
    if stk:
        out.append('\n== stack references counted for the packing order (symbol: block xcount ...), in first-reference order ==')
        for (ptr, nm), l in stk.items():
            c = collections.OrderedDict()
            for b, op in l: c[b] = c.get(b, 0) + 1
            out.append('  %-24s %3d  %s' % (nm, len(l), ' '.join('b%d%s' % (b, 'x%d' % n if n > 1 else '') for b, n in c.items())))
    marks['slots'] = len(out)
    if members:
        wn = {w[3]: '%s(%s)' % (w[0], w[5]) for w in walk}; offs = {}
        for off, grp, sym, nm, size, symno in slots: offs[grp] = s32(off)
        out.append('\n== slot membership in packing order (name(refs); * opens the slot) ==')
        g = collections.OrderedDict()
        for grp, sym, new in members: g.setdefault(grp, []).append(('*' if new else '') + wn.get(sym, '%x' % sym))
        for grp, l in sorted(g.items()): out.append('  slot %-3d offset %-5s %s' % (grp, offs.get(grp, '?'), ' '.join(l)))
    if slots and not members:
        out.append('\n== frame slots, in assignment order (offset = distance below ebp for an ebp frame; members of a group share the slot) ==')
        for off, grp, sym, nm, size, symno in slots:
            out.append('  group %-3d offset %-6d size %-4s %s' % (grp, s32(off), size, nm if isinstance(nm, str) and nm else 'sym%x' % (symno or 0)))
    marks['serve'] = len(out)
    if prefs: out.append('  copy preferences recorded: ' + '; '.join(prefs))
    out.append('\n== serving order (priority desc, tie: larger key first; register = lowest score among available, tie: eax ecx edx esi edi ebx ebp) ==')
    out.append('  %-4s %-30s %8s %8s %5s %6s  %-8s %s' % ('pass', 'candidate', 'priority', 'benefit', 'refs', 'key', 'result', 'available | own preferences | scores | unserved neighbours'))
    for s in served:
        c = s['c']; sc = ''
        if s.get('score'):
            import struct
            b = bytes.fromhex(s['score'].replace(' ', '')) if isinstance(s['score'], str) else b''
            vals = struct.unpack('<%di' % (len(b) // 4), b) if b else ()
            sc = ' '.join('%s=%d' % (REGS[r], vals[r]) for r in ORDER if r < len(vals) and vals[r])
        s['line0'] = len(out)
        out.append('  %-4s %-30s %8d %8d %5d %6x  %-8s %s | %s | %s | %s%s' % (s['npass'], s['name'], c.prio, c.benefit, c.refs, c.key or 0, s['out'], s.get('avail', ''), s.get('own', ''), sc, '; '.join(s.get('nb', [])), '  [re-split pass follows]' if s.get('split') else ''))
        if s.get('blocked'): out.append('         held by (block level): ' + s['blocked'])
        if s.get('sconf'): out.append('         overlaps at a statement: ' + '; '.join('%s: %s' % (r, ', '.join(n)) for r, n in s['sconf'].items()))
    # the same decisions in pipeline order, for diff: inline, per pass (weights, then the candidates served), temporaries, stack, cross-jumps
    order = sorted(marks.items(), key=lambda kv: kv[1]); sec = {}
    for i, (k, st) in enumerate(order): sec[k] = out[st:order[i + 1][1] if i + 1 < len(order) else len(out)]
    wl = out[:marks['weights']]; pstart = [i for i, l in enumerate(wl) if 'weight pass' in l] + [len(wl)]
    stream = wl[:pstart[0]] + sec.get('inl', [])
    for k in range(len(pstart) - 1):
        stream += wl[pstart[k]:pstart[k + 1]]
        for sv in served:
            if sv['npass'] == k + 1:
                end = min([x['line0'] for x in served if x['line0'] > sv['line0']] + [len(out)])
                stream += out[sv['line0']:end]
    stream += sec.get('temps', []) + sec.get('stk', []) + sec.get('weights', []) + sec.get('slots', []) + sec.get('xj', [])
    report.stream = stream; report.served = served; report.slots = sec.get('slots', []); report.names = names
    return '\n'.join(out)
def norm(l):
    l = re.sub(r'\(blocks [^)]*\)', '', l); l = re.sub(r'\([0-9a-f]{5,8}\)', '', l); l = re.sub(r'#[0-9a-f]+', '', l)
    l = re.sub(r'\b(tmp|local|sym|t)[0-9a-f]+\b', r'\1', l); l = re.sub(r'\b(jump|tuple) [0-9a-f]+', r'\1', l); l = re.sub(r'^  \d+ ', '  p ', l)
    l = re.sub(r'  [0-9a-f]+  (?=\S+ +\S* *\|)', '  k  ', l)   # the tie key shifts with every tuple added
    return re.sub(r' +', ' ', l)
def diff(sa, sb, limit):
    import difflib
    na = [norm(l) for l in sa]; nb = [norm(l) for l in sb]; shown = 0; out = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, na, nb, autojunk=False).get_opcodes():
        if tag == 'equal': continue
        ctx = [l for l in sa[max(0, i1 - 40):i1] if l.startswith(' block') or l.startswith('==') or l.startswith('\n==')][-2:]
        out.append('--- difference %d (after %d equal decisions)' % (shown + 1, i1)); out += ['    ' + l.strip('\n') for l in ctx]
        out += ['  A ' + l for l in sa[i1:i2][:12]] + ['  B ' + l for l in sb[j1:j2][:12]]
        shown += 1
        if shown >= limit: break
    return '\n'.join(out) if out else 'no decision differs'
def unit_command(unit, src, obj, lst):
    cc = json.load(open(MAIN + '/build/compile_commands.json')); cmd = None
    for e in cc:
        if e['file'] == MAIN + '/' + unit: cmd = e['command'].split()
    if not cmd: sys.exit('unit not in compile_commands.json')
    out = []
    for t in cmd[1:]:
        if t.startswith('/Fo'): t = '/Fo' + obj
        elif t.startswith('/Fd') or t.startswith('--repro-root') or t == '/W4': continue
        elif t == MAIN + '/' + unit: t = src
        else: t = t.replace(MAIN + '/src', ROOT + '/src')
        out.append(t)
    return out + ['/FAsc', '/Fa' + lst]
def decorated(unit_text, addr):
    sys.path.insert(0, ROOT + '/recovery/tools'); import fe
    r = fe.ident(unit_text, addr)
    if not r: sys.exit('no ORIGINAL marker for 0x%08X' % addr)
    return r[0]
REGRE = re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?bp)\b')
FULL = {'ax': 'eax', 'al': 'eax', 'ah': 'eax', 'bx': 'ebx', 'bl': 'ebx', 'bh': 'ebx', 'cx': 'ecx', 'cl': 'ecx', 'ch': 'ecx', 'dx': 'edx', 'dl': 'edx', 'dh': 'edx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp'}
def listing_lines(asm, sym):
    """offset -> (source line number, source text) for one function of a /FAsc listing"""
    m = {}; on = False; cur = (0, '')
    for l in open(asm, errors='replace'):
        if l.startswith(sym + ' PROC'): on = True; continue
        if on and l.startswith(sym + ' ENDP'): break
        if not on: continue
        k = re.match(r'; (\d+)\s+: (.*)', l)
        if k: cur = (int(k.group(1)), k.group(2).strip()); continue
        k = re.match(r'  ([0-9a-f]{5})\t', l)
        if k: m[int(k.group(1), 16)] = cur
    return m
def explain(a, S, work, tag, text):
    sys.path.insert(0, ROOT + '/recovery/tools'); import fe
    from match_recovery.pe_coff import Coff
    addr = int(a.func, 16); src = run_trace.src; sym = run_trace.name
    res = fe.evaluate(Coff(open('%s/%s.obj' % (work, tag), 'rb').read()), open(src, errors='replace').read(), addr)
    if 'error' in res: return 'fe: ' + res['error']
    if res['exact']: return 'exact: nothing to explain'
    lines = listing_lines('%s/%s.asm' % (work, tag), sym); served = report.served; out = []
    out.append('fe: diff=%d img=%d ours=%d' % (res['diff'], res['img'], res['ours']))
    first = None; slot = None; other = None
    for k, o, c in res['rows']:
        if k != '!!': continue
        if o is None or c is None:
            other = other or (o, c); continue
        ro = REGRE.findall(o[1]); rc = REGRE.findall(c[1])
        if REGRE.sub('R', o[1]) == REGRE.sub('R', c[1]) and ro != rc:
            pairs = [(FULL.get(x, x), FULL.get(y, y)) for x, y in zip(ro, rc) if FULL.get(x, x) != FULL.get(y, y)]
            if pairs: first = (o, c, pairs); break
        elif re.sub(r'ebp [-+] 0x[0-9a-f]+', 'S', o[1]) == re.sub(r'ebp [-+] 0x[0-9a-f]+', 'S', c[1]): slot = slot or (o, c)
        else: other = other or (o, c)
    def at(c): return '%x  line %s: %s' % ((c[0],) + lines.get(c[0], ('?', '')))
    if other: out.append('first row that is neither a register nor a slot difference (shape, order or scratch scheduling):\n    image %s | ours %s\n    ours at %s' % (other[0] and other[0][1], other[1] and other[1][1], at(other[1]) if other[1] else '-'))
    if slot:
        out.append('first frame-slot difference: image %s | ours %s (ours at %s)' % (slot[0][1], slot[1][1], at(slot[1])))
        out.append('  slots are decided by the packing walk: compare the slot membership below with the image offsets'); out += ['  ' + l for l in report.slots[:40]]
    if not first: return '\n'.join(out + ['no pure register disagreement found'])
    o, c, pairs = first; img_r, our_r = pairs[0]
    ln, stext = lines.get(c[0], ('?', ''))
    out.append('first register disagreement: image "%s" | ours "%s" at offset %x, line %s: %s' % (o[1], c[1], c[0], ln, stext))
    out.append('  ours has %s where the image has %s' % (our_r, img_r))
    # the candidate of ours that holds our_r here: a served candidate with that register whose name occurs in the source line
    def base(n): return re.sub(r'#.*', '', n).lstrip('_')
    holders = [s_ for s_ in served if s_['out'] == our_r]
    named = [s_ for s_ in holders if re.search(r'\b%s\b' % re.escape(base(s_['name'])), stext)] if stext else []
    cand = named or holders
    if not cand: return '\n'.join(out + ['  no served candidate has %s: it is a regasg temporary (see the temporaries section; the round-robin pointer decides)' % our_r])
    if len(cand) > 1 and not named: out.append('  %d candidates were given %s; none is named on that source line, so all are listed' % (len(cand), our_r))
    def row(s_): c_ = s_['c']; return '%s: pass %d, priority %d, benefit %d, key %x, got %s; available [%s]' % (s_['name'], s_['npass'], c_.prio, c_.benefit, c_.key or 0, s_['out'], s_.get('avail', ''))
    order = {id(s_): i for i, s_ in enumerate(served)}
    for s_ in cand[:6]:
        out.append('  ours: ' + row(s_))
        av = s_.get('avail', '').split()
        if img_r in av:
            out.append('    %s was available; the choice is by score, lowest first, then the order eax ecx edx esi edi ebx ebp.' % img_r)
            out.append('    own preferences [%s]; neighbours: %s' % (s_.get('own', ''), '; '.join(s_.get('nb', [])) or 'none'))
            lower = [h for h in served[:order[id(s_)]] if h['out'] == our_r and False]
            out.append('    for %s: something served earlier must hold %s over this range (a candidate that outranks this one and takes %s), or %s must score below %s' % (img_r, our_r, our_r, img_r, our_r))
            rivals = [h for h in served[order[id(s_)] + 1:] if h['out'] == img_r and s_['name'] in ' '.join(h.get('sconf', {}).get(our_r, {}).keys())]
            for h in rivals[:3]:
                out.append('    rival served later that then took %s (%s was held by this candidate): %s' % (img_r, our_r, row(h)))
                out.append('      margin: it needs priority > %d (now %d, short by %d) to be served first' % (s_['c'].prio, h['c'].prio, s_['c'].prio - h['c'].prio + 1))
        else:
            st = s_.get('sconf', {}).get(img_r, {}); bl = [x for x in s_.get('blocked', '').split('; ') if x.startswith(img_r + ':')]
            out.append('    %s was not available. statement-level overlap: %s; block level: %s' % (img_r, ', '.join(st) or 'none recorded', bl[0] if bl else 'none (a call or a fixed-register instruction in the range)'))
            for hn in list(st)[:3]:
                for h in served[:order[id(s_)]]:
                    if h['name'] == hn and h['out'] == img_r:
                        out.append('    holder: ' + row(h))
                        d = h['c'].prio - s_['c'].prio
                        out.append('      margin: this candidate is served after it by %d priority units (%s); served first it would have had %s free' % (d, 'tie: the larger key goes first' if d == 0 else 'it needs +%d' % (d + (1 if (s_['c'].key or 0) < (h['c'].key or 0) else 0)), img_r))
    return '\n'.join(out)
def run_trace(a, S, work, srcpath, tag, extra):
    if a.file:
        src = os.path.abspath(srcpath or a.file); name = a.func
        cmd = ['/nologo', '/c', '/TP'] + a.flags.split() + ['/Fo%s/%s.obj' % (work, tag), '/FAsc', '/Fa%s/%s.asm' % (work, tag), src]
    else:
        src = os.path.abspath(srcpath) if srcpath else ROOT + '/' + a.unit
        name = decorated(open(src, errors='replace').read(), int(a.func, 16)) if a.func.lower().startswith('0x') else a.func
        cmd = unit_command(a.unit, src, '%s/%s.obj' % (work, tag), '%s/%s.asm' % (work, tag))
    cfg = '%s/%s.cfg' % (work, tag); write_cfg(cfg, name, extra); log = '%s/%s.log' % (work, tag)
    if os.path.exists(log): os.remove(log)
    p = subprocess.run([HERE + '/run.sh', S, cfg] + cmd, cwd=work, capture_output=True, text=True)
    if not os.path.exists(log): sys.exit('no log: ' + p.stdout[-800:] + p.stderr[-800:])
    if 'error' in p.stdout: sys.stderr.write(p.stdout[-600:])
    ev = parse(log); text = report(ev, a.refs)
    run_trace.src = src; run_trace.name = name
    return text, list(report.stream), log
if __name__ == '__main__':
    ap = argparse.ArgumentParser(); ap.add_argument('scratch'); ap.add_argument('unit', nargs='?'); ap.add_argument('func')
    ap.add_argument('--file'); ap.add_argument('--flags', default='/Og /Ot /Gs /Gy /Ob2 /Oy- /Z7'); ap.add_argument('--src'); ap.add_argument('--raw', action='store_true')
    ap.add_argument('--refs', action='store_true'); ap.add_argument('--tag'); ap.add_argument('--hook', action='append', default=[], help='extra hook "name rva flags exprs"')
    ap.add_argument('--diff', metavar='ALT', help='trace ALT too and print the first decisions that differ (A = --src or the unit, B = ALT)'); ap.add_argument('--ndiff', type=int, default=3); ap.add_argument('--decisions', action='store_true', help='with --diff: compare outcomes only (served candidates, temporaries, slots, merges, inlines), not the weight arithmetic')
    ap.add_argument('--explain', action='store_true', help='compare with the image through fe and explain the first register disagreement')
    a = ap.parse_args(); S = os.path.abspath(a.scratch); work = S + '/trace'; os.makedirs(work, exist_ok=True)
    extra = []
    for h in a.hook:
        n, rva, fl, ex = (h.split(' ', 3) + [''])[:4]; extra.append((n, int(rva, 16), fl, ex))
    tag = a.tag or ((os.path.basename(a.file).split('.')[0]) if a.file else (os.path.basename(a.unit).split('.')[0] + '_' + re.sub(r'\W', '', a.func)[:24]))
    text, stream, log = run_trace(a, S, work, a.src, tag, extra)
    if a.diff:
        textb, streamb, logb = run_trace(a, S, work, a.diff, tag + '_B', extra)
        if a.decisions:
            keep = lambda L: [l for l in L if not l.startswith(' block') and not l.startswith('    ') and 'held by' not in l and 'overlaps at' not in l]
            stream, streamb = keep(stream), keep(streamb)
        print(diff(stream, streamb, a.ndiff)); sys.exit(0)
    if a.explain:
        print(explain(a, S, work, tag, text)); sys.exit(0)
    if a.raw: print(open(log).read())
    print(text); print('\nlisting: %s/%s.asm   raw log: %s' % (work, tag, log))
