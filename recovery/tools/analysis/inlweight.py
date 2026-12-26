#!/usr/bin/env python3
"""inlweight.py list|run [--from FEALL.json] [--only NAME,..] [--kinds p2i,i2p] [--json F] [--show KEY]
Inline-weight screen (MATCHING_GUIDE 4.0zi "Zero-register margin", Net::check_message in internal_receive): a helper
that VC6 expands into its hosts can give the same standalone bytes in two spellings while one INLINE copy weighs more
(more IL nodes, temporaries, an extra induction variable) and tips the host's register allocation. For every helper
that has a loop and at least one non-exact host in a unit that sees its body (a marked same-unit function: hosts are
the unit's other markers that call it by name; an unmarked header inline: hosts are markers in any unit that call it),
two loop respellings are generated:
  p2i  a pointer walk `for (i = 0; ..; ++i, ++p) .. p->f ..` (p set from E before the loop or in its init) becomes
       indexed `E[i].f` (`&X[K]` -> `X[K + i]`); the pointer's declaration is dropped when nothing else uses it.
  i2p  an indexed loop `for (i = 0; ..; ++i) .. X[i].f ..` becomes a pointer walk `T *iw_p = X; ..; ++i, ++iw_p`
       (`iw_p->f`), T from X's declaration in src/.
Each variant is compiled in a shadow copy of src/ (outside.py, build/recovery/shadow/<lane>) for the helper's unit or,
for a header inline, every host unit; the marked helper must stay fe-exact (`H=ok`) and every non-exact host is keyed
by sdeck's structural key (EH distance, named call distance, jcc/jmp/call/ret count distance, control-flow hunks,
rows) against the unmodified compile. `list` prints the helpers, hosts and sites without compiling. Lines: `WIN` = some
host's key improves and none gets worse, `MIX` = some better some worse. `--show KEY` prints a variant's diff.
Screen only; confirm with `recover measure`. FE_PFX_BASE / FE_JOBS lanes."""
import sys, os, re, json, glob, argparse, collections, difflib, threading
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S); R = os.path.dirname(os.path.dirname(T))
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, rules
import outside, sdeck, callees as CL
from concurrent.futures import ThreadPoolExecutor

MARK = re.compile(r'// ORIGINAL: (0x[0-9A-F]{8}) (\S+) 0x[0-9A-Fa-f]+-0x[0-9A-Fa-f]+([^\n]*)')
ID = r'[A-Za-z_]\w*'
CHAIN = ID + r'(?:\s*(?:\.|->)\s*' + ID + r')*'


def units():
    cc = json.load(open(fe.MAIN + '/build/compile_commands.json'))
    us = [e['file'][len(fe.MAIN) + 1:] for e in cc if e['file'].startswith((fe.MAIN + '/game/', fe.MAIN + '/libs/'))]
    if os.path.exists(R + '/build/compile_commands.json'):
        us += [e['file'][len(R) + 1:] for e in json.load(open(R + '/build/compile_commands.json'))
               if e['file'].startswith((R + '/game/', R + '/libs/')) and e['file'][len(R) + 1:] not in us]
    return [u for u in us if os.path.exists(R + '/' + u)]


def fn_name(mt, a, b):
    """name of the function whose signature lies in mt[a:b] (the text between a marker and its '{')"""
    sig = re.sub(r'(?m)^\s*//[^\n]*$', '', mt[a:b])
    sig = sig[max(sig.rfind(';'), sig.rfind('}')) + 1:]   # skip prototypes between the marker and the body
    m = re.search(r'(~?' + ID + r'(?:::~?' + ID + r')*)\s*\(', sig)
    return m and m.group(1)


