#!/usr/bin/env python3
"""dw.py: the design_workshop 0x00583E30 shape `PlayersData[f].proto_id_active[f * 64 + slot]` in isolation.
The byte array is indexed by an induction value (esi = f*64 + slot) and the row offset (f * 0x20CC,
recomputed in the loop) is added to it with the array's displacement folded: `[row+pid+K]`.  Prints the
register pair of each such access as R (row first, the image's order) or P (pid first, ours) per prefix P.
Usage: uv run python dw.py   (FE_PFX_BASE, default 21)"""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/inline')
import ib
PFX = os.environ.get('FE_PFX_BASE', '21')
H = '''
struct PD { char pad[0x858]; unsigned char act[512]; unsigned char que[512]; char pad2[0x20CC - 0xC58];
  int ga(int i) { return act[i]; } int gq(int i) { return que[i]; } };
struct PD2 { char pad[0x858]; unsigned char act[8][64]; unsigned char que[8][64]; char pad2[0x20CC - 0xC58]; };
extern PD2 PlayersData2[8]; extern PD *PDp;
struct VP { int x; unsigned short flags; unsigned char obs; char pad[0x34 - 7]; };
extern PD PlayersData[8]; extern VP Veh[512]; int exec(int, int); void u(int); extern int G1, G2, G3; int r(int);
struct Pop { Pop(); ~Pop(); char b[16]; };
'''
LOOP = '''
    if (mode != 0) {
        int best_score = 0; int best = -1;
        for (int slot = 0; slot < 64; ++slot) {
            const int pid = f * 64 + slot;
            int score;
            if (Veh[pid].flags & 1) {
                if (!(Veh[pid].obs & (1 << f))) continue;
                if (%(A)s) continue;
                score = 900 - %(Q)s;
            } else score = 999;
            if (score > best_score) { best_score = score; best = pid; }
        }
        if (best >= 0) return exec(f, best);
    }
    return 0;
'''
SPELL = {'std': dict(A='PlayersData[f].act[pid]', Q='PlayersData[f].que[pid]'),
         'ptr': dict(A='(PlayersData[f].act + pid)[0]', Q='(PlayersData[f].que + pid)[0]'),
         'acc': dict(A='PlayersData[f].ga(pid)', Q='PlayersData[f].gq(pid)'),
         '2d': dict(A='PlayersData2[f].act[f][slot]', Q='PlayersData2[f].que[f][slot]'),
         'uns': dict(A='PlayersData[f].act[(unsigned)pid]', Q='PlayersData[f].que[(unsigned)pid]'),
         'ptrd': dict(A='PDp[f].act[pid]', Q='PDp[f].que[pid]'),
         'chp': dict(A='((unsigned char *)&PlayersData[f])[0x858 + pid]', Q='((unsigned char *)&PlayersData[f])[0xa58 + pid]'),
         'slotx': dict(A='PlayersData[f].act[f * 64 + slot]', Q='PlayersData[f].que[f * 64 + slot]')}
PRE0 = [('none', ''), ('Pop', 'Pop p;'), ('u(G1)', 'u(G1);'), ('u(G1)x2', 'u(G1); u(G2);'), ('u(G1)x3', 'u(G1); u(G2); u(G3);'),
       ('u(f+1)', 'u(f + 1);'), ('u(f+1)x2', 'u(f + 1); u(f + 2);'), ('u(f+1)x3', 'u(f + 1); u(f + 2); u(f + 3);'),
       ('u(f*3)', 'u(f * 3);'), ('u(r(f))', 'u(r(f));'), ('u(Veh[f].x)', 'u(Veh[f].x);'),
       ('u(PD[f].pad[0])', 'u(PlayersData[f].pad[0]);'), ('u(PD[mode].pad)', 'u(PlayersData[mode].pad[0]);'),
       ('u(PD[0].act[f])', 'u(PlayersData[0].act[f]);'), ('u(f<<6)', 'u(f << 6);'), ('u(f*0x20CC)', 'u(f * 0x20CC);')]
PRE = PRE0[:1] + PRE0[5:6]


def classify(lines):
    out = ''
    for l in lines:
        m = re.search(r'BYTE PTR _PlayersData\[(\w+)\+(\w+)\+\d+\]|BYTE PTR _PlayersData\+\d+\[(\w+)\+(\w+)\]', l)
        if m:
            a = m.group(1) or m.group(3)
            out += a + ' '
    return out


if __name__ == '__main__':
    src = H
    names = []
    for sp, d in SPELL.items():
        for j, (pn, p) in enumerate(PRE):
            n = 'f_%s_%d' % (sp, j)
            src += 'int %s(int f, int mode) { %s %s }\n' % (n, p, LOOP % d)
            names.append((sp, pn, n))
    asm, _ = ib.compile_asm(None, PFX, text=src)
    F = {n.split('(')[0]: L for n, s, L in ib.functions(asm)}
    for sp, pn, n in names:
        L = F[n]
        acc = [re.search(r'\[([^\]]*)\]', l).group(1) for l in L if 'PlayersData' in l or 'PDp' in l and '[' in l]
        print('%-4s %-16s %s' % (sp, pn, ' | '.join(acc)))
