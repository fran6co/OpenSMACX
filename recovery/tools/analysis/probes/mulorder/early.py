# early.py --list FILE [--json OUT] | unit addr : for each function-level `T v = E;` (not first statement), number v
# at the top: `T v = 0;` at body top and `v = E;` in place (local-counter tie, per-variable first-definition index).
import sys, os, re, json
sys.path.insert(0, os.getcwd() + '/recovery/tools/analysis'); sys.path.insert(0, os.getcwd() + '/recovery/tools')
import ksweep_all as K, fe
from concurrent.futures import ThreadPoolExecutor
DECL = re.compile(r'^([ \t]+)((?:const\s+)?(?:unsigned\s+)?(?:int|uint32_t|int32_t|short|char|uint8_t|uint16_t|int16_t|BOOL|bool|[A-Z]\w*\s*\*|\w+\s*\*))\s*(\w+)\s*=\s*([^;{]*);[ \t]*(//.*)?$')
def variants(text, addr):
    ob, cb = K.body_span(text, addr)
    top = text.index('\n', ob) + 1
    out = []
    body = text[top:cb]
    lines = body.split('\n')
    ind0 = None; pos = top
    for ln in lines:
        m = DECL.match(ln)
        if ind0 is None and ln.strip(): ind0 = re.match(r'[ \t]*', ln).group(0)
        if m and pos != top and ',' not in m.group(4).replace('(', '').replace(')', '')[:0] + '' :
            ind, ty, name = m.group(1), m.group(2), m.group(3)
            if 'const' in ty: pos += len(ln) + 1; continue
            # same name declared twice in the function -> skip
            if len(re.findall(r'\b%s\s+%s\s*[=;]' % (re.escape(ty.strip()), name), text[top:cb])) > 1 or ('(' in m.group(4) and ',' in ty):
                pos += len(ln) + 1; continue
            new = text[:pos] + ind + '%s = %s;%s' % (name, m.group(4), (' ' + m.group(5)) if m.group(5) else '') + text[pos + len(ln):]
            new = new[:top] + ind0 + '%s %s = 0;\n' % (ty.strip(), name) + new[top:]
            out.append(('early:%s@L%d' % (name, text.count('\n', 0, pos) + 1), new))
        pos += len(ln) + 1
    return out
def run_one(unit, addr):
    text = open(fe.R + '/' + unit, encoding='latin-1').read(); fe.compile_cmd(unit)
    base = K.evaluate(unit, addr, text, K.BASE)
    V = variants(text, addr)
    def r(v):
        pf = K.LANES.get()
        try: return v[0], K.evaluate(unit, addr, v[1], pf)
        finally: K.LANES.put(pf)
    res = []
    with ThreadPoolExecutor(K.JOBS) as ex:
        for n, x in ex.map(r, V):
            if x: res.append((n, list(x['key']), x['exact']))
    bk = base['key'] if base else None
    good = [x for x in res if x[2] or (bk and all(x[1][i] <= bk[i] for i in range(5)) and x[1][5] < bk[5])]
    return dict(unit=unit, addr='%08X' % addr, base=bk and list(bk), n=len(V), ok=len(res), good=good)
if __name__ == '__main__':
    a = sys.argv[1:]
    todo = []
    if a[0] == '--list':
        for l in open(a[1]):
            if l.strip() and not l.startswith('#'): u, ad = l.split()[:2]; todo.append((u, int(ad, 16)))
        out = a[3] if len(a) > 3 and a[2] == '--json' else None
    else:
        todo = [(a[0], int(x, 16)) for x in a[1].split(',')]; out = None
    for u, ad in todo:
        try: o = run_one(u, ad)
        except Exception as e: o = dict(unit=u, addr='%08X' % ad, error=repr(e)[:200])
        print(json.dumps(o), flush=True)
        if out: open(out, 'a').write(json.dumps(o) + '\n')
