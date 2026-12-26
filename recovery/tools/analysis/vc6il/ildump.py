#!/usr/bin/env python3
"""ildump.py: the VC6 front end's IL for one function, as readable trees (r107b, 2026-11-27).

C1XX hands C2 the parsed unit through intermediate-language files named by `-il <base>` (FORMAT.md). This
tool compiles a unit (its compile_commands.json recipe) or a probe through `cl /B2ilkeep.dll`: a stand-in
back end that copies the IL files and, by default, does not run C2 (about 1 s per unit). It then decodes
them with the layouts C2's own reader uses and prints the function one statement per line: symbols by name
(locals from sy, globals undecorated from gl, string literals as $SG<n>), front-end temporaries numbered
tmp1.., labels L1.. in order of appearance, the source line first.

  uv run python ildump.py <unit> <0xADDR|name> [--src ALT.cpp] [--types] [--ids] [--scopes] [--raw]
  uv run python ildump.py <unit> <0xADDR|name> [--src A.cpp] --diff B.cpp       two spellings, A -> B
  uv run python ildump.py --file probe.cpp <name> [--flags "/Og /Ot ..."] [--diff probe2.cpp]
  uv run python ildump.py <unit> --list

  --root R    compile R/src (default: this checkout); the unit's own text is R/<unit> unless --src
  --scratch   where the IL and ilkeep.dll go (default $VC6IL_SCRATCH or /tmp/vc6il); lane $VC6IL_LANE (20)

Reading the output: `x` is a read of x, `x = e` a store, `p->+8` / `s.+8` a member at byte offset 8,
`a[e]` an indexed address (e already scaled), `(i4)e` a conversion, `f[inline](..)` a call of a function
the front end marked inline (C2 decides whether to expand it), `obj.f(..)` a this-call, `vtable[k]` a
virtual call through slot offset k, `if !(c) goto L` / `if (c) goto L` the front end's conditional jumps
(every if, loop, && and || is already lowered to these), `retval = e;` the return value, `ehobj(ctor,
dtor: ..)` an object with a registered destructor, `ehstate(a, b)` an EH state change.

What is NOT in the IL: common-subexpression temporaries, register candidates, inline expansion and tail
merging are all made by C2 later (see ../vc6alloc/BACKEND.md and ../vc6trace). The diff therefore shows
what C2 is given: a new named local (a new web), a subtree written twice instead of once (a CSE C2 has to
find), an accessor call instead of a member read (an inline expansion with its own locals), one store
under ?: instead of two stores in written-out arms; and the summary counts reads per lvalue, temporaries,
calls and inline calls.
"""
import sys, os, re, json, subprocess, argparse, struct, shutil

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(HERE + '/../../../..')
MAIN = os.environ.get('OPENSMACX_MAIN', '/home/fran6co/code/OpenSMACX')
VC6 = os.environ.get('VC6_ROOT', os.path.expanduser('~/.cache/opensmacx/toolchain/vc6'))

def win(p): return 'Z:' + os.path.abspath(p).replace('/', '\\')

def ensure_ilkeep(S, lane):
    dll = S + '/ilkeep/ilkeep.dll'
    src = HERE + '/ilkeep.c'
    if not os.path.exists(dll) or os.path.getmtime(dll) < os.path.getmtime(src):
        subprocess.run(['sh', HERE + '/build.sh', S, str(lane)], check=True, capture_output=True)
    return dll

def unit_command(unit, src, obj, root):
    cc = json.load(open(MAIN + '/build/compile_commands.json')); cmd = None
    for e in cc:
        if e['file'] == MAIN + '/' + unit: cmd = e['command'].split()
    if not cmd: sys.exit('unit not in compile_commands.json: ' + unit)
    out = []
    for t in cmd[1:]:
        if t.startswith('/Fo'): t = '/Fo' + obj
        elif t.startswith('/Fd') or t.startswith('--repro-root') or t == '/W4': continue
        elif t == MAIN + '/' + unit: t = src
        else: t = t.replace(MAIN + '/src', root + '/src')
        out.append(t)
    return out

def capture(S, src, cmd=None, flags='/Og /Ot /Gs /Gy /Ob2 /Oy- /Z7', lane=None, tag='il', skip_c2=True):
    """compile src (or run the unit command `cmd`) and keep its IL files in S/<tag>/; returns that dir"""
    lane = lane or int(os.environ.get('VC6IL_LANE', '20'))
    dll = ensure_ilkeep(S, lane)
    keep = S + '/' + tag
    if os.path.isdir(keep): shutil.rmtree(keep)
    os.makedirs(keep)
    obj = keep + '/out.obj'
    if cmd is None: cmd = ['/nologo', '/c', '/TP'] + flags.split() + ['/Fo' + obj, os.path.abspath(src)]
    env = dict(os.environ, VC6IL_KEEP=win(keep), VC6IL_C2=win(VC6 + '/BIN/C2.DLL'), WINEDEBUG='-all',
               VC6_PREFIX=MAIN + '/.opensmacx/wine/worker-%d' % lane)
    if skip_c2: env['VC6IL_SKIP'] = '1'
    else: env.pop('VC6IL_SKIP', None)
    p = subprocess.run([ROOT + '/cmake/toolchain/vc6-cl', '/B2' + win(dll)] + cmd, cwd=keep, env=env,
                       capture_output=True, text=True)
    files = [f for f in os.listdir(keep) if re.match(r'^[a-z]?\d+[a-z]{2}$', f)]
    if not files: sys.exit('no IL kept: ' + p.stdout[-1500:] + p.stderr[-800:])
    for f in files: os.replace(keep + '/' + f, keep + '/' + f[-2:])
    open(keep + '/cl.out', 'w').write(p.stdout + p.stderr)
    return keep

