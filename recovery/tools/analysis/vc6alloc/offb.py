#!/usr/bin/env python3
"""offb.py FE_ALL LISTING SYM : the rows outside smap.py's slot bijection, grouped by (our symbol, our offset,
image offset), with the source lines (from the /FAsc LISTING of the same compile, e.g. a vc6trace --tag run) and
which of our slots the image slot is matched to.  A group "ours X -> img Y (img slot is ours Z)" says the image
keeps that value with Z's members: a role split / merge lead (SLOTS.md, slot membership)."""
import sys,re,collections
fe,asm,sym=sys.argv[1:4]
ins={}; on=False; line=None; names=collections.defaultdict(list); pre=[]
for l in open(asm,errors='replace'):
    if not on:
        m=re.match(r'(\S+)\$ = (-?\d+)',l)
        if m: pre.append((m.group(1),int(m.group(2))))
        if l.startswith(sym+' PROC'):
            on=True
            for n,o in pre: names[o].append(n)
        elif re.match(r'\S+\s+PROC',l): pre=[]
        continue
    if l.startswith(sym+' ENDP'): break
    m=re.match(r'; (\d+)\s*:',l)
    if m: line=int(m.group(1)); continue
    m=re.match(r'\s+([0-9a-f]{5})\s+(?:[0-9a-f]{2} ?)+\s+(.*)',l)
    if m: ins[int(m.group(1),16)]=(m.group(2),line)
rows=[]; pairs=collections.defaultdict(collections.Counter)
for l in open(fe):
    if '|' not in l: continue
    a,b=l[2:].split('|',1)
    ra=re.findall(r'ebp ([-+]) (0x[0-9a-f]+|[0-9]+)\]',a); rb=re.findall(r'ebp ([-+]) (0x[0-9a-f]+|[0-9]+)\]',b)
    mo=re.match(r'\s*([0-9a-f]+)\s',b)
    if len(ra)==1 and len(rb)==1 and mo:
        ia=int(ra[0][1], 0)*(-1 if ra[0][0]=='-' else 1); ib=int(rb[0][1], 0)*(-1 if rb[0][0]=='-' else 1)
        oa=re.sub(r'ebp [-+] (?:0x[0-9a-f]+|[0-9]+)','S',a).split()[1:2]; ob=re.sub(r'ebp [-+] (?:0x[0-9a-f]+|[0-9]+)','S',b).split()[1:2]
        if oa==ob:
            pairs[ib][ia]+=1
            t,ln=ins.get(int(mo.group(1),16),('',None))
            nm=re.findall(r'(\w+)\$\d*\[ebp\]|([-\d]+)\+\[ebp\]',t)
            rows.append((ib,ia,ln,'/'.join(x[0] or x[1] for x in nm)))
P=sorted(((c,ib,ia) for ib in pairs for ia,c in pairs[ib].items()),reverse=True); ua=set(); ub=set(); M={}
for c,ib,ia in P:
    if ib in ub or ia in ua: continue
    ub.add(ib); ua.add(ia); M[ib]=ia
inv={v:k for k,v in M.items()}
g=collections.defaultdict(list)
for ib,ia,ln,nm in rows:
    if M.get(ib)!=ia: g[(nm or str(ib),ib,ia)].append(ln)
for (nm,ib,ia),ls in sorted(g.items(),key=lambda x:-len(x[1])):
    print('%-22s ours %5d -> img %5d (img slot is ours %s:%s) n=%d lines %s'%(nm,ib,ia,inv.get(ia),','.join(names.get(inv.get(ia),[]))[:30],len(ls),sorted(set(x for x in ls if x))[:10]))
