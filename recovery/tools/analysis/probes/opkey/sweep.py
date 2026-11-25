#!/usr/bin/env python3
"""sweep.py: one ordering key for commutative operands? (MATCHING_GUIDE 3.4 "Commutative operand order: one key")
For each operator form, a local x (or a pair x, y) is combined with a global / parameter / other local, and K dead
defs `{ int dK = n; }` are placed before x's definition (POS=pre) or after it (POS=post).  For each K the site's
printed form is reduced to which operand the compiler emitted first: `G` (the global loaded into the destination /
the address base), `x`, `y`, `n` (parameter).  Usage: uv run python sweep.py [FORM ...] [--kmax N] [--pos pre|post]
(FE_PFX_BASE, default 21).  Forms are in FORMS below."""
import sys, os, re, argparse
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/inline')
import ib
PFX = os.environ.get('FE_PFX_BASE', '21')
H = ('extern int G1, G2; extern unsigned char Gb[4096]; extern float F1, F2; extern float FA[16]; struct S { float m[16]; int k; void f(int); }; int r(int); void u(int); void uf(float);\n'
     'void mark(int);\n')
# name: (params, body with {X} = x definition, {Y} = optional y definition, site between mark(7) and mark(8))
FORMS = {
    'add_xG':  ('int n', '{X} mark(7); u(x + G1); mark(8); u(x);'),
    'add_Gx':  ('int n', '{X} mark(7); u(G1 + x); mark(8); u(x);'),
    'imul_xG': ('int n', '{X} mark(7); u(x * G1); mark(8); u(x);'),
    'and_xG':  ('int n', '{X} mark(7); u(x & G1); mark(8); u(x);'),
    'or_xG':   ('int n', '{X} mark(7); u(x | G1); mark(8); u(x);'),
    'xor_xG':  ('int n', '{X} mark(7); u(x ^ G1); mark(8); u(x);'),
    'mem_xG':  ('int n', '{X} mark(7); u(Gb[x + G1]); mark(8); u(x);'),
    'add_xn':  ('int n', '{X} mark(7); u(x + n); mark(8); u(x); u(n);'),
    'mem_xn':  ('int n', '{X} mark(7); u(Gb[x + n]); mark(8); u(x); u(n);'),
    'imul_xn': ('int n', '{X} mark(7); u(x * n); mark(8); u(x); u(n);'),
    'add_xy':  ('int n', 'int y = r(2); {X} mark(7); u(x + y); mark(8); u(x); u(y);'),
    'mem_xy':  ('int n', 'int y = r(2); {X} mark(7); u(Gb[x + y]); mark(8); u(x); u(y);'),
    'imul_xy': ('int n', 'int y = r(2); {X} mark(7); u(x * y); mark(8); u(x); u(y);'),
    'add_xG_3p': ('int n, int p2, int p3', '{X} mark(7); u(x + G1); mark(8); u(x); u(p2 + p3);'),
    'add_xG_0p': ('', '{X} mark(7); u(x + G1); mark(8); u(x);'),
    'add_nG':  ('int n', '{X} mark(7); u(n + G1); mark(8); u(n); u(x);'),
    'imul_nG': ('int n', '{X} mark(7); u(n * G1); mark(8); u(n); u(x);'),
    'add_GG':  ('int n', '{X} mark(7); u(G1 + G2); mark(8); u(G1); u(G2); u(x);'),
    'add_yx_pre': ('int n', '{X} int y = r(2); mark(7); u(x + y); mark(8); u(x); u(y);'),
    'add_xT':  ('int n', '{X} int t = r(3); mark(7); u(x + (t >> 1)); mark(8); u(x); u(t);'),
    'add_cseG': ('int n', '{X} int q = r(2); mark(7); u(G1 + x * q); mark(8); u(x * q);'),
    'fadd_cseF': ('int n', '{X} float a = (float)x; FA[n] = a * F2; mark(7); uf(F1 + FA[n]); mark(8); uf(F1);'),
    'fmul_aba': ('int n', '{X} float a = (float)x; FA[n] = a; mark(7); uf(FA[n] * F1 * FA[n]); mark(8); uf(F1);'),
    'fmul_aaa': ('int n', '{X} FA[n] = (float)x; mark(7); uf(FA[n] * FA[n] * FA[n]); mark(8); uf(F1);'),
    'add_xG9_late': ('int n', '{X} extern int G9; mark(7); u(x + G9); mark(8); u(x);'),
    'add_xG_decl_after': ('int n', '{X} mark(7); u(x + G1); mark(8); u(x);'),
    'add_decl_yx_def_xy': ('int n', 'int y; {X} y = r(2); mark(7); u(x + y); mark(8); u(x); u(y);'),
    'add_decl_xy_def_yx': ('int n', 'int x; int y = r(2); {X0} x = r(1); mark(7); u(x + y); mark(8); u(x); u(y);'),
    'add_x_pad_y': ('int n', 'int x = r(1); {X0} int y = r(2); mark(7); u(x + y); mark(8); u(x); u(y);'),
    'mem_x_pad_y': ('int n', 'int x = r(1); {X0} int y = r(2); mark(7); u(Gb[x + y]); mark(8); u(x); u(y);'),
    'add_n_pad_y': ('int n', '{X0} int y = r(2); mark(7); u(n + y); mark(8); u(n); u(y);'),
    'add_cse_z': ('int n', '{X} int q = r(2); int z = r(3); mark(7); u(z + x * q); mark(8); u(x * q); u(z);'),
    'add_z_cse': ('int n', 'int z = r(3); {X} int q = r(2); mark(7); u(z + x * q); mark(8); u(x * q); u(z);'),
    'mem_cse_z': ('int n', '{X} int q = r(2); int z = r(3); mark(7); u(Gb[z + x * q]); mark(8); u(x * q); u(z);'),
    'fmul_xF': ('int n', 'float x = (float)r(1); mark(7); uf(x * F1); mark(8); uf(x);'),
    'fadd_xF': ('int n', 'float x = (float)r(1); mark(7); uf(x + F1); mark(8); uf(x);'),
    'fadd_xyF': ('int n', 'float y = (float)r(2); float x = (float)r(1); mark(7); uf(x + y); mark(8); uf(x); uf(y);'),
}