# ---- primitive encodings (C2's reader, ioin.c / p2symtab.c) ----
class R:
    def __init__(s, data, pos=0): s.d = data; s.p = pos
    def b(s): v = s.d[s.p]; s.p += 1; return v
    def sb(s): v = s.b(); return v - 256 if v & 0x80 else v
    def u16(s): v = struct.unpack_from('<H', s.d, s.p)[0]; s.p += 2; return v
    def s16(s): v = struct.unpack_from('<h', s.d, s.p)[0]; s.p += 2; return v
    def u32(s): v = struct.unpack_from('<I', s.d, s.p)[0]; s.p += 4; return v
    def s32(s): v = struct.unpack_from('<i', s.d, s.p)[0]; s.p += 4; return v
    def short(s):                       # one signed byte; 0x80 escapes a 16-bit little-endian value
        v = s.b()
        return s.s16() if v == 0x80 else (v - 256 if v & 0x80 else v)
    def long(s):                        # one signed byte; 0x80 escapes a 32-bit little-endian value
        v = s.b()
        return s.s32() if v == 0x80 else (v - 256 if v & 0x80 else v)
    def index(s):                       # 15 bits little endian; bit 15 set: two more bytes (bits 15..30)
        lo = s.u16()
        if lo & 0x8000: hi = s.u16(); return (lo & 0x7fff) | (hi << 15)
        return lo
    def type(s):                        # one byte, or bit 7 set: a 15-bit word (first byte high)
        v = s.b()
        if v & 0x80: v = ((v & 0x7f) << 8) | s.b()
        return v
    def cstr(s):
        e = s.d.index(b'\0', s.p); v = s.d[s.p:e].decode('latin-1'); s.p = e + 1; return v

# ---- per-opcode tables read from C2.DLL 12.00.8168 (data, see FORMAT.md) ----
# FMT[op]: operand format class of the ex-file reader (getattr.c, 0x10730155 / table 0x107a3008)
FMT = bytes.fromhex('0000000000000000000000000000000101010101010101010101000000000000000000000000020102020304050200010101010605010100020202020708090a01010000000b0000000200000000000c0d0d0d000d0100000100010d131414000015000200000000000200000000000000000000000000010e0000000001090f0010101000000001000000000001000000000000000000000001011201000d0d01')
# ATTR[op]: the reader's opcode attribute word (table 0x107a2e8c)
ATTR = [0x1002, 0x1002, 0x61ac, 0x61a0, 0x612c, 0x6120, 0x6120, 0x6120, 0x4121, 0x6120, 0x6120, 0x612c, 0x612c, 0x612c, 0x4121, 0x6e00, 0x6e00, 0x6e00, 0x6e00, 0x6e00, 0x6e00, 0x6e00, 0x6e00, 0x6e00, 0x6e00, 0x6e00, 0x4121, 0x2000, 0x2000, 0x6020, 0x6020, 0x6118, 0x6118, 0x6118, 0x6118, 0x6118, 0x6118, 0x4101, 0x0142, 0x2000, 0x2000, 0x1002, 0x1002, 0x1002, 0x0001, 0x1002, 0x6003, 0x6003, 0x4501, 0x0001, 0x6e00, 0x4142, 0x4121, 0x6e00, 0x6e00, 0x6100, 0xd001, 0xd001, 0x1002, 0xd001, 0x1002, 0x1002, 0xe203, 0x6203, 0x6203, 0xd001, 0x6100, 0x6100, 0x2000, 0x5001, 0x3003, 0x1002, 0x3003, 0x1002, 0x3003, 0x1001, 0x1042, 0x1002, 0x0002, 0x1002, 0x4001, 0x0002, 0x1002, 0x1002, 0x1002, 0x6001, 0x1002, 0x7001, 0x0001, 0x4101, 0x4501, 0x0002, 0x6200, 0x4202, 0x4202, 0x0002, 0x1002, 0x1002, 0x1002, 0x1002, 0x0002, 0x0002, 0x0002, 0x0002, 0x6100, 0x4142, 0x0002, 0x0002, 0x0002, 0x0002, 0x0002, 0x0002, 0x0002, 0x0002, 0x0002, 0x0002, 0x6120, 0x6100, 0x6100, 0x2000, 0x7203, 0x4021, 0x6103, 0x6000, 0x6000, 0x6e00, 0x6203, 0x1002, 0x0002, 0x61ac, 0x61a8, 0x612c, 0x4121, 0x0002, 0x0001, 0x6e00, 0x0001, 0x0001, 0x6100, 0x6100, 0x0002, 0x5001, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x1002, 0x2000, 0x2000, 0x0042, 0x2000, 0x3003, 0x4142, 0x4142, 0x4101]
# SUBFMT[sub]: operand string of opcode 0x4f (info record) per subcode (table 0x107a30d0)
SUBFMT = [None, 'l', 's', 'dK', 'o', 'C', 'I', '', None, None, '\x07', '\x0b', 'M', 'A', 'F', None, None, None, None, '\x08', '\t', '\n', '\x0c', '\r', '\x0e', None, None, None, None, None, 'b', '\x14', '\x15', 'q', None, '\x17', '\x02', '\x18']

