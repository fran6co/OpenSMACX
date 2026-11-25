# kline.py unit addr line[,line] kmin kmax [tpl] : K dead defs before given candidate line(s); sig/rows per K
import sys, os, re
sys.path.insert(0, os.getcwd() + '/recovery/tools/analysis'); sys.path.insert(0, os.getcwd() + '/recovery/tools')
import ksweep_all as K, fe
from concurrent.futures import ThreadPoolExecutor
unit, addr = sys.argv[1], int(sys.argv[2], 16)
lns = [int(x) for x in sys.argv[3].split(',')]; kmin, kmax = int(sys.argv[4]), int(sys.argv[5])
tpl = sys.argv[6] if len(sys.argv) > 6 else None
SIG = os.environ.get('MECH_SIG')
text = open(fe.R + '/' + unit, encoding='latin-1').read(); fe.compile_cmd(unit)
ob, cb = K.body_span(text, addr); cands = K.candidates(text, ob, cb)
def ins(t, c, k):
    if k == 0: return t
    if tpl: return t[:c[0]] + ''.join(c[2] + tpl.replace('{j}', str(j)) + '\n' for j in range(k)) + t[c[0]:]
    return K.insert(t, c[0], c[2], k)
def ev(t, pf):
    path = '%s/k%s.cpp' % (K.KS, pf); open(path, 'w', encoding='latin-1').write(t)
    c, err = fe.compile_unit(unit, path, str(pf))
    if c is None: return None
    sym, lo, hi = fe.ident(t, addr); s = c.function(sym); sec = c.sections[s.section - 1]
    sig = ''
    if SIG:
        asm = '\n'.join('%s %s' % (i.mnemonic, i.op_str) for i in fe.md.disasm(sec.data, 0))
        sig = ' '.join(re.sub(r'dword ptr \[[^]]*\]', 'G', m.group(1)).replace('\n', ';') for m in re.finditer(SIG, asm))
    r = fe.evaluate(c, t, addr)
    return ('E' if r.get('exact') else r.get('diff')), sig
def run(j):
    ln, k = j
    if ln == 0: c = (text.index('\n', ob) + 1, 0, cands[0][2])
    else: c = next(x for x in cands if x[1] == ln)
    pf = K.LANES.get()
    try: return j, ev(ins(text, c, k), pf)
    finally: K.LANES.put(pf)
jobs = [(ln, k) for ln in lns for k in range(kmin, kmax)]
with ThreadPoolExecutor(K.JOBS) as ex:
    cur = None
    for (ln, k), r in ex.map(run, jobs):
        print('L%d K=%d %s' % (ln, k, r), flush=True)
