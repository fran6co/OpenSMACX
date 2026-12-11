#!/usr/bin/env python3
"""cmord.py <scratch> <unit> <0xADDR> [--src ALT.cpp] [--tag T] [--off OFF ...] [--all]
   cmord.py <scratch> --file probe.cpp '<decorated name>' [...]
The operand order of commutative instructions in one function: the lowering sort that decides it, per final
listing instruction (BACKEND "(next) g11", g11 r91).

VC6 lowering (0x1070bb6b) runs twice. Both runs re-key every operand and merge-sort the source list of a
commutative tuple in descending key order (0x107092cb, hook at rva 0x9451). For a register-register instruction
the list after the second run is final: its first operand is the one the MS listing prints first (a test's ModRM
reg field, which capstone and fe print second; the destination of and/or/xor/add/imul). Keys:
  0x01xxxxxx                 a tree temporary: the key of its defining tuple;
  0x2xxxx                    global memory;
  0x10000 | n*32             a local or parameter, n = symbol number (hashed from n = 0x800 on, opord.key_of) (parameters numbered last-to-first, then
                             locals in declaration order; a block-scoped `for (int i ...)` is a new symbol);
  0x10000 | ((n<<6) & 0xffff) a CSE / value-number temporary, n = value number (given at the expression's first
                             occurrence in statement order and reused function-wide; only n mod 1024 counts);
  0x10000 | ((t - 0x145 + fold(disp) + ((ikey & 0xff) << 8)) & 0xffff)
                             an indexed memory operand (kind 6, `[index*s + global + disp]`; 0x10709584), t = its
                             type word (+4; 0x14c for an int element), fold(d) = (d >> 16) ^ (d & 0xffff), ikey = the
                             key of its index operand (+0x28). Only the index key's low byte counts: an index value
                             number n gives (n mod 4) << 14 (int element, disp 0: 0x10007 / 0x14007 / 0x18007 /
                             0x1c007), an index symbol (n mod 8) << 13. So such a load loses to a local (0x10000|n*32)
                             only when its index value number is 0 mod 4 (sk r115, enemy_strategy L1078/L1079).
So a pair flips by renumbering: a value number moves when the expressions numbered before its first
occurrence change. When both operands are memory the order is not final here: a later spill of two same-round
pieces decides it (BACKEND 104.35); such instructions say so.
Prints each sorted tuple of the final listing (two-register forms only, unless --all) with both operands and,
when a value-number temporary is involved, the shifts d of that number that would reverse the pair. --swaps runs
fe first and keeps only the instructions whose operands the image has reversed (fe prints the r/m operand first,
so a reversed pair there is a reversed pair in the listing too).
--folded (with --off) also reports the address additions folded into a memory operand (`[base+index+disp]`):
they are sorted, then deleted, so the emission walk cannot place them; each is placed between the emitted tuples
sorted before and after it in the same lowering run (narrowest window first), with its operand keys and the
value-number or symbol shifts that reverse it (bf2, probe 0x59F9BD: value number 1e66 vs has_fac's offset symbol).
Run from the tracer's directory or set VC6TRACE_HOME to it; lane VC6TRACE_LANE."""
import sys, os, re, subprocess, argparse
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import vc6trace as V

HOOKS = ['lky 930d - ebx eax [esi+8] [esi+4] [esi+24] [[esi+28]+8] [[[esi+28]+14]+4] [[[esi+28]+14]+1c] [[[esi+28]+14]+14]',
         'srt 9451 - ebx [ebx+4] [eax+8] [eax+c] [[eax+14]+1c] [[eax+14]+14] [[eax]+8] [[eax]+c] [[[eax]+14]+1c] [[[eax]+14]+14]',
         'pbb bb6b - edx']
REG = r'(?:e?[abcd]x|[abcd][lh]|e?[sd]i|e?bp)'
COMM = {'test', 'and', 'or', 'xor', 'add', 'imul', 'adc'}
TWO = re.compile(r'^(\w+)\s+(%s)\s*,\s*(%s)$' % (REG, REG))


def fold(d):
    return ((d >> 16) ^ (d & 0xffff)) & 0xffff


