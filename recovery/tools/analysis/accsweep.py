import json,re,os,subprocess,sys,threading,queue
from concurrent.futures import ThreadPoolExecutor
W='/home/fran6co/code/OpenSMACX/.opensmacx/worktrees/r41-b'
S='/tmp/claude-1000/-home-fran6co-code-OpenSMACX/be235c8c-71b6-49f3-abea-875f51ac16da/scratchpad/r45b'
os.chdir(W)
acc={}  # field -> set(names)
rx=re.compile(r"\b([a-z_][A-Za-z0-9_]*)\(\)\s*(const)?\s*\{\s*return\s+(this->)?([A-Za-z_][A-Za-z0-9_]*)\s*;\s*\}")
for root,_,fs in os.walk('src'):
    for f in fs:
        if f.endswith('.h'):
            for m in rx.finditer(open(os.path.join(root,f),encoding='latin-1').read()):
                acc.setdefault(m.group(4),set()).add(m.group(1))
d=json.load(open(S+'/base.json'))
bad=[r for r in d if not r.get('exact') and r.get('diff') is not None]
jobs=[]
files={}
for r in bad:
    u=r['unit']
    if u not in files: files[u]=open(u,encoding='latin-1').read().split('\n')
    L=files[u]
    idx=[i for i,l in enumerate(L) if re.search(r'ORIGINAL: 0x'+r['addr'],l,re.I)]
    if not idx: continue
    i=idx[0]; j=i+1
    while j<len(L) and 'ORIGINAL: 0x' not in L[j]: j+=1
    # find body start: first line with '{' after a non-comment line
    for k in range(i,j):
        line=L[k]
        if line.strip().startswith('//') or line.strip().startswith('*'): continue
        for fld,names in acc.items():
            for m in re.finditer(r'(?<![A-Za-z0-9_])((?:[A-Za-z_][A-Za-z0-9_\[\]\.]*?(?:\.|->))?)'+re.escape(fld)+r'\b(?!\s*(=[^=]|\+=|-=|\+\+|--|\|=|&=|\())',line):
                pre=line[:m.start()]
                if pre.rstrip().endswith('&') and not pre.rstrip().endswith('&&'): continue
                if 'RECOVERY' in line: continue
                for nm in names:
                    new=line[:m.start()]+m.group(1)+nm+'()'+line[m.end():]
                    jobs.append((r['unit'],r['addr'],r['sym'],r['diff'],k,line,new,fld,nm))
print(len(jobs),'jobs',file=sys.stderr)
if len(sys.argv)>1 and sys.argv[1]=='--list':
    for j in jobs: print(j[0],j[1],j[3],'L%d'%(j[4]+1),j[7],'->',j[8])
    sys.exit()
LQ=queue.Queue()
for l in range(10): LQ.put(l)
def run(n_job):
    n,(u,a,sym,base,k,old,new,fld,nm)=n_job
    t=list(files[u]); t[k]=new
    p='%s/acc_%d%s'%(S,n,os.path.splitext(u)[1])
    open(p,'w',encoding='latin-1').write('\n'.join(t))
    lane=LQ.get()
    try:
        r=subprocess.run(['uv','run','python','recovery/tools/fe.py',u,'0x'+a,'--src',p,'--quiet'],env=dict(os.environ,FE_PFX_BASE=str(lane)),capture_output=True,text=True)
    finally: LQ.put(lane)
    os.remove(p)
    m=re.search(r'diff=(\d+)',r.stdout+r.stderr)
    return (u,a,sym,base,k+1,fld,nm,int(m.group(1)) if m else None)
with ThreadPoolExecutor(10) as ex:
    for res in ex.map(run,enumerate(jobs)):
        u,a,sym,base,ln,fld,nm,v=res
        tag='WIN' if v is not None and v<base else ('ERR' if v is None else ('same' if v==base else 'worse'))
        print(tag,u,a,sym[:40],'L%d'%ln,fld,'->',nm,base,'->',v,flush=True)
