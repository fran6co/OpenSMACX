#!/usr/bin/env python3
"""c2db.py <dll> <command> ... : static map of a VC compiler DLL (C2.DLL, C1XX.DLL, ...).

Recursive-descent disassembly from the exports, the entry point and every relocated code
pointer; call/jump/data cross references; function bodies that follow the cold tails the
linker split off; and the source file of every function that holds an internal check
(the check passes its file name and line).  Results are cached under build/recovery/vc6trace.

  files                 functions per original source file, with the check line numbers
  dis <addr>            disassembly of one function (hot body and cold tails), callees annotated
  calls <addr>          the calls it makes, in address order
  callers <addr>        who calls it
  tree <addr> [depth]   callee tree
  up <addr> [depth]     caller tree
  grep <regex> [lo hi]  instructions matching a regex
  words <addr> <n>      dump n dwords of initialised data

Addresses are virtual addresses of the DLL at its preferred base.  Findings: ../vc6alloc/BACKEND.md.
Run with: uv run python recovery/tools/analysis/vc6trace/c2db.py ~/.cache/opensmacx/toolchain/vc6/BIN/C2.DLL files
"""
import sys,struct,re,bisect,pickle,os,collections
import capstone
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))))
CACHE=os.environ.get('C2DB_CACHE',R+'/build/recovery/vc6trace'); os.makedirs(CACHE,exist_ok=True)
class PE:
    def __init__(s,path):
        s.d=open(path,'rb').read(); pe=struct.unpack_from('<I',s.d,0x3c)[0]
        n=struct.unpack_from('<H',s.d,pe+6)[0]; opt=struct.unpack_from('<H',s.d,pe+20)[0]
        s.base=struct.unpack_from('<I',s.d,pe+24+28)[0]; s.secs=[]
        for i in range(n):
            o=pe+24+opt+40*i; name=s.d[o:o+8].rstrip(b'\0').decode(); vs,va,rs,ro=struct.unpack_from('<IIII',s.d,o+8)
            s.secs.append((name,s.base+va,vs,ro,rs))
    def off(s,va):
        for n,a,vs,ro,rs in s.secs:
            if a<=va<a+max(vs,rs): return ro+va-a if va-a<rs else None
    def rd(s,va,n):
        o=s.off(va); return s.d[o:o+n] if o is not None else None
    def u32(s,va):
        b=s.rd(va,4); return struct.unpack('<I',b)[0] if b and len(b)==4 else None
    def cstr(s,va):
        o=s.off(va)
        if o is None: return None
        e=s.d.find(b'\0',o); return s.d[o:e].decode('latin1')
    def sec(s,name):
        for x in s.secs:
            if x[0]==name: return x
def _key(path):
    import hashlib
    return hashlib.sha1(open(path,'rb').read()).hexdigest()[:12]   # two builds can share name and size
