# possweep.py unit addr K : insert K dead defs before each candidate statement of the function; print sig/rows
import sys, os, re
sys.path.insert(0, os.getcwd() + '/recovery/tools/analysis'); sys.path.insert(0, os.getcwd() + '/recovery/tools')
import ksweep_all as K, fe
from concurrent.futures import ThreadPoolExecutor
unit, addr, k = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3])
SIG = os.environ.get('MECH_SIG')
text = open(os.environ.get('POS_SRC') or fe.R + '/' + unit, encoding='latin-1').read(); fe.compile_cmd(unit)
if os.environ.get('POS_TOPK'):
    _ob, _cb = K.body_span(text, addr); _c = K.candidates(text, _ob, _cb); text = K.insert(text, text.index('\n', _ob) + 1, _c[0][2], int(os.environ['POS_TOPK']), 'tk')
ob, cb = K.body_span(text, addr); cands = K.candidates(text, ob, cb)
if os.environ.get('POS_TOP_ONLY_LINES'):
    keep = set(int(x) for x in os.environ['POS_TOP_ONLY_LINES'].split(',')); cands = [c for c in cands if c[1] in keep]
lines = text.split('\n')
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
    return r.get('diff'), r.get('exact'), sig
def run(c):
    pf = K.LANES.get()
    try: return c, ev(K.insert(text, c[0], c[2], k), pf)
    finally: K.LANES.put(pf)
print('base', ev(text, K.BASE))
with ThreadPoolExecutor(K.JOBS) as ex:
    for c, r in ex.map(run, cands):
        print('L%-5d %-40s %s' % (c[1], r, lines[c[1] - 1].strip()[:60]), flush=True)
