#!/usr/bin/env python3
"""run.py [name ...]: how VC6 passes a two-literal choice as a call argument (w3 r115, BACKEND 84.48).
t_*: a ternary written in the argument list, with the other arguments varied (constants, a global, a global
address, a function address, a function-pointer variable, a computed array element, parameters) and the
ternary in the first, second or last position.  i_*: the choice inside an inline helper.  two_*: an if/else
with one call per arm that differs only in the literal.  tail*: identical store tails at three or four sites.
Prints each function's listing on one line.  FE_PFX_BASE selects the compiler prefix (default 21).
Measured: every ternary and inline form selects the literal into a register first (`mov eax,A; jcc; mov eax,B`)
and then pushes all arguments; only the two-call if/else gives one merged call with the identical leading
pushes hoisted above the test and one push per arm (two_if, two_v; not two_go, whose arms end in a goto)."""
import sys, os, re
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)) + '/inline')
import ib
PFX = os.environ.get('FE_PFX_BASE', '21')
HDR = '''#include "probe.h"
struct Spr; struct Pl { int pad[8]; int flags; int pad2[3]; };
extern Pl P[]; extern Spr *Port[]; extern Spr *port1; extern Spr gspr;
int Xp(const char *label, int value, Spr *s, int (__cdecl *cb)());
int Xq(int value, const char *label, Spr *s, int (__cdecl *cb)());
int Xr(Spr *s, int (__cdecl *cb)(), int value, const char *label);
int __cdecl pw(); extern int (__cdecl *pwv)();
extern int G1, G2, G3, G4, G5, G6, G7, G8;
void f0(); void unl(); void tro(int, int, int, int);
inline const char *lab_t(int i) { return (P[i].flags & 0x80) ? "ALIEN" : "PLAIN"; }
inline const char *lab_if(int i) { if (P[i].flags & 0x80) return "ALIEN"; return "PLAIN"; }
inline const char *lab_ifn(int i) { if (!(P[i].flags & 0x80)) return "PLAIN"; return "ALIEN"; }
inline const char *lab_var(int i) { const char *s = "PLAIN"; if (P[i].flags & 0x80) s = "ALIEN"; return s; }
inline int is_al(int i) { return P[i].flags & 0x80; }
'''
C = 'P[g].flags & 0x80'
TERN = '(%s) ? "ALIEN" : "PLAIN"' % C
V = {
 # ternary argument, first argument (evaluated last)
 't_all':     'if (!Xp(%s, 0x100000, Port[a], pw)) return 0; use(1); return 1;' % TERN,
 't_neg':     'if (!Xp(!(%s) ? "PLAIN" : "ALIEN", 0x100000, Port[a], pw)) return 0; use(1); return 1;' % C,
 't_gport':   'if (!Xp(%s, 0x100000, port1, pw)) return 0; use(1); return 1;' % TERN,
 't_addr':    'if (!Xp(%s, 0x100000, &gspr, pw)) return 0; use(1); return 1;' % TERN,
 't_kk':      'if (!Xp(%s, 0x100000, 0, 0)) return 0; use(1); return 1;' % TERN,
 't_cbvar':   'if (!Xp(%s, 0x100000, Port[a], pwv)) return 0; use(1); return 1;' % TERN,
 't_val':     'if (!Xp(%s, b, Port[a], pw)) return 0; use(1); return 1;' % TERN,
 't_glob':    'if (!Xp(%s, g2, Port[g3], pw)) return 0; use(1); return 1;' % TERN,
 't_pos2':    'if (!Xq(0x100000, %s, Port[a], pw)) return 0; use(1); return 1;' % TERN,
 't_last':    'if (!Xr(Port[a], pw, 0x100000, %s)) return 0; use(1); return 1;' % TERN,
 't_stmt':    'Xp(%s, 0x100000, Port[a], pw); use(1); return 1;' % TERN,
 't_simple':  'if (!Xp(a ? "ALIEN" : "PLAIN", 0x100000, Port[b], pw)) return 0; use(1); return 1;',
 't_g':       'if (!Xp(g ? "ALIEN" : "PLAIN", 0x100000, Port[b], pw)) return 0; use(1); return 1;',
 't_portg':   'if (!Xp(%s, 0x100000, Port[g4], pw)) return 0; use(1); return 1;' % TERN,
 'i_t':   'if (!Xp(lab_t(g), 0x100000, Port[a], pw)) return 0; use(1); return 1;',
 'i_if':  'if (!Xp(lab_if(g), 0x100000, Port[a], pw)) return 0; use(1); return 1;',
 'i_ifn': 'if (!Xp(lab_ifn(g), 0x100000, Port[a], pw)) return 0; use(1); return 1;',
 'i_var': 'if (!Xp(lab_var(g), 0x100000, Port[a], pw)) return 0; use(1); return 1;',
 'i_isal': 'if (!Xp(is_al(g) ? "ALIEN" : "PLAIN", 0x100000, Port[a], pw)) return 0; use(1); return 1;',
 'two_if':  'if (P[g].flags & 0x80) { if (!Xp("ALIEN", 0x100000, Port[a], pw)) return 0; } else { if (!Xp("PLAIN", 0x100000, Port[a], pw)) return 0; } use(1); return 1;',
 'two_v':   'int r; if (P[g].flags & 0x80) r = Xp("ALIEN", 0x100000, Port[a], pw); else r = Xp("PLAIN", 0x100000, Port[a], pw); if (!r) return 0; use(1); return 1;',
 'two_go':  'if (P[g].flags & 0x80) { if (!Xp("ALIEN", 0x100000, Port[a], pw)) goto out; } else if (!Xp("PLAIN", 0x100000, Port[a], pw)) goto out; use(1); return 1; out: use(2); return 0;',
 # four sites with the same tail (communicate's A, A', B, C)
 'tail4': '''if (G1) { if (P[g].flags & 0x80) { if (!cond()) goto cont; f0(); unl(); G5 = G1; G1 = 0; G6 = 0; a = 1; G7 = 0; b = 1; goto cont; }
   else { if (!cond()) goto cont; tro(c, G1, 0x8000008, 0); unl(); G5 = G1; G1 = 0; G6 = 0; a = 1; G7 = 0; b = 1; goto cont; } }
 if (G2 && cond()) { f0(); unl(); G5 = G2; G2 = 0; G6 = 0; a = 1; G7 = 0; b = 1; goto cont; }
 if (G3 && cond()) { f0(); unl(); G5 = G3; G3 = 0; G6 = 0; a = 1; G7 = 0; b = 1; goto cont; }
 use(5);
cont: use(a); use(b); return 1;''',
 'tail3': '''if (G1 && cond()) { f0(); unl(); G5 = G1; G1 = 0; G6 = 0; a = 1; G7 = 0; b = 1; goto cont; }
 if (G2 && cond()) { f0(); unl(); G5 = G2; G2 = 0; G6 = 0; a = 1; G7 = 0; b = 1; goto cont; }
 if (G3 && cond()) { f0(); unl(); G5 = G3; G3 = 0; G6 = 0; a = 1; G7 = 0; b = 1; goto cont; }
 use(5);
cont: use(a); use(b); return 1;''',
 'tail3d': '''if (G1 && cond()) { f0(); tro(c, 1, 2, 3); G5 = G1; G1 = 0; G6 = 0; a = 1; G7 = 0; b = 1; goto cont; }
 if (G2 && cond()) { f0(); unl(); G5 = G2; G2 = 0; G6 = 0; a = 1; G7 = 0; b = 1; goto cont; }
 if (G3 && cond()) { f0(); f0(); G5 = G3; G3 = 0; G6 = 0; a = 1; G7 = 0; b = 1; goto cont; }
 use(5);
cont: use(a); use(b); return 1;''',
}
def compact(L):
    o=[]
    for l in L:
        l=re.sub(r'\?(\w+)@@\w+', r'\1', l).replace('DWORD PTR ','').replace('\t',' ').strip()
        l=re.sub(r'\$SG\d+','S',l); l=re.sub(r'OFFSET FLAT:','',l)
        o.append(l)
    return o
if __name__ == '__main__':
    sel = sys.argv[1:] or list(V)
    src = HDR + ''.join('int %s(int a, int b, int c) {\n%s\n}\n' % (n, V[n]) for n in sel)
    asm, out = ib.compile_asm(None, PFX, text=src)
    F = {f[1]: f[2] for f in ib.functions(asm)}
    for n in sel:
        L = next((l for k, l in F.items() if ('?%s@@' % n) in k), None)
        if L is None: print(n, 'MISSING'); continue
        print('== %s' % n); print('   ' + ' ; '.join(compact(L)))
