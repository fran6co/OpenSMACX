#!/usr/bin/env python3
"""fam.py [--show KEY] [FILTER]: combinatorial reload-placement family (MATCHING_GUIDE 2.7 rule 8a).
A sampler loop draws x, y (y must lose its register and be cached in pieces), an `owner` test guards a
clobbering arm, then the JOIN test (on g4) and the uses of y after it.  For each variant prints where the
first reload of y after the arm sits:
  EDGE   on the arm's exit edges, before the join test (the join's other predecessors jump past it)
  JOIN   at the head of the join, before its test (no skip label between the reload and the test)
  LATE   after the join test, at the head of the block that first needs y
  NONE   no reload of y after the arm (y kept in a register or read from memory at each use)
plus the block (label) and jmp counts.  Axes: ARM (the clobbering arm), PRE (uses of y between the draw and
the owner test), JOIN (the join test), POST (the uses after it), AFTERLOOP (uses after the sampler)."""
import sys, os, re, itertools
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
sys.path.insert(0, os.path.dirname(os.path.dirname(H)) + '/inline')
import ib
from run import compact, HDR
PFX = os.environ.get('FE_PFX_BASE', '21')
ARM = {
 'brk':   'for (i = 9; i < 25; ++i) { x2 = x + ga[i]; y2 = y + gb[i]; if (r2(x2, y2)) continue; if (r2(y2, x2)) continue; f2(x2, y2); break; }',
 'nobrk': 'for (i = 9; i < 25; ++i) { x2 = x + ga[i]; y2 = y + gb[i]; if (r2(x2, y2)) continue; if (r2(y2, x2)) continue; f2(x2, y2); }',
 'brkvis': 'for (i = 9; i < 25; ++i) { x2 = x + ga[i]; y2 = y + gb[i]; if (r2(x2, y2)) continue; if (r2(y2, x2)) continue; int v = r2(x2, y2); if (v >= 0 && vis(v, g8)) f2(x2, y2); break; }',
 'brkvis1': 'for (i = 9; i < 25; ++i) { x2 = x + ga[i]; y2 = y + gb[i]; if (r2(x2, y2)) continue; if (r2(y2, x2)) continue; int v = r2(x2, y2); if (v >= 0 && vv[v].f == g8) f2(x2, y2); break; }',
 'brkg8': 'for (i = 9; i < 25; ++i) { x2 = x + ga[i]; y2 = y + gb[i]; if (r2(x2, y2)) continue; if (r2(y2, x2)) continue; int v = r2(x2, y2); if (v >= 0 && vv[v].f == g8 && vv[v].vis == g8) f2(x2, y2); break; }',
 'brkvis2': 'for (i = 9; i < 25; ++i) { x2 = x + ga[i]; y2 = y + gb[i]; if (r2(x2, y2)) continue; if (r2(y2, x2)) continue; int v; if (rnd(5) == 0 && g9) v = r2(15, x2); else v = r2(8, x2); if (v >= 0 && vis(v, g8)) f2(x2, y2); break; }',
 'brkexp2': 'for (i = 9; i < 25; ++i) { x2 = x + ga[i]; y2 = y + gb[i]; if (r2(x2, y2)) continue; if (r2(y2, x2)) continue; int v; if (rnd(5) == 0 && g9) v = r2(15, x2); else v = r2(8, x2); if (v >= 0 && ((vv[v].f == g8 && (vv[v].flags & 0x440) != 0x440) || (vv[v].vis & (1 << g8)))) f2(x2, y2); break; }',
 'brkvis3': 'for (i = 9; i < 25; ++i) { x2 = x + ga[i]; y2 = y + gb[i]; if (r2(x2, y2)) continue; if (r2(y2, x2)) continue; int v; if (rnd(5) == 0 && g9) v = r2(15, x2); else v = r2(8, x2); if (v >= 0 && vis(v, cg.fid)) f2(x2, y2); break; }',
 'brkvisb': 'for (i = 9; i < 25; ++i) { x2 = x + ga[i]; y2 = y + gb[i]; if (r2(x2, y2)) continue; if (r2(y2, x2)) continue; int v; if (rnd(5) == 0 && g9) v = r2(15, x2); else v = r2(8, x2); if (v >= 0 && visb(v, cg.fid)) f2(x2, y2); break; }',
 'brkexpb': 'for (i = 9; i < 25; ++i) { x2 = x + ga[i]; y2 = y + gb[i]; if (r2(x2, y2)) continue; if (r2(y2, x2)) continue; int v; if (rnd(5) == 0 && g9) v = r2(15, x2); else v = r2(8, x2); if (v >= 0 && ((vb[v].f == cg.fid && (vb[v].flags & 0x440) != 0x440) || (vb[v].vis & (1 << cg.fid)))) f2(x2, y2); break; }',
 'noy':   'for (i = 9; i < 25; ++i) { x2 = x + ga[i]; y2 = ga[i + 1]; if (r2(x2, y2)) continue; if (r2(y2, x2)) continue; f2(x2, y2); break; }',
 'ret':   'for (i = 9; i < 25; ++i) { x2 = x + ga[i]; y2 = y + gb[i]; if (r2(x2, y2)) continue; if (r2(y2, x2)) continue; f2(x2, y2); return 1; }',
}
PRE = {
 '0': '',
 # y not read between its draw and the owner test: no predecessor of the join holds a piece
 'n': 'NOY',
 '2': 'if (r2(x, y) >= 0) continue; ',
}
JOIN = {
 'one':   'if (owner >= 0 || g4) continue;',
 'or3':   'if (owner >= 0 || g4 <= 1 || g4 >= 6) continue;',
 'or3y':  'if (owner >= 0 || g4 <= 1 || g4 >= 6 || !gb[x + y * g6]) continue;',
 'plain': 'if (g4 == 3) continue;',
 'none':  '',
}
POST = {
 '1': 'f2(x, y);',
 '2': 'f3(x, y, 2); f3(y, x, y);',
 '2c': 'if (g7) f3(x, y, 2); else f3(y, x, y);',
}
AFTER = {
 '0': '',
 'y': '  f2(x, y); f2(y, x);\n',
}


