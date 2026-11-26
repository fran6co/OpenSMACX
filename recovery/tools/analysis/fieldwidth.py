#!/usr/bin/env python3
"""fieldwidth.py params [--feall FEALL.json] [--json OUT] [--all] [--fn SUBSTR]
fieldwidth.py fields TYPESCAN.json [--imgtypes IMGTYPES.json] [--field SUBSTR] [--min N] [--json OUT]

Declared-width census (MATCHING_GUIDE 3.4, header family H8): what width and extension the IMAGE gives a
declaration, against the type our source declares, across every function (exact functions included: a type
must agree with every exact user, so the exact rows also calibrate each flag).

`params`: callee-side parameter census from the image alone. Every ORIGINAL marker's span is disassembled;
the stack pointer is tracked through push/pop/sub/add/call (a jcc carries its delta to its target; after an
unconditional jump the delta is taken from the next recorded target or lost), so parameters are found in
ebp frames ([ebp + 8 + 4k] after `push ebp; mov ebp, esp`) and in esp frames. Each access of a parameter
slot is classified: ld b/w/d (plain load), sx/zx b/w (movsx/movzx), cmp b/w/d (memory compare), mask b/w/d
(test/and with an immediate: a narrowed mask test is normal VC6 and says nothing), st b/w/d, op d (other
dword use: push, arithmetic), lea (address taken), inner (a byte/word read inside the slot). The declared
type comes from the emitted symbol (`// symbol` line, else the ORIGINAL symbol) through llvm-undname.
Flags per parameter:
  NARROW  declared a 4-byte integer, every value read of the image is a byte/word read (ld/sx/zx/cmp b|w)
  WIDE    declared 1/2 bytes, the image reads the slot as a dword (ld/cmp/op d)
  SIGN    declared narrow signed with only zx reads, or narrow unsigned (bool included) with only sx reads
`fields`: per field of a typescan.py JSON (and imgtypes.py JSON for globals), the image's access widths and
extensions, split exact/non-exact, the declared type, the casts our source applies to the field, and the
same flags (W = the image's operand width differs from the declaration outside mask tests; S = image signed
use of a field declared unsigned with no unsigned use; Z/X = movzx/movsx of a narrow field declared signed/
unsigned). A flag with exact rows is a property of the screen, not of the type: read it against those rows.
Screen only; confirm a retype tree-wide with `feall.py --all --base` and `recover measure`."""
import sys, os, re, json, argparse, collections, subprocess
T = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, T)
import fe  # noqa: E402
import capstone  # noqa: E402
from capstone import x86 as X  # noqa: E402

MARK = re.compile(r'// ORIGINAL: 0x([0-9A-F]{8}) (\S+) 0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)([^\n]*)')
SYMLINE = re.compile(r'// symbol\s+(\S+)')
SIZE = {'char': (1, 'S'), 'signed char': (1, 'S'), 'unsigned char': (1, 'U'), 'bool': (1, 'U'),
        'short': (2, 'S'), 'unsigned short': (2, 'U'), 'wchar_t': (2, 'U'),
        'int': (4, 'S'), 'long': (4, 'S'), 'unsigned int': (4, 'U'), 'unsigned long': (4, 'U'),
        'float': (4, 'F'), 'double': (8, 'F'), '__int64': (8, 'S'), 'unsigned __int64': (8, 'U')}
WN = {1: 'b', 2: 'w', 4: 'd', 8: 'q'}


def markers():
    out = []
    for root, _, files in os.walk(fe.R + '/src'):
        if '/vendor' in root:
            continue
        for f in files:
            if not f.endswith('.cpp'):
                continue
            p = os.path.join(root, f)
            lines = open(p, encoding='latin-1').read().split('\n')
            for i, l in enumerate(lines):
                m = MARK.search(l)
                if not m or 'UNBOUND' in m.group(5):
                    continue
                sym = m.group(2)
                for l2 in lines[i + 1:i + 40]:
                    if MARK.search(l2) or (l2 and not l2.startswith('//')):
                        break
                    s = SYMLINE.search(l2)
                    if s:
                        sym = s.group(1)
                spans = [tuple(int(x, 16) for x in s.split('-')) for s in
                         (m.group(3) + '-' + m.group(4)).split(';')[:1]]
                out.append(dict(unit=os.path.relpath(p, fe.R), addr=m.group(1), sym=sym, lo=spans[0][0],
                                hi=spans[0][1], claimed='BYTE_EXACT' in m.group(5)))
    return out