def relocs(pe):
    d=pe.d; p=struct.unpack_from('<I',d,0x3c)[0]; opt=p+24
    rva,size=struct.unpack_from('<II',d,opt+96+5*8); out=[]
    if not rva or pe.off(pe.base+rva) is None: return []          # an EXE linked without relocations
    o=pe.off(pe.base+rva); end=o+size
    while o<end:
        page,bs=struct.unpack_from('<II',d,o)
        if bs==0: break
        for i in range((bs-8)//2):
            e=struct.unpack_from('<H',d,o+8+2*i)[0]
            if e>>12==3: out.append(pe.base+page+(e&0xfff))
        o+=bs
    return out
def exports(pe):
    d=pe.d; p=struct.unpack_from('<I',d,0x3c)[0]; opt=p+24
    rva,size=struct.unpack_from('<II',d,opt+96); 
    if not rva: return {}
    o=pe.off(pe.base+rva); nf,nn,af,an,ao=struct.unpack_from('<5I',d,o+20); res={}
    for i in range(nn):
        nm=pe.cstr(pe.base+struct.unpack_from('<I',d,pe.off(pe.base+an)+4*i)[0]); od=struct.unpack_from('<H',d,pe.off(pe.base+ao)+2*i)[0]
        res[nm]=pe.base+struct.unpack_from('<I',d,pe.off(pe.base+af)+4*od)[0]
    return res
def analyze(path):
    cache=os.path.join(CACHE,os.path.basename(path)+'.'+_key(path)+'.rd.pkl')
    pe=PE(path)
    if os.path.exists(cache): return pe,pickle.load(open(cache,'rb'))
    _,tva,tvs,tro,trs=pe.sec('.text'); code=pe.d[tro:tro+tvs]; tend=tva+tvs
    md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32); md.detail=False
    rl=relocs(pe); rlset=set(rl)
    seeds=set(exports(pe).values()); p=struct.unpack_from('<I',pe.d,0x3c)[0]; seeds.add(pe.base+struct.unpack_from('<I',pe.d,p+40)[0])
    codeptr=set()
    for a in rl:
        v=pe.u32(a)
        if v and tva<=v<tend: codeptr.add(v)
    if not rl:                                                    # no relocations: take aligned data words that point into .text
        for name,va,vs,ro,rs in pe.secs:
            if name=='.text': continue
            for o in range(0,max(rs-3,0),4):
                v=struct.unpack_from('<I',pe.d,ro+o)[0]
                if tva<=v<tend: codeptr.add(v)
    seeds|=codeptr
    ins={}; calls=collections.defaultdict(list); jumps=collections.defaultdict(list); drefs=collections.defaultdict(list)
    work=list(seeds); hexre=re.compile(r'0x[0-9a-f]+')
    while work:
        a=work.pop()
        while a not in ins and tva<=a<tend:
            it=next(md.disasm(code[a-tva:a-tva+16],a,1),None)
            if it is None: break
            m,o,sz=it.mnemonic,it.op_str,it.size
            ins[a]=(sz,m,o)
            if m=='call' or m.startswith('j') or m.startswith('loop'):
                if hexre.fullmatch(o):
                    t=int(o,16)
                    (calls if m=='call' else jumps)[t].append(a); work.append(t)
                if m=='jmp': break
            elif m in('ret','retf','int3'): break
            a+=sz
    # data refs: relocated operands inside instructions
    ia=sorted(ins)
    for r_ in rl:
        if tva<=r_<tend:
            k=bisect.bisect_right(ia,r_)-1
            if k>=0 and ia[k]+ins[ia[k]][0]>r_: drefs[pe.u32(r_)].append(ia[k])
    if not rl:                                                    # no relocations: any operand constant inside the image
        lo=min(x[1] for x in pe.secs); hi=max(x[1]+max(x[2],x[4]) for x in pe.secs)
        for a_ in ia:
            m_,o_=ins[a_][1:]
            if m_=='call' or m_.startswith('j'): continue
            for mm in hexre.finditer(o_):
                v=int(mm.group(0),16)
                if lo<=v<hi and not (tva<=v<tend): drefs[v].append(a_)
    res=dict(ins=ins,calls=dict(calls),jumps=dict(jumps),drefs=dict(drefs),codeptr=sorted(codeptr),exports=exports(pe))
    pickle.dump(res,open(cache,'wb')); return pe,res
class DB:
    def __init__(s,path):
        s.pe,r=analyze(path); s.__dict__.update(r); s.ia=sorted(s.ins)
        # function starts: call targets + code pointers that are not jump-table targets (heuristic: preceded by ret/jmp/pad)
        s.starts=sorted(set(s.calls)|set(s.exports.values()))
    def body(s,start):
        seen=set(); work=[start]
        while work:
            a=work.pop()
            while a not in seen and a in s.ins:
                seen.add(a); sz,m,o=s.ins[a]
                if m.startswith('j'):
                    if re.fullmatch(r'0x[0-9a-f]+',o):
                        t=int(o,16)
                        if m=='jmp' and t in s.calls and t!=start: break   # tail call
                        work.append(t)
                    else:
                        mm=re.search(r'\*4 \+ (0x[0-9a-f]+)\]',o)
                        if mm:
                            tb=int(mm.group(1),16); i=0
                            while True:
                                v=s.pe.u32(tb+4*i)
                                if v is None or v not in s.ins or (i>0 and (tb+4*i) in s.ins): break
                                work.append(v); i+=1
                    if m=='jmp': break
                elif m in('ret','retf','int3'): break
                a+=sz
        return sorted(seen)
    def func_of(s,a):
        k=bisect.bisect_right(s.starts,a)-1; return s.starts[k]
def load(path):
    db=DB(path); c=os.path.join(CACHE,os.path.basename(path)+'.'+_key(path)+'.own.pkl')
    if os.path.exists(c): db.owner,db.bodies,db.files,db.fline=pickle.load(open(c,'rb')); return db
    owner={}; bodies={}
    # pointer-called functions: codeptrs not reached as jump/fallthrough inside a call-target body
    for f in db.starts:
        b=db.body(f); bodies[f]=b
        for a in b: owner.setdefault(a,[]).append(f)
    for p in db.codeptr:
        if p not in owner:
            b=db.body(p); bodies[p]=b
            for a in b: owner.setdefault(a,[]).append(p)
    pe=db.pe; files={}
    for _n,ra,rvs,rro,rrs in pe.secs:
        if _n=='.text': continue
        for m in re.finditer(rb'[A-Za-z]:\\[^\0]+\.(c|cpp|h|cxx)\0',pe.d[rro:rro+rrs]): files[ra+m.start()]=m.group(0)[:-1].decode().replace('\\\\','\\').split('\\src\\')[-1]
    fline=collections.defaultdict(lambda: collections.defaultdict(set))
    ia=db.ia
    for v,name in files.items():
        for a in db.drefs.get(v,()):
            k=bisect.bisect_left(ia,a); ln=None
            for j in list(range(k-1,max(k-5,0),-1))+list(range(k+1,min(k+5,len(ia)))):
                sz,m,o=db.ins[ia[j]]
                mm=re.fullmatch(r'(?:e[dc]x, )?(0x[0-9a-f]+|\d+)',o)
                if m in('push','mov') and mm and int(mm.group(1),0)<20000: ln=int(mm.group(1),0); break
            for f in owner.get(a,[0]): fline[name][f].add(ln)
    fline={k:{f:sorted(x for x in v if x) for f,v in d.items()} for k,d in fline.items()}
    db.owner,db.bodies,db.files,db.fline=owner,bodies,files,fline
    pickle.dump((owner,bodies,files,fline),open(c,'wb')); return db