def kind(key, n, dfn, idx=None):
    """(label, class, number) of one sorted operand; idx = (type, disp, index kind, index sym kind, index n, index def)
    from the lky hook for an indexed memory operand (kind 6)"""
    if key is None: return ('?', None, None)
    if idx and idx[0] is not None and idx[4] is not None and not idx[5]:
        t, d, ik, isk, inn = idx[0] & 0xffff, idx[1] or 0, idx[2], idx[3], idx[4]
        ikey = ((inn << 6) & 0xffff) if isk == 3 else skey(inn)
        if 0x10000 | ((t - 0x145 + fold(d) + ((ikey & 0xff) << 8)) & 0xffff) == key:
            return ('indexed load key %x (type %x disp %x, index %s %x)' % (key, t, d, 'value number' if isk == 3 else
                    'symbol #', inn), 'ix', (t, d, isk, inn))
    if key >= 0x1000000: return ('tree temp key %x' % key, 'tree', None)
    if 0x20000 <= key < 0x30000: return ('global key %x' % key, 'glob', None)
    low = key & 0xffff
    if n is not None and not dfn:
        if (n << 6) & 0xffff == low: return ('value number %x key %x' % (n, key), 'vn', n)
        if skey(n) == low: return ('symbol #%x key %x' % (n, key), 'sym', n)
    return ('key %x (n %s)' % (key, '?' if n is None else '%x' % n), None, n)


def skey(n):
    """a symbol's key: n*32 below 0x800, hashed above (opord.key_of)"""
    h = (n >> 16) ^ (n & 0xffff)
    return (((h & 0x7ff) << 5) ^ ((h << 5) >> 16)) & 0xffff


def vkey(c, n):
    if c == 'ix':
        t, d, isk, inn = n
        ikey = ((inn << 6) & 0xffff) if isk == 3 else skey(inn)
        return (t - 0x145 + fold(d) + ((ikey & 0xff) << 8)) & 0xffff
    return ((n << 6) & 0xffff) if c == 'vn' else skey(n)


def shifted(c, n, d):
    """a value number (or an indexed load's index value number) moved by d"""
    if c == 'ix': return (n[0], n[1], n[2], n[3] + d) if n[2] == 3 else n
    return n + d if c == 'vn' else n


def flips(a, b):
    """shifts d of a value number (a's, b's, or both when both are value numbers) that reverse a before b"""
    out = []
    for who in ('first', 'second', 'both'):
        mv = lambda o: o[1] == 'vn' or (o[1] == 'ix' and o[2][2] == 3)
        if who == 'first' and not mv(a): continue
        if who == 'second' and not mv(b): continue
        if who == 'both' and not (mv(a) and mv(b)): continue
        ds = []
        for d in range(-1023, 1024):
            na = shifted(a[1], a[2], d if who in ('first', 'both') else 0)
            nb = shifted(b[1], b[2], d if who in ('second', 'both') else 0)
            if min(x for x in ((na,) if not isinstance(na, tuple) else (na[3],)) + ((nb,) if not isinstance(nb, tuple) else (nb[3],))) < 0: continue
            if vkey(b[1], nb) > vkey(a[1], na): ds.append(d)
        rs = []; i = 0
        while i < len(ds):
            j = i
            while j + 1 < len(ds) and ds[j + 1] == ds[j] + 1: j += 1
            rs.append((min(abs(ds[i]), abs(ds[j])) if ds[i] * ds[j] > 0 else 0, '%+d..%+d' % (ds[i], ds[j]))); i = j + 1
        rs = [r for _, r in sorted(rs)]   # nearest shifts first (an indexed load flips every 4)
        out.append('%s %s' % (who, ', '.join(rs[:3]) if rs else 'never'))
    return out