def body_open(mt, pos, sym):
    """the '{' of the marked function's body: the first `name(...) {` after the marker for the decorated name's
    first component (static inline helpers may sit between a marker and its body), else the first '{'"""
    m = re.match(r'\?(\w+)@', sym) or re.match(r'_?(\w+)', sym)
    if m:
        n = re.compile(r'\b' + re.escape(m.group(1)) + r'\s*\(')
        for x in n.finditer(mt, pos):
            q = rules.match(mt, x.end() - 1, '(', ')')
            if q < 0: break
            r = re.match(r'\s*(?:const\s*)?\{', mt[q + 1:q + 64])
            if r: return q + r.end()
            if mt.find(';', pos, x.start()) >= 0 and re.match(r'\s*;', mt[q + 1:q + 8]): continue
    return mt.find('{', pos)


def bodies(text):
    """[(addr, exact_marker, qualified name, body start '{', body end '}')]"""
    mt = rules.mask(text); out = []
    for m in MARK.finditer(text):
        b = body_open(mt, m.end(), m.group(2))
        if b < 0: continue
        e = rules.match(mt, b, '{', '}')
        if e < 0: continue
        out.append((m.group(1), 'BYTE_EXACT' in m.group(3), fn_name(mt, m.end(), b), b, e))
    return out


def header_inlines():
    """unmarked functions with a body in a header: [(path, name, body start, body end)] (loops only)"""
    out = []
    for p in [q for d in ('/game/', '/libs/') for q in glob.glob(R + d + '**/*.h', recursive=True)]:
        if '/vendor/' in p: continue
        t = open(p, encoding='latin-1').read(); mt = rules.mask(t)
        for m in re.finditer(r'\b(?:for|while)\s*\(', mt):
            # the enclosing function body: walk back to the '{' at depth 0 of a function
            d = 0; i = m.start()
            while i > 0:
                i -= 1
                if mt[i] == '}': d += 1
                elif mt[i] == '{':
                    if d == 0:
                        j = i - 1
                        while j > 0 and mt[j] in ' \t\r\n': j -= 1
                        k = j
                        while k > 0 and mt[k] in ' \t\r\nconstvoltaiew': k -= 1   # `) const {`
                        if mt[k] == ')':
                            o = k; dd = 0
                            while o > 0:
                                if mt[o] == ')': dd += 1
                                elif mt[o] == '(':
                                    dd -= 1
                                    if dd == 0: break
                                o -= 1
                            nm = re.search(r'(~?' + ID + r')\s*$', mt[max(0, o - 120):o])
                            if nm and nm.group(1) not in ('if', 'for', 'while', 'switch'):
                                e = rules.match(mt, i, '{', '}')
                                out.append((os.path.relpath(p, R), nm.group(1), i, e)); break
                        d = 0 if False else d
                    else: d -= 1
    seen = set(); res = []
    for x in out:
        if (x[0], x[2]) not in seen: seen.add((x[0], x[2])); res.append(x)
    return res


def split_top(s, sep):
    out = []; d = 0; cur = 0
    for i, c in enumerate(s):
        if c in '([{': d += 1
        elif c in ')]}': d -= 1
        elif c == sep and d == 0: out.append((cur, i)); cur = i + 1
    out.append((cur, len(s)))
    return out


def loops(t, mt, lo, hi):
    """for-loops inside mt[lo:hi]: dict(start, hp (header '('), hq (')'), init, cond, inc (abs spans), bs, be (body span))"""
    res = []
    for m in re.finditer(r'\bfor\s*\(', mt[lo:hi]):
        s = lo + m.start(); hp = lo + m.end() - 1; hq = rules.match(mt, hp, '(', ')')
        if hq < 0: continue
        parts = split_top(mt[hp + 1:hq], ';')
        if len(parts) != 3: continue
        sp = [(hp + 1 + a, hp + 1 + b) for a, b in parts]
        bs = rules.skipws(mt, hq + 1)
        if mt[bs] == '{': be = rules.match(mt, bs, '{', '}') + 1
        else:
            be = bs; d = 0
            while be < hi:
                c = mt[be]
                if c in '([{': d += 1
                elif c in ')]}': d -= 1
                elif c == ';' and d == 0: break
                be += 1
            be += 1
            if re.match(r'\s*(if|for|while|switch)\b', mt[bs:be]): continue   # nested statement body: not parsed
        res.append(dict(start=s, hp=hp, hq=hq, init=sp[0], cond=sp[1], inc=sp[2], bs=bs, be=be))
    return res


