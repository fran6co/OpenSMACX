#!/usr/bin/env python3
"""vc6trace.py: dump the VC6 back end's own register-allocation decisions for one function.

  uv run python vc6trace.py <scratch> <unit> <0xADDR | decorated-name> [--src ALT] [--raw] [--refs] [--keep]
  uv run python vc6trace.py <scratch> --file probe.cpp <decorated-name-substring> [--flags "/Og /Ot ..."]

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
    ('slotsym', 0x26adc, '-', 'esi [[esi]+18]:s [esi+20] [esi+4] [esi+1c]'),   # packing walk: next memory symbol offered to the groups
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
    slots = []; walk = []; cblocks = {}; busy = collections.defaultdict(lambda: collections.defaultdict(set)); curblk = None; pend = []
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
        elif name == 'slotsym': walk.append([v[1] if isinstance(v[1], str) and v[1] else 'sym%x' % (v[4] or 0), v[2], (v[3] or 0) & 0xff, v[0], False])
        elif name == 'slotnew':
            for w in reversed(walk):
                if w[3] == v[0]: w[4] = True; break
        elif name == 'slotb': slots.append([(-s32(v[0])) & 0xffffffff] + v[1:6])
    if walk:
        out.append('\n== frame packing walk (memory symbols are offered to the slot groups first-fit in this order) ==')
        out.append('  ' + ' '.join(w[0] + ('(param)' if w[2] == 5 else '') for w in walk))
    if slots:
        out.append('\n== frame slots, in assignment order (offset = distance below ebp for an ebp frame; members of a group share the slot) ==')
        for off, grp, sym, nm, size, symno in slots:
            out.append('  group %-3d offset %-6d size %-4s %s' % (grp, s32(off), size, nm if isinstance(nm, str) and nm else 'sym%x' % (symno or 0)))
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
        out.append('  %-4s %-30s %8d %8d %5d %6x  %-8s %s | %s | %s | %s%s' % (s['npass'], s['name'], c.prio, c.benefit, c.refs, c.key or 0, s['out'], s.get('avail', ''), s.get('own', ''), sc, '; '.join(s.get('nb', [])), '  [re-split pass follows]' if s.get('split') else ''))
        if s.get('blocked'): out.append('         held by: ' + s['blocked'])
    return '\n'.join(out)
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
if __name__ == '__main__':
    ap = argparse.ArgumentParser(); ap.add_argument('scratch'); ap.add_argument('unit', nargs='?'); ap.add_argument('func')
    ap.add_argument('--file'); ap.add_argument('--flags', default='/Og /Ot /Gs /Gy /Ob2 /Oy- /Z7'); ap.add_argument('--src'); ap.add_argument('--raw', action='store_true')
    ap.add_argument('--refs', action='store_true'); ap.add_argument('--tag'); ap.add_argument('--hook', action='append', default=[], help='extra hook "name rva flags exprs"')
    a = ap.parse_args(); S = os.path.abspath(a.scratch); work = S + '/trace'; os.makedirs(work, exist_ok=True)
    extra = []
    for h in a.hook:
        n, rva, fl, ex = (h.split(' ', 3) + [''])[:4]; extra.append((n, int(rva, 16), fl, ex))
    if a.file:
        src = os.path.abspath(a.file); name = a.func; tag = a.tag or os.path.basename(src).split('.')[0]
        cmd = ['/nologo', '/c', '/TP'] + a.flags.split() + ['/Fo%s/%s.obj' % (work, tag), '/FAsc', '/Fa%s/%s.asm' % (work, tag), src]
    else:
        src = os.path.abspath(a.src) if a.src else ROOT + '/' + a.unit
        tag = a.tag or (os.path.basename(a.unit).split('.')[0] + '_' + re.sub(r'\W', '', a.func)[:24])
        name = decorated(open(src, errors='replace').read(), int(a.func, 16)) if a.func.lower().startswith('0x') else a.func
        cmd = unit_command(a.unit, src, '%s/%s.obj' % (work, tag), '%s/%s.asm' % (work, tag))
    cfg = '%s/%s.cfg' % (work, tag); write_cfg(cfg, name, extra)
    p = subprocess.run([HERE + '/run.sh', S, cfg] + cmd, cwd=work, capture_output=True, text=True)
    log = '%s/%s.log' % (work, tag)
    if not os.path.exists(log): sys.exit('no log: ' + p.stdout[-800:] + p.stderr[-800:])
    if 'error' in p.stdout: sys.stderr.write(p.stdout[-600:])
    ev = parse(log)
    if a.raw: print(open(log).read())
    print(report(ev, a.refs)); print('\nlisting: %s/%s.asm   raw log: %s' % (work, tag, log))