def ext80(b):
    m, e = struct.unpack('<QH', b); sign = -1 if e & 0x8000 else 1; e &= 0x7fff
    return 0.0 if m == 0 and e == 0 else sign * m * 2.0 ** (e - 16383 - 63)

def lex(data, pos=0, end=None):
    """yield (offset, op, operands) for the ex stream from pos; stops after opcode 0x4d (end of function)"""
    r = R(data, pos); end = len(data) if end is None else end
    while r.p < end:
        at = r.p; op = r.b(); f = FMT[op] if op < len(FMT) else -1; o = {}
        if f in (1, 5, 6, 7, 9, 14, 18, 19, 3) and f != 3: o['t'] = r.type()
        if f == 0 or f == 16: pass
        elif f == 1: pass
        elif f == 2: o['s'] = r.index()
        elif f == 3: o['s'] = r.index(); o['t'] = r.type(); o['b'] = (r.b(), r.b())
        elif f == 4: o['s'] = r.index(); o['b'] = r.b()
        elif f == 5: o['b'] = r.b()
        elif f == 6:
            t = o['t']
            if (t & 15) in (5, 10):         # floating constant: 12 bytes, an 80-bit extended value + 2
                o['f'] = ext80(r.d[r.p:r.p + 10]); r.p += 12
            elif (t & 15) in (1, 2) and ((t >> 4) & 31) == 8:   # 64-bit: one byte, 0x80 escapes 8 bytes
                v = r.b()
                if v == 0x80: o['v'] = struct.unpack_from('<q', r.d, r.p)[0]; r.p += 8
                else: o['v'] = v - 256 if v & 0x80 else v
            else: o['v'] = r.long()
        elif f in (7, 8): o['s'] = r.index()
        elif f in (9, 10): o['b'] = r.b()
        elif f == 12:
            sub = r.short(); o['sub'] = sub; sf = SUBFMT[sub] if 0 <= sub < len(SUBFMT) else None
            vals = []
            for c in (sf or ''):
                if c in 'l\x15\x0e': vals.append(r.short())
                elif c == '\x02': vals.append(r.short())
                elif c == '\x14': vals.append(r.long())
                elif c in 's\x16\x18': vals.append(('sym', r.index()))
                elif c == '\x17':
                    lst = []
                    while True:
                        v = r.short()
                        if v == -1: break
                        lst.append((v, r.sb()))
                    vals.append(lst)
                elif c == '\x0b': k = r.b(); vals.append((k, r.cstr()))
                elif c == '\x0c': n = r.short(); vals.append(r.d[r.p:r.p + n].decode('latin-1')); r.p += n
                else: raise ValueError('info subcode %d format %r at %x' % (sub, c, at))
            o['v'] = vals
        elif f in (13, 17): o['v'] = r.long()
        elif f == 14: o['s'] = r.index(); o['s2'] = r.index()
        elif f == 15: o['v'] = r.short()
        elif f == 18: o['v'] = r.index()
        elif f == 19: o['v'] = r.long()
        elif f == 20: o['v'] = r.long(); o['v2'] = r.long()
        elif f == 21: o['s'] = r.index(); o['s2'] = r.index(); o['v'] = r.short()
        else: raise ValueError('opcode %02x format %d at %x' % (op, f, at))
        yield at, op, o
        if op == 0x4d: return

# ---- symbol records (sy and gl files; p2symtab.c reader, kind byte first) ----
SYMKIND = {1: 'var', 2: 'var2', 3: 'label', 4: 'func', 5: 'k5', 7: 'k7', 8: 'k8', 9: 'k9', 0xa: 'end-gl', 0xb: 'tag',
           0xd: 'scope', 0xe: 'funcdef', 0x10: 'k10', 0x12: 'file', 0x19: 'k19'}