def undname(syms):
    syms = [s for s in syms if s.startswith('?')]
    out = {}
    for k in range(0, len(syms), 400):
        chunk = syms[k:k + 400]
        p = subprocess.run(['llvm-undname'] + chunk, capture_output=True, text=True)
        blocks = [b for b in p.stdout.split('\n\n') if b.strip()]
        for b in blocks:
            ls = b.strip().split('\n')
            if len(ls) >= 2:
                out[ls[0].strip()] = ls[1].strip()
    return out


def split_params(dem):
    """'int __cdecl f(int, char *)' -> (conv, [types]) or None"""
    m = re.search(r'__(cdecl|stdcall|thiscall|fastcall)\b', dem)
    if not m:
        return None
    i = dem.rfind('(')
    j = dem.rfind(')')
    if i < 0 or j < i:
        return None
    inner = dem[i + 1:j].strip()
    if inner in ('', 'void'):
        return m.group(1), []
    out, depth, cur = [], 0, ''
    for ch in inner:
        if ch in '<(':
            depth += 1
        elif ch in '>)':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur.strip()); cur = ''
        else:
            cur += ch
    out.append(cur.strip())
    return m.group(1), out


def ptype(t):
    """-> (size, sign) or (4, 'P') for pointers/refs, (None, None) unknown"""
    t = t.replace('const ', '').replace('volatile ', '').strip()
    if t.endswith('*') or t.endswith('&') or '(__' in t:
        return 4, 'P'
    if t.startswith('enum '):
        return 4, 'E'
    if t == '...':
        return None, None
    return SIZE.get(t, (None, None))


def ret_flow(ins):
    return ins.mnemonic in ('ret', 'jmp', 'retn')


