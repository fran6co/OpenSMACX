#!/usr/bin/env python3
"""fe.py <unit> <addr[,addr]> [--src ALT] [--all] [--ctx N] [--pfx N] [--quiet] [--win lo-hi,lo-hi] [--batch]
Fast evaluator: raw-compile one unit (optionally from ALT source text), disassemble each function's
COMDAT and the image span, and diff them with relocations masked.
Summary line: 'FE <addr> <sym> exact=<bool> diff=<n> img=<n> ours=<n> ratio=<r>' (and 'WIN n n' with --win).
--batch: read ALT source paths from stdin, one per line; print one 'B <win...> <diff> <exact>' line each.
Failures print 'B FAIL'. With --batch-errors the first diagnostic follows on the same line.
By default (FE_SLIM=0 turns it off) --batch, and every caller that passes compile_unit the function it evaluates, compiles a reduced
copy of the unit when slim.py has shown it gives that function identical code; see slim.py.
This is a screen only: confirm with `recover measure` and bank with `recover record`."""
import sys, os, re, json, subprocess, struct, difflib, argparse, hashlib, bisect
import threading
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
MAIN=os.environ.get('OPENSMACX_MAIN', R)
SCR=os.environ.get('FE_SCRATCH', R+'/build/recovery/fe')
# default wine prefix lane: FE_PFX_BASE when set (every tool that compiles through fe honours it)
PFX=os.environ.get('FE_PFX_BASE','21')
sys.path.insert(0, R+'/packages/match-recovery/src')
from match_recovery.pe_coff import Coff
import capstone
os.makedirs(SCR,exist_ok=True)
_img=open(MAIN+'/.opensmacx/game/terranx_original.exe','rb').read()
_pe=struct.unpack_from('<I',_img,0x3c)[0]; _nsec=struct.unpack_from('<H',_img,_pe+6)[0]; _opt=struct.unpack_from('<H',_img,_pe+20)[0]
_base=struct.unpack_from('<I',_img,_pe+24+28)[0]; _secs=[]
for _i in range(_nsec):
    _o=_pe+24+_opt+40*_i; _vs,_va,_rs,_ro=struct.unpack_from('<IIII',_img,_o+8); _secs.append((_base+_va,_vs,_ro))
def imgbytes(lo,hi):
    for va,vs,ro in _secs:
        if va<=lo<va+vs: return _img[ro+lo-va:ro+hi-va]
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
_CC=None
_CC_LOCK=threading.Lock()
def here(text):
    """the main checkout's source paths, in this worktree"""
    for d in ('/game', '/libs'): text=text.replace(MAIN+d,R+d)
    return text
def _load_compile_commands():
    commands={}
    with open(MAIN+'/build/compile_commands.json') as f:
        for e in json.load(f):
            commands[here(e['file'])]=[here(t) for t in e['command'].split()]
    # A regroup can create units known only to the worktree.
    if R!=MAIN and os.path.exists(R+'/build/compile_commands.json'):
        with open(R+'/build/compile_commands.json') as f:
            for e in json.load(f):
                if e['file'] not in commands and e['file'].startswith((R + '/game/', R + '/libs/')):
                    commands[e['file']]=[here(t.replace(R,MAIN)) for t in e['command'].split()]
    return commands

def compile_cmd(unit):
    global _CC
    # Parallel screens must see the complete database on their first lookup.
    if _CC is None:
        with _CC_LOCK:
            if _CC is None:
                _CC=_load_compile_commands()
    return _CC.get(R+'/'+unit)