def incvar(s):
    s = s.strip()
    m = re.fullmatch(r'(?:\+\+\s*(' + ID + r')|(' + ID + r')\s*\+\+)', s)
    return m and (m.group(1) or m.group(2))


def zero_init(mt, lp, i, lo):
    """i starts at 0: in the loop init, or the last plain store before the loop"""
    if re.search(r'(?:^|,)\s*(?:int\s+|unsigned\s+|short\s+)?' + i + r'\s*=\s*0\s*(?:,|$)', mt[lp['init'][0]:lp['init'][1]]):
        return True
    if mt[lp['init'][0]:lp['init'][1]].strip(): return False
    st = list(re.finditer(r'\b' + i + r'\s*=\s*([^;=][^;]*);', mt[lo:lp['start']]))
    return bool(st) and st[-1].group(1).strip() == '0'


def sub_uses(seg, p, base_idx, bare):
    """rewrite every use of pointer p in seg: p->f -> B.f, *p -> B, bare p -> &B (B = base_idx)"""
    seg = re.sub(r'\b' + p + r'\s*->', base_idx + '.', seg)
    seg = re.sub(r'(?<![\w)\]])\*\s*' + p + r'\b(?!\s*(?:\[|->|\+\+|--))', base_idx, seg)
    if re.search(r'\b' + p + r'\b', seg):
        if not bare: return None
        seg = re.sub(r'(?<![.\w>])\b' + p + r'\b(?!\s*(?:\+\+|--|=[^=]|\+=|-=))', '&' + base_idx, seg)
        if re.search(r'\b' + p + r'\b', seg): return None
    return seg


