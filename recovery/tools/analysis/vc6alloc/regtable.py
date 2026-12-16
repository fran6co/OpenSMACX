# regtable.py ASM LO HI : per basic block, callee-saved register holders (esi/edi/ebx) with what defines them
# (load from a frame home, copy, constant, arithmetic) and the frame stores of those registers. For the image
# register table of a stretch (sg, 2026-12-16).
import sys, re
f, lo, hi = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16)
rows = [(int(l.split(None,1)[0],16), l.split(None,1)[1].rstrip()) for l in open(f)]
rows = [r for r in rows if lo <= r[0] <= hi]
targets = set()
for o, t in rows:
    pass
# block starts: after a jcc/jmp, and incoming targets are unknown from text (labels masked) -> use jcc/jmp ends only
blocks, cur = [], []
for o, t in rows:
    cur.append((o, t))
    if t.startswith('j') or t.startswith('ret'):
        blocks.append(cur); cur = []
if cur: blocks.append(cur)
REGS = ('ebx', 'esi', 'edi')
for b in blocks:
    ev = []
    for o, t in b:
        m = re.match(r'(\w+) (e\w\w), (.*)', t)
        if m and m.group(2) in REGS and m.group(1) in ('mov', 'movsx', 'movzx', 'lea', 'xor', 'or', 'add', 'sub', 'inc', 'dec', 'shl', 'sar', 'imul', 'and'):
            src = m.group(3)
            kind = 'home' if re.match(r'dword ptr \[ebp - 0x\w+\]$', src) else src
            ev.append('%s<=%s%s' % (m.group(2), '' if m.group(1) == 'mov' else m.group(1) + ' ', kind if kind != 'home' else src.replace('dword ptr ', '')))
        m2 = re.match(r'mov dword ptr (\[ebp - 0x\w+\]), (ebx|esi|edi)$', t)
        if m2: ev.append('%s->%s' % (m2.group(2), m2.group(1)))
        if re.match(r'(inc|dec) (ebx|esi|edi)$', t): ev.append(t)
        if t.startswith('call'): ev.append('|call|')
    print('%5x-%5x  %s' % (b[0][0], b[-1][0], '  '.join(ev)))