SENT=0x5A5A5A5A
def dis(data,org,relocs=(),lo=None,hi=None,selfsec=None,syms=None):
    rs=sorted(r[0] for r in relocs); res=[]; end=len(data)
    rmap={r[0]:r for r in relocs}
    if relocs:
        data=bytearray(data)
        for r in rs: data[r:r+4]=struct.pack('<I',SENT)
        data=bytes(data)
    num=r'(?:0x[0-9a-f]+|\d+)'
    addr=lambda m_: '<r>' if 0x400000<=int(m_.group(0),16)<0xa00000 else m_.group(0)
    for ins in md.disasm(data,org):
        off=ins.address-org
        if off>=end: break
        k_=bisect.bisect_left(rs,off); mine=[]
        while k_<len(rs) and rs[k_]<off+ins.size: mine.append(rs[k_]); k_+=1
        masked=bool(mine)
        if selfsec is not None:
            for r in mine:
                _,si,ty=rmap[r]; sy=syms.get(si)
                # A same-section DIR32 target past this point is a switch table
                # ($L<n>) that starts the data after the code. Inline-assembly code
                # labels (`lea edx, label` in the hand-written blitters) are
                # emitted as $<label>$<n> and stay inside the code.
                if ty==6 and sy is not None and sy.section==selfsec and sy.value>off and not re.fullmatch(r'\$[^$]+\$\d+',sy.name): end=min(end,sy.value)
        op=ins.op_str; tgt=None
        if ins.mnemonic=='call' or ins.mnemonic.startswith('j') or ins.mnemonic.startswith('loop'):
            if re.fullmatch(num,op):
                t=int(op,0)
                if masked or (lo is not None and (not (lo<=t<hi) or t==lo)): op='<ext>'
                else: op='L'; tgt=t-org
            else:
                m=re.search(r'\*4 \+ ('+num+r')\]',op)
                if m and ins.mnemonic=='jmp' and lo is not None and lo<=int(m.group(1),0)<hi:
                    end=min(end,int(m.group(1),0)-org)
                op=op.replace('0x%x'%SENT,'<r>'); op=re.sub(r'0x[0-9a-f]{6,}',addr,op)
        else:
            op=op.replace('0x%x'%SENT,'<r>'); op=re.sub(r'0x[0-9a-f]{6,}',addr,op)
        op=op.replace('fs:[<r>]','fs:[0]')
        res.append((off,ins.mnemonic+' '+op,ins.size,tgt))
    res=[x for x in res if x[0]<end]
    # Trailing rows after the last ret/jmp are padding or table bytes, except a
    # noreturn tail: a body whose last instruction, padding aside, is a call (Heap::get 0x005D4680 ends in `call exit`).
    while res and res[-1][1].strip() in ('nop','int3'): res.pop()   # COMDAT alignment padding
    if not (res and res[-1][1].startswith('call')):
        while res and not res[-1][1].startswith(('ret','jmp')): res.pop()
    return res
# align(A,B): the opcodes of the instruction-text alignment. Two routes, chosen by size as they always were:
# up to 1.5M cells an LCS table with a forward greedy traceback (match when equal, else delete when the cell
# below is at least the cell to the right), above that difflib.SequenceMatcher(autojunk=False). Both are the
# same results as the original quadratic Python (kept as _align_ref for checks), computed faster
# (2026-11-27): the table bit-parallel on Python ints, and difflib's find_longest_match on large ranges by
# binary search over exactly named k-grams. Validated identical on every non-exact function over 200 rows and 300
# others (recovery/tools/README.md).
def _lcs_ops(A,B):
    # L[i][j] = LCS(A[i:],B[j:]) = prefix LCS of the reversed sequences, P[n-i][m-j]. Row k of P is the Hyyro
    # bit vector V_k over reversed B: P[k][t] = t - popcount(V_k & (2^t-1)). Only path cells are read.
    n,m=len(A),len(B); M={}
    for t,c in enumerate(reversed(B)): M[c]=M.get(c,0)|(1<<t)
    full=(1<<m)-1; V=full; Vs=[V]; Mg=M.get
    for k in range(n):
        U=V&Mg(A[n-1-k],0); V=((V+U)|(V-U))&full; Vs.append(V)
    def L(i,j):
        t=m-j; return t-(Vs[n-i]&((1<<t)-1)).bit_count()
    ops=[]; i=j=0
    while i<n and j<m:
        if A[i]==B[j]: ops.append(('equal',i,i+1,j,j+1)); i+=1; j+=1
        elif L(i+1,j)>=L(i,j+1): ops.append(('delete',i,i+1,j,j)); i+=1
        else: ops.append(('insert',i,i,j,j+1)); j+=1
    if i<n: ops.append(('delete',i,n,j,j))
    if j<m: ops.append(('insert',i,i,j,m))
    return ops
def _names(xs):   # equal items -> equal small ints
    ids={x:i for i,x in enumerate(dict.fromkeys(xs))}; return list(map(ids.__getitem__,xs))