def folded(srt, seq, tmap, lky, lst, want):
    """address additions folded into a memory operand (`[base + index + disp]`): the add tuple is sorted like any
    commutative tuple, its first operand becomes the base, then it is deleted and never emitted, so the emission walk
    cannot place it. A lowering run visits the tuples in block order, so a deleted sorted tuple lies between the emitted
    tuples sorted just before and just after it; each wanted offset gets the deleted additions whose window holds it,
    narrowest first (a window of one source line is the expansion itself)."""
    def off(t):
        w = tmap.get(t); return w.get('off') if w else None
    hits = {o: [] for o in want}
    for p, ts in sorted(seq.items()):
        emitted = [(i, off(t)) for i, t in enumerate(ts) if off(t) is not None]
        for i, t in enumerate(ts):
            if off(t) is not None or srt[t].get(p) is None: continue
            lo = ([o for j, o in emitted if j < i] or [-1])[-1]; hi = ([o for j, o in emitted if j > i] or [1 << 30])[0]
            if lo > hi: lo, hi = hi, lo
            for o in want:
                if lo < o <= hi: hits[o].append((hi - lo, p, t, lo, hi))
    print('\nfolded address additions (deleted after sorting), per wanted offset, narrowest window first:')
    ln = lambda o: lst['lines'].get(o, ('?', ''))[0]
    for o in sorted(want):
        rows = sorted(x for x in hits[o] if srt[x[2]][x[1]][1] in (0x16d,))   # opcode 0x16d: the integer add
        print('@%x L%s  %s' % (o, ln(o), lst['text'].get(o, '')))
        if not rows: print('      none'); continue
        rows = [x for x in rows if x[1] == max(srt[x[2]])] or rows   # its last sort is the one that counts
        for w, p, t, lo, hi in rows[:3]:
            v = srt[t][p]; ix = lky.get((t, p), {})
            A = kind(v[3], v[4], v[5], ix.get(v[3])); B = kind(v[7], v[8], v[9], ix.get(v[7]))
            print('      t%x pass%d window @%x..@%x (L%s..L%s): first (base) [%s]  second [%s]' % (t, p, lo, hi, ln(lo), ln(hi), A[0], B[0]))
            if A[1] in ('vn', 'sym', 'ix') and B[1] in ('vn', 'sym', 'ix') and \
                    ('vn' in (A[1], B[1]) or any(q[1] == 'ix' and q[2][2] == 3 for q in (A, B))):
                print('        reverses for value-number shift d: ' + '; '.join(flips(A, B)))
            elif A[1] == 'sym' and B[1] == 'sym':
                print('        two symbols: reverses only by renumbering (symbol numbers %x, %x)' % (A[2], B[2]))
            for who, q, r in (('first', A, B), ('second', B, A)):
                if q[1] != 'sym' or r[1] not in ('vn', 'sym', 'ix'): continue
                ds = [d for d in range(1, 2048) if (vkey('sym', q[2] + d) > vkey(r[1], r[2])) != (who == 'first')]
                rs = []; i = 0
                while i < len(ds):
                    j = i
                    while j + 1 < len(ds) and ds[j + 1] == ds[j] + 1: j += 1
                    rs.append('+%d..+%d' % (ds[i], ds[j])); i = j + 1
                print('        reverses for d symbols created before the %s operand only (symbol pads): %s' % (who, ', '.join(rs[:3]) or 'never'))