def src(arm, pre, join, post, after, guard='owner > 0 && (g2 < 0 || g3 > 2)'):
    head = ('    x = rnd(g); y = rnd(g2); x = (y & 1) + x;\n'
            '    if (gb[x + y * g6]) continue;\n    ' + pre + '\n'
            '    int owner = r2(x, y);\n')
    if pre == 'NOY':
        head = ('    y = rnd(g2); x = rnd(g);\n'
                '    if (gb[x]) continue;\n'
                '    int owner = r2(x, g3);\n')
    return ('int att = 0; int x, y, i, x2, y2;\n  do {\n' + head +
            '    if (' + guard + ') { ' + arm + ' }\n'
            '    ' + join + '\n    ' + post + '\n'
            '  } while (++att < g5);\n' + after + '  return x;')


def classify(c):
    # first label after the arm's loop: find the last `jl`/`jne` back edge? use the arm's f2 call as anchor
    rel = re.compile(r'mov (e\w\w), _y\$\[ebp\]')
    k0 = max((k for k, s in enumerate(c) if 'r2@' in s), default=0)  # last r2 call: inside the arm
    kj = next((k for k in range(k0, len(c)) if re.search(r'\bg4\b', c[k])), None)
    if kj is None:   # join 'none'/'plain'
        kj = next((k for k in range(k0, len(c)) if re.search(r'\bg4\b|owner', c[k])), None)
    ku = next((k for k in range(k0, len(c)) if rel.match(c[k])), None)
    if ku is None:
        return 'NONE'
    if kj is None:
        return 'R@%d' % (ku - k0)
    if ku > kj:
        return 'LATE'
    # before the join test: on edges (a label between the reload and the test = the skip target of the
    # predecessors that already hold y) or at the join head (every predecessor passes through it)
    return 'EDGE' if any(c[k].endswith(':') for k in range(ku + 1, kj)) else 'JOIN'


def main():
    show = sys.argv[sys.argv.index('--show') + 1] if '--show' in sys.argv else None
    filt = [a for a in sys.argv[1:] if not a.startswith('--') and a != show]
    V = []
    for a, p, j, q, f in itertools.product(ARM, PRE, JOIN, POST, AFTER):
        key = '%s/%s/%s/%s/%s' % (a, p, j, q, f)
        if filt and not all(x in key for x in filt):
            continue
        V.append((key, src(ARM[a], PRE[p], JOIN[j], POST[q], AFTER[f])))
    names = {}
    text = HDR
    for n, (key, s) in enumerate(V):
        names['t%d' % n] = key
        text += 'int t%d(int a) {\n  %s\n}\n' % (n, s)
    asm, out = ib.compile_asm(None, PFX, text=text)
    F = {}
    for f in ib.functions(asm):
        m = re.match(r'\?(t\d+)@@', f[1])
        if m:
            F[m.group(1)] = f[2]
    for n, key in names.items():
        c = compact(F[n])
        nl = sum(1 for s in c if s.endswith(':'))
        nj = sum(1 for s in c if s.startswith('jmp'))
        print('%-28s %-5s blocks=%2d jmps=%d' % (key, classify(c), nl, nj))
        if show == key:
            print('   ' + '\n   '.join(c))


if __name__ == '__main__':
    main()