class _SM(difflib.SequenceMatcher):
    # SequenceMatcher(None,a,b,autojunk=False). With no junk and no popular elements find_longest_match is the
    # longest common block, earliest in a, then earliest in b. On large ranges that is found by binary search on
    # the size k, bounded by the enclosing range's block, over exact k-gram names: two overlapping 2^p-grams
    # named by prefix doubling (no hashing), compared as sets in C. Small ranges use difflib's scan.
    MIN=20000
    def __init__(self,a,b):
        super().__init__(None,a,b,autojunk=False)
        self._n=len(a); self._R=[_names(a+b)]
    def _keys(self,lo,hi,k,it=False):   # names of the k-grams starting in [lo,hi-k], positions in a+b
        p=k.bit_length()-1; R=self._R
        while len(R)<=p:
            r=R[-1]; h=1<<(len(R)-1); R.append(_names(list(zip(r,r[h:]))))
        r=R[p]; e=hi-k+1; o=k-(1<<p)
        if o==0: return r[lo:e]
        z=zip(r[lo:e],r[lo+o:e+o]); return z if it else list(z)
    def _flm(self,alo,ahi,blo,bhi,kmax):
        if (ahi-alo)*(bhi-blo)<self.MIN: return super().find_longest_match(alo,ahi,blo,bhi)
        n=self._n; lo,hi=0,min(ahi-alo,bhi-blo,kmax)      # a common block of size lo exists
        def common(k): return not set(self._keys(n+blo,n+bhi,k,True)).isdisjoint(self._keys(alo,ahi,k,True))
        if kmax>hi:                                      # no bound from an enclosing block: gallop up first
            k=1
            while k<=hi and common(k): lo=k; k*=2
            hi=min(hi,k-1)
        while lo<hi:
            k=(lo+hi+1)//2
            if common(k): lo=k
            else: hi=k-1
        if lo==0: return difflib.Match(alo,blo,0)
        kb=self._keys(n+blo,n+bhi,lo); kb.reverse(); first=dict(zip(kb,range(bhi-lo,blo-1,-1)))
        ka=self._keys(alo,ahi,lo); s=list(map(first.__contains__,ka)).index(True)
        return difflib.Match(alo+s,first[ka[s]],lo)
    def find_longest_match(self,alo=0,ahi=None,blo=0,bhi=None):
        return self._flm(alo,len(self.a) if ahi is None else ahi,blo,len(self.b) if bhi is None else bhi,1<<62)
    def get_matching_blocks(self):
        # difflib's own loop, with each range carrying the size of the block it was cut from (an upper bound)
        if self.matching_blocks is not None: return self.matching_blocks
        la,lb=len(self.a),len(self.b); queue=[(0,la,0,lb,1<<62)]; matching_blocks=[]
        while queue:
            alo,ahi,blo,bhi,kmax=queue.pop()
            i,j,k=x=self._flm(alo,ahi,blo,bhi,kmax)
            if k:
                matching_blocks.append(x)
                if alo<i and blo<j: queue.append((alo,i,blo,j,k))
                if i+k<ahi and j+k<bhi: queue.append((i+k,ahi,j+k,bhi,k))
        matching_blocks.sort()
        i1=j1=k1=0; non_adjacent=[]
        for i2,j2,k2 in matching_blocks:
            if i1+k1==i2 and j1+k1==j2: k1+=k2
            else:
                if k1: non_adjacent.append((i1,j1,k1))
                i1,j1,k1=i2,j2,k2
        if k1: non_adjacent.append((i1,j1,k1))
        non_adjacent.append((la,lb,0))
        self.matching_blocks=list(map(difflib.Match._make,non_adjacent))
        return self.matching_blocks
def _merge(ops):
    out=[]
    for t,i1,i2,j1,j2 in ops:
        if out and (out[-1][0]!='equal') and t!='equal':
            o=out[-1]; out[-1]=('replace',o[1],i2,o[3],j2)
        elif out and out[-1][0]=='equal' and t=='equal':
            o=out[-1]; out[-1]=('equal',o[1],i2,o[3],j2)
        else: out.append((t,i1,i2,j1,j2))
    return out
def align(A,B):
    if len(A)*len(B)>1500000: return _SM(A,B).get_opcodes()
    return _merge(_lcs_ops(A,B))
