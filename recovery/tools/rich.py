"""Compare the Rich header (objects linked per compiler build) of our link with the pinned image."""
import struct,sys,glob,os
def rich(p):
    d=open(p,'rb').read(); e=struct.unpack_from('<I',d,60)[0]; r=d[:e].rfind(b'Rich')
    if r<0: return None
    k=struct.unpack_from('<I',d,r+4)[0]; o=[]; i=r-8
    while True:
        a,b=(x^k for x in struct.unpack_from('<II',d,i))
        if a==0x536e6144: break
        if a or b: o.append(((a>>16,a&0xffff),b))
        i-=8
    return dict(reversed(o))
if __name__=='__main__':
    A=rich('.opensmacx/game/terranx_original.exe'); c=[p for p in glob.glob('build/*.exe')]; print(c)
    for p in c:
        B=rich(p); print(p); 
        for k in sorted(set(A)|set(B or {})): print('  tool %3d build %5d'%k,'original',A.get(k,0),'ours',(B or {}).get(k,0),'' if A.get(k,0)==(B or {}).get(k,0) else '<<')