def main():
    db=load(sys.argv[1]); mode=sys.argv[2]; a=sys.argv[3:]
    lab={}
    for name,d in db.fline.items():
        for f,l in d.items(): lab.setdefault(f,[]).append(name.split(chr(92))[-1]+':'+','.join(map(str,l)))
    L=lambda f:' '.join(lab.get(f,[])); sz=lambda f:len(db.bodies.get(f,()))
    if mode=='files':
        for name in sorted(db.fline):
            print(name)
            for f in sorted(db.fline[name]): print('   %08x insns=%5d callers=%3d lines=%s'%(f,sz(f),len(db.calls.get(f,())),db.fline[name][f]))
    elif mode=='words':
        va=int(a[0],16)
        for i in range(int(a[1])):
            v=db.pe.u32(va+4*i); s=db.pe.cstr(v) if v and db.pe.off(v) is not None else None
            print('%08x: %08x%s'%(va+4*i,v or 0,' '+repr(s) if s and 0<len(s)<40 and s.isprintable() else ''))
    elif mode=='grep':
        pat=re.compile(a[0]); lo=int(a[1],16) if len(a)>1 else 0; hi=int(a[2],16) if len(a)>2 else 1<<32
        for x in db.ia:
            if lo<=x<hi:
                _,m,o=db.ins[x]; t=m+' '+o
                if pat.search(t): print('%08x %-44s in %s'%(x,t,' '.join('%08x'%f for f in db.owner.get(x,[])[:2])))
    elif mode=='callers':
        for c in db.calls.get(int(a[0],16),()): print('%08x in %s'%(c,' '.join('%08x[%d] %s'%(f,sz(f),L(f)) for f in db.owner.get(c,[0])[:3])))
    elif mode in('calls','dis'):
        st=int(a[0],16); b=db.bodies.get(st) or db.body(st); prev=None
        print('; %08x insns=%d %s callers=%d'%(st,len(b),L(st),len(db.calls.get(st,()))))
        for x in b:
            s_,m,o=db.ins[x]
            if mode=='dis':
                if prev is not None and x!=prev: print('  ...')
                if x in db.jumps: print('L%08x:'%x)
                n=''
                if m=='call' and o.startswith('0x'): t=int(o,16); n='   ; [%d] %s'%(sz(t),L(t))
                print('%08x  %s %s%s'%(x,m,o,n)); prev=x+s_
            elif m=='call':
                if o.startswith('0x'): t=int(o,16); print('%08x call %08x [%d] ncallers=%d %s'%(x,t,sz(t),len(db.calls.get(t,())),L(t)))
                else: print('%08x call %s'%(x,o))
    elif mode=='tree':
        depth=int(a[1]) if len(a)>1 else 2; seen=set()
        def rec(f,d):
            cs=[]
            for x in db.bodies.get(f) or []:
                _,m,o=db.ins[x]
                if m=='call' and o.startswith('0x') and int(o,16) not in cs: cs.append(int(o,16))
            for t in cs:
                print('  '*d+'%08x [%d] nc=%d %s'%(t,sz(t),len(db.calls.get(t,())),L(t))+(' (seen)' if t in seen else ''))
                if t not in seen and d<depth and sz(t)>=30: seen.add(t); rec(t,d+1)
        rec(int(a[0],16),0)
    elif mode=='up':
        depth=int(a[1]) if len(a)>1 else 4
        def up(f,d,seen):
            cs=set()
            for c in db.calls.get(f,()): cs|={o for o in db.owner.get(c,[]) if o in db.calls or o in db.exports.values()}
            for j in db.jumps.get(f,()): cs|={o for o in db.owner.get(j,[]) if o!=f and o in db.calls}
            for o in sorted(cs):
                print('  '*d+'<- %08x [%d] %s'%(o,sz(o),L(o))+(' ...' if o in seen else ''))
                if o not in seen and d<depth: seen.add(o); up(o,d+1,seen)
        up(int(a[0],16),1,set())
    else: sys.exit(__doc__)
if __name__=='__main__': main()
