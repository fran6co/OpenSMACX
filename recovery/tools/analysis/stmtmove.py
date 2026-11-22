"""stmtmove.py <unit.cpp> <addr> [K]: move each single-line statement up/down by up to K (default 5) positions
among same-indent single-line statements of its block; report variants that cut fe rows. Lanes FE_PFX_BASE..+FE_JOBS-1.
Screen only: every hit must be checked for independence (behaviour) by hand."""
import sys, os, re, threading
from concurrent.futures import ThreadPoolExecutor
R = os.getcwd()
sys.path.insert(0, R + '/recovery/tools'); import fe
S = os.path.dirname(os.path.abspath(__file__))
unit, addr = sys.argv[1], int(sys.argv[2], 16)
K = int(sys.argv[3]) if len(sys.argv) > 3 else 5
base = int(os.environ.get('FE_PFX_BASE', '3')); jobs = int(os.environ.get('FE_JOBS', '3'))
text = open(R + '/' + unit, encoding='latin-1').read()
lines = text.split('\n')
mk = None
for i, l in enumerate(lines):
    if l.startswith('// ORIGINAL: 0x%08X' % addr): mk = i; break
assert mk is not None
# body: first line after marker that starts a function definition (non-comment line ending with '{' at col 0)
st = None
for i in range(mk, len(lines)):
    l = lines[i]
    if l and not l[0].isspace() and l.rstrip().endswith('{') and not l.startswith('//') and '(' in l:
        st = i; break
en = None
for i in range(st + 1, len(lines)):
    if lines[i].startswith('}'): en = i; break
def indent(l): return len(l) - len(l.lstrip())
def simple(i):
    l = lines[i].strip()
    if not l.endswith(';') or '{' in l or '}' in l or l.startswith('//'): return False
    if re.match(r'(return|break|continue|goto|case|default)\b', l): return False
    p = lines[i - 1].strip()
    if not (p.endswith(';') or p.endswith('{') or p.endswith('}') or p.startswith('//') or p == '' or p.endswith(':')): return False
    return True
cands = []
for i in range(st + 1, en):
    if not simple(i): continue
    ind = indent(lines[i])
    for d in (-1, 1):
        j = i
        for k in range(1, K + 1):
            j += d
            if j <= st or j >= en: break
            if not simple(j) or indent(lines[j]) != ind: break
            new = lines[:]
            ln = new.pop(i)
            new.insert(j, ln)
            cands.append((i + 1, j + 1, '\n'.join(new)))
def ev(src_text, lane):
    p = S + '/sm_%d_%s' % (lane, os.path.basename(unit))
    open(p, 'w', encoding='latin-1').write(src_text)
    c, err = fe.compile_unit(unit, p, str(lane))
    if c is None: return None
    r = fe.evaluate(c, src_text, addr)
    if 'error' in r: return None
    return r['diff'], r['img'] - r['ours']
b = ev(text, base)
print('base', b, 'candidates', len(cands), flush=True)
lock = threading.Lock(); free = list(range(base, base + jobs))
def run(c):
    with lock: lane = free.pop()
    try: return c, ev(c[2], lane)
    finally:
        with lock: free.append(lane)
res = []
with ThreadPoolExecutor(jobs) as ex:
    for c, r in ex.map(run, cands):
        if r is not None and r[0] < b[0]:
            print('HIT move line %d -> %d: %s rows=%d' % (c[0], c[1], lines[c[0] - 1].strip()[:70], r[0]), flush=True)
            res.append((r[0], c))
res.sort(key=lambda x: x[0])
if res:
    best = res[0][1]
    open(S + '/sm_best_%s' % os.path.basename(unit), 'w', encoding='latin-1').write(best[2])
    print('best', res[0][0], 'written', S + '/sm_best_%s' % os.path.basename(unit))
