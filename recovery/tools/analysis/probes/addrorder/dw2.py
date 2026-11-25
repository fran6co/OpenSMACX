#!/usr/bin/env python3
"""dw2.py: whole-loop variants of the design_workshop shape (see dw.py); prints the PlayersData operands and
whether the rest of the function equals the `std` variant (same=Y) so only clean flips count.
Usage: uv run python dw2.py   (FE_PFX_BASE, default 21)"""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/inline')
import ib
from dw import H, LOOP
PFX = os.environ.get('FE_PFX_BASE', '21')
H2 = H + 'inline int pact(int f, int p) { return PlayersData[f].act[p]; } inline int pque(int f, int p) { return PlayersData[f].que[p]; }\ninline int pact2(int p, int f) { return PlayersData[f].act[p]; } inline int pque2(int p, int f) { return PlayersData[f].que[p]; }\n'
STD = LOOP % dict(A='PlayersData[f].act[pid]', Q='PlayersData[f].que[pid]')
def rep(a, b, t=STD):
    assert a in t, a
    return t.replace(a, b)
V = [('std', STD),
     ('pid outside', rep('const int pid = f * 64 + slot;', 'pid = f * 64 + slot;').replace('int score;', 'int score;', 1).replace('if (mode != 0) {', 'int pid; if (mode != 0) {')),
     ('pid=slot+(f<<6)', rep('f * 64 + slot', 'slot + (f << 6)')),
     ('pid=(f<<6)+slot', rep('f * 64 + slot', '(f << 6) + slot')),
     ('pid=slot+f*64', rep('f * 64 + slot', 'slot + f * 64')),
     ('PD& p', rep('if (%s) continue;' % 'PlayersData[f].act[pid]', '{ PD &pd = PlayersData[f]; if (pd.act[pid]) continue; score = 900 - pd.que[pid]; }').replace('score = 900 - PlayersData[f].que[pid];', '')),
     ('PD* p', rep('if (%s) continue;' % 'PlayersData[f].act[pid]', '{ PD *pd = &PlayersData[f]; if (pd->act[pid]) continue; score = 900 - pd->que[pid]; }').replace('score = 900 - PlayersData[f].que[pid];', '')),
     ('act!=0', rep('if (PlayersData[f].act[pid]) continue;', 'if (PlayersData[f].act[pid] != 0) continue;')),
     ('que int', rep('score = 900 - PlayersData[f].que[pid];', 'score = 900 - (int)PlayersData[f].que[pid];')),
     ('f local', rep('const int pid', 'const int ff = f; const int pid')),
     ('64>slot', rep('slot < 64', '64 > slot')),
     ('obs first', rep('if (!(Veh[pid].obs & (1 << f))) continue;\n                if (PlayersData[f].act[pid]) continue;', 'if (PlayersData[f].act[pid]) continue;\n                if (!(Veh[pid].obs & (1 << f))) continue;')),
     ('|| test', rep('if (!(Veh[pid].obs & (1 << f))) continue;\n                if (PlayersData[f].act[pid]) continue;', 'if (!(Veh[pid].obs & (1 << f)) || PlayersData[f].act[pid]) continue;')),
     ('slot do', rep('for (int slot = 0; slot < 64; ++slot) {', 'int slot = 0; for (; slot < 64; ++slot) {')),
     ('Veh ptr', rep('if (Veh[pid].flags & 1) {', 'VP *vp = &Veh[pid]; if (vp->flags & 1) {').replace('Veh[pid].obs', 'vp->obs')),
     ('pid++ in for', rep('for (int slot = 0; slot < 64; ++slot) {\n            const int pid = f * 64 + slot;', 'int pid = f * 64; for (int slot = 0; slot < 64; ++slot, ++pid) {')),
     ('pid++ only', rep('for (int slot = 0; slot < 64; ++slot) {\n            const int pid = f * 64 + slot;', 'for (int pid = f * 64, slot = 0; slot < 64; ++slot, ++pid) {')),
     ('pid cnt', rep('for (int slot = 0; slot < 64; ++slot) {\n            const int pid = f * 64 + slot;', 'int pid = f * 64; for (int slot = 64; slot; --slot, ++pid) {')),
     ('inl fn', rep('PlayersData[f].act[pid]', 'pact(f, pid)').replace('PlayersData[f].que[pid]', 'pque(f, pid)')),
     ('inl fn2', rep('PlayersData[f].act[pid]', 'pact2(pid, f)').replace('PlayersData[f].que[pid]', 'pque2(pid, f)')),
     ('que via act', rep('PlayersData[f].que[pid]', 'PlayersData[f].act[pid + 512]')),
     ('score first', rep('if (PlayersData[f].act[pid]) continue;\n                score = 900 - PlayersData[f].que[pid];', 'score = 900 - PlayersData[f].que[pid];\n                if (PlayersData[f].act[pid]) continue;')),
     ('pid nonconst', rep('const int pid = f * 64 + slot;', 'int pid; pid = f * 64 + slot;')),
     ('best=f*64+slot', rep('best = pid;', 'best = f * 64 + slot;')),
     ('Veh[f*64+slot]', rep('Veh[pid].flags', 'Veh[f * 64 + slot].flags')),
     ('Veh all slotx', rep('Veh[pid]', 'Veh[f * 64 + slot]')),
     ('pid++ Veh slotx', rep('for (int slot = 0; slot < 64; ++slot) {\n            const int pid = f * 64 + slot;', 'int pid = f * 64; for (int slot = 0; slot < 64; ++slot, ++pid) {').replace('Veh[pid]', 'Veh[f * 64 + slot]')),
     ('pid++ Veh+best slotx', rep('for (int slot = 0; slot < 64; ++slot) {\n            const int pid = f * 64 + slot;', 'int pid = f * 64; for (int slot = 0; slot < 64; ++slot, ++pid) {').replace('Veh[pid]', 'Veh[f * 64 + slot]').replace('best = pid;', 'best = f * 64 + slot;')),
     ('pid++ PD only', rep('for (int slot = 0; slot < 64; ++slot) {\n            const int pid = f * 64 + slot;', 'int pid = f * 64; for (int slot = 0; slot < 64; ++slot, ++pid) { const int id = f * 64 + slot;').replace('Veh[pid]', 'Veh[id]').replace('best = pid;', 'best = id;')),
     ('pid2 local', rep('for (int slot = 0; slot < 64; ++slot) {\n            const int pid = f * 64 + slot;', 'for (int slot = 0; slot < 64; ++slot) {\n            const int pid = f * 64 + slot; int q = pid;').replace('.act[pid]', '.act[q]').replace('.que[pid]', '.que[q]')),
     ]
if __name__ == '__main__':
    src = H2
    for j, (k, t) in enumerate(V):
        src += 'int g%d(int f, int mode) { %s }\n' % (j, t)
    asm, _ = ib.compile_asm(None, PFX, text=src)
    F = {n.split('(')[0]: L for n, s, L in ib.functions(asm)}
    norm = lambda L: [re.sub(r'\$L\d+|\$\d+|PlayersData\S*\[[^\]]*\]', 'X', l) for l in L if not l.endswith(':')]
    base = norm(F['g0'])
    for j, (k, t) in enumerate(V):
        L = F['g%d' % j]
        acc = [re.search(r'\[([^\]]*)\]', l).group(1) for l in L if 'PlayersData' in l and '[' in l]
        print('%-16s same=%s %s' % (k, 'Y' if norm(L) == base else 'n%d' % len(L), ' | '.join(acc)))