def site(lines):
    try:
        i0 = next(k for k, l in enumerate(lines) if l == 'push 7')
        i = next(k for k in range(i0, len(lines)) if 'mark@@' in lines[k]) + 1
        j = next(k for k, l in enumerate(lines) if l == 'push 8')
    except StopIteration:
        return []
    return [l for l in lines[i:j] if not l.startswith('push') and not l.startswith('call') and not l.startswith('add esp')
            and not l.startswith('fstp') and not l.startswith('sub esp')]


def first(seq, regs):
    """which operand the operation takes first: the origin (G global, x / y local, n parameter) of the
    destination register of `op d, s`, of the base of `[a+b]`, or of the fld operand; `m` when the destination
    already held x and the global is the second operand of the first op"""
    org = {v: k for k, v in regs.items()}
    def o(t):
        if '?G1@@' in t or '?F1@@' in t: return 'G'
        return org.get(t, '?')
    for l in seq:
        m = re.match(r'(\w+) ([^,]+)(?:, (.*))?$', l)
        if not m: continue
        mn, a, b = m.groups()
        mm = re.search(r'\[(e\w\w)\+(e\w\w)', l.replace(' ', ''))
        if mm and '*' not in l.split('[', 1)[1].split('+')[1][:4]:
            return org.get(mm.group(1), '?')
        if mn == 'mov' and b is not None:
            org[a] = o(b); continue
        if mn == 'fld':
            return o(a)
        if mn in ('xor',) and a == b: continue
        if mn in ('add', 'imul', 'and', 'or', 'xor', 'sub', 'cmp'):
            return org.get(a, o(a))
    return '?'


def regs_of(lines):
    """register/slot holding the r(1) result (x) and r(2) result (y): the `mov R, eax` after the call"""
    out = {}
    for k, l in enumerate(lines):
        if l in ('push 1', 'push 2'):
            name = 'x' if l == 'push 1' else 'y'
            for l2 in lines[k + 2:k + 9]:
                m = re.match(r'mov\s+(\S+), eax$', l2)
                if m: out[name] = m.group(1); break
                if l2.startswith('fild') or l2.startswith('fst'):
                    out[name] = 'st'; break
            out.setdefault(name, 'eax')
    out['n'] = 'DWORD PTR _n$[ebp]'
    return out


def run(forms, kmax, pos, show=False):
    src = H
    names = []
    for f in forms:
        par, body = FORMS[f]
        for K in range(kmax + 1):
            pad = ''.join('{ int d%d = %s; } ' % (q, 'n' if 'int n' in par else str(q)) for q in range(K))
            xdef = 'int x = r(1); '
            b = body.replace('{X0}', pad).replace('{X}', pad + xdef if pos == 'pre' else xdef + pad)
            if 'float x' in b:
                b = (pad if pos == 'pre' else '') + b
            src += 'void %s_%d(%s) { %s }\n' % (f, K, par, b)
            names.append((f, K))
    asm, _ = ib.compile_asm(None, PFX, text=src)
    F = {n.split('(')[0].split()[-1]: [re.sub(r'\s+', ' ', l) for l in L] for n, s, L in ib.functions(asm)}
    for f in forms:
        row = ''
        for K in range(kmax + 1):
            L = F['%s_%d' % (f, K)]
            s = site(L)
            row += first(s, regs_of(L))[0]
            if show and K in (0, kmax): print('   ', f, K, s)
        print('%-10s %s' % (f, row))


if __name__ == '__main__':
    ap = argparse.ArgumentParser(); ap.add_argument('forms', nargs='*'); ap.add_argument('--kmax', type=int, default=40)
    ap.add_argument('--pos', default='pre'); ap.add_argument('--show', action='store_true')
    a = ap.parse_args()
    run(a.forms or list(FORMS), a.kmax, a.pos, a.show)