STORAGE = {1: 'auto', 2: 'static', 3: 'param', 4: 'k4', 5: 'k5'}
NAMEOK = re.compile(r'^[\x21-\x7e]*$')
def symbol_record(r, syms):
    """parse one record at r.p into syms; returns its kind (6 and 0xa end a section). Raises on unknown kinds."""
    k = r.b()
    if k in (1, 2):
        lev = r.b(); i = r.index(); r.b(); name = r.cstr(); t = r.type(); r.b(); sc = r.b(); r.b()
        size = r.long(); fl = r.index()
        if fl & 0x200: r.index()
        cv = r.long()
        if k == 2: r.long()
        syms[i] = dict(kind='var', name=name, level=lev, storage=STORAGE.get(sc, sc), size=size, cv=cv, type=t, flags=fl)
    elif k == 3:
        lev = r.b(); i = r.index(); r.b(); name = r.cstr(); r.short(); r.b()
        syms[i] = dict(kind='label', name=name, level=lev)
    elif k in (4, 0xe, 0x10):
        i = r.index(); lev = r.b(); name = r.cstr(); t = r.type(); cls = r.b() & 15
        size = r.long(); fl = r.index()
        if fl & 0x200: r.index()
        cv = r.long()
        if fl & 0xc == 0xc: r.b(); r.long()
        d = dict(kind='func', name=name, level=lev, cv=cv, flags=fl, cls=cls)
        if k == 0xe:
            d['ex'] = r.long(); r.long(); r.short(); r.index(); r.short(); d['defined'] = True
        elif k == 0x10: r.index()
        syms[i] = d
    elif k == 0xb:
        lev = r.b(); i = r.index(); name = r.cstr(); r.b(); cv = r.long()
        syms[i] = dict(kind='tag', name=name, level=lev, cv=cv)
    elif k == 0xd: r.b()
    elif k == 0x12:
        i = r.index(); name = r.cstr(); syms[i] = dict(kind='file', name=name)
    elif k in (6, 0xa): pass
    elif k == 0x19: r.long()
    elif k == 7:
        lev = r.b(); i = r.index(); name = r.cstr(); t = r.type(); r.b(); r.long(); r.b(); r.long(); r.long(); r.index(); r.long()
        syms[i] = dict(kind='k7', name=name, level=lev)
    elif k == 8:                      # a named constant (enumerator): value bytes follow
        lev = r.b(); i = r.index(); name = r.cstr(); r.long(); r.type(); r.b(); r.long(); n = r.short(); r.p += max(n, 0)
        syms[i] = dict(kind='const', name=name, level=lev)
    elif k == 9:
        i = r.index(); name = r.cstr(); r.b(); r.cstr(); syms[i] = dict(kind='k9', name=name)
    elif k == 5:
        r.index(); i = r.index(); r.long(); r.b(); r.long(); syms[i] = dict(kind='k5', name='')
    else: raise ValueError('symbol kind %x' % k)
    if 'name' in syms.get(locals().get('i', -1), {}) and not NAMEOK.match(syms[i]['name']): raise ValueError('bad name')
    return k

def read_symbols(data, syms, start=0, resync=True):
    """parse records from start to the end of the section (kind 6) or of the file (kind 0xa); returns the
    offset after it. A record this reader does not know is skipped by resynchronising on the next offset
    where two records parse (the skipped bytes are counted in syms['__skipped'])."""
    r = R(data, start)
    while r.p < len(data):
        at = r.p
        try:
            k = symbol_record(r, syms)
            if k in (6, 0xa): return r.p
        except (IndexError, struct.error, ValueError, UnicodeDecodeError):
            if not resync: return -at - 1
            q = at + 1
            while q < len(data):
                try:
                    t = {}; rr = R(data, q); k1 = symbol_record(rr, t)
                    if k1 in (6, 0xa) or (t and symbol_record(rr, t) is not None): break
                except (IndexError, struct.error, ValueError, UnicodeDecodeError): pass
                q += 1
            syms['__skipped'] = syms.get('__skipped', 0) + q - at; r.p = q
    return r.p

def gl_symbols(data):
    """the gl file: a header record (kind 0x11, skipped by searching the first file record) then symbol records"""
    syms = {}
    m = re.search(rb'\x12(..)[A-Za-z]:\\', data, re.S) or re.search(rb'\x12(..)[\x20-\x7e]{3}', data, re.S)
    read_symbols(data, syms, m.start() if m else 0)
    return syms

# ---- the unit: functions, their symbols and their IL ----
def in_functions(data):
    """the in file: kind 9 + index = a function to compile, in compile order (sy sections follow this order)"""
    out = []; r = R(data)
    while r.p + 3 <= len(data) and data[r.p] == 9:
        r.b(); out.append(r.index())
    return out

def undecorate(n):
    if not n: return n
    if n.startswith('??_G'): return n[4:n.index('@@')].replace('@', '::') + '::`scalar deleting dtor`'
    if n.startswith('??0'): c = n[3:n.index('@@')]; return c.replace('@', '::') + '::' + c.split('@')[0]
    if n.startswith('??1'): c = n[3:n.index('@@')]; return c.replace('@', '::') + '::~' + c.split('@')[0]
    if n.startswith('??2'): return 'operator new'
    if n.startswith('??3'): return 'operator delete'
    if n.startswith('??_C@'): return '"' + n + '"'
    if n.startswith('?') and '@@' in n:
        body = n[1:n.index('@@')]
        if body.startswith('?'): return n   # nested special names: leave decorated
        parts = body.split('@'); return '::'.join(reversed(parts[1:])) + ('::' if len(parts) > 1 else '') + parts[0]
    return n

