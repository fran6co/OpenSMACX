#!/usr/bin/env python3
"""fpchain.py: x87 order of `a * a * a` and `a * F * a` chains (ReportWin::draw_sat 0x0049F350) against the
pad count K before the chain and the operand kinds (global array, this-member array with a member index).
Prints per variant and K the chain's instruction shape.  Usage: uv run python fpchain.py [--kmax N]"""
import sys, os, re, argparse
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/inline')
import ib
PFX = os.environ.get('FE_PFX_BASE', '21')
H = ('extern float FA[16]; extern float F1; double sqrt(double); void mark(int); void uf(float);\n'
     'struct W { int pad[100]; int idx; float acc[16]; float k; void f(int n); };\n')
V = {
    'g_aaa': 'FA[n] = (float)sqrt(n); mark(7); FA[n] = (float)sqrt(1.0 / (FA[n] * FA[n] * FA[n])); mark(8);',
    'm_aaa': 'acc[idx] = (float)sqrt(n); mark(7); acc[idx] = (float)sqrt(1.0 / (acc[idx] * acc[idx] * acc[idx])); mark(8);',
    'm_aaa_noprior': 'mark(7); acc[idx] = (float)sqrt(1.0 / (acc[idx] * acc[idx] * acc[idx])); mark(8);',
    'm_aka': 'acc[idx] = (float)sqrt(n); mark(7); acc[idx] = acc[idx] * k * acc[idx]; mark(8);',
    'm_aka_loop': 'for (idx = 0; idx < 16; ++idx) { acc[idx] = (float)sqrt(n); mark(7); acc[idx] = acc[idx] * k * acc[idx]; mark(8); }',
    'm_aaa_loop': 'for (idx = 0; idx < 16; ++idx) { acc[idx] = (float)sqrt(n); mark(7); acc[idx] = (float)sqrt(1.0 / (acc[idx] * acc[idx] * acc[idx])); mark(8); }',
    'm_aaa_do': 'idx = 0; do { acc[idx] = (float)sqrt(n); mark(7); acc[idx] = (float)sqrt(1.0 / (acc[idx] * acc[idx] * acc[idx])); mark(8); ++idx; } while (idx < 16);',
    'm_aaa_while': 'idx = 0; while (idx < 16) { acc[idx] = (float)sqrt(n); mark(7); acc[idx] = (float)sqrt(1.0 / (acc[idx] * acc[idx] * acc[idx])); mark(8); ++idx; }',
    'l_aaa_loop': 'for (int i = 0; i < 16; ++i) { acc[i] = (float)sqrt(n); mark(7); acc[i] = (float)sqrt(1.0 / (acc[i] * acc[i] * acc[i])); mark(8); }',
    'm_aaa_loop_paren': 'for (idx = 0; idx < 16; ++idx) { acc[idx] = (float)sqrt(n); mark(7); acc[idx] = (float)sqrt(1.0 / (acc[idx] * (acc[idx] * acc[idx]))); mark(8); }',
    'm_aaa_loop_tmp': 'for (idx = 0; idx < 16; ++idx) { acc[idx] = (float)sqrt(n); mark(7); float a = acc[idx]; acc[idx] = (float)sqrt(1.0 / (a * a * a)); mark(8); }',
    'm_aaa_loop_ga': 'for (idx = 0; idx < 16; ++idx) { FA[idx] = (float)sqrt(n); mark(7); FA[idx] = (float)sqrt(1.0 / (FA[idx] * FA[idx] * FA[idx])); mark(8); }',
    'g_aaa_loopn': 'for (int i = 0; i < 16; ++i) { FA[i] = (float)sqrt(n); mark(7); FA[i] = (float)sqrt(1.0 / (FA[i] * FA[i] * FA[i])); mark(8); }',
    'm_aka_do': 'idx = 0; do { acc[idx] = (float)sqrt(n); mark(7); uf(acc[idx] * k * acc[idx]); mark(8); ++idx; } while (idx < 16);',
    'm_aka_for': 'for (idx = 0; idx < 16; ++idx) { acc[idx] = (float)sqrt(n); mark(7); uf(acc[idx] * k * acc[idx]); mark(8); }',
    'm_aka_flat': 'acc[idx] = (float)sqrt(n); mark(7); uf(acc[idx] * k * acc[idx]); mark(8);',
    'g_aka_flat': 'FA[n] = (float)sqrt(n); mark(7); uf(FA[n] * F1 * FA[n]); mark(8);',
    'm_aka_do_st': 'idx = 0; do { acc[idx] = (float)sqrt(n); mark(7); acc[idx] = acc[idx] * k * acc[idx]; uf(0); mark(8); ++idx; } while (idx < 16);',
    'm_fadd_x': '{K} float x = (float)n * F1; mark(7); uf(acc[idx] + x); mark(8); uf(x);',
    'm_fadd_xi': '{K} float x = (float)n * F1; mark(7); uf(acc[n] + x); mark(8); uf(x);',
    'g_fadd_x': '{K} float x = (float)n * F1; mark(7); uf(F1 + x); mark(8); uf(x);',
    'm_fadd_cse': '{K} FA[n] = (float)n * F1; mark(7); uf(acc[idx] + FA[n]); mark(8);',
    'm_fadd_larr': '{K} float px[16]; px[n] = (float)n * F1; mark(7); uf(acc[idx] + px[n]); mark(8); uf(px[3]);',
    'm_fadd_larr_i2': '{K} float px[16]; px[idx] = (float)n * F1; mark(7); uf(acc[idx] + px[idx]); mark(8); uf(px[3]);',
    'draw_sat_like': '{K} float px[16]; int i = idx; float a = (float)i; px[i] = a * F1; mark(7); uf(acc[idx] + px[idx]); mark(8); uf(px[3]);',
    'draw_sat_like2': '{K} float px[16]; idx = n; float a = (float)idx; px[idx] = a * F1; mark(7); uf(acc[idx] + px[idx]); mark(8); uf(px[3]);',
}