def p2i(t, lo, hi):
    """pointer walk -> indexed. yields (label, new text)"""
    mt = rules.mask(t)
    for lp in loops(t, mt, lo, hi):
        inc = mt[lp['inc'][0]:lp['inc'][1]]
        items = split_top(inc, ',')
        if len(items) != 2: continue
        vs = [incvar(inc[a:b]) for a, b in items]
        if None in vs: continue
        body = mt[lp['cond'][0]:lp['be']]
        for k in (0, 1):
            p, i = vs[k], vs[1 - k]
            if not re.search(r'\b' + p + r'\s*->|(?<![\w)\]])\*\s*' + p + r'\b', body): continue
            if not zero_init(mt, lp, i, lo): continue
            # the pointer's start E: in the init or the last store before the loop
            E = None; decl = None
            im = re.search(r'(?:^|,)\s*' + p + r'\s*=\s*([^,]+?)\s*(?:,|$)', mt[lp['init'][0]:lp['init'][1]])
            if im: E = im.group(1)
            else:
                st = list(re.finditer(r'(?:\b(' + ID + r'(?:\s*::\s*' + ID + r')?)\s*\*\s*)?\b' + p + r'\s*=\s*([^;=][^;]*);', mt[lo:lp['start']]))
                if st:
                    E = st[-1].group(2); decl = (lo + st[-1].start(), lo + st[-1].end()) if st[-1].group(1) else None
                    between = mt[lo + st[-1].end():lp['start']]
                    if re.search(r'\b' + p + r'\b', between): continue
            if not E: continue
            E = E.strip()
            if re.search(r'\b' + i + r'\b', E): continue
            mm = re.fullmatch(r'&\s*(' + CHAIN + r')\s*\[\s*([^\[\]]+)\s*\]', E)
            if mm and mm.group(2).strip() == '0': bi = '%s[%s]' % (mm.group(1), i)
            elif mm: bi = '%s[%s + %s]' % (mm.group(1), mm.group(2).strip(), i)
            elif re.fullmatch(CHAIN, E): bi = '%s[%s]' % (E, i)
            elif E.startswith('&'): continue
            else: bi = '(%s)[%s]' % (E, i)
            # the pointer must be dead after the loop (or overwritten first)
            after = mt[lp['be']:hi]; nx = re.search(r'\b' + p + r'\b(\s*=[^=])?', after)
            if nx and not nx.group(1): continue
            # E's names must not be written in the loop
            ids = set(re.findall(ID, E)) - {i}
            if any(re.search(r'\b' + x + r'\s*(?:=[^=]|\+=|-=|\+\+|--)|(?:\+\+|--)\s*' + x + r'\b', mt[lp['cond'][0]:lp['be']]) for x in ids): continue
            for bare in (False, True):
                cond = sub_uses(t[lp['cond'][0]:lp['cond'][1]], p, bi, bare)
                bd = sub_uses(t[lp['hq']:lp['be']], p, bi, bare)
                if cond is None or bd is None: continue
                ni = inc[items[1 - k][0]:items[1 - k][1]].strip()
                init = t[lp['init'][0]:lp['init'][1]]
                if im:
                    parts = [x for x in (init[a:b] for a, b in split_top(init, ',')) if not re.match(r'\s*' + p + r'\s*=', x)]
                    init = ','.join(parts)
                new = t[:lp['init'][0]] + init + ';' + cond + '; ' + ni + bd + t[lp['be']:]
                lab = 'p2i:%s@%d' % (p, t.count('\n', 0, lp['start']) + 1)
                yield lab, new
                # drop the now-unused declaration of p
                if decl:
                    nm = rules.mask(new); d0, d1 = decl
                    rest = nm[:d0] + nm[d1:]
                    seg = rest[lo:hi + len(new) - len(t) - (d1 - d0)] if False else rest
                    fs = rest[lo:]
                    if not re.search(r'\b' + p + r'\b', fs[:hi - lo + len(new) - len(t) - (d1 - d0)]):
                        ln0 = new.rfind('\n', 0, d0) + 1; ln1 = new.find('\n', d1)
                        if new[ln0:d0].strip() == '' and new[d1:ln1].strip() == '':
                            yield lab + ':nodecl', new[:ln0] + new[ln1 + 1:]
                break


_TYPES = {}; _SRC = None


def decl_types(name):
    """element types of an array/pointer named `name` declared anywhere in src/"""
    if name in _TYPES: return _TYPES[name]
    ts = collections.Counter()
    global _SRC
    if _SRC is None:
        _SRC = [open(p, encoding='latin-1').read() for p in [q for d in ('/game/', '/libs/') for q in glob.glob(R + d + '**/*.h', recursive=True)] +
                [q for d in ('/game/', '/libs/') for q in glob.glob(R + d + '**/*.cpp', recursive=True)] if '/vendor/' not in p]
    for txt in _SRC:
        if name not in txt: continue
        for m in re.finditer(r'(?:^|[;{(,]|\bextern\b|\bstatic\b)\s*((?:const\s+)?(?:struct\s+|unsigned\s+|signed\s+)?' + ID +
                             r'(?:\s*::\s*' + ID + r')*)\s*(\*?)\s*\b' + name + r'\s*(\[|;|=)', txt, re.M):
            ty = m.group(1).strip()
            if ty in ('return', 'else', 'case', 'goto', 'delete', 'new', 'sizeof'): continue
            if m.group(3) == '[' and not m.group(2): ts[ty] += 1
            elif m.group(2) and m.group(3) != '[': ts[ty] += 1
    _TYPES[name] = [k for k, _ in ts.most_common(2)]
    return _TYPES[name]


