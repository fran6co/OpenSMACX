#!/usr/bin/env python3
"""run.py [name ...]: zero-code costed references (gt2 r150). Each variant is one cdecl function `int NAME(int a, int b, int c)`;
prints its compact listing so a reference that the allocator saw but the final code lacks shows up as a missing
instruction (compare against the `*_ref` control).  The priority side is measured with cpprobe.py on post.spec.
FE_PFX_BASE selects the compiler prefix (default 21)."""
import sys, os, re
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(H) + '/crossjump'); sys.path.insert(0, os.path.dirname(os.path.dirname(H)) + '/inline')
import ib
from run import compact
PFX = os.environ.get('FE_PFX_BASE', '21')
HDR = '''extern int va, vb; extern void f0(); extern void f1(int); extern void f2(int, int); extern int g, g2;
'''
V = {
 # 9.3a cross-jump control: b used in both arm tails, merged after allocation
 'xj_ref':   'int v = va; if (a) { f1(1); } else { f1(2); } f1(v); f1(v); return 0;',
 'xj':       'int v = va; if (a) { f1(1); f1(v); } else { f1(2); f1(v); } f1(v); return 0;',
 # 0x1073cdb9 hoisting: identical heads of both arms (second branch run)
 'hoist_ref':'int v = va; f1(v); if (a) { f1(1); } else { f1(2); } f1(v); return 0;',
 'hoist':    'int v = va; if (a) { f1(v); f1(1); } else { f1(v); f1(2); } f1(v); return 0;',
 # 0x1073cca8 jump threading: a test implied by the jump that reaches it, its arm unreachable afterwards
 'thr_ref':  'int v = va; if (v) { f1(1); } f1(v); return 0;',
 'thr_else': 'int v = va; if (v) { f1(1); } else if (v) { f1(v); } f1(v); return 0;',
 'thr_seq':  'int v = va; if (!v) goto L; f1(1); if (v) f1(2); L: f1(v); return 0;',
 'thr_and':  'int v = va; if (v && a) { f1(1); } else if (v && b) { f1(2); } f1(v); return 0;',
 'thr_ne':   'int v = va; if (v == 3) { f1(1); } else if (v == 3) { f1(v); } f1(v); return 0;',
 'thr_two':  'int v = va; if (v) { f1(1); if (v) f1(2); } f1(v); return 0;',
 # peephole self-copy: a copy that survives globopt and coalesces
 'cp_ref':   'int v = va; int t; if (a) t = 5; else t = 7; f1(t); f1(v); return 0;',
 'cp':       'int v = va; int t; if (a) t = v; else t = 7; f1(t); f1(v); return 0;',
 # whole-arm merges: identical arms (front end or cross-jump + hoist), does the test survive?
 'full_id':  'int v = va; if (a) { f1(1); f1(v); } else { f1(1); f1(v); } f1(v); return 0;',
 'full_call':'int v = va; if (a) { f1(v); } else { f1(v); } f1(v); return 0;',
 'full_v':   'int v = va; if (v) { f1(1); f1(v); } else { f1(1); f1(v); } f1(v); return 0;',
 'full_b':   'int v = va; if (b) { f2(v, 1); } else { f2(v, 1); } f1(v); return 0;',
 # split heads: one hoisted statement then different tails
 'hoist2':   'int v = va; if (a) { f1(v); f1(v); f1(1); } else { f1(v); f1(v); f1(2); } f1(v); return 0;',
 'hoist_g':  'int v = va; if (a) { g = v; f1(1); } else { g = v; f1(2); } f1(v); return 0;',
 # arm order (pred-list order for the region partition): does placement restore the layout?
 'ord_a':    'int v = va; if (a) { f1(1); } else { f1(2); f1(v); } f1(v); return 0;',
 'ord_b':    'int v = va; if (!a) { f1(2); f1(v); } else { f1(1); } f1(v); return 0;',
 'ord_c':    'int v = va; if (a > 3) { f1(1); return v; } f1(2); return 0;',
 'ord_d':    'int v = va; if (a <= 3) { f1(2); return 0; } f1(1); return v;',
 'ord_e':    'int v = va; for (int i = 0; i < b; i++) { if (a == i) continue; f1(i); f1(v); } return 0;',
 'ord_f':    'int v = va; for (int i = 0; i < b; i++) { if (a != i) { f1(i); f1(v); } } return 0;',
 # dead store of a register value (store sinking 0x1073d59d / dead store)
 'ss':       'int v = va; if (a) { g = v; } else { g = v; } f1(v); return 0;',
}
if __name__ == '__main__':
    sel = sys.argv[1:] or list(V)
    src = HDR + ''.join('int %s(int a, int b, int c) {\n%s\n}\n' % (n, V[n]) for n in sel)
    asm, out = ib.compile_asm(None, PFX, text=src)
    F = {f[1]: f[2] for f in ib.functions(asm)}
    for n in sel:
        L = next((l for k, l in F.items() if ('?%s@@' % n) in k), None)
        if L is None:
            print(n, 'MISSING', out[-300:] if out else ''); continue
        c = [s for s in compact(L) if not s.startswith(('push ebp', 'mov ebp', 'pop ebp'))]
        print('== %-10s %s\n   %s' % (n, V[n], ' ; '.join(c)))
