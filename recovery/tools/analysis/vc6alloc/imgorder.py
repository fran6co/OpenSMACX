"""imgorder.py TRACEBASE [idx=count,...]: the image's membership taken as given; each slot is created at the
walk position of its first member (size, -count, last reference), sorted with qsort_order, and compared with
the image's slot order (SLOTS.md, "Large frames ..." w4 r67).  idx=count overrides counts.
  EXTRA=off:n,..  add n hidden counts to the image slot at off (a member ours lacks, e.g. an inline temp)
  SEARCH=1        single count changes ranked by mismatched positions
  GREEDY=n / MGREEDY=n  greedy count search (MGREEDY keeps the image's keys non-increasing)
  MOVES=1|2       single (and paired) moves in the creation order"""
import sys, re, collections, itertools, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../vc6trace'))
import slotmodel as S
T=sys.argv[1]; log=T+'.log'; asm=T+'.asm'; fe=T+'.fe'
P=S.parse_log(log); syms=P['syms']; kw=S.opts(P)
fsym=re.search(r'^FE \S+ (\S+)', open(fe).read(), re.M).group(1)
procs=[m.group(1) for m in re.finditer(r'^(\S+)\s+PROC', open(asm, errors='replace').read(), re.M)]
full=[p for p in procs if p.startswith(fsym)]
if fsym not in procs and len(full)==1: fsym=full[0]
img, lines = S.image_offsets(fe, asm, fsym, S.listing_offsets(asm, fsym))
homes=S.param_homes(asm, fsym)
S.lastref_order(log, syms)
d=S.resolve_params(S.replay(syms,**kw), syms, homes)
target,_=S.bind(img, lines, S.listing_offsets(asm,fsym), syms, d, S.symlines(log,asm,fsym))
N={s['idx']:s for s in syms}
pos={s['idx']:i for i,s in enumerate(syms)}
g=collections.defaultdict(list)
for i,t in target.items():
    if N[i]['kind']!=5: g[t.most_common(1)[0][0]].append(i)
offs=sorted((o for o in g if o<0),reverse=True)
EXTRA={int(a):int(b) for a,b in (x.split(":") for x in os.environ.get("EXTRA","").split(",") if x)}
def run(cnt):
    c=lambda i:cnt.get(i,N[i]['count'])
    wk=lambda i:(N[i]['size'],-c(i),N[i].get('last',pos[i]))
    slots=[dict(off=o,members=g[o],count=sum(c(i) for i in g[o])+EXTRA.get(o,0),size=max(N[i]['size'] for i in g[o]),first=min(wk(i) for i in g[o])) for o in offs]
    pre=sorted(slots,key=lambda s:s['first'])
    out=S.qsort_order(pre,S._key)
    return pre,out
def dist(cnt):
    _,out=run(cnt); return sum(1 for s,o in zip(out,offs) if s['off']!=o)
lab=lambda s:'/'.join('%s#%d'%(N[m]['name'],m) for m in s['members'])
cnt={}
for a in sys.argv[2:]:
    if '=' in a:
        for x in a.split(','):
            k,v=x.split('='); cnt[int(k)]=int(v)
pre,out=run(cnt)
print('mismatched positions', dist(cnt))
for i,(s,o) in enumerate(zip(out,offs)):
    if s['off']!=o: print('  %4d key %5d ours %-40s image %s'%(o,S._key(s),lab(s),lab([x for x in out if x['off']==o][0])))
if os.environ.get('SEARCH'):
    loc=[s for s in syms if s['kind']!=5 and s['idx'] in target]
    res=[]
    for s in loc:
        for r in (-2,-1,1,2):
            c2=dict(cnt); c2[s['idx']]=cnt.get(s['idx'],s['count'])+r
            if c2[s['idx']]>=1: res.append((dist(c2),s['name']+'#%d'%s['idx'],r))
    res.sort(); print(res[:20])
if os.environ.get('GREEDY'):
    loc=[s for s in syms if s['kind']!=5 and s['idx'] in target]
    cur=dict(cnt); best=dist(cur)
    for step in range(int(os.environ['GREEDY'])):
        opts=[]
        for s in loc:
            for r in (-2,-1,1,2):
                c2=dict(cur); c2[s['idx']]=cur.get(s['idx'],s['count'])+r
                if c2[s['idx']]<1: continue
                if c2[s['idx']]==s['count']: del c2[s['idx']]
                opts.append((dist(c2),sum(abs(v-N[k]['count']) for k,v in c2.items()),s['name']+'#%d'%s['idx'],r,c2))
        opts.sort(key=lambda x:(x[0],x[1]))
        if opts[0][0]>=best: break
        best=opts[0][0]; cur=opts[0][4]; print('step',step,best,opts[0][2],opts[0][3], [o[:4] for o in opts[1:5]])
    print('final',best,{('%s#%d'%(N[k]['name'],k)):(N[k]['count'],v) for k,v in cur.items()})
def mono(cnt):
    c=lambda i:cnt.get(i,N[i]['count'])
    ks=[int(sum(c(i) for i in g[o])*1000/max(N[i]['size'] for i in g[o])) for o in offs]
    return all(a>=b for a,b in zip(ks,ks[1:]))
if os.environ.get('MGREEDY'):
    loc=[s for s in syms if s['kind']!=5 and s['idx'] in target]
    cur=dict(cnt); print('start mono',mono(cur),dist(cur)); best=dist(cur)
    for step in range(int(os.environ['MGREEDY'])):
        opts=[]
        for s in loc:
            for r in (-2,-1,1,2):
                c2=dict(cur); c2[s['idx']]=cur.get(s['idx'],s['count'])+r
                if c2[s['idx']]<1: continue
                if c2[s['idx']]==s['count']: del c2[s['idx']]
                if not mono(c2): continue
                opts.append((dist(c2),sum(abs(v-N[k]['count']) for k,v in c2.items()),s['name']+'#%d'%s['idx'],r,c2))
        opts.sort(key=lambda x:(x[0],x[1]))
        if not opts or opts[0][0]>=best: break
        best=opts[0][0]; cur=opts[0][4]; print('step',step,best,opts[0][2],opts[0][3], [o[:4] for o in opts[1:6]])
    print('final',best,{('%s#%d'%(N[k]['name'],k)):(N[k]['count'],v) for k,v in cur.items()})
if os.environ.get('MOVES'):
    pre,_=run(cnt)
    def d2(p): return sum(1 for s,o in zip(S.qsort_order(p,S._key),offs) if s['off']!=o)
    n=len(pre); res=[]
    for i in range(n):
        for j in range(n):
            if i!=j:
                p=list(pre); x=p.pop(i); p.insert(j,x); res.append((d2(p),i,j,lab(x),lab(pre[j]),S._key(x)))
    res.sort(); print('creation-order single moves:'); [print('  ',r) for r in res[:12]]
    if os.environ['MOVES']=='2':
        cand=[(i,j) for _,i,j,*_ in res[:80]]; b2=[]
        for (i,j),(k,l) in itertools.combinations(cand,2):
            p=list(pre); x=p.pop(i); p.insert(j,x); y=p.pop(k); p.insert(l,y)
            b2.append((d2(p),lab(x),j,lab(y),l))
        b2.sort(); print('pairs:'); [print('  ',b) for b in b2[:12]]
    print('creation order:'); print('  '+' | '.join('%d:%s(%d)'%(k,lab(s),S._key(s)) for k,s in enumerate(pre)))
