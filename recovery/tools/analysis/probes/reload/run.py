#!/usr/bin/env python3
"""run.py [name ...]: where VC6 reloads a spilled variable's cached piece relative to a join
(MATCHING_GUIDE 2.7 rule 8a, 3.7 "Reload-skip block").
Each variant is one cdecl function.  The listing is compact (labels as Ln:, calls by name); a reload
`mov reg, DWORD PTR _v$[ebp]` of a watched variable (default `y`) is marked `<<`, and a `jmp` that lands
just after such a reload (a skip jump) is marked `>>`.  The summary counts the watched reloads, the
blocks (labels) and the `jmp`s.  SHOW=1 prints the raw listing.  FE_PFX_BASE selects the compiler lane."""
import sys, os, re
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)) + '/inline')
import ib
PFX = os.environ.get('FE_PFX_BASE', '21')
WATCH = os.environ.get('WATCH', 'y')
HDR = '''#include "probe.h"
int r1(int); int r2(int, int); void f2(int, int); void f3(int, int, int); int rnd(int);
extern int gb[];
struct M { unsigned char a, b, v2, c; int bit; };
extern M *mt;
struct VV { unsigned char f, pad[3]; int flags; int vis; };
extern VV vv[];
struct CG { int pad[5]; int fid; }; extern CG cg;
static int vis2(int v, int f) {
  if (vv[v].f == f && (vv[v].flags & 0x440) != 0x440) return 1;
  if (vv[v].vis & (1 << f)) return 1;
  return 0;
}
static bool vis(int v, int f) { return vis2(v, f); }
struct VB { int a, b, c; unsigned char pad[2], f, q; short flags; short s2; int d; unsigned char e[3], vis; int z[5]; };
extern VB vb[];
static int visb2(int v, int f) {
  if (vb[v].f == f && (vb[v].flags & 0x440) != 0x440) return 1;
  if (vb[v].vis & (1 << f)) return 1;
  return 0;
}
static bool visb(int v, int f) { return visb2(v, f); }
inline int who(int x, int y) {
  M *t = &mt[(x >> 1) + y * g6];
  if (!(t->bit & 2)) return -1;
  int o = t->v2 & 0xF;
  return o >= 8 ? -1 : o;
}
'''
# The skeleton: a sampler loop; x/y are drawn, tested, an `owner` decides whether a
# clobbering inner loop runs; after a join both x and y are used again.
#   PRE   statements between the draw and the owner test
#   ARM   the inner loop (in an `if (owner > 0 && C)` arm)
#   JOIN  the join test
#   POST  the uses after the join
def sk(own='r2(x, y)', pre='', arm=None, join='if (owner >= 0 || g4) continue;', post='f3(x, y, 2);', guard='owner > 0 && (g2 < 0 || g3 > 2)', tail='', loop='do'):
    if arm is None:
        arm = ARM['brk']
    body = ('    x = rnd(g); y = rnd(g2); x = (y & 1) + x;\n'
            '    if (gb[x + y * g6]) continue;\n' + pre +
            '    int owner = ' + own + ';\n'
            '    if (' + guard + ') {\n' + arm + '    }\n'
            '    ' + join + '\n    ' + post + '\n')
    if loop == 'do':
        return 'int att = 0; int x, y, i, x2, y2;\n  do {\n' + body + '  } while (++att < g5);\n' + tail + '  return x;'
    return 'int att; int x, y, i, x2, y2;\n  for (att = 0; att < g5; ++att) {\n' + body + '  }\n' + tail + '  return x;'