class Unit:
    def __init__(s, d):
        s.dir = d
        s.ex = open(d + '/ex', 'rb').read(); s.gl = gl_symbols(open(d + '/gl', 'rb').read())
        s.order = in_functions(open(d + '/in', 'rb').read())
        # sy holds one section (ended by kind 6) per function body the front end processed; symbol numbers
        # are unique in the unit, so the sections are merged into one table
        sy = open(d + '/sy', 'rb').read(); s.locals = {}; p = 0
        while 0 <= p < len(sy):
            p = read_symbols(sy, s.locals, p)
        s.funcs = sorted((v['ex'], i) for i, v in s.gl.items() if isinstance(v, dict) and 'ex' in v)
    def find(s, key):
        """function index by decorated name, substring of the decorated or undecorated name"""
        k2 = key.lstrip('@_') if not key.startswith('?') else key
        hits = [i for e, i in s.funcs if s.gl[i]['name'] in (key, k2)] or \
               [i for e, i in s.funcs if key in s.gl[i]['name'] or key in undecorate(s.gl[i]['name'])]
        if not hits: sys.exit('function not in the IL: %s (have %s)' % (key, ', '.join(undecorate(s.gl[i]['name']) for e, i in s.funcs[:40])))
        if len(hits) > 1:
            exact = [i for i in hits if undecorate(s.gl[i]['name']).split('::')[-1] == key or undecorate(s.gl[i]['name']) == key]
            if len(exact) == 1: return exact[0]
            sys.exit('ambiguous: ' + ', '.join(s.gl[i]['name'] for i in hits))
        return hits[0]
    def tokens(s, f):
        start = s.gl[f]['ex']; nxt = [e for e, i in s.funcs if e > start]
        out = []; depth = 0
        for t in lex(s.ex, start, min(nxt) if nxt else None):
            out.append(t)
            if t[1] == 0x53: depth += 1
            elif t[1] == 0x54:
                depth -= 1
                if depth == 0: break
        return out

# ---- trees ----
BIN = {2: '+', 3: '-', 4: '*', 5: '/', 6: '%', 9: '<<', 0xa: '>>', 0xb: '&', 0xc: '|', 0xd: '^',
       0xf: '+=', 0x10: '-=', 0x11: '*=', 0x12: '/=', 0x13: '%=', 0x15: '<<=', 0x16: '>>=', 0x17: '&=', 0x18: '^=', 0x19: '|=',
       0x1b: '||', 0x1c: '&&', 0x1f: '==', 0x20: '!=', 0x21: '<=', 0x22: '<', 0x23: '>=', 0x24: '>',
       0x32: '=', 0x35: 'post+=', 0x36: 'post-=', 0x44: ','}
UN = {8: '-', 0xe: '~', 0x1a: '!'}
NAME = {0x26: 'sym', 0x27: 'field', 0x28: 'index', 0x29: 'label', 0x2a: 'regparm', 0x2b: 'endparm', 0x2c: 'cvt', 0x2d: 'param',
        0x30: 'ld', 0x33: 'const', 0x37: 'bitfield', 0x38: 'jf', 0x39: 'jt', 0x3a: 'goto', 0x3b: 'switch', 0x3c: 'cases',
        0x3d: 'case', 0x3e: 'call', 0x41: 'retval', 0x42: '?', 0x43: ':', 0x46: 'fnhead', 0x47: 'return', 0x4b: 'eval',
        0x4c: 'end', 0x4d: 'eof', 0x4f: 'info', 0x53: 'open', 0x54: 'close', 0x55: 'arg', 0x5a: 'ldthis', 0x5c: 'ehobj',
        0x5d: 'eh5d', 0x5e: 'ehstate', 0x99: 'thisarg', 0x9a: 'vslot', 0x9b: 'tmp', 0x77: 'tobase', 0x40: 'throw',
        0x9d: 'thunk'}
LEAF_SPECIAL = {0x5d, 0x5e}
def arity(op):
    if op in BIN: return 2
    a = ATTR[op] if op < len(ATTR) else 0
    if op in LEAF_SPECIAL: return 0
    if op == 0x3d: return 1
    if a & 1: return 1
    if a & 0x40: return 0
    if a & 0x2000: return 2
    return 0
STMT = {0x4b, 0x41, 0x38, 0x39, 0x3a, 0x29, 0x3b, 0x2a, 0x2b, 0x47, 0x53, 0x54}

def tname(t):
    if t is None: return ''
    c = t & 15; n = (t >> 4) & 31; q = 'v' if t & 0x1000 else ''
    base = {1: 'i%d' % n, 2: 'u%d' % n, 3: 'p', 5: 'f%d' % n, 6: 'b%d' % n, 7: 'void', 10: 'f%d' % n}.get(c, 't%x' % t)
    return q + base

class Node:
    __slots__ = ('op', 'o', 'kids', 'at')
    def __init__(s, op, o, kids, at): s.op = op; s.o = o; s.kids = kids; s.at = at