def _align_ref(A,B):   # the original implementation (reference for checks)
    n,m=len(A),len(B)
    if n*m>1500000:
        return difflib.SequenceMatcher(None,A,B,autojunk=False).get_opcodes()
    L=[[0]*(m+1) for _ in range(n+1)]
    for i in range(n-1,-1,-1):
        Li=L[i]; Ln=L[i+1]; ai=A[i]
        for j in range(m-1,-1,-1):
            Li[j]=Ln[j+1]+1 if ai==B[j] else (Ln[j] if Ln[j]>=Li[j+1] else Li[j+1])
    ops=[]; i=j=0
    while i<n and j<m:
        if A[i]==B[j]: ops.append(('equal',i,i+1,j,j+1)); i+=1; j+=1
        elif L[i+1][j]>=L[i][j+1]: ops.append(('delete',i,i+1,j,j)); i+=1
        else: ops.append(('insert',i,i,j,j+1)); j+=1
    if i<n: ops.append(('delete',i,n,j,j))
    if j<m: ops.append(('insert',i,i,j,m))
    out=[]
    for t,i1,i2,j1,j2 in ops:
        if out and (out[-1][0]!='equal') and t!='equal':
            o=out[-1]; out[-1]=('replace',o[1],i2,o[3],j2)
        elif out and out[-1][0]=='equal' and t=='equal':
            o=out[-1]; out[-1]=('equal',o[1],i2,o[3],j2)
        else: out.append((t,i1,i2,j1,j2))
    return out
def ident(text,addr):
    m=re.search(r'// ORIGINAL: 0x%08X (\S+) 0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)[^\n]*\n((?://(?! ORIGINAL:)[^\n]*\n|\*/[ \t]*\n)*)'%addr,text)
    if not m: return None
    sym=m.group(1); m2=re.search(r'(?m)^// symbol\s+([?_]\S*|\S*@\S*)\s*$',m.group(4))
    if m2: sym=m2.group(1)
    lo,hi=int(m.group(2),16),int(m.group(3),16)
    # A RECOVERY_FRAGMENT of this parent that overlaps the span's end (a terminal
    # ret reached by fallthrough) belongs to the listing: without it the image
    # side has no final ret and is trimmed back to its last jmp.
    for f in re.finditer(r'// RECOVERY_FRAGMENT: [^\n]*?:0x([0-9A-Fa-f]{8})-0x([0-9A-Fa-f]{8})"[^\n]*"parent_address":"0x%08X"'%addr,text):
        flo,fhi=int(f.group(1),16),int(f.group(2),16)
        if flo<=hi<fhi: hi=fhi
    return sym,lo,hi
_IMGC={}
def imgdis(lo,hi):
    if (lo,hi) not in _IMGC:
        O=dis(imgbytes(lo,hi),lo,(),lo,hi)
        _IMGC[(lo,hi)]=O
    return _IMGC[(lo,hi)]
def compile_unit(unit,srcpath,pfx,addr=None,*,batch_seen=None):
    # addr: the one function the caller will evaluate. Unless FE_SLIM=0 the compile may then use a reduced copy
    # of the source that is shown to give that function the same code (slim.py); other functions of the
    # returned object are not meaningful. With FE_SLIM=0, or without addr, this is the plain unit compile.
    cmd=compile_cmd(unit)
    if not cmd: return None,'unit not in compile_commands'
    if addr is not None and os.environ.get('FE_SLIM','1')!='0':
        import slim
        srcpath=slim.resolve(unit,srcpath,pfx,addr,batch_seen=batch_seen)
    xtra=sys.modules['slim'].extra(srcpath) if 'slim' in sys.modules else []   # /Yu against slim's precompiled prefix
    tag=hashlib.md5((srcpath+str(pfx)).encode()).hexdigest()[:8]
    obj=f'{SCR}/{tag}.obj'; out=[]
    drop=set(os.environ.get('FE_DROP_FLAGS','').split()) if '/Og' in cmd and '/uv/' not in unit else set()  # hypothesis runs, e.g. FE_DROP_FLAGS=/Oi
    for t in cmd:
        if t in drop: continue
        if t.startswith('/Fo'): t='/Fo'+obj
        elif t.startswith('/Fd') or t.startswith('--repro-root') or t=='/W4': continue
        elif t==R+'/'+unit: t=srcpath
        out.append(t)
    out[1:1]=xtra
    # The build groups functions into one section per unit; evaluation needs one COMDAT per function.
    if '/Gy' not in out: out.insert(len(out)-1,'/Gy')
    worker=f'{MAIN}/.opensmacx/wine/worker-{pfx}'
    env=dict(os.environ, VC6_PREFIX=worker) if os.path.isdir(worker) else None  # else the build's own prefix
    if os.path.exists(obj): os.remove(obj)
    p=subprocess.run(out,cwd=SCR,env=env,capture_output=True,text=True)
    if not os.path.exists(obj):
        return None,'\n'.join(l for l in (p.stdout+p.stderr).split('\n') if 'error' in l)[:1500]
    return Coff(open(obj,'rb').read()),None
