"""conjswap.py UNIT ADDR [--lanes 0,1,2,3] [--src ALT.cpp] : operand-order screen for top-level &&/|| chains.

Every if/while condition of the function whose top-level && or || chain has 2..6 operands (none assigning or
stepping) gets variants: each adjacent swap, each operand moved last, each moved first.  Each variant is keyed
by cmpflip's structural key (EH, named calls, frame, jcc/jmp count distance, hunks, rows); `*` marks a key
below the base.  One serial lane per --lanes entry (wine prefix).  Screen only: an operand order changes which
test VC6 threads and can trade one rung for another elsewhere (prune_protos L1694 fixed the count rung by
breaking a block that already matched), so read the variant's window against the image before keeping it.
2026-11-27: social_ai police test (ranking before tech_ranking) 192 -> 118 with every rung matching."""
import sys, os, re, argparse
H = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(H); R = os.path.dirname(os.path.dirname(T))
sys.path.insert(0, T); sys.path.insert(0, H)
os.chdir(R)
import fe, cmpflip
from rules import mask

def split_top(s, op):
    out=[]; d=0; i=0; last=0
    while i < len(s):
        c=s[i]
        if c in '([': d+=1
        elif c in ')]': d-=1
        elif d==0 and s.startswith(op, i):
            out.append(s[last:i]); i+=len(op); last=i; continue
        i+=1
    out.append(s[last:]); return out

def conds(t, lo, hi, mt):
    for m in re.finditer(r'\b(if|while)\s*\(', mt[lo:hi]):
        s=lo+m.end(); d=1; i=s
        while d and i < hi:
            if mt[i]=='(': d+=1
            elif mt[i]==')': d-=1
            i+=1
        yield s, i-1

def ok(x):
    return not re.search(r'(?<![=!<>])=(?!=)|\+\+|--', x)

def variants(t, addr):
    mt=mask(t)
    sym, lo, hi = fe.ident(t, addr)
    m=re.search(r'// ORIGINAL: 0x%08X'%addr, t); b=t.find('{', t.find(')', m.end()))
    # body end: brace match on masked
    d=0; i=b
    while True:
        if mt[i]=='{': d+=1
        elif mt[i]=='}':
            d-=1
            if d==0: break
        i+=1
    e=i
    out=[]
    for s, en in conds(t, b, e, mt):
        inner=mt[s:en]
        for op in ('&&','||'):
            parts=split_top(inner, op)
            if len(parts) < 2 or len(parts) > 6: continue
            # map spans back into the real text
            spans=[]; p=s
            for x in parts:
                spans.append((p, p+len(x))); p+=len(x)+len(op)
            real=[t[a:b_] for a,b_ in spans]
            if not all(ok(x) for x in real): continue
            n=len(real); seen=set()
            orders=[]
            for k in range(n-1):
                o=list(range(n)); o[k],o[k+1]=o[k+1],o[k]; orders.append(o)
            for k in range(n):
                o=[j for j in range(n) if j!=k]+[k]; orders.append(o)
                o=[k]+[j for j in range(n) if j!=k]; orders.append(o)
            line=t[:s].count('\n')+1
            for o in orders:
                if o==list(range(n)) or tuple(o) in seen: continue
                seen.add(tuple(o))
                stripped=[x.strip() for x in real]
                lead=[x[:len(x)-len(x.lstrip())] for x in real]
                trail=[x[len(x.rstrip()):] for x in real]
                new=''.join(lead[j]+stripped[o[j]]+trail[j]+(op if j<n-1 else '') for j in range(n))
                out.append(('L%d%s%s'%(line,op,''.join(map(str,o))), t[:s]+new+t[en:]))
    return out, lo, hi

def runlane(ch): return [ev(j) for j in ch]

def ev(args):
    unit, addr, lo, hi, key, text, pfx = args
    try: return key, cmpflip.evaluate(unit[4:], addr, lo, hi, text, pfx)
    except Exception as ex: return key, None

if __name__=='__main__':
    ap=argparse.ArgumentParser(); ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('--lanes', default='0,1,2,3'); ap.add_argument('--src')
    a=ap.parse_args(); addr=int(a.addr,16); lanes=a.lanes.split(',')
    t=open(a.src or a.unit,encoding='latin-1').read()
    V, lo, hi = variants(t, addr)
    base=cmpflip.evaluate(a.unit[4:], addr, lo, hi, t, lanes[0])
    print('BASE', base, 'variants', len(V), flush=True)
    jobs=[(a.unit, addr, lo, hi, k, x, lanes[i%len(lanes)]) for i,(k,x) in enumerate(V)]
    chunks=[[j for j in jobs if j[6]==l] for l in lanes]
    from multiprocessing import Pool
    with Pool(len(lanes)) as p:
        res=[r for part in p.map(runlane, chunks) for r in part]
    res=[r for r in res if r[1] is not None]
    res.sort(key=lambda r: r[1])
    for k, key in res[:15]:
        print('  ', key, k, '*' if key < base else '')