def scan_params(lo, hi, nparams):
    """-> {k: Counter(form)} accesses of parameter slot k (0-based) in the image span"""
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    data = fe.imgbytes(lo, hi)
    if not data:
        return None, 'nobytes'
    ins = list(md.disasm(data, lo))
    acc = collections.defaultdict(collections.Counter)
    sp = 0                      # esp relative to entry (entry: [esp] = return address, [esp+4] = param 0)
    ebp_frame = None            # entry-relative offset of ebp when ebp = esp copy
    targets = {}
    known = True
    # ebp frame: `push ebp; mov ebp, esp` among the first instructions; VC6 never reuses ebp in such a
    # function, so ebp-based slots hold for the whole span (blocks after a mid-function epilogue included)
    fixed_ebp = None
    for x in ins[:6]:
        if x.mnemonic == 'push' and x.op_str == 'ebp':
            fixed_ebp = -4
        if x.mnemonic == 'mov' and x.op_str == 'ebp, esp' and fixed_ebp is not None:
            break
    else:
        fixed_ebp = None
    for n, i in enumerate(ins):
        if i.address in targets and not known:
            sp = targets[i.address]; known = True
        if fixed_ebp is not None:
            ebp_frame = fixed_ebp
        elif not known:
            continue
        mn = i.mnemonic
        ops = i.operands
        # parameter accesses
        for oi, op in enumerate(ops):
            if op.type != X.X86_OP_MEM:
                continue
            base = i.reg_name(op.mem.base) if op.mem.base else None
            if op.mem.index:
                continue
            off = None
            if base == 'esp':
                if not known:
                    continue
                off = op.mem.disp + sp     # entry-relative
                if mn == 'push':
                    off = op.mem.disp + sp  # capstone reads esp before the push
            elif base == 'ebp' and ebp_frame is not None:
                off = op.mem.disp + ebp_frame
            if off is None or off < 4 or off >= 4 + 4 * max(nparams, 0) + 8:
                continue
            k, inner = divmod(off - 4, 4)
            w = op.size
            if mn == 'lea':
                form = 'lea'
            elif inner:
                form = 'inner'
            elif mn in ('movsx', 'movzx'):
                form = ('sx ' if mn == 'movsx' else 'zx ') + WN.get(w, '?')
            elif mn == 'mov' and oi == 0:
                form = 'st ' + WN.get(w, '?')
            elif mn == 'mov':
                form = 'ld ' + WN.get(w, '?')
            elif mn in ('test', 'and', 'or') and len(ops) == 2 and ops[1].type == X.X86_OP_IMM:
                form = 'mask ' + WN.get(w, '?')
            elif mn == 'cmp':
                form = 'cmp ' + WN.get(w, '?')
            elif oi == 0 and mn in ('add', 'sub', 'inc', 'dec', 'and', 'or', 'xor', 'shl', 'sar', 'shr', 'neg', 'not'):
                form = 'rmw ' + WN.get(w, '?')
            elif mn.startswith('f'):
                form = 'fp ' + WN.get(w, '?')
            else:
                form = 'op ' + WN.get(w, '?')
            acc[k][form] += 1
        # stack tracking
        if mn == 'push':
            sp -= 4
        elif mn == 'pop':
            if ops and ops[0].type == X.X86_OP_REG and i.reg_name(ops[0].reg) == 'ebp':
                ebp_frame = None
            sp += 4
        elif mn == 'pushal':
            sp -= 32
        elif mn == 'popal':
            sp += 32
        elif mn in ('sub', 'add') and ops and ops[0].type == X.X86_OP_REG and i.reg_name(ops[0].reg) == 'esp':
            if ops[1].type == X.X86_OP_IMM:
                sp += -ops[1].imm if mn == 'sub' else ops[1].imm
            else:
                known = False      # sub esp, eax after _chkstk-style probes
        elif mn == 'mov' and len(ops) == 2 and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_REG:
            d, s = i.reg_name(ops[0].reg), i.reg_name(ops[1].reg)
            if d == 'ebp' and s == 'esp':
                ebp_frame = sp
            elif d == 'esp' and s == 'ebp' and ebp_frame is not None:
                sp = ebp_frame
        elif mn == 'mov' and ops and ops[0].type == X.X86_OP_REG and i.reg_name(ops[0].reg) == 'ebp':
            ebp_frame = None       # ebp used as a general register
        elif mn == 'lea' and ops and ops[0].type == X.X86_OP_REG and i.reg_name(ops[0].reg) == 'esp':
            known = False
        elif mn == 'call':
            # __chkstk: `mov eax, N; call __chkstk` drops esp by eax; stdcall callees pop their arguments.
            # Unknown callees: assume cdecl (the caller's `add esp` follows); the next ret/target corrects.
            pass
        if mn.startswith('j') and ops and ops[0].type == X.X86_OP_IMM:
            t = ops[0].imm
            if lo <= t < hi:
                if t in targets and targets[t] != sp:
                    targets[t] = sp       # disagreeing deltas: keep the latest
                else:
                    targets[t] = sp
            if mn == 'jmp':
                known = False
        elif mn in ('ret', 'retn') or (mn == 'jmp'):
            known = False
    return acc, 'ebp' if fixed_ebp is not None else 'esp'


def flag(size, sign, c):
    reads = {f: n for f, n in c.items() if not f.startswith(('mask', 'st', 'lea', 'rmw'))}
    if not reads:
        return None
    narrow = sum(n for f, n in reads.items() if f.split()[-1] in ('b', 'w') and not f.startswith('inner'))
    dword = sum(n for f, n in reads.items() if f.split()[-1] == 'd' and not f.startswith('fp'))
    sx = sum(n for f, n in reads.items() if f.startswith('sx'))
    zx = sum(n for f, n in reads.items() if f.startswith('zx'))
    if size == 4 and sign in ('S', 'U', 'E') and narrow and not dword:
        return 'NARROW'
    if size in (1, 2) and dword:
        return 'WIDE'
    if size in (1, 2) and sign == 'S' and zx and not sx:
        return 'SIGN'
    if size in (1, 2) and sign == 'U' and sx and not zx:
        return 'SIGN'
    return None