def i2p(t, lo, hi):
    """indexed loop -> pointer walk. yields (label, new text)"""
    mt = rules.mask(t)
    for lp in loops(t, mt, lo, hi):
        i = incvar(mt[lp['inc'][0]:lp['inc'][1]])
        if not i or not zero_init(mt, lp, i, lo): continue
        seg = mt[lp['hq']:lp['be']]
        xs = collections.Counter(m.group(1).replace(' ', '') for m in re.finditer(r'(?<![\w.>])(' + CHAIN + r')\s*\[\s*' + i + r'\s*\]', seg))
        for X, n in xs.most_common(2):
            last = re.split(r'\.|->', X)[-1]
            ids = set(re.findall(ID, X))
            if any(re.search(r'\b' + x + r'\s*(?:=[^=]|\+=|-=|\+\+|--)', seg) for x in ids): continue
            for ty in decl_types(last):
                pw = 'iw_p'
                pat = r'(?<![\w.>])' + re.escape(X).replace(r'\.', r'\s*\.\s*').replace(r'\-\>', r'\s*->\s*').replace('->', r'\s*->\s*') + r'\s*\[\s*' + i + r'\s*\]'
                bd = t[lp['hq']:lp['be']]
                bd = re.sub(pat + r'\s*\.', pw + '->', bd)
                bd = re.sub(pat, '(*' + pw + ')', bd)
                cond = t[lp['cond'][0]:lp['cond'][1]]
                cond = re.sub(pat + r'\s*\.', pw + '->', cond); cond = re.sub(pat, '(*' + pw + ')', cond)
                inc = t[lp['inc'][0]:lp['inc'][1]].strip() + ', ++' + pw
                ind = re.match(r'[ \t]*', t[t.rfind('\n', 0, lp['start']) + 1:]).group(0)
                new = (t[:lp['start']] + '{ ' + ty + ' *' + pw + ' = ' + ('&' + X + '[0]') + ';\n' + ind + t[lp['start']:lp['cond'][0]] +
                       cond + '; ' + inc + bd + ' }' + t[lp['be']:])
                yield 'i2p:%s[%s]:%s@%d' % (X, i, ty.replace(' ', '_'), t.count('\n', 0, lp['start']) + 1), new
                break


def pc2i(t, lo, hi):
    """a cached element pointer `T *p = &X[E];` (or `&X[E].f`) whose names stay unmodified -> X[E] at every use"""
    mt = rules.mask(t)
    for m in re.finditer(r'(?m)^[ \t]*(?:const\s+)?' + ID + r'(?:\s*::\s*' + ID + r')?\s*\*\s*(' + ID + r')\s*=\s*&\s*(' + CHAIN +
                         r'\s*\[[^\[\];]+\](?:\s*(?:\.|->)\s*' + ID + r')*)\s*;[ \t]*\n', mt[lo:hi]):
        p = m.group(1); E = t[lo + m.start(2):lo + m.end(2)].strip(); d0, d1 = lo + m.start(), lo + m.end()
        rest = mt[d1:hi]
        ids = set(re.findall(ID, E))
        if re.search(r'\b' + p + r'\s*(?:=[^=]|\+=|-=|\+\+|--)|(?:\+\+|--)\s*' + p + r'\b', rest): continue
        if any(re.search(r'\b' + x + r'\s*(?:=[^=]|\+=|-=|\+\+|--)|(?:\+\+|--)\s*' + x + r'\b|&\s*' + x + r'\b', rest) for x in ids): continue
        if re.search(r'\b' + p + r'\s*\[', rest): continue
        seg = t[d1:hi]
        seg = re.sub(r'\b' + p + r'\s*->', '(' + E + ').' if re.search(r'[^\w\]]$', E) else E + '.', seg)
        seg = re.sub(r'(?<![\w)\]])\*\s*' + p + r'\b', '(' + E + ')', seg)
        seg = re.sub(r'(?<![.\w>])\b' + p + r'\b', '&' + E, seg)
        yield 'pc2i:%s@%d' % (p, t.count('\n', 0, d0) + 1), t[:d0] + seg + t[hi:]