def build(toks):
    """postfix stream -> list of (line, statement node) ; lists (call/fnhead/cases) collect until opcode 0x4c"""
    st = []; frames = []; out = []; line = 0
    def pop():
        return st.pop() if st else Node(-1, {}, [], -1)
    for at, op, o in toks:
        if op == 0: continue
        if op == 0x4f:
            if o['sub'] == 1: line = o['v'][0]
            elif o['sub'] in (0x11, 0x12): out.append((line, Node(op, o, [], at)))
            continue
        if op in (0x3e, 0x46, 0x3c):
            head = pop(); frames.append((len(st), Node(op, o, [head], at))); continue
        if op == 0x4c:
            if not frames: out.append((line, Node(op, o, [], at))); continue
            base, n = frames.pop(); n.kids += st[base:]; del st[base:]
            if n.op in (0x46, 0x3c): out.append((line, n))
            else: st.append(n)
            continue
        k = arity(op); kids = [pop() for _ in range(k)][::-1]
        n = Node(op, o, kids, at)
        if op in STMT and not (frames and op not in (0x53, 0x54, 0x29)):
            base = frames[-1][0] if frames else 0
            while len(st) > base: out.append((line, Node(-2, {}, [st.pop(0 if base == 0 else base)], -1)))
            out.append((line, n))
        else: st.append(n)
    for n in st: out.append((line, Node(-2, {}, [n], -1)))
    return out

class Printer:
    def __init__(s, unit, f, types=False, ids=False):
        s.u = unit; s.f = f; s.types = types; s.ids = ids; s.loc = unit.locals; s.tmp = {}; s.lab = {}
        s.reads = {}; s.stats = {'tmp': set(), 'calls': 0, 'inline_calls': 0}
    def sym(s, i):
        v = s.loc.get(i) or s.u.gl.get(i)
        if v is None: return '$%d' % i
        if v['kind'] == 'label': return s.label(i)
        if not v.get('name'):
            # unnamed statics are string literals: the symbol number is the listing's $SG number
            return ('$SG%d' % i) if v['kind'] == 'var' and v.get('storage') == 'static' else '$%d' % i
        return undecorate(v['name']) + ('#%d' % i if s.ids else '')
    def label(s, i):
        if i not in s.lab: s.lab[i] = 'L%d' % (len(s.lab) + 1)
        return s.lab[i]
    def ty(s, n, always=False):
        t = n.o.get('t'); return (':' + tname(t & ~0x2000)) if t is not None and (s.types or always) else ''
    def lv(s, n):
        if n.op == 0x26: return s.sym(n.o['s'])
        if n.op == 0x27 and n.kids[1].op == 0x33:
            b = n.kids[0]
            if b.op in (0x26, 0x27, 0x28, 0x37, 0x9b): return s.lv(b) + '.+%d' % n.kids[1].o['v']
            return s.ex(b) + '->+%d' % n.kids[1].o['v']          # base is a pointer value
        if n.op == 0x28:
            b = n.kids[0]
            base = s.lv(b) if b.op in (0x26, 0x27, 0x28, 0x37, 0x9b) else s.ex(b)
            return base + '[' + s.ex(n.kids[1]) + ']'
        if n.op == 0x37: return s.lv(n.kids[0]) + '{%s}' % s.ex(n.kids[1])
        if n.op == 0x9b: return s.ex(n)
        return '*(' + s.ex(n) + ')'
    def obj(s, ob):
        """the object operand of a this-call: a load whose operand is the object's address"""
        a = ob.kids[0] if ob.op == 0x30 else ob
        return (s.lv(a) + '.') if a.op in (0x26, 0x27, 0x28, 0x37, 0x9b) else (s.ex(a) + '->')
    def ex(s, n):
        op = n.op; k = n.kids
        if op == -1: return '<?>'
        if op == 0x26:
            v = s.loc.get(n.o['s']) or s.u.gl.get(n.o['s'])
            return ('&' if not (v and v['kind'] == 'func') else '') + s.sym(n.o['s'])
        if op == 0x33:
            v = n.o.get('v', n.o.get('f')); return str(v)
        if op == 0x9b:
            t = n.o['v']; s.stats['tmp'].add(t)
            if t not in s.tmp: s.tmp[t] = 'tmp%d' % (len(s.tmp) + 1)
            return s.tmp[t] + s.ty(n)
        if op in (0x30, 0x5a):
            if k[0].op in (0x26, 0x27, 0x28, 0x37):
                name = s.lv(k[0]); s.reads[name] = s.reads.get(name, 0) + 1
                return name + s.ty(n)
            return '*(' + s.ex(k[0]) + ')' + s.ty(n)
        if op == 0x2c: return '(%s)%s' % (tname(n.o['t'] & ~0x2000), s.ex(k[0]))
        if op in UN: return UN[op] + s.ex(k[0])
        if op == 0x42 and k[1].op == 0x43: return '(%s ? %s : %s)' % (s.ex(k[0]), s.ex(k[1].kids[0]), s.ex(k[1].kids[1]))
        if op in BIN:
            if op in (0x32,) or 0xf <= op <= 0x19 or op in (0x35, 0x36):
                return '%s %s%s %s' % (s.lv(k[0]), BIN[op], s.ty(n), s.ex(k[1]))
            return '(%s %s %s)' % (s.ex(k[0]), BIN[op], s.ex(k[1]))
        if op == 0x27: return '&' + s.lv(n)
        if op == 0x28: return '&' + s.lv(n)
        if op == 0x55: return s.ex(k[0])
        if op == 0x3e:
            s.stats['calls'] += 1; callee = k[0]; args = [s.ex(a) for a in k[1:]][::-1]   # arguments arrive last first
            this = ''
            if callee.op == 0x99:     # the this operand is the object: its address (one load layer up) becomes `this`
                this = s.obj(callee.kids[1]); callee = callee.kids[0]
            if callee.op == 0x9a:
                vp = callee.kids[1]; this = s.obj(vp.kids[0] if vp.op == 0x30 else vp)
                fn = 'vtable[%s]' % s.ex(callee.kids[0])
            elif callee.op == 0x26:
                fn = s.sym(callee.o['s']); g = s.u.gl.get(callee.o['s'], {})
                if g.get('flags', 0) & 0x20 and g.get('defined'): fn += '[inline]'; s.stats['inline_calls'] += 1
            else: fn = '(' + s.ex(callee) + ')'
            cc = {0: '', 0x14: ''}.get(n.o.get('b'), ' cc%x' % n.o.get('b', 0))
            return '%s%s(%s)%s%s' % (this, fn, ', '.join(args), s.ty(n), cc)
        if op == 0x5c: return 'ehobj(%s, dtor: %s)' % (s.ex(k[0]), s.ex(k[1]))
        if op == 0x5e: return 'ehstate(%s, %s)' % (n.o.get('v'), n.o.get('v2'))
        nm = NAME.get(op, 'op%02x' % op); extra = []
        for kk, vv in n.o.items():
            if kk in ('s', 's2'): extra.append(s.sym(vv))
            elif kk == 't': extra.append(tname(vv))
            else: extra.append(str(vv))
        return '%s<%s>(%s)' % (nm, ','.join(extra), ', '.join(s.ex(c) for c in k))
    def stmt(s, n):
        op = n.op; k = n.kids
        if op == -2: return s.ex(k[0]) + '   [value left on the stack]'
        if op == 0x4b: return s.ex(k[0]) + ';'
        if op == 0x41: return 'retval = %s;' % s.ex(k[0])
        if op in (0x38, 0x39): return 'if %s(%s) goto %s;' % ('!' if op == 0x38 else '', s.ex(k[0]), s.label(n.o['s']))
        if op == 0x3a: return 'goto %s;' % s.label(n.o['s'])
        if op == 0x29: return s.label(n.o['s']) + ':'
        if op == 0x3b: return 'switch (%s) goto table %s;' % (s.ex(k[0]), s.label(n.o['s']))
        if op == 0x3c:
            cs = []; ks = k[1:]
            for c in ks: cs.append('%s: %s' % (s.ex(c.kids[0]) if c.kids else '?', s.label(c.o['s'])))
            t = s.label(k[0].o['s']) if k[0].op == 0x26 else s.ex(k[0])
            return 'table %s: %s; default: %s' % (t, ', '.join(cs), s.label(n.o['s']))
        if op == 0x46:
            ps = [s.sym(c.o['s']) for c in k[1:] if c.op == 0x2d]
            return 'function %s(%s)' % (s.ex(k[0]) if k[0].op != 0x26 else s.sym(k[0].o['s']), ', '.join(reversed(ps)))
        if op == 0x53: return '{'
        if op == 0x54: return '}'
        if op == 0x47: return 'return;'
        if op == 0x4f: return {0x11: '-- body --', 0x12: '-- epilogue --'}.get(n.o['sub'], 'info %d' % n.o['sub'])
        if op == 0x2a: return 'regparm %s' % s.sym(n.o['s'])
        if op == 0x2b: return 'endparm %s' % s.sym(n.o['s'])
        return s.ex(n)