def cmd_params(a):
    ex = {}
    if a.feall:
        for r in json.load(open(a.feall)):
            ex[r['addr']] = r['exact']
    ms = markers()
    dem = undname(sorted({m['sym'] for m in ms}))
    rows = []
    stats = collections.Counter()
    for m in ms:
        if a.fn and a.fn not in m['sym']:
            continue
        d = dem.get(m['sym'])
        sp = split_params(d) if d else None
        if sp is None:
            stats['no-signature'] += 1
            continue
        conv, ps = sp
        types = [ptype(t) for t in ps]
        # slot index per parameter (8-byte types take two slots); unknown types end the walk
        slots, k = [], 0
        for (sz, sg), t in zip(types, ps):
            if sz is None:
                break
            slots.append((k, sz, sg, t))
            k += 2 if sz == 8 else 1
        if not slots:
            stats['no-params'] += 1
            continue
        acc, frame = scan_params(m['lo'], m['hi'], k)
        if acc is None:
            stats['no-bytes'] += 1
            continue
        stats['functions'] += 1
        exact = ex.get(m['addr'], m['claimed'])
        for pi, (k0, sz, sg, t) in enumerate(slots):
            c = acc.get(k0, collections.Counter())
            f = flag(sz, sg, c)
            stats['params'] += 1
            if f:
                stats[(f, 'exact' if exact else 'nonexact')] += 1
            if f or a.all:
                rows.append(dict(addr=m['addr'], unit=m['unit'], sym=m['sym'], demangled=d, param=pi, type=t,
                                 size=sz, sign=sg, forms=dict(c), flag=f, exact=exact, frame=frame))
    for f in ('NARROW', 'WIDE', 'SIGN'):
        print('%-6s exact=%d nonexact=%d' % (f, stats[(f, 'exact')], stats[(f, 'nonexact')]))
    print('functions %d params %d (no signature %d, no params %d)' % (
        stats['functions'], stats['params'], stats['no-signature'], stats['no-params']))
    for r in sorted(rows, key=lambda r: (r['exact'], r['flag'] or '', r['unit'])):
        if not r['flag'] and not a.all:
            continue
        print('%-6s %s %s %-28s p%d %-16s %s  %s' % (
            r['flag'] or '-', 'X' if r['exact'] else '-', r['addr'], r['unit'][4:], r['param'], r['type'],
            ' '.join('%s:%d' % kv for kv in sorted(r['forms'].items())), r['demangled'][:70]))
    if a.json:
        json.dump(rows, open(a.json, 'w'), indent=0)


CASTS = r'(?:static_cast<\s*(?:const\s+)?[\w: ]+\s*\*?>\s*\(|\(\s*(?:unsigned\s+|signed\s+)?(?:int|char|short|long|u?int(?:8|16|32)_t|BOOL|DWORD|WORD|BYTE)\s*\)\s*)'


def source_texts():
    out = {}
    for root, _, files in os.walk(fe.R + '/src'):
        if '/vendor' in root:
            continue
        for f in files:
            if f.endswith(('.cpp', '.h')):
                p = os.path.join(root, f)
                out[os.path.relpath(p, fe.R)] = open(p, encoding='latin-1').read().split('\n')
    return out