_SLOT=re.compile(r'\[ebp ([-+]) (0x[0-9a-f]+|[0-9]+)\]')
def slot_norm(t):
    """an instruction's text with its [ebp +/- d] frame displacement masked: two rows equal under it differ only in
    the frame slot (rung 5)"""
    return _SLOT.sub('[ebp+S]',t)

_GPR32=re.compile(r'\be(?:[abcd]x|[sd]i)\b')
def _register_shape(text):
    # Keep repeated operands distinct from two different registers, e.g.
    # xor eax,eax and xor eax,ecx. Leave the stack and frame pointers intact.
    names={}
    return _GPR32.sub(lambda m: names.setdefault(m[0], 'R'+str(len(names))), text)

def _same_target(o,c):
    if o is None or c is None:
        return False
    if slot_norm(o[1])==slot_norm(c[1]):
        return True
    # A register change at a shared destination is one differing instruction.
    # Only use this fallback at the same byte offset and instruction size.
    return o[0]==c[0] and o[2]==c[2] and _register_shape(o[1])==_register_shape(c[1])

def evaluate(c,text,addr,wins=()):
    """-> dict(sym, exact, diff, img, ours, ratio, rows, win) or dict(error=...)"""
    idn=ident(text,addr)
    if not idn: return dict(error='no ORIGINAL marker')
    sym,lo,hi=idn
    O=imgdis(lo,hi)
    try: s=c.function(sym)
    except Exception as e:
        # A RECOVERY_FRAGMENT marker (a terminal ret reached by fallthrough)
        # has no symbol of its own: recover measure compares it as the bytes of
        # its parent's compiled body at the same offset.
        f=re.search(r'// ORIGINAL: 0x%08X [^\n]*\n// RECOVERY_FRAGMENT: [^\n]*"parent_address":"0x([0-9A-F]{8})","parent_symbol":"([^"]+)"'%addr,text)
        pid=f and ident(text,int(f.group(1),16))
        if not pid: return dict(error='nosymbol '+sym,sym=sym)
        try: s=c.function(pid[0])
        except Exception: return dict(error='nosymbol '+pid[0],sym=sym)
        sec=c.sections[s.section-1]; off=lo-pid[1]
        rel=[(r[0]-off,)+tuple(r[1:]) for r in sec.relocations if off<=r[0]<off+(hi-lo)]
        C=dis(sec.data[off:off+(hi-lo)],0,rel)
        O=dis(imgbytes(lo,hi),lo,(),lo,hi)
    else:
        sec=c.sections[s.section-1]
        C=dis(sec.data,0,sec.relocations,selfsec=s.section,syms=c.symbols)
    A=[x[1] for x in O]; B=[x[1] for x in C]
    ops=align(A,B); eq=sum(i2-i1 for t,i1,i2,j1,j2 in ops if t=='equal')
    nd=0; rows=[]
    for t,i1,i2,j1,j2 in ops:
        if t=='equal':
            for k in range(i2-i1): rows.append(('  ',O[i1+k],C[j1+k]))
        else:
            k_=max(i2-i1,j2-j1); nd+=k_
            for k in range(k_): rows.append(('!!',O[i1+k] if i1+k<i2 else None,C[j1+k] if j1+k<j2 else None))
    # Compare local jump destinations independently of the target row's own
    # operand differences. That row still counts towards nd and blocks exact.
    targets={o[3] for o in O if o[3] is not None}
    omap={}
    for k,o,c_ in rows:
        if o is not None and o[0] in targets and (k=='  ' or _same_target(o,c_)):
            omap[o[0]]=c_[0]
    for i,(k,o,c_) in enumerate(rows):
        if k=='  ' and o[3] is not None and c_[3] is not None and omap.get(o[3],-1)!=c_[3]:
            rows[i]=('!>',o,c_); nd+=1
    exact = nd==0 and len(A)==len(B) and all(o[2]==c_[2] for o,c_ in zip(O,C))
    cnt=[0]*len(wins)
    if wins:
        nxt=[None]*len(rows); last=None
        for i in range(len(rows)-1,-1,-1):
            if rows[i][1] is not None: last=lo+rows[i][1][0]
            nxt[i]=last
        for i,r in enumerate(rows):
            if r[0]!='  ' and nxt[i] is not None:
                for wi,(w0,w1) in enumerate(wins):
                    if w0<=nxt[i]<=w1: cnt[wi]+=1
    jt=sum(1 for r_ in rows if r_[0]=='!>')
    return dict(sym=sym,lo=lo,exact=exact,jt=jt,diff=nd,img=len(A),ours=len(B),ratio=2.0*eq/max(1,len(A)+len(B)),rows=rows,win=cnt)
