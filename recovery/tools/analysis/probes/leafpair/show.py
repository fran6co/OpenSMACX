import sys,re
for l in sys.stdin:
    n,_,b=l.partition('|')
    ins=[s.strip() for s in b.split(';')]
    out=[]
    for s in ins:
        m=re.match(r'mov\s+(\w+), DWORD PTR \?PDs@@3PAUPD@@A\[\w+\+(988|1004)\]',s)
        if m: out.append(('F' if m.group(2)=='988' else 'P')+':'+m.group(1))
        elif re.match(r'add\s+e\w\w, e\w\w$',s): out.append('ADD '+s.split(None,1)[1])
        elif 'push\t1' in s or 'push\t2' in s: out.append('|')
    print('%-16s'%n.strip(), ' '.join(out))
