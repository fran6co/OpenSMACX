"""relchk.py UNIT ADDR[,ADDR] [--src ALT]: for fe-aligned equal rows, compare the image's absolute
DIR32 operand with our relocation target (RECOVERY_OBJECT address of the symbol + addend).
fe masks relocated fields, so a different field (PlayersData[f].ranking vs .tech_ranking) is
invisible to it. Prints mismatching rows. Scratch tool (r67a)."""
import sys,os,re,glob,struct,argparse
R='/home/fran6co/code/OpenSMACX/.opensmacx/worktrees/r41-a'
sys.path.insert(0,R+'/recovery/tools'); import fe
ap=argparse.ArgumentParser(); ap.add_argument('unit'); ap.add_argument('addrs'); ap.add_argument('--src'); a=ap.parse_args()
symaddr={}
for f in glob.glob(R+'/src/**/*.*',recursive=True):
    if not f.endswith(('.cpp','.h','.c','.inc','.hpp')): continue
    for m in re.finditer(r'// RECOVERY_(?:OBJECT|LITERAL): v\d+ 0x([0-9A-Fa-f]{8})(?: 0x[0-9A-Fa-f]{8})? (\S+)',open(f,encoding='latin-1').read()):
        symaddr.setdefault(m.group(2),int(m.group(1),16))
unit=a.unit; src=a.src or R+'/'+unit
c,err=fe.compile_unit(unit,os.path.abspath(src),fe.PFX)
if c is None: sys.exit('COMPILE FAIL '+str(err))
text=open(src,encoding='latin-1').read()
for addr in [int(x,16) for x in a.addrs.split(',')]:
    res=fe.evaluate(c,text,addr)
    if 'error' in res: print(hex(addr),res['error']); continue
    s=c.function(res['sym']); sec=c.sections[s.section-1]
    rel={r[0]:r for r in sec.relocations}
    lo=res['lo']; bad=0; unk=set(); n=0
    rows=res['rows']
    for ri,(k,o,cc) in enumerate(rows):
        if k=='!!' or o is None or cc is None: continue
        W=3
        if any(rows[x][0]=='!!' for x in range(max(0,ri-W),min(len(rows),ri+W+1))): continue
        if o[2]!=cc[2]: continue
        for ro in range(cc[0],cc[0]+cc[2]):
            if ro in rel and rel[ro][2]==6:
                sy=c.symbols.get(rel[ro][1]); name=sy.name if sy else '?'
                add=struct.unpack_from('<I',sec.data,ro)[0]
                if name not in symaddr:
                    unk.add(name); continue
                ours=(symaddr[name]+add)&0xffffffff
                ib=fe.imgbytes(lo+o[0]+(ro-cc[0]),lo+o[0]+(ro-cc[0])+4)
                img=struct.unpack('<I',ib)[0]; n+=1
                if img!=ours:
                    bad+=1
                    print('  MISMATCH img %x %-40s img=%08x ours=%s+%x=%08x (d=%+d)'%(lo+o[0],o[1][:40],img,name,add,ours,img-ours))
    print('%08X %s checked=%d mismatches=%d unknown_syms=%d %s'%(addr,res['sym'][:40],n,bad,len(unk),','.join(sorted(unk))[:200]))