def cmd_fields(a):
    uses = json.load(open(a.typescan))
    if a.imgtypes:
        for u in json.load(open(a.imgtypes)):
            f = u.get('form') or ''
            parts = f.split()
            if not parts:
                continue
            u2 = dict(key=u['key'], decl=u['decl'], fn=u['fn'], addr=u['addr'], exact=u['exact'],
                      img_at=u['at'], iw=u.get('w') or 0, img=u.get('sg'), img_text=u['txt'], src='imgtypes',
                      mn=u.get('mn'))
            uses.append(u2)
    by = collections.defaultdict(list)
    for u in uses:
        if a.field and a.field not in u['key']:
            continue
        by[u['key']].append(u)
    texts = source_texts()
    rx_cast = re.compile(CASTS)
    rows = []
    for key, us in by.items():
        decl = us[0]['decl'] or [0, '?', '?']
        dw, dsg, dname = decl[0], decl[1], decl[2]
        forms = collections.Counter()
        flags = collections.Counter()
        fns = collections.defaultdict(set)
        for u in us:
            t = (u.get('img_text') or '')
            mn = t.split(' ')[0] if t else ''
            w = u.get('iw') or 0
            mask = mn in ('test', 'and', 'or') and re.search(r',\s*(0x[0-9a-f]+|\d+)$', t)
            ext = 'sx' if mn == 'movsx' else 'zx' if mn == 'movzx' else mn
            forms[(ext, WN.get(w, '?'), 'X' if u['exact'] else '-')] += 1
            x = 'exact' if u['exact'] else 'nonexact'
            fns[x].add(u['fn'])
            # arrays and pointer globals: the element width says nothing about a pointer load or a string copy
            if w and dw and w != dw and not mask and mn not in ('lea', 'push') and dw in (1, 2, 4) \
                    and '[]' not in dname and dname != 'pointer':
                flags[('W', x)] += 1
            if dw == 4 and dsg == 'U' and u.get('img') == 'S' and mn != 'imul':   # imul is either signedness
                flags[('S', x)] += 1
            if dw == 4 and dsg == 'U' and u.get('img') == 'U':
                flags[('u', x)] += 1
            if dw in (1, 2) and dsg == 'S' and mn == 'movzx':
                flags[('Z', x)] += 1
            if dw in (1, 2) and dsg == 'U' and mn == 'movsx':
                flags[('X', x)] += 1
        if flags.get(('S', 'exact')) or flags.get(('S', 'nonexact')):
            if flags.get(('u', 'exact')) or flags.get(('u', 'nonexact')):
                flags.pop(('S', 'exact'), None); flags.pop(('S', 'nonexact'), None)
        flags.pop(('u', 'exact'), None); flags.pop(('u', 'nonexact'), None)
        if not flags:
            continue
        nflag = sum(flags.values())
        if nflag < a.min:
            continue
        member = key.split('::')[-1].split('+')[0]
        casts = []
        if re.match(r'^\w+$', member) and len(member) > 2:
            mrx = re.compile(r'\b%s\b' % re.escape(member))
            for p, ls in texts.items():
                for i, l in enumerate(ls):
                    if mrx.search(l) and rx_cast.search(l):
                        casts.append('%s:%d: %s' % (p, i + 1, l.strip()[:110]))
        rows.append(dict(key=key, decl=dname, width=dw, sign=dsg, flags={'%s/%s' % k: n for k, n in flags.items()},
                         forms={'%s %s %s' % k: n for k, n in forms.items()}, exact_fns=len(fns['exact']),
                         nonexact_fns=len(fns['nonexact']), casts=casts))
    # fields no exact user contradicts first (a flag that exact users share is the screen's, not the type's)
    rows.sort(key=lambda r: (any(k.endswith('/exact') for k in r['flags']),
                             -sum(n for k, n in r['flags'].items() if k.endswith('nonexact'))))
    for r in rows:
        print('FIELD %-44s decl=%-16s fns X=%d -=%d flags %s' % (
            r['key'], r['decl'], r['exact_fns'], r['nonexact_fns'],
            ' '.join('%s:%d' % kv for kv in sorted(r['flags'].items()))))
        print('      forms', ' '.join('%s:%d' % kv for kv in sorted(r['forms'].items(), key=lambda kv: -kv[1])[:10]))
        for c in r['casts'][:6]:
            print('      cast', c)
    print('fields flagged', len(rows), 'of', len(by))
    if a.json:
        json.dump(rows, open(a.json, 'w'), indent=0)


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest='cmd', required=True)
    p = sub.add_parser('params')
    p.add_argument('--feall')
    p.add_argument('--json')
    p.add_argument('--all', action='store_true')
    p.add_argument('--fn', default='')
    f = sub.add_parser('fields')
    f.add_argument('typescan')
    f.add_argument('--imgtypes')
    f.add_argument('--field', default='')
    f.add_argument('--min', type=int, default=1)
    f.add_argument('--json')
    a = ap.parse_args()
    cmd_params(a) if a.cmd == 'params' else cmd_fields(a)


if __name__ == '__main__':
    main()