def shape(L):
    i = next(k for k, l in enumerate(L) if l == 'push 7'); j = next(k for k, l in enumerate(L) if l == 'push 8')
    out = []
    for l in L[i:j]:
        if (l.startswith('f') or 'PTR' in l) and not l.startswith('fstp QWORD'):
            l = re.sub(r'DWORD PTR (_\w+)\$\[e[bs]p\]', r'L:\1', l); l = re.sub(r'DWORD PTR \?(\w+)@@\S*', r'G:\1', l)
            l = re.sub(r'DWORD PTR \[(e\w\w)[^\]]*\]', r'm:[\1]', l); l = re.sub(r'DWORD PTR _\w+\$\[e[bs]p\+\w+\]', 'arr', l); out.append(l.replace('fmul ST(0), ST(1)', 'fmul st1'))
    return '; '.join(out)


ap = argparse.ArgumentParser(); ap.add_argument('--kmax', type=int, default=0); ap.add_argument('--step', type=int, default=8)
a = ap.parse_args()
src = H
for v, b in V.items():
    for K in range(0, a.kmax + 1, a.step):
        pad = ''.join('{ int d%d = n; } ' % q for q in range(K))
        b2 = b.replace('{K}', pad) if '{K}' in b else pad + b
        src += 'struct W_%s_%d : W { void g(int n); };\nvoid W_%s_%d::g(int n) { %s %s }\n' % (v, K, v, K, '', b2)
asm, _ = ib.compile_asm(None, PFX, text=src)
F = {}
for n, s, L in ib.functions(asm):
    m = re.search(r'W_(\w+?)_(\d+)::g', n)
    if m: F[(m.group(1), int(m.group(2)))] = [re.sub(r'\s+', ' ', l) for l in L]
for v in V:
    for K in range(0, a.kmax + 1, a.step):
        print('%-14s K=%-3d %s' % (v, K, shape(F[(v, K)])))