ARM = {
 # break out after the first hit (alien_fauna)
 'brk': '      for (i = 9; i < 25; ++i) {\n        x2 = x + ga[i]; y2 = y + gb[i];\n        if (r2(x2, y2)) continue;\n        if (r2(y2, x2)) continue;\n        f2(x2, y2);\n        break;\n      }\n',
 # no break: normal exit only
 'nobrk': '      for (i = 9; i < 25; ++i) {\n        x2 = x + ga[i]; y2 = y + gb[i];\n        if (r2(x2, y2)) continue;\n        if (r2(y2, x2)) continue;\n        f2(x2, y2);\n      }\n',
 # break, the hit path also uses y after the call
 'brk_usey': '      for (i = 9; i < 25; ++i) {\n        x2 = x + ga[i]; y2 = y + gb[i];\n        if (r2(x2, y2)) continue;\n        if (r2(y2, x2)) continue;\n        f2(x2, y);\n        break;\n      }\n',
 # no loop: one clobbering call
 'call': '      f2(x, 0); i = r2(g7, g8); use(i); use(i + g9);\n',
 # no loop, no call: an arm that clobbers esi-ish with pressure
 'none': '      use(1);\n',
}
V = {
 'af':        sk(),
 'af_for':    sk(loop='for'),
 'nobrk':     sk(arm=ARM['nobrk']),
 'brk_usey':  sk(arm=ARM['brk_usey']),
 'call':      sk(arm=ARM['call']),
 'none':      sk(arm=ARM['none']),
 # the join test grows before the first use of y
 'join3':     sk(join='if (owner >= 0 || g4 <= 1 || g4 >= 6) continue;'),
 'join_y4':   sk(join='if (owner >= 0 || g4 <= 1 || g4 >= 6 || !gb[x + y * g6]) continue;'),
 'join_y4t':  sk(join='if (owner >= 0 || g4 <= 1 || g4 >= 6 || !gb[x + y * g6]) continue;', tail='  f2(x, y);\n'),
 'tail':      sk(tail='  f2(x, y);\n'),
 'who':       sk(own='who(x, y)'),
 'who_y4t':   sk(own='who(x, y)', join='if (owner >= 0 || g4 <= 1 || g4 >= 6 || !gb[x + y * g6]) continue;', tail='  f2(x, y);\n'),
 'who_x2':    sk(own='who(x, y)', join='if (owner >= 0 || g4 <= 1 || g4 >= 6 || !gb[x + y * g6]) continue;', post='f3(x, y, 2); if (r1(x)) f2(x2, y2);', tail='  f2(x, y);\n'),
 'who_x2b':   sk(own='who(x, y)', join='if (owner >= 0 || g4 <= 1 || g4 >= 6 || !(mt[(x >> 1) + y * g6].bit & 4) || r2(x, y)) continue;', post='f3(x, y, 2); if (r1(x)) f2(x2, y2);', tail='  f2(x, y);\n'),
 'join_y4t_nb': sk(arm=ARM['nobrk'], join='if (owner >= 0 || g4 <= 1 || g4 >= 6 || !gb[x + y * g6]) continue;', tail='  f2(x, y);\n'),
}


def compact(L):
    out = []
    for l in L:
        if l.endswith(':'):
            out.append(l[:-1].split('$')[-1] + ':')
            continue
        m = re.match(r'(j\w+)\s+\$(\w+)', l)
        if m:
            out.append('%s %s' % (m.group(1), m.group(2).split('$')[-1]))
            continue
        s = re.sub(r'\?(\w+)@@\w+', r'\1', l).replace('DWORD PTR ', '').replace('\t', ' ')
        s = re.sub(r'^call (\w+)', r'call \1', s)
        out.append(s)
    return out


def annotate(c, watch):
    rel = re.compile(r'mov (e[a-ds][xi]|e[sd]i|ebx), _%s\$\[ebp\]' % re.escape(watch))
    after = set()
    for k, s in enumerate(c):
        if rel.match(s):
            if k + 1 < len(c) and c[k + 1].endswith(':'):
                after.add(c[k + 1][:-1])
    res = []
    n = nj = nl = 0
    for s in c:
        tag = ''
        if rel.match(s):
            tag = '<<'; n += 1
        m = re.match(r'j\w+ (\S+)', s)
        if m and m.group(1) in after:
            tag = '>>'
        if s.startswith('jmp'):
            nj += 1
        if s.endswith(':'):
            nl += 1
        res.append(tag + s)
    return res, n, nl, nj


def run(sel, watch=WATCH):
    src = HDR + ''.join('int %s(int a) {\n  %s\n}\n' % (n, V[n]) for n in sel)
    asm, out = ib.compile_asm(None, PFX, text=src)
    F = {f[1]: f[2] for f in ib.functions(asm)}
    res = {}
    for n in sel:
        L = next((l for k, l in F.items() if ('?%s@@' % n) in k), None)
        if L is None:
            print(n, 'MISSING', out[-300:] if out else '')
            continue
        c, nr, nl, nj = annotate(compact(L), watch)
        res[n] = (nr, nl, nj, c)
        print('== %-14s reloads(%s)=%d blocks=%d jmps=%d' % (n, watch, nr, nl, nj))
        if os.environ.get('SHOW') or len(sel) == 1:
            print('   ' + '\n   '.join(c))
    return res


if __name__ == '__main__':
    run(sys.argv[1:] or list(V))
