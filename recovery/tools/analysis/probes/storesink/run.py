#!/usr/bin/env python3
"""run.py [name ...]: where VC6 puts the store of a value defined on two paths into a memory home
(BACKEND "Store per arm or at the join"): one store at the join (`mov [home], reg` after both paths
meet) or one store per arm (`mov [home], imm` / `mov [home], reg; jmp`).  Each variant is one cdecl
function; the home is forced to memory (address taken by `use_p(&v)` after the join, a struct
field, or a global) and the value is defined by an if/else, an inline with two returns, or an
in-place wrap.  Prints the stores to the home (or to the return temporary's `$T` slot) as
`bBLOCK store`, BLOCK counting labels before the store.
SHOW=1 prints the full listing.  FE_PFX_BASE selects the compiler prefix (default 21)."""
import sys, os, re
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)) + '/inline')
import ib
PFX = os.environ.get('FE_PFX_BASE', '21')
HDR = '''#include "probe.h"
void use_p(int *);
struct R { int l, t, r, b; };
void use_r(R *);
extern int gb;
inline int find(int k) { for (int i = 0; i < 128; i++) { if (ga[i] == k) return i; } return -1; }
inline int find_r(int k) { int r = -1; for (int i = 0; i < 128; i++) { if (ga[i] == k) { r = i; break; } } return r; }
inline int findp(int f, int k) { for (int i = 0; i < 128; i++) { int p = i < 64 ? i : f * 64 + (i - 64); if (ga[p] == k) return p; } return -1; }
inline int findc(int f, int k) { for (int i = 0; i < 128; i++) { int p = i < 64 ? i : f * 64 + (i - 64); if (ga[p] & 1 && (p >= 64 || cond()) && ga[p + 1] == k) return p; } return -1; }
struct P { int flags; char obs; short preq; char plan; };
extern P gp[];
int has(int, int);
int gplan(int f, int plan) { for (int i = 0; i < 128; i++) { int p = (i < 64) ? i : f * 64 + (i - 64); if (gp[p].flags & 1 && !(gp[p].obs & (1 << f)) && (p >= 64 || has(gp[p].preq, f)) && gp[p].plan == plan) return p; } return -1; }
enum E { E0, E1 = 1000 };
short gplan_s(int f, int plan);
inline int gp2(int f, int p) { return gplan(f, p); }
inline int rd(const int &x) { return x; }
inline void rd2(int *x) { use(*x); }
inline unsigned gplan_u(int f, int p) { return gplan(f, p); }
inline long gplan_l(int f, int p) { return gplan(f, p); }
inline int gtern(int f, int plan) { int i; int p = 0; for (i = 0; i < 128; i++) { p = (i < 64) ? i : f * 64 + (i - 64); if (gp[p].flags & 1 && !(gp[p].obs & (1 << f)) && (p >= 64 || has(gp[p].preq, f)) && gp[p].plan == plan) break; } return i < 128 ? p : -1; }
inline int gasg(int f, int plan) { int r; for (int i = 0; i < 128; i++) { int p = (i < 64) ? i : f * 64 + (i - 64); if (gp[p].flags & 1 && !(gp[p].obs & (1 << f)) && (p >= 64 || has(gp[p].preq, f)) && gp[p].plan == plan) return (r = p); } return (r = -1); }
static inline int gstat(int f, int plan) { return gplan(f, plan); }
__inline int g__in(int f, int plan) { return gplan(f, plan); }
inline int wmx(int x) { return (g & 1) ? x : x < 0 ? x + gb : x >= gb ? x - gb : x; }
inline int wref(const int &x) { return (g & 1) ? x : x < 0 ? x + gb : x >= gb ? x - gb : x; }
inline const int &cref(const int &x) { return x; }
inline int pick(int k) { if (ga[k]) return k + 1; return -1; }
inline int wrap(int x) { int r; if (!(g & 1)) { if (x < 0) r = x + gb; else if (x >= gb) r = x - gb; else r = x; } else r = x; return r; }
inline int wrap_in(int x) { if (!(g & 1)) { int b = gb; if (x < 0) x += b; else if (x >= b) x -= b; } return x; }
inline int xr(int x) { if (g & 1) return x; if (x < 0) return x + gb; if (x >= gb) return x - gb; return x; }
'''
# v is the home; a/b/c are parameters
V = {
    # --- if/else defining an address-taken local
    'ie_k':      'int v; if (a) v = 1; else v = 2; use_p(&v); return 0;',
    'ie_par':    'int v; if (a) v = b; else v = c; use_p(&v); return 0;',
    'ie_expr':   'int v; if (a) v = b + 1; else v = c * 3; use_p(&v); return 0;',
    'ie_call':   'int v; if (a) v = cond(); else v = 2; use_p(&v); return 0;',
    'ie_pre':    'int v = 2; if (a) v = b + 1; use_p(&v); return 0;',
    'ie_pre_k':  'int v = -1; if (a) v = 1; use_p(&v); return 0;',
    # --- inline with two returns
    'in_find':   'int v = find(a); use_p(&v); return 0;',
    'in_find_r': 'int v = find_r(a); use_p(&v); return 0;',
    'in_pick':   'int v = pick(a); use_p(&v); return 0;',
    'in_find_g': 'g2 = find(a); use(g2); return 0;',
    'in_find_s': 'R r; r.l = find(a); r.t = b; use_r(&r); return 0;',
    'in_find_l': 'int v = find(a); use(b); use(v); return 0;',
    'in_find_lc': 'int v = find(a); for (int i = 0; i < b; i++) use(i * c + v); use(v); return 0;',
    # --- wraps into a struct field
    'wr_s':      'R r; r.l = b - 1; r.r = c + 2; r.l = wrap(r.l); r.r = wrap(r.r); use_r(&r); return 0;',
    'wr_in_s':   'R r; r.l = b - 1; r.r = c + 2; r.l = wrap_in(r.l); r.r = wrap_in(r.r); use_r(&r); return 0;',
    'wr_xr_s':   'R r; r.l = b - 1; r.r = c + 2; r.l = xr(r.l); r.r = xr(r.r); use_r(&r); return 0;',
    'wr_in_x':   'R r; if (a) { r.l = b - 1; r.r = c + 2; } else { r.l = c; r.r = b + 1; } r.l = wrap_in(r.l); r.r = xr(r.r); use_r(&r); return 0;',
    'wr_v':      'int v = wrap(b - 1); use_p(&v); return 0;',
    'wr_in_v':   'int v = wrap_in(b - 1); use_p(&v); return 0;',
    'wr_xr_v':   'int v = xr(b - 1); use_p(&v); return 0;',
    # --- a register candidate pushed to memory by pressure (several hot values in a loop)
    'pr_find':   'int v = find(a); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); }  use(v); return 0;',
    'pr_find_r': 'int v = find_r(a); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); }  use(v); return 0;',
    'pr_ie':     'int v; if (a) v = b + 1; else v = c * 3; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); }  use(v); return 0;',
    'pr_ie_k':   'int v; if (a) v = 1; else v = -1; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); }  use(v); return 0;',
    'pr_pre':    'int v = -1; if (a) v = b + 1; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); }  use(v); return 0;',
    'pr_wr_in':  'int v = wrap_in(b - 1); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); }  use(v); return 0;',
    'pr_wr':     'int v = wrap(b - 1); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); }  use(v); return 0;',
    'pr_xr':     'int v = xr(b - 1); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); }  use(v); return 0;',
    'pr_find_u': 'int v = find(a); use(v); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); }  use(v); return 0;',
    'pr_find_x': 'int v; v = find(a); v += 0; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); }  use(v); return 0;',
    # --- one tail, only the destination's kind varies (BACKEND: store per arm or at the join)
    'k_reg':     'int v = find(a); use(b); use(v); return 0;',
    'k_addr':    'int v = find(a); use(b); use(v); use_p(&v); return 0;',
    'k_addr0':   'int v = find(a); use_p(&v); use(b); use(v); return 0;',
    'k_vol':     'volatile int v = find(a); use(b); use(v); return 0;',
    'k_glob':    'g2 = find(a); use(b); use(g2); return 0;',
    'k_field':   'R r; r.l = find(a); use(b); use(r.l); use_r(&r); return 0;',
    'k_field0':  'R r; r.l = find(a); use(b); use(r.l); return 0;',
    'k_arr':     'int v[2]; v[0] = find(a); use(b); use(v[0]); use_p(v); return 0;',
    'k_par':     'a = find(b); use(c); use(a); return 0;',
    'k_par_a':   'a = find(b); use(c); use(a); use_p(&a); return 0;',
    # --- the returned value is computed in the loop (get_plan's proto_id), with or without a call
    'p_reg':     'int v = findp(a, b); use(c); use(v); return 0;',
    'p_addr':    'int v = findp(a, b); use(c); use(v); use_p(&v); return 0;',
    'p_pr':      'int v = findp(a, b); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'c_reg':     'int v = findc(a, b); use(c); use(v); return 0;',
    'c_addr':    'int v = findc(a, b); use(c); use(v); use_p(&v); return 0;',
    'c_pr':      'int v = findc(a, b); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'c_arr':     'int v[2]; v[0] = findc(a, b); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v[0]); use_p(v); return 0;',
    'c_glob':    'g2 = findc(a, b); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(g2); return 0;',
    # --- get_plan's own shape (an out-of-line function /Ob2 expands), then a call
    'g_reg':     'int v = gplan(a, 6); int w = has(gp[3].preq, a) ? 3 : 4; use(w); use(v); return 0;',
    'g_addr':    'int v = gplan(a, 6); int w = has(gp[3].preq, a) ? 3 : 4; use(w); use(v); use_p(&v); return 0;',
    'g_pr':      'int v = gplan(a, 6); int w = has(gp[3].preq, a) ? 3 : 4; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(w); use(v); return 0;',
    'g_glob':    'g2 = gplan(a, 6); int w = has(gp[3].preq, a) ? 3 : 4; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(w); use(g2); return 0;',
    'g_two':     'int v = gplan(a, 6); int w = gplan(a, 3); if (w < 0) w = gplan(a, 1); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(w); use(v); return 0;',
    'g_two_a':   'int v = gplan(a, 6); int w = gplan(a, 3); if (w < 0) w = gplan(a, 1); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(w); use(v); use_p(&v); return 0;',
    # --- a spilled register candidate (pressure) with get_plan's shape: what keeps the return temp
    'q_base':    'int v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'q_arr':     'int v[2]; v[0] = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v[0]); return 0;',
    'q_ref':     'int v = gplan(a, 6); int &r = v; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(r); return 0;',
    'q_redef':   'int v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); v = cond(); use(v); return 0;',
    'q_redef0':  'int v = cond(); use(v); v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'q_twouse':  'int v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); use(v + 1); if (v >= 0) use(ga[v]); return 0;',
    'q_inloop':  'int v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } for (int j = 0; j < c; j++) if (ga[j] && v >= 0) use(ga[v]); return 0;',
    'q_cond':    'int v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } if (c) { if (v >= 0) { ga[v] |= 4; use(v); } } return 0;',
    'q_short':   'short v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'q_char':    'char v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'q_uns':     'unsigned v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'q_cast':    'int v = (int)(short)gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'q_expr':    'int v = gplan(a, 6) | 0; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'q_cmp':     'int v; if ((v = gplan(a, 6)) < -5) use(1); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    # --- conversions between the expanded return and the variable (no code vs code)
    'x_enum':    'E v = (E)gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'x_uint':    'int v = (int)(unsigned)gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'x_sint':    'int v = (signed)gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'x_cond':    'int v = gplan(a, 6) ? gplan(a, 6) : 0; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'x_neg':     'int v = -(-gplan(a, 6)); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'x_comma':   'int v = (use(0), gplan(a, 6)); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    # --- no-code alias marks: an inline taking the variable by reference/pointer, a two-level return
    'y_two':     'int v = gp2(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'y_ref':     'int v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(rd(v)); return 0;',
    'y_ptr':     'int v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } rd2(&v); return 0;',
    'y_vol':     'volatile int v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    # --- many expanded returns in one function: does coalescing stop after a count?
    'm_8': 'int v0 = gplan(a, 0); int v1 = gplan(a, 1); int v2 = gplan(a, 2); int v3 = gplan(a, 3); int v4 = gplan(a, 4); int v5 = gplan(a, 5); int v6 = gplan(a, 6); int v7 = gplan(a, 7); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v0); use(v1); use(v2); use(v3); use(v4); use(v5); use(v6); use(v7); return 0;',
    'm_16': 'int v0 = gplan(a, 0); int v1 = gplan(a, 1); int v2 = gplan(a, 2); int v3 = gplan(a, 3); int v4 = gplan(a, 4); int v5 = gplan(a, 5); int v6 = gplan(a, 6); int v7 = gplan(a, 7); int v8 = gplan(a, 8); int v9 = gplan(a, 9); int v10 = gplan(a, 10); int v11 = gplan(a, 11); int v12 = gplan(a, 12); int v13 = gplan(a, 13); int v14 = gplan(a, 14); int v15 = gplan(a, 15); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v0); use(v1); use(v2); use(v3); use(v4); use(v5); use(v6); use(v7); use(v8); use(v9); use(v10); use(v11); use(v12); use(v13); use(v14); use(v15); return 0;',
    'm_32': 'int v0 = gplan(a, 0); int v1 = gplan(a, 1); int v2 = gplan(a, 2); int v3 = gplan(a, 3); int v4 = gplan(a, 4); int v5 = gplan(a, 5); int v6 = gplan(a, 6); int v7 = gplan(a, 7); int v8 = gplan(a, 8); int v9 = gplan(a, 9); int v10 = gplan(a, 10); int v11 = gplan(a, 11); int v12 = gplan(a, 12); int v13 = gplan(a, 13); int v14 = gplan(a, 14); int v15 = gplan(a, 15); int v16 = gplan(a, 16); int v17 = gplan(a, 17); int v18 = gplan(a, 18); int v19 = gplan(a, 19); int v20 = gplan(a, 20); int v21 = gplan(a, 21); int v22 = gplan(a, 22); int v23 = gplan(a, 23); int v24 = gplan(a, 24); int v25 = gplan(a, 25); int v26 = gplan(a, 26); int v27 = gplan(a, 27); int v28 = gplan(a, 28); int v29 = gplan(a, 29); int v30 = gplan(a, 30); int v31 = gplan(a, 31); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v0); use(v1); use(v2); use(v3); use(v4); use(v5); use(v6); use(v7); use(v8); use(v9); use(v10); use(v11); use(v12); use(v13); use(v14); use(v15); use(v16); use(v17); use(v18); use(v19); use(v20); use(v21); use(v22); use(v23); use(v24); use(v25); use(v26); use(v27); use(v28); use(v29); use(v30); use(v31); return 0;',
    'm_48': 'int v0 = gplan(a, 0); int v1 = gplan(a, 1); int v2 = gplan(a, 2); int v3 = gplan(a, 3); int v4 = gplan(a, 4); int v5 = gplan(a, 5); int v6 = gplan(a, 6); int v7 = gplan(a, 7); int v8 = gplan(a, 8); int v9 = gplan(a, 9); int v10 = gplan(a, 10); int v11 = gplan(a, 11); int v12 = gplan(a, 12); int v13 = gplan(a, 13); int v14 = gplan(a, 14); int v15 = gplan(a, 15); int v16 = gplan(a, 16); int v17 = gplan(a, 17); int v18 = gplan(a, 18); int v19 = gplan(a, 19); int v20 = gplan(a, 20); int v21 = gplan(a, 21); int v22 = gplan(a, 22); int v23 = gplan(a, 23); int v24 = gplan(a, 24); int v25 = gplan(a, 25); int v26 = gplan(a, 26); int v27 = gplan(a, 27); int v28 = gplan(a, 28); int v29 = gplan(a, 29); int v30 = gplan(a, 30); int v31 = gplan(a, 31); int v32 = gplan(a, 32); int v33 = gplan(a, 33); int v34 = gplan(a, 34); int v35 = gplan(a, 35); int v36 = gplan(a, 36); int v37 = gplan(a, 37); int v38 = gplan(a, 38); int v39 = gplan(a, 39); int v40 = gplan(a, 40); int v41 = gplan(a, 41); int v42 = gplan(a, 42); int v43 = gplan(a, 43); int v44 = gplan(a, 44); int v45 = gplan(a, 45); int v46 = gplan(a, 46); int v47 = gplan(a, 47); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v0); use(v1); use(v2); use(v3); use(v4); use(v5); use(v6); use(v7); use(v8); use(v9); use(v10); use(v11); use(v12); use(v13); use(v14); use(v15); use(v16); use(v17); use(v18); use(v19); use(v20); use(v21); use(v22); use(v23); use(v24); use(v25); use(v26); use(v27); use(v28); use(v29); use(v30); use(v31); use(v32); use(v33); use(v34); use(v35); use(v36); use(v37); use(v38); use(v39); use(v40); use(v41); use(v42); use(v43); use(v44); use(v45); use(v46); use(v47); return 0;',
    # --- a separate return temp (type differs) and a variable with a second reaching definition
    'z_uns_def':  'unsigned v = gplan(a, 6); if (c) v = 5; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'z_uns_loop': 'unsigned v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } for (int j = 0; j < c; j++) { use(v); v = ga[j]; } return 0;',
    'z_int_def':  'int v = gplan(a, 6); if (c) v = 5; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'z_ref_def':  'int v = gplan(a, 6); if (c) v = 5; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(rd(v)); return 0;',
    # --- a separate return temp (type differs) with several uses: does forward substitution stop?
    'u_many':    'unsigned v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); use(v + 1); if (c) use(v * 2); use(ga[v]); return 0;',
    'u_loop':    'unsigned v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } for (int j = 0; j < c; j++) if (ga[j]) { use(ga[v]); use(v); } return 0;',
    'u_ret':     'int v = gplan_u(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'l_ret':     'int v = gplan_l(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'u_ret_def': 'int v = gplan_u(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } if (v < 3) use(v); return 0;',
    # --- parameters and conditional definitions as the destination
    'w_par':     'a = gplan(b, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(a); return 0;',
    'w_par_u':   'a = gplan_u(b, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(a); return 0;',
    'w_cond':    'int v = -1; if (c) v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'w_cond_u':  'int v = -1; if (c) v = gplan_u(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    # --- no-code conversions between an expanded int return and an int variable (BACKEND 86 rule 2)
    'n_ptr':     'int v = (int)(void *)gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'n_mul1':    'int v = gplan(a, 6) * 1; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'n_and':     'int v = gplan(a, 6) & 0xFFFFFFFF; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'n_shl0':    'int v = gplan(a, 6) << 0; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'n_i64':     'int v = (int)(__int64)gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'n_dbl':     'int v = (int)(double)gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'n_ushort':  'int v = (unsigned short)gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'n_short':   'int v = (short)gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    # --- r57: candidates for rule 2's no-code separate temporary (gplan shape r_*, wrap shape w_*)
    'r_tern': 'int v = gtern(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'r_asg': 'int v = gasg(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'r_chain': 'int w; int v = w = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'r_chain2': 'int w; int v; v = w = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); use(w); return 0;',
    'r_cond': 'int v; if ((v = gplan(a, 6)) < 0) use(1); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'r_reg': 'register int v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'r_stat': 'int v = gstat(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'r__in': 'int v = g__in(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'r_outer': 'int v = 0; use(c); { v = gplan(a, 6); } for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'r_outer2': 'int v; v = 0; v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'r_cref': 'int v = cref(gplan(a, 6)); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'w_base': 'int v = wmx(b + ga[a]); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'w_uns': 'unsigned v = (unsigned)wmx(b + ga[a]); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use((int)v); return 0;',
    'w_ref': 'int v = wref(b + ga[a]); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'w_chain': 'int w; int v = w = wmx(b + ga[a]); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'w_outer': 'int v = 0; use(c); v = wmx(b + ga[a]); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'w_cref': 'int v = cref(wmx(b + ga[a])); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    # --- r57: does a later expansion of the same inline (a shared return temporary) stop the forward copy?
    's_two_st': 'int v = gstat(a, 6); int w = gstat(b, 3); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(w); use(v); return 0;',
    's_two_u': 'unsigned v = gplan(a, 6); unsigned w = gplan(b, 3); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(w); use(v); return 0;',
    's_two_u2': 'unsigned v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } unsigned w = gplan(b, 3); use(w); use(v); return 0;',
    's_two_i': 'int v = gplan(a, 6); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } int w = gplan(b, 3); use(w); use(v); return 0;',
    's_wtwo': 'int v = wmx(b + ga[a]); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } int w = wmx(c + ga[b]); use(w); use(v); return 0;',
    's_wtwo_u': 'unsigned v = wmx(b + ga[a]); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } unsigned w = wmx(c + ga[b]); use(w); use(v); return 0;',
    # --- r57: the join store is the cross-jumped tail of identical per-arm stores (same register in every arm)
    't_same': 'int v = ga[a]; if (c) v += b; else v -= b; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    't_diff': 'int v; if (c) v = b + ga[a]; else v = ga[c] * 3; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    't_wbase': 'int v = wmx(b + ga[a]); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    't_win': 'int v = wrap_in(b + ga[a]); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    't_win2': 'int v = wrap_in(b + ga[a]); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } int w = wrap_in(c + ga[b]); use(w); use(v); return 0;',
    # --- r57: a body ?: (its value temporary joins once) against the same ternary returned by an inline
    'q_tern': 'const int t = b + ga[a]; int v = (g & 1) ? t : t < 0 ? t + gb : t >= gb ? t - gb : t; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'q_tern_k': 'int v = ga[a] ? b + 1 : -1; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'q_tern_s': 'int v = b + ga[a]; v = (g & 1) ? v : v < 0 ? v + gb : v >= gb ? v - gb : v; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'q_inl': 'const int t = b + ga[a]; int v = wmx(t); for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
    'q_if': 'const int t = b + ga[a]; int v; if (g & 1) v = t; else if (t < 0) v = t + gb; else if (t >= gb) v = t - gb; else v = t; for (int i = 0; i < b; i++) { int x = ga[i] + a, y = ga[i + 1] * c, z = ga[i + 2] - b, w = g2 + i; use(x); use(y); use(z); use(w); use(x + y + z + w + i); } use(v); return 0;',
}


def stores(L):
    """[(block, text)] of stores to a home, block = label count before it"""
    out = []
    blk = 0
    for l in L:
        if l.endswith(':'):
            blk += 1
            continue
        m = re.match(r'mov\s+(?:DWORD PTR )?(\S+),', l)
        if m and re.search(r'_v\d*\$|_r\$|\?g2@@|_a\$|\$T', m.group(1)) or (m and m.group(1).startswith('_v$')):
            out.append((blk, l))
    return out


if __name__ == '__main__':
    sel = sys.argv[1:] or list(V)
    src = HDR + ''.join('int %s(int a, int b, int c) {\n%s\n}\n' % (n, V[n]) for n in sel)
    asm, out = ib.compile_asm(None, PFX, text=src)
    F = {f[1]: f[2] for f in ib.functions(asm)}
    for n in sel:
        L = next((l for k, l in F.items() if ('?%s@@' % n) in k), None)
        if L is None:
            print(n, 'MISSING', out[-300:] if out else '')
            continue
        L = [l for l in L if not l.startswith(';')]
        st = stores(L)
        print('%-11s %s' % (n, ' | '.join('b%d %s' % (b, re.sub(r'\s+', ' ', t)) for b, t in st)))
        if os.environ.get('SHOW'):
            print('   ' + ' ; '.join(L))
