#!/usr/bin/env python3
"""run.py [name ...]: which epilogue copy a VC6 `return K` branch lands in (MATCHING_GUIDE 3.7, "Shared
return host").  Each variant is a function with several `return 0` sites; markers use(K) name the code
before each site.  Per variant prints the compact listing and a ROUTE line: every `ret` copy as
`R<n>[fall uK | jumps from uK..]` so the host of the conditional returns is visible at a glance.
FE_PFX_BASE selects the compiler prefix; FE_SCRATCH the scratch directory."""
import sys, os, re, importlib.util
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(H) + '/crossjump')
sys.path.insert(0, os.path.dirname(os.path.dirname(H)) + '/inline')
import ib
import run as cj
PFX = os.environ.get('FE_PFX_BASE', '21')
HDR = cj.HDR + 'extern int ga[]; extern int g2; int r2(int, int); struct W { void f(int); }; extern W w;\n'
PRO = os.environ.get('PRO', 'int x = r1(a); int y = r1(b); int z = r1(c); ')
FRAME = 'int buf[8]; r2((int)buf, 0); '   # three values live to the end: ebx/esi/edi saved


def route(c):
    """-> list of ret copies: (index, fall-in marker, [markers of the jumps into the copy])"""
    lab = {}
    for k, s in enumerate(c):
        if s.endswith(':'):
            lab[s[:-1]] = k
    def marker(k):
        for j in range(k, -1, -1):
            m = re.match(r'u(-?\d+)$', c[j])
            if m:
                return 'u' + m.group(1)
        return 'u?'
    rets = [k for k, s in enumerate(c) if s == 'ret 0' or s == 'ret']
    out = []
    start = 0
    for n, r in enumerate(rets):
        # tail start: walk back over pops / value sets / labels
        t = r
        while t - 1 > start and re.match(r'(pop|xor eax|mov eax|or eax|mov esp|leave|\w+:$)', c[t - 1]):
            t -= 1
        labs = [c[j][:-1] for j in range(t, r) if c[j].endswith(':')]
        js = []
        for k, s in enumerate(c):
            m = re.match(r'>?>?(j\w+) (?:SHORT )?\$?(\S+)', s)
            if m and m.group(2) in labs:
                js.append('%s@%s' % (m.group(1), marker(k)))
        fall = '' if (t > 0 and re.match(r'>?>?(jmp|ret)', c[t - 1])) else 'F:' + marker(t - 1)
        out.append('R%d[%s%s]' % (n, fall, (' ' if fall and js else '') + ','.join(js)))
        start = r
    return out


def load(path):
    spec = importlib.util.spec_from_file_location('deck', path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m.V


if __name__ == '__main__':
    args = sys.argv[1:]
    V = load(os.path.join(H, 'deck.py'))
    if args and args[0].endswith('.py'):
        V = load(args.pop(0))
    sel = args or list(V)
    src = HDR + ''.join('int %s(int a, int b, int c) {\n%s%s\n}\n' % (n, '' if 'NOPRO' in V[n] else PRO + (FRAME if os.environ.get('FRAMED') else ''), V[n].replace('NOPRO', ''))
                        for n in sel)
    asm, out = ib.compile_asm(None, PFX, text=src)
    F = {f[1]: f[2] for f in ib.functions(asm)}
    for n in sel:
        L = next((l for k, l in F.items() if ('?%s@@' % n) in k), None)
        if L is None:
            print(n, 'MISSING', out[-400:] if out else '')
            continue
        c = cj.short(cj.compact(L))
        print('== %-12s %s' % (n, ' '.join(route(c))))
        if os.environ.get('LIST'):
            print('   ' + ' ; '.join(c))