def i2pc(t, lo, hi):
    """X[E].f repeated (E a name the body never writes, or a literal) -> one `T *iw_c = &X[E];` at the body top"""
    mt = rules.mask(t)
    body = mt[lo:hi]
    xs = collections.Counter(re.sub(r'\s+', '', m.group(0)) for m in
                             re.finditer(r'(?<![\w.>&])' + CHAIN + r'\s*\[\s*(?:' + ID + r'|\d+)\s*\]\s*(?=\.|->)', body))
    for xe, n in xs.most_common(3):
        if n < 2: break
        X, E = re.match(r'(.*)\[(.*)\]$', xe).groups()
        ids = set(re.findall(ID, xe))
        if any(re.search(r'\b' + x + r'\s*(?:=[^=]|\+=|-=|\+\+|--)|(?:\+\+|--)\s*' + x + r'\b', body) for x in ids): continue
        last = re.split(r'\.|->', X)[-1]
        for ty in decl_types(last):
            pat = r'(?<![\w.>&])' + r'\s*'.join(re.escape(c) for c in re.findall(r'->|\w+|.', xe)) + r'\s*\.'
            seg = re.sub(pat, 'iw_c->', t[lo + 1:hi])
            new = t[:lo + 1] + '\n    ' + ty + ' *iw_c = &' + xe + ';' + seg + t[hi:]
            yield 'i2pc:%s:%s@%d' % (xe, ty.replace(' ', '_'), t.count('\n', 0, lo) + 1), new
            break


KINDS = dict(p2i=p2i, i2p=i2p, pc2i=pc2i, i2pc=i2pc)


_IMGCALLS = None


def img_calls():
    """rel32 call targets of the image's code (E8 xx xx xx xx anywhere: a superset, so a count is an upper bound)"""
    global _IMGCALLS
    if _IMGCALLS is None:
        import struct
        _IMGCALLS = collections.Counter()
        va, vs, ro = fe._secs[0]; data = fe._img[ro:ro + vs]
        i = data.find(b'\xe8')
        while i >= 0 and i + 5 <= len(data):
            _IMGCALLS[(va + i + 5 + struct.unpack_from('<i', data, i + 1)[0]) & 0xFFFFFFFF] += 1
            i = data.find(b'\xe8', i + 1)
    return _IMGCALLS


CALLRE = re.compile(r'(?<![\w~])(~?' + ID + r')\s*\(')


def collect(base, only=None, allhelpers=False):
    """-> helpers: [dict(kind='unit'|'header', path, name, addr, lo, hi, hosts=[(unit, addr)], sites, imgcalls)]
    A marked helper is kept when the image calls its address fewer times than the unit's source names it (some site
    is expanded), unless allhelpers."""
    nonexact = {(x['unit'], '0x' + x['addr']) for x in base if not x['exact'] and x['diff'] >= 0}
    U = units(); texts = {u: open(R + '/' + u, encoding='latin-1').read() for u in U}
    B = {}; calls = {}
    for u in U:
        mt = rules.mask(texts[u]); B[u] = bodies(texts[u])
        for a2, _, n2, b2, e2 in B[u]: calls[(u, a2)] = collections.Counter(CALLRE.findall(mt[b2:e2]))
    out = []; ic = img_calls()
    for u in U:
        mt = rules.mask(texts[u])
        for addr, ex, name, b, e in B[u]:
            if not name: continue
            short = name.split('::')[-1]
            if only and short not in only and name not in only: continue
            sites = sum(calls[(u, a2)][short] for a2, _, _, _, _ in B[u] if a2 != addr)
            n_img = ic[int(addr, 16)]
            if not allhelpers and n_img >= sites: continue
            hosts = [(u, a2) for a2, _, n2, b2, e2 in B[u] if a2 != addr and (u, a2) in nonexact and calls[(u, a2)][short]]
            if hosts: out.append(dict(kind='unit', path=u, name=name, addr=addr, lo=b, hi=e, hosts=hosts, sites=sites, imgcalls=n_img))
    for path, name, b, e in header_inlines():
        if only and name not in only: continue
        hosts = [(u, a2) for u in U if name in texts[u] for a2, _, _, _, _ in B[u] if (u, a2) in nonexact and calls[(u, a2)][name]]
        if hosts: out.append(dict(kind='header', path=path, name=name, addr=None, lo=b, hi=e, hosts=hosts, sites=None, imgcalls=None))
    return out


