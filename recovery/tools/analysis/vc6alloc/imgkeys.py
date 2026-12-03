"""imgkeys.py TRACEBASE: the image's slots (our symbols grouped by image offset, from fe-aligned rows) with
their density keys from our counts (count*1000 / largest member size), in frame order.  In a re-sorted frame
(> 0x80) the keys must not rise from one slot to the next; each `<--` rise is a count or membership fact
(SLOTS.md, "Large frames ..." w4 r67).  Slots holding unbound compiler temps (`symN`) can rise for that
reason alone.  TRACEBASE is a trace's path without extension (.log/.asm/.fe, slotmodel trace/inverse)."""
import sys, os, re, collections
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
g=collections.defaultdict(list)
for i,t in target.items():
    if N[i]['kind']!=5: g[t.most_common(1)[0][0]].append(i)
unb=[s for s in syms if s['kind']!=5 and s['idx'] not in target]
print('unbound locals:',[(s['name'],s['idx'],s['count']) for s in unb])
prev=None
for o in sorted((o for o in g if o < 0), reverse=True):   # locals only (parameter homes are not sorted)
    c=sum(N[i]['count'] for i in g[o]); z=max(N[i]['size'] for i in g[o]); k=int(c*1000/z)
    fl='  <-- key above previous' if prev is not None and k>prev else ''
    print('%5d size %3d count %2d key %5d %s%s'%(o,z,c,k,' '.join('%s#%d(%d)'%(N[i]['name'],i,N[i]['count']) for i in g[o]),fl)); prev=k
