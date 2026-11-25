# mech.py unit addr prevaddr kinds Kmax [step]
# Mechanism probe for the local-counter tie: for each kind of padding and K, compile and report the key/exact.
# kinds (comma list):
#   top      K dead defs `int lcN = 0;` at the function's top
#   topnd    K declared-only `int lcN;` at top
#   topblk   K `{ int dd = <param>; }` at top (block locals, separate scopes)
#   prev     K dead defs at the top of the function at prevaddr (earlier in the unit)
#   proto    K prototypes `void kpN(void);` at file scope right before the function's comment block
#   protof   K prototypes at the start of the file
#   lit      a function `void klit(void)` before this one calling kfn("sN") K times (K $SG literals)
#   litc     control: same function with kfn2(N) K times (no literals)
#   litin    K literals inside the function: `if (lc_never_ < 0) kfn("sN");`  -> code (expect size effect)
#   sz       K dead calls `if (faction_id == -1000-N) kfn2(N);` at top (size, no locals)
#   tmpl     K `(void)sizeof(int[N+1]);` statements at top (front end only)
import sys, os, re, json
sys.path.insert(0, os.getcwd() + '/recovery/tools/analysis'); sys.path.insert(0, os.getcwd() + '/recovery/tools')
import ksweep_all as K, fe
from concurrent.futures import ThreadPoolExecutor

unit, addr, prev = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16)
kinds = sys.argv[4].split(','); kmax = int(sys.argv[5]); step = int(sys.argv[6]) if len(sys.argv) > 6 else 1
param = os.environ.get('MECH_PARAM', '0')
text = open(fe.R + '/' + unit, encoding='latin-1').read(); fe.compile_cmd(unit)


def top_at(t, a):
    ob, cb = K.body_span(t, a); c = K.candidates(t, ob, cb)
    return t.index('\n', ob) + 1, (c[0][2] if c else '    ')


def block_start(t, a):
    i = t.index('// ORIGINAL: 0x%08X ' % a)
    j = t.rfind('/*', 0, i)
    return t.rfind('\n', 0, j) + 1


def mk(kind, k):
    if k == 0: return text
    if kind in ('top', 'topnd', 'topblk', 'sz', 'tmpl', 'litin'):
        at, ind = top_at(text, addr)
        if kind == 'top': s = ind + 'int ' + ', '.join('lc%d = 0' % j for j in range(k)) + ';\n'
        elif kind == 'topnd': s = ind + 'int ' + ', '.join('lc%d' % j for j in range(k)) + ';\n'
        elif kind == 'topblk': s = ''.join(ind + '{ int dd%d = %s; }\n' % (j, param) for j in range(k))
        elif kind == 'sz': s = ''.join(ind + 'if (%s == -1000 - %d) kfn2(%d);\n' % (param, j, j) for j in range(k))
        elif kind == 'tmpl': s = ''.join(ind + '(void)sizeof(int[%d]);\n' % (j + 1) for j in range(k))
        elif kind == 'litin': s = ''.join(ind + 'if (%s == -1000 - %d) kfn("s%d");\n' % (param, j, j) for j in range(k))
        t = text[:at] + s + text[at:]
        b = block_start(t, addr)
        return t[:b] + 'void kfn(const char *); void kfn2(int);\n' + t[b:]
    if kind.startswith('S'):
        at, ind = top_at(text, addr)
        tpl = TPL[int(kind[1:])]
        s = ''.join(ind + tpl.replace('{j}', str(j)).replace('{p}', param) + '\n' for j in range(k))
        t = text[:at] + s + text[at:]
        b = block_start(t, addr)
        return t[:b] + 'void kfn(const char *); void kfn2(int);\n' + t[b:]
    if kind == 'prev':
        at, ind = top_at(text, prev)
        return text[:at] + ind + 'int ' + ', '.join('lc%d = 0' % j for j in range(k)) + ';\n' + text[at:]
    if kind == 'proto':
        b = block_start(text, addr)
        return text[:b] + ''.join('void kp%d(void);\n' % j for j in range(k)) + text[b:]
    if kind == 'protof':
        return ''.join('void kp%d(void);\n' % j for j in range(k)) + text
    if kind in ('lit', 'litc'):
        b = block_start(text, addr)
        if kind == 'lit': body = ''.join(' kfn("q%d");' % j for j in range(k))
        else: body = ''.join(' kfn2(%d);' % j for j in range(k))
        return text[:b] + 'void kfn(const char *); void kfn2(int);\nvoid klit(void) {%s }\n' % body + text[b:]
    raise SystemExit(kind)


jobs = [(kd, k) for kd in kinds for k in range(0, kmax, step)]


SIG = os.environ.get('MECH_SIG')
TPL = [x for x in os.environ.get('MECH_TPL', '').split('|||')]


def sigeval(t, pf):
    path = '%s/k%s.cpp' % (K.KS, pf); open(path, 'w', encoding='latin-1').write(t)
    c, err = fe.compile_unit(unit, path, str(pf))
    if c is None: return None
    sym, lo, hi = fe.ident(t, addr); s = c.function(sym); sec = c.sections[s.section - 1]
    asm = '\n'.join('%s %s' % (i.mnemonic, i.op_str) for i in fe.md.disasm(sec.data, 0))
    m = re.search(SIG, asm)
    r = fe.evaluate(c, t, addr)
    return dict(exact=r.get('exact'), key=(0, 0, 0, 0, 0, r.get('diff', -1)), sig=(re.sub(r'dword ptr \[[^]]*\]','G',m.group(1)).replace('imul ','').replace('\n','').replace('mov ecx, eax','+mov').replace(' ','') if m else '?') + '/' + str(r.get('diff')))


def run(j):
    p = K.LANES.get()
    try:
        t = mk(*j)
        if SIG: return j, sigeval(t, p)
        return j, K.evaluate(unit, addr, t, p)
    finally: K.LANES.put(p)


out = {}
with ThreadPoolExecutor(K.JOBS) as ex:
    for (kd, k), r in ex.map(run, jobs):
        out.setdefault(kd, {})[k] = r
for kd in kinds:
    row = []
    for k in sorted(out[kd]):
        r = out[kd][k]
        if r and 'sig' in r: row.append('%d:%s' % (k, r['sig'])); continue
        row.append('%d:%s' % (k, 'X' if r is None else ('E' if r['exact'] else '%d%s' % (r['key'][5], '' if not any(r['key'][:5]) else '*'))))
    print('%-7s %s' % (kd, ' '.join(row)), flush=True)
