#!/usr/bin/env python3
"""dupdecl.py [UNIT ...] [--write-variants DIR] : top-level function prototypes in a unit that redeclare a function
the same TU already declared earlier, in the file itself or in a header it includes (transitively, src/ headers
only) before that line.

Each redeclaration adds one to the unit's front-end declaration counter (canarywin.py's D axis; reports.cpp's 7
duplicates were the on_iface_button_clicked flip), so removing recovery-artefact duplicates is the faithful
direction. A prototype matches an earlier one when the name and the parameter types (names, defaults, __cdecl and
whitespace dropped) agree and both are at namespace scope; overloads with other parameter types are not touched.
Headers are read without the preprocessor (#if branches are all taken); the caller must compile the variant.
--write-variants writes DIR/<unit-stem>.cpp with the duplicate lines removed and DIR/<unit-stem>.lines."""
import os, re, sys, argparse
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))))
SRC = os.path.join(R, 'src')
PROTO = re.compile(r'^(?:extern\s+(?:"C"\s+)?)?(?!return\b|typedef\b|using\b|friend\b|static\b)'
                   r'([A-Za-z_][\w:<>\s\*&,]*?[\s\*&])(?:__cdecl\s+|__stdcall\s+|__fastcall\s+|WINAPI\s+)?'
                   r'([A-Za-z_]\w*)\s*\(([^;{}()]*(?:\([^()]*\)[^;{}()]*)*)\)\s*;\s*(?://.*)?$')
KW = {'const', 'unsigned', 'signed', 'int', 'char', 'short', 'long', 'void', 'float', 'double', 'struct', 'class',
      'enum', 'volatile', 'bool', '__int64'}
def norm_params(p):
    p = re.sub(r'/\*.*?\*/', '', p).strip()
    if p in ('', 'void'): return ''
    out = []
    for a in p.split(','):
        a = a.split('=')[0].strip()
        a = re.sub(r'\s+', ' ', a.replace('*', ' * ').replace('&', ' & ')).strip()
        t = a.split(' ')
        if len(t) > 1 and re.match(r'^[A-Za-z_]\w*$', t[-1]) and t[-1] not in KW and not (
                len(t) == 2 and t[0] in ('unsigned', 'signed', 'long', 'short', 'struct', 'class', 'enum', 'const')):
            t = t[:-1]
        out.append(' '.join(t).replace(' *', '*').replace(' &', '&'))
    return ','.join(out)
def protos(text):
    """namespace-scope prototypes: (line_no, name, normalized params); skips class/struct bodies and functions."""
    out = []; depth = 0; in_c = False
    for i, l in enumerate(text.split('\n')):
        s = l
        if in_c:
            if '*/' not in s: continue
            s = s[s.index('*/') + 2:]; in_c = False
        s = re.sub(r'/\*.*?\*/', '', s)
        if '/*' in s: s = s[:s.index('/*')]; in_c = True
        code = re.sub(r'//.*', '', s)
        code = re.sub(r'"(?:\\.|[^"\\])*"', '""', code)
        if depth == 0 and not l.startswith((' ', '\t')):
            m = PROTO.match(l.strip())
            if m and '(' not in m.group(1) and m.group(1).strip() not in ('else', 'return', 'delete', 'new'):
                out.append((i + 1, m.group(2), norm_params(m.group(3)).replace('__cdecl', '').strip()))
        depth += code.count('{') - code.count('}')
        if depth < 0: depth = 0
    return out
_hcache = {}
def header_set(path, seen):
    """all prototypes declared by a src header and its src includes."""
    if path in seen: return set()
    seen.add(path)
    if path not in _hcache:
        t = open(path, encoding='latin-1').read()
        _hcache[path] = (t, {(n, p) for _, n, p in protos(t)})
    t, own = _hcache[path]; acc = set(own)
    for inc in re.findall(r'^\s*#\s*include\s+"([^"]+)"', t, re.M):
        h = os.path.normpath(os.path.join(os.path.dirname(path), inc))
        if not os.path.exists(h): h = os.path.join(SRC, inc)
        if os.path.exists(h) and h.startswith(SRC): acc |= header_set(h, seen)
    return acc
def scan(unit):
    path = os.path.join(R, unit); text = open(path, encoding='latin-1').read(); lines = text.split('\n')
    incs = []   # (line, header) in order
    for i, l in enumerate(lines):
        m = re.match(r'^\s*#\s*include\s+"([^"]+)"', l)
        if m:
            h = os.path.normpath(os.path.join(os.path.dirname(path), m.group(1)))
            if not os.path.exists(h): h = os.path.join(SRC, m.group(1))
            if os.path.exists(h): incs.append((i + 1, h))
    dups = []; own = {}
    seen = set(); visible = set(); ii = 0
    for ln, n, p in protos(text):
        while ii < len(incs) and incs[ii][0] < ln:
            visible |= header_set(incs[ii][1], seen); ii += 1
        k = (n, p)
        if k in own: dups.append((ln, n, 'file L%d' % own[k], lines[ln - 1].strip()))
        elif k in visible: dups.append((ln, n, 'header', lines[ln - 1].strip()))
        else: own[k] = ln
    return dups
def main():
    ap = argparse.ArgumentParser(); ap.add_argument('units', nargs='*'); ap.add_argument('--write-variants')
    a = ap.parse_args()
    units = a.units or sorted(os.path.relpath(os.path.join(d, f), R) for d, _, fs in os.walk(SRC) for f in fs if f.endswith('.cpp'))
    tot = 0
    for u in units:
        d = scan(u)
        if not d: continue
        tot += len(d); print('%s %d' % (u, len(d)))
        for ln, n, why, l in d: print('  L%-6d %-28s %-10s %s' % (ln, n, why, l[:100]))
        if a.write_variants:
            os.makedirs(a.write_variants, exist_ok=True); stem = u.replace('/', '__')
            drop = {ln for ln, *_ in d}; lines = open(os.path.join(R, u), encoding='latin-1').read().split('\n')
            open(os.path.join(a.write_variants, stem), 'w', encoding='latin-1').write('\n'.join(l for i, l in enumerate(lines) if i + 1 not in drop))
            open(os.path.join(a.write_variants, stem + '.lines'), 'w').write(' '.join(map(str, sorted(drop))) + '\n')
    print('total', tot, file=sys.stderr)
main()
