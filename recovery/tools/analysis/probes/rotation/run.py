#!/usr/bin/env python3
"""run.py [--show NAME] [FILTER ...]: scratch-cursor (MATCHING_GUIDE 3.2 S1) probe family.

Every variant is one function `void T_<name>(int p, int q, int *pp, S *s)` whose body is
    <X>  mark();  f3(ga + 1, gb + 2, gc + 3);
The probe line after mark() allocates three single-use temporaries, c first (S1: arguments right
to left). The register `gc` lands in is the cursor's phase after X: eax = 0, ecx = 1, edx = 2.
Each family prints the phase per variant; `delta` is the phase against the family's first variant.
Variant sources live in fam.py (FAMILIES: name -> list of (key, X, extra_decls)). Game unit flags
(/Og /Ot /Gs /Gy /Ob2 /GX /Oy-), lane FE_PFX_BASE.
"""
import os, re, sys
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)) + '/sched')
import run as sched  # noqa: E402

PFX = os.environ.get('FE_PFX_BASE', '21')
SCR = os.environ.get('ROT_SCRATCH', '/tmp/rotprobe')
PH = {'eax': 0, 'ecx': 1, 'edx': 2}

HDR = r'''
extern void f0(); extern void f1(int); extern void f2(int, int); extern void f3(int, int, int);
extern void mark(); extern int g0(); extern int g1(int); extern char *gs0();
extern int ga, gb, gc, gd, ge, gf;
extern int garr[]; extern short gsh; extern unsigned char guc; extern signed char gsc;
extern char *gp; extern char *gpp[];
extern "C" char *strcat(char *, const char *); extern "C" unsigned strlen(const char *);
struct S { int a, b, c, d; char *t; short w; unsigned char u; int arr[8]; void m0(); void m1(int); int r0(); };
extern S gs; extern S *gps; extern S gsa[];
inline int add1(int x) { return x + 1; }
inline int idn(int x) { return x; }
inline int nva(int x) { int v = x; return v; }
inline void cat_to(char *d, const char *s) { *d = 0; strcat(d, s); }
inline int twice(int x) { f1(x); return x + x; }
'''


def gen(fam, defs=''):
    out = [HDR, defs]
    for key, x, extra in fam:
        out.append(extra)
        if 'MARK' in x:  # full int-returning body; MARK is the probe point
            out.append('int T_%s(int p, int q, int *pp, S *s) {\n%s\n}\n' % (key, x.replace('MARK', 'mark(); f3(ga + 1, gb + 2, gc + 3);')))
        else:
            out.append('void T_%s(int p, int q, int *pp, S *s) {\n%s\n mark(); f3(ga + 1, gb + 2, gc + 3);\n}\n' % (key, x))
    return '\n'.join(out)


def phase(ins):
    try:
        k = max(i for i, x in enumerate(ins) if re.search(r'call\s+\S*mark\b', x))
    except ValueError:
        return None, []
    tail = ins[k + 1:]
    for x in tail:
        m = re.match(r'mov (e[acd]x), d _?gc\b', x)
        if m:
            return PH[m.group(1)], tail
    return None, tail


def run_family(name, fam, defs='', show=None):
    os.makedirs(SCR, exist_ok=True)
    src = '%s/rot_%s.cpp' % (SCR, name)
    open(src, 'w').write(gen(fam, defs))
    asm = sched.compile_asm(src, PFX)
    fns = {n: ins for n, ins in sched.functions(asm)}
    res = []
    base = None
    for key, x, extra in fam:
        ins = next((v for n, v in fns.items() if re.match(r'T_%s\b' % re.escape(key), n.split('(')[0].strip())), None)
        if ins is None:
            res.append((key, None, None)); continue
        ph, tail = phase(ins)
        if base is None:
            base = ph
        d = None if ph is None or base is None else (ph - base) % 3
        res.append((key, ph, d))
        if show and re.search(show, key):
            print('--- %s' % key)
            print('\n'.join('    ' + i for i in ins))
    return res


def main():
    import fam
    fam.FAMILIES = {k: (v, '') for k, v in fam.F.items()}
    show = None
    args = sys.argv[1:]
    if '--show' in args:
        i = args.index('--show'); show = args[i + 1]; del args[i:i + 2]
    for name, (fm, defs) in fam.FAMILIES.items():
        if args and not any(re.search(a, name) for a in args):
            continue
        print('== %s' % name)
        for key, ph, d in run_family(name, fm, defs, show):
            src = next(x for k, x, e in fm if k == key)
            print('  %-14s phase %s delta %s   %s' % (key, '?' if ph is None else ph, '?' if d is None else d,
                                                     ' '.join(src.split())[:90]))


if __name__ == '__main__':
    main()
