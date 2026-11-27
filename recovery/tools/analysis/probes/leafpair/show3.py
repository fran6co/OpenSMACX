import sys,re
# every add of two leaf registers: which global/field is the destination
for l in sys.stdin:
    n,_,b=l.partition('|')
    ins=[s.strip() for s in b.split(';')]
    reg={}; res=[]
    for s in ins:
        m=re.match(r'mov\s+(\w+), DWORD PTR (\S+)$',s)
        if m and ('MSt' in m.group(2) or 'GSt' in m.group(2) or 'PDs' in m.group(2) or 'GA' in m.group(2) or 'GB' in m.group(2)):
            g=m.group(2); reg[m.group(1)]=('S' if 'MSt' in g else 'T' if 'GSt' in g else 'A' if 'GA' in g else 'B' if 'GB' in g else ('F' if '988' in g else 'P')); continue
        m=re.match(r'add\s+(e\w\w), (e\w\w)$',s)
        if m and m.group(1) in reg and m.group(2) in reg: res.append(reg[m.group(1)]); reg={}
        m=re.match(r'mov\s+(e\w\w), ',s)
        if m and m.group(1) in reg: del reg[m.group(1)]
    print('%-16s %s'%(n.strip(),' '.join(res)))
