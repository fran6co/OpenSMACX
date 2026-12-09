#!/usr/bin/env python3
"""canarywin.py [--only NAME,..] [--addrs 0xA,0xB] [--axes D,L] [--out JSON] : count windows of the AGENTS.md count-sensitive canaries.

For each canary (name + address parsed from AGENTS.md "Measured members"; unit found by its ORIGINAL marker) two
sweeps, each one fe deck (FE_SLIM=0, lanes FE_PFX_BASE.., FE_JOBS):
  D  n = 0..63 dummy declarations (`void FeCwDeclN();`) right before the function's marker: the unit-level counter
     (period 64, padany.py; the $SG/declaration counter AGENTS.md names).
  L  n = 0..31 dead `int` locals at the top of the function body: the function's own read-phase locals-pool records
     (32-number chunks, vc6trace README "Symbol numbering").
Window = the residues n that stay byte exact (fe). Because both counters act modulo their period, a residue r
also stands for r - period (r missing records). A change that adds k records of either kind keeps the canary exact
iff (r0 + k) mod period is in its set, where r0 = 0 today. Report: per canary, exact sets as intervals."""
import sys, os, re, json, argparse
os.environ['FE_SLIM'] = '0'
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))))
sys.path.insert(0, R + '/recovery/tools'); import perm
def canaries():
    t = open(R + '/AGENTS.md').read()
    t = t[t.index('Measured members:'):]; t = t[:t.index('A header batch')]
    t = re.sub(r'\s+', ' ', t)
    return [(m.group(1).replace('Measured members: ', '').strip(' ,(').replace('(and the large swings of', '').strip(), m.group(2))
            for m in re.finditer(r'([A-Za-z_:][\w: ]*?) (0x[0-9A-F]{8})', t)]
def locate(addr):
    tag = '// ORIGINAL: 0x%08X' % int(addr, 16)
    for d, _, fs in sorted(os.walk(R + '/src')):
        for f in sorted(fs):
            if f.endswith('.cpp'):
                s = open(os.path.join(d, f), encoding='latin-1').read()
                if tag in s: return os.path.relpath(os.path.join(d, f), R), s, s.index(tag)
    return None, None, None
def body_open(s, m):
    for mm in re.finditer(r'^(?!\s*//).*\)\s*(const\s*)?\{[ \t]*(//[^\n]*)?$', s[m:], re.M):
        return m + mm.end()   # the function's opening brace (signature may span lines)
def ivals(xs):
    out = []; xs = sorted(xs)
    for x in xs:
        if out and x == out[-1][1] + 1: out[-1][1] = x
        else: out.append([x, x])
    return ' '.join('%d' % a if a == b else '%d-%d' % (a, b) for a, b in out) or '-'
ap = argparse.ArgumentParser(); ap.add_argument('--only'); ap.add_argument('--axes', default='D,L'); ap.add_argument('--out')
ap.add_argument('--addrs', help='screen these functions (comma list of 0x addresses) instead of the AGENTS.md canaries')
a = ap.parse_args()
targets = [(x.strip(), x.strip()) for x in a.addrs.split(',')] if a.addrs else canaries()
res = json.load(open(a.out)) if a.out and os.path.exists(a.out) else {}
for name, addr in targets:
    if a.only and not any(o in name or o.lower() == addr.lower() for o in a.only.split(',')): continue
    unit, s, m = locate(addr)
    if not unit: print('%-36s %s no marker' % (name, addr)); continue
    c = s.rfind('/*', 0, m); e = s.rfind('*/', 0, m)
    if c > e: m = c
    r = res.setdefault(addr, {'name': name, 'unit': unit})
    for ax in a.axes.split(','):
        if ax in r: continue
        if ax == 'D':
            deck = [(n, s[:m] + ''.join('void FeCwDecl%d();\n' % i for i in range(n)) + s[m:]) for n in range(64)]
        elif ax == 'T':
            t = [mm.end() for mm in re.finditer(r'^#include[^\n]*\n', s[:m], re.M)]
            t = t[-1] if t else 0
            deck = [(n, s[:t] + ''.join('void FeCwDecl%d();\n' % i for i in range(n)) + s[t:]) for n in range(64)]
        else:
            b = body_open(s, m)
            deck = [(n, s[:b] + '\n' + ''.join('    int fecw%d = 0; (void)fecw%d;\n' % (i, i) for i in range(n)) + s[b:]) for n in range(32)]
        out = perm.run_deck(unit, addr, deck)
        r[ax] = {'exact': sorted(k for w, d, ex, k in out if ex), 'diff': {str(k): d for w, d, ex, k in out}}
        if a.out: json.dump(res, open(a.out, 'w'), indent=0)
    mn = lambda ax: min(r[ax]['diff'].values()) if ax in r and r[ax]['diff'] else '-'
    print('%-34s %s %-28s base %s D(mod64): %-22s min %-4s L(mod32): %-14s min %s' % (name[:34], addr, unit,
          r.get('D', {}).get('diff', {}).get('0', '-'), ivals(r.get('D', {}).get('exact', [])), mn('D'),
          ivals(r.get('L', {}).get('exact', [])), mn('L')), flush=True)