def swaps(a):
    """our listing offsets (hex) where fe shows the image with the same commutative instruction, operands reversed"""
    env = dict(os.environ, FE_SLIM=os.environ.get('FE_SLIM', '0'))
    cmd = ['uv', 'run', 'python', os.path.join(V.ROOT, 'recovery/tools/fe.py'), a.unit, a.func, '--ctx', '0']
    if a.src: cmd += ['--src', os.path.abspath(a.src)]
    p = subprocess.run(cmd, cwd=V.ROOT, env=env, capture_output=True, text=True)
    out = []
    for l in p.stdout.splitlines():
        if not l.startswith('!!') or '|' not in l: continue
        img, ours = (x.strip() for x in l[3:].split('|', 1))
        mi = re.match(r'[0-9a-f]+ (.*)$', img); mo = re.match(r'([0-9a-f]+)\s+(.*)$', ours)
        if not mi or not mo: continue
        ti, to = TWO.match(mi.group(1).replace(', ', ',').replace(',', ', ')), TWO.match(mo.group(2))
        if ti and to and ti.group(1) == to.group(1) in COMM and ti.group(2) == to.group(3) and ti.group(3) == to.group(2) \
                and ti.group(2) != ti.group(3):
            out.append(mo.group(1))
    return out


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('scratch'); ap.add_argument('unit', nargs='?'); ap.add_argument('func')
    ap.add_argument('--file'); ap.add_argument('--src'); ap.add_argument('--tag'); ap.add_argument('--flags')
    ap.add_argument('--off', nargs='*', default=[], help='listing offsets (hex) to report; default all')
    ap.add_argument('--all', action='store_true', help='also memory and immediate forms')
    ap.add_argument('--folded', action='store_true', help='with --off: also the address additions folded into a memory operand '
                    '(sorted, then deleted, so never emitted): each is placed in the window between the emitted tuples sorted '
                    'before and after it in the same lowering run; narrowest windows first')
    ap.add_argument('--swaps', action='store_true', help='unit mode: run fe (FE_SLIM=0, your FE_PFX_BASE) and report only the '
                    'instructions whose operands the image has in the other order')
    a = ap.parse_args()
    if a.swaps:
        if a.file: sys.exit('--swaps needs a unit and an address')
        a.off = a.off or swaps(a)
        if not a.off: print('no commutative register-register swap against the image'); return
    S = os.path.abspath(a.scratch)
    tag = a.tag or ('cm_' + re.sub(r'\W', '', a.func)[-12:])
    cmd = ['uv', 'run', 'python', os.environ.get('VC6TRACE_HOME', HERE) + '/vc6trace.py', S]
    cmd += ['--file', os.path.abspath(a.file), a.func] if a.file else [a.unit, a.func]
    if a.src: cmd += ['--src', os.path.abspath(a.src)]
    if a.flags: cmd += ['--flags', a.flags]
    cmd += ['--tag', tag]
    for h in HOOKS: cmd += ['--hook', h]
    p = subprocess.run(cmd, capture_output=True, text=True)
    log = '%s/trace/%s.log' % (S, tag); asm = '%s/trace/%s.asm' % (S, tag)
    if not os.path.exists(log): sys.exit('trace failed:\n' + (p.stdout + p.stderr)[-1500:])
    if a.file: name = a.func
    else:
        src = os.path.abspath(a.src) if a.src else os.path.join(V.ROOT, a.unit)
        name = V.decorated(open(src, errors='replace').read(), int(a.func, 16)) if a.func.lower().startswith('0x') else a.func
    ev = V.parse(log); text = {}
    lst = dict(lines=V.listing_lines(asm, name, text), text=text)
    tmap, _ = V.emission(ev, lst)
    srt = {}; npass = 0; lky = {}; seq = {}
    for nm, v in ev:
        if nm == 'pbb': npass = v[0] or npass
        elif nm == 'lky' and len(v) >= 9 and v[2] is not None and v[2] & 0xff == 6:
            # v: ebx(tuple) eax(key) kind type disp index-kind index-sym-kind index-n index-def
            lky.setdefault((v[0], npass), {})[v[1]] = (v[3], v[4], v[5] and v[5] & 0xff, v[6], v[7], v[8])
        elif nm == 'srt' and len(v) >= 10:
            # v: ebx(tuple) [ebx+4] [eax+8] key1 n1 def1 [[eax]+8] key2 n2 def2 (vc6trace drops none; '?' = None)
            srt.setdefault(v[0], {})[npass] = v
            seq.setdefault(npass, []).append(v[0])
    want = {int(x, 16) for x in a.off}
    rows = []
    for t, by in srt.items():
        w = tmap.get(t)
        if not w or w.get('off') is None: continue
        if want and w['off'] not in want: continue
        txt = w.get('text', '')
        two = TWO.match(txt)
        if not want and 2 not in by: continue   # sorted in pass 1 only: not the final list
        if not want and not a.all and not (two and two.group(1) in COMM and two.group(2) != two.group(3)): continue
        last = by[max(by)]
        ix = lky.get((t, max(by)), {})
        A = kind(last[3], last[4], last[5], ix.get(last[3])); B = kind(last[7], last[8], last[9], ix.get(last[7]))
        mem = A[1] == 'glob' or B[1] == 'glob'
        rows.append((w['off'], txt, max(by), A, B, mem, by))
    rows.sort()
    print('%d sorted tuples in the final listing of %s (%s)' % (len(rows), name, 'all forms' if a.all or want else 'two-register forms'))
    for off, txt, ps, A, B, mem, by in rows:
        ln = lst['lines'].get(off, ('?', ''))[0]
        print('@%x L%s  %-28s pass%d: first [%s]  second [%s]%s' % (off, ln, txt, ps, A[0], B[0], '\n      memory operand: not final here, the spill order of the two pieces decides (BACKEND 104.35)' if mem else ''))
        if TWO.match(txt):
            r = TWO.match(txt)
            print('      listing first = %s (%s), second = %s' % (r.group(2), 'reg field' if r.group(1) == 'test' else 'destination', r.group(3)))
        if A[1] in ('vn', 'sym', 'ix') and B[1] in ('vn', 'sym', 'ix') and \
                ('vn' in (A[1], B[1]) or any(o[1] == 'ix' and o[2][2] == 3 for o in (A, B))):
            print('      reverses for value-number shift d: ' + '; '.join(flips(A, B)))
        elif A[1] == 'sym' and B[1] == 'sym':
            print('      two symbols: reverses only by renumbering (symbol numbers %x, %x)' % (A[2], B[2]))
    if a.folded and want:
        folded(srt, seq, tmap, lky, lst, want)
    print('\nlisting: %s   raw log: %s' % (asm, log))


if __name__ == '__main__': main()
