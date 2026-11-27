import sys,re
# first pair: two leaf loads then 'add r, r' -> which leaf is the add destination
for l in sys.stdin:
    n,_,b=l.partition('|')
    ins=[s.strip() for s in b.split(';')]
    reg={}; res='?'
    for s in ins:
        m=re.match(r'mov\s+(\w+), DWORD PTR \?PDs@@3PAUPD@@A\[\w+\+(988|1004)\]',s)
        if m: reg[m.group(1)]='F' if m.group(2)=='988' else 'P'; continue
        m=re.match(r'add\s+(e\w\w), (e\w\w)$',s)
        if m and m.group(1) in reg and m.group(2) in reg: res=reg[m.group(1)]; break
        m=re.match(r'add\s+(e\w\w), DWORD PTR \?PDs@@3PAUPD@@A\[\w+\+(988|1004)\]',s)
        if m and m.group(1) in reg: res=reg[m.group(1)]+'(mem)'; break
    print('%-16s %s'%(n.strip(),res))