def render(unit, f, types=False, lines=True, scopes=False, ids=False):
    """the function's IL as text lines (statement per line); returns (lines, printer)"""
    toks = unit.tokens(f); p = Printer(unit, f, types, ids); out = []; depth = 0
    for line, n in build(toks):
        if n.op == 0x53:
            depth += 1
            if not scopes: continue
        if n.op == 0x54:
            depth -= 1
            if not scopes: continue
        txt = p.stmt(n)
        ind = '  ' * max(depth - 1, 0)
        out.append(('%5d  ' % line if lines else '') + ind + txt)
    return out, p

def capture_unit(S, unit, src=None, root=None, tag='il', lane=None):
    root = root or ROOT
    src = os.path.abspath(src) if src else root + '/' + unit
    cmd = unit_command(unit, src, S + '/' + tag + '.obj', root)
    return capture(S, src, cmd=cmd, tag=tag, lane=lane)

# ---- diff ----
def summary(unit, f):
    lines, p = render(unit, f)
    toks = unit.tokens(f)
    ops = {}
    for at, op, o in toks: ops[op] = ops.get(op, 0) + 1
    used = set(o['s'] for at, op, o in toks if 's' in o)
    named = sorted(set(unit.locals[i]['name'] for i in used if isinstance(unit.locals.get(i), dict)
                       and unit.locals[i]['kind'] == 'var' and unit.locals[i].get('name')))
    return dict(lines=lines, reads=p.reads, temps=len(p.stats['tmp']), calls=p.stats['calls'],
                inline_calls=p.stats['inline_calls'], locals=named, ops=ops, nodes=sum(ops.values()))