def skey(c, text, addr):
    a = int(addr, 16)
    r = fe.evaluate(c, text, a)
    if 'error' in r: return None, False
    sym, lo, hi = fe.ident(text, a); s = c.function(sym); sec = c.sections[s.section - 1]
    tk = lambda ins: [('jcc' if i.mnemonic[0] == 'j' and i.mnemonic != 'jmp' else i.mnemonic) for i in ins
                      if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    b = tk(fe.md.disasm(sec.data, 0)); im = tk(fe.md.disasm(fe.imgbytes(lo, hi), lo))
    ca, cb = collections.Counter(im), collections.Counter(b)
    cnt = sum(abs(ca[k] - cb[k]) for k in set(ca) | set(cb))
    h = sum(1 for op in difflib.SequenceMatcher(None, im, b, autojunk=False).get_opcodes() if op[0] != 'equal')
    d = CL.diff(c, text, a); named = None
    if d: ci, co = d; named = sum(((ci - co) + (co - ci)).values())
    return (sdeck.ehdist(lo, c, sym), named, cnt, h, r['diff']), r['exact']


_lanes = None; _lk = threading.Lock()


def lane():
    global _lanes
    with _lk:
        if _lanes is None:
            base = int(fe.PFX); _lanes = list(range(base, base + int(os.environ.get('FE_JOBS', '5'))))
            for k in _lanes: outside.shadow(k)
        return _lanes.pop()


def release(k):
    with _lk: _lanes.append(k)


def measure(job):
    """job: (unit, overlay{rel:text}, unit text for markers, [addrs]) -> {addr: (key, exact)}"""
    u, ov, text, addrs = job
    if not fe.compile_cmd(u): return None
    k = lane()
    try:
        c, _ = outside.compile_shadow(u, ov, k, str(k))
    finally:
        release(k)
    if c is None: return None
    return {a: skey(c, text, a) for a in addrs}


def cmpkey(a, b):
    if a is None or b is None: return 0
    return (a > b) - (a < b)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('mode', choices=['list', 'run']); ap.add_argument('--from', dest='src', required=True)
    ap.add_argument('--only'); ap.add_argument('--kinds', default='p2i,i2p,pc2i,i2pc'); ap.add_argument('--json')
    ap.add_argument('--show'); ap.add_argument('--max-hosts', type=int, default=40); ap.add_argument('--all-helpers', action='store_true')
    a = ap.parse_args()
    base = json.load(open(a.src)); only = set(a.only.split(',')) if a.only else None
    hs = collect(base, only, a.all_helpers); kinds = a.kinds.split(',')
    deck = []; seen = set()
    for h in hs:
        if (h['path'], h['lo']) in seen: continue
        seen.add((h['path'], h['lo']))
        t = open(R + '/' + h['path'], encoding='latin-1').read()
        for kd in kinds:
            for lab, new in KINDS[kd](t, h['lo'], h['hi']):
                deck.append((h, lab, new))
    if a.mode == 'list':
        for h in hs:
            vs = [lab for hh, lab, _ in deck if hh is h]
            print('%-6s %-40s %s %s hosts=%d src/img=%s/%s %s' % (h['kind'], h['name'][:40], h['addr'] or '-', h['path'],
                                                    len(h['hosts']), h['sites'], h['imgcalls'], ' '.join(vs)))
        print('helpers', len(hs), 'with sites', len({id(h) for h, _, _ in deck}), 'variants', len(deck))
        return
    if a.show:
        for h, lab, new in deck:
            if lab == a.show or '%s:%s' % (h['name'], lab) == a.show:
                old = open(R + '/' + h['path'], encoding='latin-1').read()
                sys.stdout.writelines(difflib.unified_diff(old.splitlines(1), new.splitlines(1), h['path'], h['path'], n=2))
        return
    texts = {}
    def utext(u):
        if u not in texts: texts[u] = open(R + '/' + u, encoding='latin-1').read()
        return texts[u]
    # base keys per unit (every host and helper of the deck)
    need = collections.defaultdict(set)
    for h, _, _ in deck:
        for u, ad in h['hosts'][:a.max_hosts]: need[u].add(ad)
        if h['addr']: need[h['path']].add(h['addr'])
    jobs = [(u, {}, utext(u), sorted(ad)) for u, ad in need.items()]
    nj = int(os.environ.get('FE_JOBS', '5'))
    br = {jobs[0][0]: measure(jobs[0])}   # serial first: callees/ehcensus build their lazy tables unlocked
    with ThreadPoolExecutor(nj) as ex: br.update(zip([j[0] for j in jobs[1:]], ex.map(measure, jobs[1:])))
    vjobs = []; meta = []
    for h, lab, new in deck:
        hosts = h['hosts'][:a.max_hosts]
        byu = collections.defaultdict(list)
        for u, ad in hosts: byu[u].append(ad)
        if h['kind'] == 'unit':
            byu[h['path']].append(h['addr'])
            for u, ad in byu.items():
                vjobs.append((u, {u: new}, new, sorted(set(ad)))); meta.append((h, lab))
        else:
            for u, ad in byu.items():
                vjobs.append((u, {h['path']: new}, utext(u), sorted(set(ad)))); meta.append((h, lab))
    with ThreadPoolExecutor(nj) as ex: vr = list(ex.map(measure, vjobs))
    agg = collections.OrderedDict()
    for (h, lab), j, r in zip(meta, vjobs, vr):
        e = agg.setdefault((h['name'], lab), dict(h=h, rows=[], fail=False, hok=None))
        if r is None: e['fail'] = True; continue
        for ad in j[3]:
            k1, ex1 = r.get(ad, (None, False)); k0, ex0 = (br.get(j[0]) or {}).get(ad, (None, False))
            if ad == h['addr']: e['hok'] = ex1; continue
            e['rows'].append((j[0], ad, k0, k1, ex1))
    out = []
    for (name, lab), e in agg.items():
        if e['fail']: print('FAIL   %s %s' % (name, lab)); continue
        bet = [x for x in e['rows'] if cmpkey(x[3], x[2]) < 0]; wor = [x for x in e['rows'] if cmpkey(x[3], x[2]) > 0]
        tag = 'WIN' if bet and not wor else 'MIX' if bet else 'worse' if wor else 'same'
        h0 = (br.get(e['h']['path']) or {}).get(e['h']['addr'], (None, False))[1] if e['h']['addr'] else None
        hk = '-' if e['hok'] is None else 'ok' if e['hok'] else 'LOST' if h0 else 'no'
        print('%-5s H=%-4s %s %s' % (tag, hk, name, lab))
        for u, ad, k0, k1, ex1 in e['rows']:
            if k0 != k1: print('      %s %s %s -> %s%s' % (os.path.basename(u), ad, k0, k1, ' EXACT' if ex1 else ''))
        out.append(dict(name=name, label=lab, tag=tag, helper_exact=e['hok'],
                        rows=[dict(unit=u, addr=ad, base=k0, new=k1, exact=ex1) for u, ad, k0, k1, ex1 in e['rows']]))
    if a.json: json.dump(out, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