def show(res,all_=False,ctx=1):
    rows=res['rows']; lo=res['lo']; shown=set()
    for i,r in enumerate(rows):
        if all_ or r[0]!='  ': shown.update(range(max(0,i-ctx),min(len(rows),i+ctx+1)))
    last=-2
    for i in sorted(shown):
        if i!=last+1: print('   ...')
        k,o,c_=rows[i]
        print(f"{k} {('%x'%(lo+o[0])) if o else '':6s} {o[1] if o else '':44s} | {('%3x'%c_[0]) if c_ else '':4s} {c_[1] if c_ else ''}")
        last=i
def main():
    ap=argparse.ArgumentParser(); ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('--src'); ap.add_argument('--all',action='store_true')
    ap.add_argument('--ctx',type=int,default=1); ap.add_argument('--pfx',default=PFX); ap.add_argument('--quiet',action='store_true'); ap.add_argument('--win',default=''); ap.add_argument('--batch',action='store_true')
    ap.add_argument('--batch-errors',action='store_true')
    a=ap.parse_args()
    unit=a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    addrs=[int(x,16) for x in a.addr.split(',')]
    wins=[tuple(int(x,16) for x in w.split('-')) for w in a.win.split(',')] if a.win else []
    if a.batch:
        def fail(reason):
            detail=str(reason or 'no diagnostic').splitlines()[0] if a.batch_errors else ''
            print(('B FAIL '+detail).rstrip(),flush=True)
        seen=set()
        for line in sys.stdin:
            path=line.strip()
            if not path: continue
            c,err=compile_unit(unit,path,a.pfx,addrs[0],batch_seen=seen)
            if c is None: fail(err); continue
            r=evaluate(c,open(path,encoding='latin-1').read(),addrs[0],wins)
            if 'error' in r: fail(r['error']); continue
            print('B',' '.join(str(x) for x in r['win']),r['diff'],r['exact'],flush=True)
        return
    srcpath=os.path.abspath(a.src) if a.src else R+'/'+unit
    text=open(srcpath,encoding='latin-1').read()
    c,err=compile_unit(unit,srcpath,a.pfx)
    if c is None: print('COMPILE FAIL'); print(err); raise SystemExit(2)
    ctxc={}
    for addr in addrs:
        cc_=c
        # A marker with `// compile_context <tu>` is measured (recover measure)
        # in that unit's compile; do the same unless --src overrides the host.
        m=re.search(r'// ORIGINAL: 0x%08X [^\n]*\n((?://(?! ORIGINAL)[^\n]*\n)*)'%addr,text)
        mc=m and re.search(r'// compile_context (\S+)',m.group(1))
        if mc and mc.group(1)!=unit and not a.src:
            if mc.group(1) not in ctxc: ctxc[mc.group(1)]=compile_unit(mc.group(1),R+'/'+mc.group(1),a.pfx)[0]
            if ctxc[mc.group(1)] is not None: cc_=ctxc[mc.group(1)]
        r=evaluate(cc_,text,addr,wins)
        if 'error' in r: print('FE %08X %s'%(addr,r['error'])); continue
        if wins: print('WIN',' '.join(str(x) for x in r['win']))
        if not a.quiet: show(r,a.all,a.ctx)
        print('FE %08X %s exact=%s diff=%d img=%d ours=%d ratio=%.4f jt=%d'%(addr,r['sym'][:40],r['exact'],r['diff'],r['img'],r['ours'],r['ratio'],r['jt']))
if __name__=='__main__': main()
