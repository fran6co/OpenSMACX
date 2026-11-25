#!/usr/bin/env python3
"""s05_size.py: does the after-call pairing `mov eax,[esi]; push 3; add eax,K; push eax` change with the amount of
code before it in the function (a scheduler window / function-size limit)? Prints the target site per filler count."""
import os, sys, re
HERE = os.path.dirname(os.path.abspath(__file__))
import run  # noqa: this directory's run.py
H = '''extern "C" __declspec(dllimport) long __stdcall IE(long *, long);
extern "C" void __stdcall Sd(int); extern int ga, gb, gc;
struct D { char pad[0x94]; int prog; long state; int flags; int a[64]; };
struct R { D *d; int x; int y; int z[64]; void m(int); };
'''
def body(n, kind):
    f = ''
    for i in range(n):
        if kind == 'call': f += 'Sd(x + %d);' % i
        elif kind == 'arith': f += 'z[%d] = d->a[%d] * y + x;' % (i % 64, (i * 7) % 64)
        elif kind == 'blocks': f += 'if (z[%d]) Sd(%d);' % (i % 64, i)
    return f + 'Sd(20); IE(&d->state, 3);'
src = H
NS = [0, 1, 2, 4, 8, 16, 32, 64, 128, 256]
for kind in ('call', 'arith', 'blocks'):
    for n in NS:
        src += 'void %s_%d(R *r) { r->m(%d); }\n' % (kind, n, n)
src = src.replace('void m(int);', 'void m(int);' + ''.join('void %s%d();' % (k, n) for k in ('call', 'arith', 'blocks') for n in NS))
for kind in ('call', 'arith', 'blocks'):
    for n in NS:
        src += 'void R::%s%d() { %s }\n' % (kind, n, body(n, kind))
p = os.environ.get('SCHED_TMP', '/tmp') + '/s05_size_gen.cpp'
open(p, 'w').write(src)
for name, ins in run.compile_fns(p, os.environ.get('FE_PFX_BASE', '0'), uv='--uv' in sys.argv):
    if '::' not in name: continue
    t = '; '.join(ins)
    m = re.search(r'push 20; call _Sd@4; (.*?)call', t)
    print('%-14s %d %s' % (name, len(ins), m.group(1) if m else '?'))
