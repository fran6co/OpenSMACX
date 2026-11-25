#!/usr/bin/env python3
"""s11_window.py: does the post-call pairing `mov eax,[esi]; push 3; add; push` depend on how many instructions
precede it in its block (a scheduling-window boundary)? K stores to distinct globals in front of `Sd(20);`, and
K stores after the IE call."""
import os, sys, re
import run
H = '''extern "C" __declspec(dllimport) long __stdcall IE(long *, long);
extern "C" void __stdcall Sd(int); extern int g[64];
struct D { char pad[0x94]; int prog; long state; int flags; };
struct R { D *d; int x; %s };
'''
src = ''
decl = ''
for k in range(0, 80):
    decl += 'void b%d(); void a%d();' % (k, k)
    src += 'void R::b%d() { %s Sd(20); IE(&d->state, 3); }\n' % (k, ''.join('g[%d] = x;' % i for i in range(k)))
    src += 'void R::a%d() { Sd(20); IE(&d->state, 3); %s }\n' % (k, ''.join('g[%d] = x;' % i for i in range(k)))
p = os.environ.get('SCHED_TMP', '/tmp') + '/s11_gen.cpp'
open(p, 'w').write(H % decl + src)
res = {}
for name, ins in run.compile_fns(p, os.environ.get('FE_PFX_BASE', '0'), uv='--uv' in sys.argv):
    t = '; '.join(ins)
    m = re.search(r'call _Sd@4; (.*?)call', t)
    s = m.group(1) if m else '?'
    form = 'A' if re.match(r'mov (\w+), d \[esi\]; push 3; add', s) else ('B' if re.match(r'mov (\w+), d \[esi\]; add \w+, 152; push 3', s) else s)
    res[name] = form
for pre in ('b', 'a'):
    print(pre, ''.join(res.get('R::%s%d' % (pre, k), '?')[0] for k in range(80))); [print(' ', k, res['R::%s%d' % (pre, k)]) for k in range(80) if res.get('R::%s%d' % (pre, k)) not in ('A',)]
