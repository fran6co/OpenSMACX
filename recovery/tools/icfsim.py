"""replay LINK's COMDAT folding choice: candidates in link order, msvcrt qsort by (size,relocs), first of each identical group stays"""
import re,struct,os,sys,json
R=os.getcwd()
def coff(d):
    n,=struct.unpack_from('<H',d,2); sp,ns=struct.unpack_from('<II',d,8); st=sp+18*ns; secs=[]
    for i in range(n):
        p=20+40*i; size,raw=struct.unpack_from('<II',d,p+16); nr,=struct.unpack_from('<H',d,p+32); ch,=struct.unpack_from('<I',d,p+36); rp,=struct.unpack_from('<I',d,p+24)
        secs.append([size,nr,ch,None,d[raw:raw+size] if raw else b'',rp,0])
    i=0; syms=[None]*ns; seen={}
    while i<ns:
        p=sp+18*i; nm=d[p:p+8]
        if nm[:4]==b'\0\0\0\0': o=st+struct.unpack_from('<I',nm,4)[0]; nm=d[o:d.index(b'\0',o)]
        nm=nm.rstrip(b'\0').decode('latin1'); v,sn,ty,sc,na=struct.unpack_from('<IhHBB',d,p+8); syms[i]=(nm,v,sn,sc)
        if sn>0:
            s=secs[sn-1]
            if sc==3 and na and v==0 and sn not in seen: seen[sn]=1; s[6]=d[p+18+14]
            elif s[2]&0x1000 and s[3] is None and sn in seen: s[3]=nm if sc==2 else nm+'@@static'
        i+=1+na
    return secs,syms,d
def archive(path):
    d=open(path,'rb').read(); p=8; o={}; L=b''
    while p+60<=len(d):
        h=d[p:p+60]; n=h[:16].decode('latin1').rstrip(); s=int(h[48:58]); b=d[p+60:p+60+s]
        if n=='//': L=b
        elif n!='/':
            if n[0]=='/': k=int(n[1:]); e=min(x for x in (L.find(b'\0',k),L.find(b'\n',k),len(L)) if x>=0); n=L[k:e].decode('latin1')
            o.setdefault(re.split(r'[\\/]',n.rstrip('/'))[-1].lower(),b)
        p+=60+s+(s&1)
    return o
def order(verbose='build/recovery/lnk/verbose.txt',link='build/recovery/link.txt'):
    """[(label, bytes)] in the order the linker reads objects"""
    t=open(link).read(); t=t[t.index('/cmake/toolchain/vc6-link'):].split(' && ')[0]; O=[]
    for x in t.split():
        if x.endswith('.obj'): O.append((os.path.basename(x),open(x if x[0]=='/' else f'{R}/build/{x}','rb').read()))
    libs={}; seen=set()
    for m in re.finditer(r'Loaded (\S+?)\(([^)]+)\)',open(verbose,errors='replace').read()):
        l,o=m[1],m[2]; o=re.split(r'[\\/]',o)[-1].lower()
        if (l,o) in seen or not o.endswith('.obj'): continue
        seen.add((l,o))
        if l not in libs:
            c=[p for p in (f'{R}/build/{l}',*(f'{r}/{f}' for r in (os.path.expanduser('~/.cache/opensmacx/toolchain/vc6/LIB'),f'{R}/build/libs/jackal',f'{R}/build/libs/uv', f'{R}/build/libs/uv/unrecovered',f'{R}/build/jackal') if os.path.isdir(r) for f in os.listdir(r) if f.lower()==os.path.basename(l).lower())) if os.path.exists(p)]
            libs[l]=archive(c[0]) if c else {}
        if o in libs[l]: O.append((o,libs[l][o]))
    return O
def scan(d):
    """[(size,relocs,name,selection,section,parent)] of one object's code COMDATs"""
    S,Y,_=coff(d); par={}; sp,ns=struct.unpack_from('<II',d,8); i=0
    while i<ns:
        p=sp+18*i; v,sn,ty,sc,na=struct.unpack_from('<IhHBB',d,p+8)
        if sc==3 and na and v==0 and sn>0 and sn not in par: par[sn]=struct.unpack_from('<H',d,p+18+12)[0]
        i+=1+na
    return [(s[0],s[1],s[3],s[6],k,par.get(k)) for k,s in enumerate(S,1) if s[2]&0x1000 and s[2]&0x20000000 and s[0]]
def cands(O,scans=None):
    C=[]; have=set()
    for n,(lab,d) in enumerate(O):
        if d[:2]!=b'\x4c\x01': continue
        kept=set()
        for sz,nr,nm,sel,k,par in (scans[n] if scans else scan(d)):
            if sel==5:
                if par not in kept: continue
                C.append((sz,nr,f'{nm}@{lab}',lab)); continue
            if nm is None: nm=f'?sec{k}@{lab}'
            if nm and nm.endswith('@@static'): nm=f'{nm}@{lab}'
            if nm in have: continue
            have.add(nm); kept.add(k); C.append((sz,nr,nm,lab))
    return C
def qsort(a,key):
    """MSVCRT 6 qsort: middle pivot, CUTOFF 8 selection sort"""
    n=len(a); K=[key(x) for x in a]; a=list(range(n)); st=[(0,n-1)] if n>1 else []
    def sw(i,j): a[i],a[j]=a[j],a[i]
    while st:
        lo,hi=st.pop()
        while True:
            size=hi-lo+1
            if size<=8:
                while hi>lo:
                    mx=lo
                    for p in range(lo+1,hi+1):
                        if K[a[p]]>K[a[mx]]: mx=p
                    sw(mx,hi); hi-=1
                break
            sw(lo+size//2,lo); l=lo; h=hi+1; pv=K[a[lo]]
            while True:
                l+=1
                while l<=hi and K[a[l]]<=pv: l+=1
                h-=1
                while h>lo and K[a[h]]>=pv: h-=1
                if h<l: break
                sw(l,h)
            sw(lo,h)
            if h-1-lo>=hi-l:
                if lo+1<h: st.append((lo,h-1))
                if l<hi: lo=l; continue
            else:
                if l<hi: st.append((l,hi))
                if lo+1<h: hi=h-1; continue
            break
    return a
def groups(verbose='build/recovery/lnk/verbose.txt'):
    t=open(verbose,errors='replace').read(); G=[]
    for b in t.split('Selected symbol:')[1:]:
        s,r=b.split('Replaced symbol(s):'); f=lambda x:re.findall(r'\((\S+?)\) from (\S+)',x) or re.findall(r'^\s+"?(\S+?)"? from (\S+)',x,re.M)
        r=r.split('\n\n')[0]; e=lambda n:'??_G'+n[4:] if n.startswith('??_E') and '@@UA' in n else n; k=f(s); G.append(((e(k[0][0]),k[0][1]) if k else None,[e(y[0]) for y in f(r)]))
    return G
def pos(C,key=lambda c:(c[0],c[1])): return {C[i][2]:k for k,i in enumerate(qsort(C,key))}
if __name__=='__main__':
    O=order(); C=cands(O); P=pos(C); G=groups(); print(len(O),'objects',len(C),'candidates',len(G),'groups'); ok=bad=0
    for s,r in G:
        if not s: print('no parse'); continue
        m=[x for x in [s[0],*r] if x in P]
        if len(m)<1+len(r): print('missing',s[0],1+len(r)-len(m))
        if not m: continue
        w=min(m,key=P.get)
        if w==s[0]: ok+=1
        else: bad+=1; print('differs: real',s,'predicted',w)
    print('right',ok,'wrong',bad)