def diff_text(ua, fa, ub, fb, context=3):
    import difflib
    A = summary(ua, fa); B = summary(ub, fb)
    na = [l[7:] for l in A['lines']]; nb = [l[7:] for l in B['lines']]
    out = ['--- A  %s' % undecorate(ua.gl[fa]['name']), '+++ B  %s' % undecorate(ub.gl[fb]['name'])]
    d = list(difflib.unified_diff(na, nb, lineterm='', n=context))[2:]
    out += d if d else ['(identical statement text)']
    out.append('== summary (A -> B)')
    for k in ('nodes', 'temps', 'calls', 'inline_calls'):
        out.append('  %-13s %d -> %d%s' % (k, A[k], B[k], '' if A[k] == B[k] else '   *'))
    la, lb = set(A['locals']), set(B['locals'])
    if la != lb: out.append('  named locals: only A %s, only B %s' % (sorted(la - lb), sorted(lb - la)))
    rd = [(n, A['reads'].get(n, 0), B['reads'].get(n, 0)) for n in sorted(set(A['reads']) | set(B['reads']))]
    rd = [x for x in rd if x[1] != x[2]]
    if rd: out.append('  reads changed: ' + ', '.join('%s %d->%d' % x for x in rd))
    od = [(NAME.get(o, BIN.get(o, UN.get(o, 'op%02x' % o))), A['ops'].get(o, 0), B['ops'].get(o, 0))
          for o in sorted(set(A['ops']) | set(B['ops']))]
    od = [x for x in od if x[1] != x[2]]
    if od: out.append('  opcode counts changed: ' + ', '.join('%s %d->%d' % x for x in od))
    return '\n'.join(out)

# ---- command line ----
def pick(unit, key, srctext):
    if re.match(r'^0x[0-9a-fA-F]+$', key) and srctext is not None:
        sys.path.insert(0, ROOT + '/recovery/tools'); import fe
        r = fe.ident(srctext, int(key, 16))
        if not r: sys.exit('no ORIGINAL marker for %s' % key)
        key = r[0]
    return unit.find(key)

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', nargs='?', help='unit path relative to the repository root (as in compile_commands.json)')
    ap.add_argument('func', nargs='?', help='0xADDR (ORIGINAL marker), decorated name, or a name substring')
    ap.add_argument('--file', help='compile this file alone with --flags instead of a unit')
    ap.add_argument('--flags', default='/Og /Ot /Gs /Gy /Ob2 /Oy- /Z7')
    ap.add_argument('--src', help='alternative source text for the unit (A side)')
    ap.add_argument('--diff', metavar='ALT', help='B side: another source text of the same unit (or --file)')
    ap.add_argument('--root', default=None, help='repository whose src/ is compiled (default: this checkout)')
    ap.add_argument('--scratch', default=os.environ.get('VC6IL_SCRATCH', '/tmp/vc6il'))
    ap.add_argument('--types', action='store_true', help='show operand types')
    ap.add_argument('--scopes', action='store_true', help='show the scope open/close records')
    ap.add_argument('--ids', action='store_true', help='append each named symbol\'s front-end number (#N; the $SG counter)')
    ap.add_argument('--raw', action='store_true', help='print the token stream instead of trees')
    ap.add_argument('--list', action='store_true', help='list the functions that have IL')
    ap.add_argument('--keep', help='use an already captured IL directory instead of compiling')
    a = ap.parse_args()
    if a.file and a.unit and not a.func: a.func, a.unit = a.unit, None
    root = os.path.abspath(a.root or ROOT); S = os.path.abspath(a.scratch); os.makedirs(S, exist_ok=True)
    def get(src, tag):
        if a.keep and tag == 'A': return Unit(a.keep), None
        if a.file:
            path = src or a.file
            return Unit(capture(S, path, flags=a.flags, tag=tag)), open(path, errors='replace').read()
        path = os.path.abspath(src) if src else root + '/' + a.unit
        return Unit(capture_unit(S, a.unit, src=path, root=root, tag=tag)), open(path, errors='replace').read()
    ua, ta = get(a.src, 'A')
    if a.list or not a.func:
        for e, f in ua.funcs: print('%6x  %s  %s' % (e, ua.gl[f]['name'], undecorate(ua.gl[f]['name'])))
        return
    fa = pick(ua, a.func, ta)
    if a.diff:
        ub, tb = get(a.diff, 'B'); fb = pick(ub, a.func if a.func.startswith('0x') else ua.gl[fa]['name'], tb)
        print(diff_text(ua, fa, ub, fb)); return
    if a.raw:
        for at, op, o in ua.tokens(fa):
            print('%6x %02x %-8s %s' % (at, op, NAME.get(op, BIN.get(op, UN.get(op, ''))), ' '.join('%s=%s' % kv for kv in o.items())))
        return
    print('\n'.join(render(ua, fa, a.types, scopes=a.scopes, ids=a.ids)[0]))

if __name__ == '__main__':
    main()
