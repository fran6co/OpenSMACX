#!/usr/bin/env python3
"""spillscan.py census [unit ...] [--from FEALL.json] [--addr A,..] [--json F] [-v]
             | fn <unit> <0xADDR> [--show KEY] [--write KEY] [--list]
             | tree --from FEALL.json --out RES.json [--skip A,..] [--only A,..] [--max-rows N]
One-sided frame-slot screen (MATCHING_GUIDE 2.7 "Named copies of a field", 3.3 Frame and locals; round 52,
Console::upgrade 208 -> 159: a stand-in byte local spilled through a slot the image does not have, and a
function-scope call result the image re-reads per branch).

Census: per function, both sides' frame accesses (ebp slots, and esp slots normalised to the frame top
through a linear push/pop walk) are paired through the fe alignment; inside each differing hunk the rows
are re-aligned on a shape with registers and slots abstracted, so a row that differs only by register or
slot still pairs. A slot is ONE-SIDED when none of its accesses pairs with a slot access of the other side:
  OURS  our slot, named from the /FAsc listing (`name`, block-local `name#NNN`, temporaries `$T..`/`tv..`)
        with the source lines of its accesses: a local or temporary of ours the original did not keep in
        the frame (inline it at its uses, read it in each branch, or let it share a register).
  IMG   image slot, with our nearest aligned source lines: a value the original named (or a temporary
        it spilled) that our source computes in place (introduce a local before its first use).
`weak` = a few of the accesses pair (< 25%).  Parameters (positive ebp offsets) are skipped.

fn / tree: variants generated from the one-sided slots, judged by the structure ladder
(EH unwind-depth distance, named call multiset distance, frame size difference, jcc/jmp/call/ret count
distance + control-flow hunks, one-sided slot count, fe rows):
  INL:v        every use of a single-assignment local v (an OURS slot) reads its initialiser in place;
               the definition goes (a declaration without initialiser stays)
  S:v@Lnnn     one use of v in place, the local stays
  SINK:v       `T v = E;` moved to just before the statement of its first use
  INTRO:E@Lnnn `int spill_N = E;` before the statement holding the first occurrence of E on an IMG
               slot's line, that occurrence spelled through the local
  INTROALL:E@Lnnn  the same, every later occurrence of E in the block while no identifier of E is assigned
Safety is textual: the initialiser has no assignment/increment, no identifier it names is assigned between
the definition and the last use, `&v` is never taken. Calls and stores between the read and a use are NOT
proved: a field read after a call that writes it is another program, so read every win against the image
(`fe.py --all`) and check the callee/stores by hand. INTRO types the local `int`: a float, pointer or
unsigned 32-bit value needs its real type before keeping. --write KEY applies one variant to the unit.
Lanes FE_PFX_BASE..+FE_JOBS-1 (default 21, 5)."""
import sys, os, re, json, argparse, collections, difflib, subprocess, hashlib
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
T_ = os.path.dirname(H)
R = os.path.dirname(os.path.dirname(T_))
sys.path.insert(0, T_)
sys.path.insert(0, H)
os.chdir(R)
import fe
import framescan as FS
import callees as CL
import sdeck
import armwo
import reusesweep as rs

PB = int(os.environ.get('FE_PFX_BASE', '21'))
JOBS = int(os.environ.get('FE_JOBS', '5'))
SCR = fe.SCR + '/spillscan'
os.makedirs(SCR, exist_ok=True)

SLOTRE = re.compile(r'\[(ebp|esp)(?: ([-+]) (0x[0-9a-f]+|\d+))?\]')
REGRE = re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?[sd]i|ebx|bx|bp)\b')
CODSYM = re.compile(r'(\$T\d+|tv\d+|_\w+?\$\d*|\w+\$\d+)\[e[bs]p')


# ---------------------------------------------------------------- slot normalisation
def slot_seq(texts, ebp):
    """per instruction text: normalised slot key or None (ebp: offset; esp: offset from the frame top)"""
    out = []
    depth = 0
    for t in texts:
        mn, _, op = t.partition(' ')
        key = None
        m = SLOTRE.search(op)
        if m and 'fs:' not in op:
            d = int(m.group(3), 0) if m.group(3) else 0
            if m.group(2) == '-':
                d = -d
            if m.group(1) == 'ebp' and ebp:
                key = d if d < 0 else None
            elif m.group(1) == 'esp' and not ebp:
                key = ('s', d - depth)
        out.append(key)
        if not ebp:
            if mn == 'push':
                depth += 4
            elif mn == 'pop':
                depth -= 4
            elif mn in ('add', 'sub') and op.startswith('esp, '):
                try:
                    v = int(op[5:], 0)
                    depth += -v if mn == 'add' else v
                except ValueError:
                    pass
            elif mn in ('ret', 'jmp'):
                depth = 0
    return out


def shape(t):
    t = SLOTRE.sub('[S]', t)
    return REGRE.sub('R', t)


def pairing(r):
    """fe result -> (img_acc {slot: [image index]}, our_acc {slot: [our index]}, pairs Counter((islot, oslot)),
    iidx->our idx nearest map, image texts, our texts)"""
    rows = r['rows']
    I = [o for k, o, c in rows if o is not None]
    O = [c for k, o, c in rows if c is not None]
    ebp_i = len(I) > 1 and I[0][1] == 'push ebp' and I[1][1] == 'mov ebp, esp'
    ebp_o = len(O) > 1 and O[0][1] == 'push ebp' and O[1][1] == 'mov ebp, esp'
    si = slot_seq([x[1] for x in I], ebp_i)
    so = slot_seq([x[1] for x in O], ebp_o)
    ipos = {id(x): n for n, x in enumerate(I)}
    opos = {id(x): n for n, x in enumerate(O)}
    pairs = collections.Counter()
    near = {}
    pi, po = set(), set()
    # hunks
    hunk_i, hunk_o = [], []
    lasto = None

    def flush():
        if not hunk_i and not hunk_o:
            return
        A = [shape(I[n][1]) for n in hunk_i]
        B = [shape(O[n][1]) for n in hunk_o]
        sm = difflib.SequenceMatcher(None, A, B, autojunk=False)
        for t, i1, i2, j1, j2 in sm.get_opcodes():
            if t == 'equal':
                for k in range(i2 - i1):
                    a, b = hunk_i[i1 + k], hunk_o[j1 + k]
                    near[a] = b
                    if si[a] is not None and so[b] is not None:
                        pairs[(si[a], so[b])] += 1
                        pi.add(a)
                        po.add(b)
        hunk_i.clear()
        hunk_o.clear()
    for k, o, c in rows:
        if k == '  ' or k == '!>':
            flush()
            a, b = ipos[id(o)], opos[id(c)]
            near[a] = b
            lasto = b
            if si[a] is not None and so[b] is not None:
                pairs[(si[a], so[b])] += 1
                pi.add(a)
                po.add(b)
        else:
            if o is not None:
                hunk_i.append(ipos[id(o)])
            if c is not None:
                hunk_o.append(opos[id(c)])
    flush()
    # unpaired image rows: nearest previous paired our row
    last = None
    for a in range(len(I)):
        if a in near:
            last = near[a]
        else:
            near[a] = last
    img_acc = collections.defaultdict(list)
    our_acc = collections.defaultdict(list)
    for n, k in enumerate(si):
        if k is not None:
            img_acc[k].append(n)
    for n, k in enumerate(so):
        if k is not None:
            our_acc[k].append(n)
    return img_acc, our_acc, pairs, near, I, O, pi, po


def one_sided(r):
    """-> (unpaired image slot accesses {slot: [index]}, unpaired our accesses {slot: [index]}, all accesses
    (img_acc, our_acc), pairing tuple)"""
    img_acc, our_acc, pairs, near, I, O, pi, po = pairing(r)
    ui = collections.defaultdict(list)
    uo = collections.defaultdict(list)
    for s, ix in img_acc.items():
        for n in ix:
            if n not in pi:
                ui[s].append(n)
    for s, ix in our_acc.items():
        for n in ix:
            if n not in po:
                uo[s].append(n)
    return ui, uo, (img_acc, our_acc, pairs, near, I, O)


def count_onesided(r):
    ui, uo, _ = one_sided(r)
    return sum(len(v) for v in ui.values()) + sum(len(v) for v in uo.values())


# ---------------------------------------------------------------- /FAsc names and lines
def cod_text(unit, src, pfx):
    cmd = fe.compile_cmd(unit)
    tag = '%d_%s' % (os.getpid(), pfx)
    asm = SCR + '/c_%s.cod' % tag
    obj = SCR + '/c_%s.obj' % tag
    out = []
    for t in cmd:
        if t.startswith('/Fo'):
            t = '/Fo' + obj
        elif t.startswith('/Fd') or t.startswith('--repro-root') or t == '/W4':
            continue
        elif t == fe.R + '/' + unit:
            t = os.path.abspath(src)
        out.append(t)
    out.insert(-1, '/FAsc')
    out.insert(-1, '/Fa' + asm)
    env = dict(os.environ, VC6_PREFIX='%s/.opensmacx/wine/worker-%s' % (fe.MAIN, pfx))
    subprocess.run(out, cwd=SCR, env=env, capture_output=True, text=True)
    try:
        t = open(asm, errors='replace').read().replace('\r', '')
    except OSError:
        return None
    os.remove(asm)
    os.path.exists(obj) and os.remove(obj)
    return t


def cod_proc(t, sym):
    """-> list of (offset, line, name or None) for our function's instructions (main body only)"""
    i = t.find(sym + ' PROC')
    if i < 0:
        return None
    e = t.find(sym + ' ENDP', i)
    out = []
    cur = 0
    pend = None
    lastoff = -1
    for l in t[i:e].split('\n'):
        m = re.match(r'; (\d+)\s*:', l)
        if m:
            cur = int(m.group(1))
            continue
        m = re.match(r'  ([0-9a-f]{5})\t([0-9a-f ]+)(?:\t+ ?(.*))?$', l)
        ins = None
        if m:
            off = int(m.group(1), 16)
            if m.group(3):
                ins = m.group(3)
            else:
                pend = off
                continue
        else:
            m = re.match(r'\t[0-9a-f ]+\t+ ?(\S.*)$', l)
            if m and pend is not None:
                off, ins, pend = pend, m.group(1), None
        if ins:
            if off < lastoff:
                break
            lastoff = off
            mm = CODSYM.search(ins)
            nm = None
            if mm:
                s = mm.group(1)
                s = s[1:] if s.startswith('_') else s
                m2 = re.match(r'(\w+?)\$(\d*)$', s)
                nm = (m2.group(1) + ('#' + m2.group(2)[-3:] if m2.group(2) else '')) if m2 else s
            out.append((off, cur, nm))
    return out


def census_fn(text, c, cod, addr):
    r = fe.evaluate(c, text, addr)
    if 'error' in r:
        return None
    ui, uo, (img_acc, our_acc, pairs, near, I, O) = one_sided(r)
    proc = cod_proc(cod, r['sym']) if cod else None
    info = {}
    if proc:
        for off, ln, nm in proc:
            info[off] = (ln, nm)
    fi = FS.frame([(x[0], x[1].partition(' ')[0], x[1].partition(' ')[2], 0) for x in I])
    fo = FS.frame([(x[0], x[1].partition(' ')[0], x[1].partition(' ')[2], 0) for x in O])
    out = dict(addr='%08X' % addr, sym=r['sym'], rows=r['diff'], frame=[fi[0], fo[0]], slots=[])
    sname = lambda s: s if not isinstance(s, tuple) else 'esp%+d' % s[1]
    # ours: by variable name (VC6 packs several names into one slot)
    byname = collections.defaultdict(lambda: [0, [], collections.Counter()])
    for s, ix in our_acc.items():
        un = set(uo.get(s, ()))
        for n in ix:
            ln, nm = info.get(O[n][0], (0, None))
            nm = nm or 'T%s' % sname(s)
            e = byname[nm]
            e[0] += 1
            if n in un:
                e[1].append(ln)
            e[2][sname(s)] += 1
    for nm, (n, ul, sl) in byname.items():
        u = len(ul)
        if u >= 1 and (u == n or (u >= 2 and 2 * u >= n)):
            out['slots'].append(dict(side='OURS', slot=','.join(str(x) for x in sl), n=n, unpaired=u,
                                     kind='strong' if u == n else 'weak', names={nm: n}, lines=sorted(set(ul))))
    for s, ix in img_acc.items():
        ul = []
        for n in ui.get(s, ()):
            b = near.get(n)
            ul.append(info.get(O[b][0], (0, None))[0] if b is not None else 0)
        u, n = len(ul), len(ix)
        if u >= 1 and (u == n or (u >= 2 and 2 * u >= n)):
            out['slots'].append(dict(side='IMG', slot=sname(s), n=n, unpaired=u, kind='strong' if u == n else 'weak',
                                     names={}, lines=sorted(set(ul))))
    return out


def census_unit(unit, addrs, pfx):
    src = R + '/' + unit
    text = open(src, encoding='latin-1').read()
    c, err = fe.compile_unit(unit, src, pfx)
    if c is None:
        return []
    cod = cod_text(unit, src, pfx)
    out = []
    for a in addrs:
        try:
            d = census_fn(text, c, cod, a)
        except Exception as e:  # noqa
            d = None
            print('ERR %s %08X %s' % (unit, a, e), file=sys.stderr)
        if d:
            d['unit'] = unit
            out.append(d)
    return out


def from_feall(path, skip=(), only=None, max_rows=None):
    by = collections.defaultdict(list)
    for e in json.load(open(path)):
        if e.get('exact') or 'diff' not in e or e.get('error'):
            continue
        if e['addr'] in skip or (only and e['addr'] not in only):
            continue
        if max_rows and e['diff'] > max_rows:
            continue
        by[e['unit']].append(int(e['addr'], 16))
    return by


def run_census(by):
    units = sorted(by)
    res = []

    def lane(k):
        for i in range(k, len(units), JOBS):
            res.extend(census_unit(units[i], by[units[i]], PB + k))
    with ThreadPoolExecutor(JOBS) as ex:
        list(ex.map(lane, range(JOBS)))
    return res


def print_census(res, verbose=False):
    tot = collections.Counter()
    for d in sorted(res, key=lambda d: -len([s for s in d['slots'] if s['kind'] == 'strong'])):
        strong = [s for s in d['slots'] if s['kind'] == 'strong']
        if not d['slots']:
            continue
        for s in d['slots']:
            tot[(s['side'], s['kind'])] += 1
        print('%s %s %s rows=%d frame img=0x%x ours=0x%x  one-sided: img %d ours %d (weak %d)' % (
            d['addr'], d['unit'][4:], d['sym'][:50], d['rows'], d['frame'][0], d['frame'][1],
            sum(1 for s in strong if s['side'] == 'IMG'), sum(1 for s in strong if s['side'] == 'OURS'),
            len(d['slots']) - len(strong)))
        if verbose:
            for s in d['slots']:
                print('   %-4s %-6s %-12s n=%-3d u=%-2d %s L%s' % (
                    s['side'], s['kind'], s['slot'], s['n'], s['unpaired'],
                    ','.join('%s:%d' % kv for kv in s['names'].items()), ','.join(map(str, s['lines'][:12]))))
    print('TOTAL', dict(tot))


# ---------------------------------------------------------------- variants
ASSIGN = r'\s*(?:=(?!=)|\+=|-=|\*=|/=|%=|\|=|&=|\^=|<<=|>>=|\+\+|--)'
KW = {'return', 'sizeof', 'true', 'false', 'NULL', 'this', 'if', 'else', 'while', 'for', 'int', 'char', 'short',
      'unsigned', 'signed', 'const', 'long', 'switch', 'case', 'do', 'break', 'continue', 'goto', 'default'}
TYPE = r'(?:const\s+)?(?:unsigned\s+|signed\s+)?[A-Za-z_]\w*(?:\s*\*)*'


def line_of(text, off):
    return text.count('\n', 0, off) + 1


def stmt_start(m, o, bs):
    """start of the statement holding offset o (masked text), skipping parentheses that enclose o"""
    d = 0
    q = o - 1
    while q > bs:
        ch = m[q]
        if ch == ')':
            d += 1
        elif ch == '(':
            d = max(0, d - 1)  # leaving a parenthesis that encloses o (an if/while condition)
        elif ch in ';{}' and d == 0:
            break
        q -= 1
    p = q + 1
    while p < o and m[p].isspace():
        p += 1
    return p


def expr_end(m, p):
    d = 0
    while p < len(m):
        ch = m[p]
        if ch in '([{':
            d += 1
        elif ch in ')]}':
            if d == 0:
                return p
            d -= 1
        elif ch == ';' and d == 0:
            return p
        p += 1
    return p


def idents(e):
    return set(x for x in re.findall(r'(?<![\w.>])([A-Za-z_]\w*)(?!\s*\()', re.sub(r'(?:\.|->)\s*\w+', '', e))
               if x not in KW)


def assigned_in(m, name, a, b):
    seg = m[a:b]
    return bool(re.search(r'(?<![\w.$>:])%s%s' % (re.escape(name), ASSIGN), seg) or
                re.search(r'(?:\+\+|--)\s*%s(?!\w)' % re.escape(name), seg) or
                re.search(r'&\s*%s(?![\w\[.(])' % re.escape(name), seg))


def simple(e):
    return re.fullmatch(r'[\w.\->\[\]\s:]+|[\w:]+\s*\([^()]*\)', e.strip()) is not None


def local_variants(text, m, bs, be, v):
    """INL / S / SINK variants for local v -> [(key, new text, note)]"""
    out = []
    ir = rs.ident_re(v)
    body = m[bs:be]
    defs = [x for x in re.finditer(r'(?<![\w.$>:])%s%s' % (re.escape(v), ASSIGN), body)]
    incs = re.findall(r'(?:\+\+|--)\s*%s(?!\w)' % re.escape(v), body)
    if len(defs) != 1 or incs or re.search(r'(?<![&\w)\]])\s*&\s*%s(?![\w\[.(])' % re.escape(v), body):
        return out
    d0 = bs + defs[0].start()
    if not re.fullmatch(r'%s\s*=' % re.escape(v), defs[0].group(0).strip()):
        return out  # compound assignment or increment
    if re.search(r'(?<![\w.$>:])%s\s*(?:\.\s*\w+|\[[^\]]*\])+%s' % (re.escape(v), ASSIGN), body) or \
            re.search(r'(?:\+\+|--)\s*%s\s*[.\[]' % re.escape(v), body):
        return out  # an aggregate whose members are written: not a single value
    es = bs + defs[0].end()
    ee = expr_end(m, es)
    if ee >= len(m) or m[ee] != ';':
        return out
    E = text[es:ee].strip()
    ME = m[es:ee]
    if re.search(r'(?<![=!<>])=(?!=)|\+\+|--', ME) or not E:
        return out
    ss = stmt_start(m, d0, bs)
    pre = m[ss:d0].strip()
    decl = bool(pre) and re.fullmatch(TYPE, pre) is not None
    if pre and not decl:
        return out  # `a = v = E`, a for-init or a declarator list: leave alone
    uses = [bs + u.start() for u in ir.finditer(body) if bs + u.start() > ee]
    pre_uses = [bs + u.start() for u in ir.finditer(body) if bs + u.start() < d0 and not decl]
    # a use before the definition (other than its declaration) can be a loop-carried read: skip
    if pre_uses:
        for u in pre_uses:
            if not re.match(r'\s*[,;]', m[u + len(v):u + len(v) + 3]):
                return out
    if not uses:
        return out
    last = uses[-1]
    for idn in idents(E):
        if idn != v and assigned_in(m, idn, ee, last):
            return out
    call = '(' in re.sub(r'\b(?:sizeof|if)\s*\(', '', ME) and re.search(r'\w\s*\(', ME) is not None
    note = 'call' if call else ''
    rep = E if simple(E) else '(%s)' % E
    lo = ss if decl else d0
    hi = ee + 1
    # INL: drop the definition, every use in place
    t = text
    for u in reversed(uses):
        t = t[:u] + rep + t[u + len(v):]
    t = t[:lo] + t[hi:]
    out.append(('INL:%s' % v, t, note))
    if len(uses) > 1:
        for u in uses:
            t = text[:u] + rep + text[u + len(v):]
            out.append(('S:%s@L%d' % (v, line_of(text, u)), t, note))
    # SINK
    if decl:
        p = stmt_start(m, uses[0], bs)
        kw = re.match(r'(\w+)', m[p:p + 12])
        if p > hi and not (kw and kw.group(1) in ('else', 'case', 'default', 'do', 'while', 'for')):
            if not any(assigned_in(m, idn, hi, p) for idn in idents(E)) and not re.search(r'\w\s*\(', m[hi:p]) or not call:
                ind = re.match(r'[ \t]*', text[text.rfind('\n', 0, p) + 1:]).group(0)
                stmt = text[ss:hi].strip()
                t = text[:p] + stmt + '\n' + ind + text[p:]
                t = t[:ss] + t[hi:]
                out.append(('SINK:%s' % v, t, note))
    return out


PATHRE = re.compile(r'(?<![\w.>])[A-Za-z_]\w*(?:::\w+)*(?:\s*(?:\.|->)\s*\w+|\s*\[[^\[\]();=?]*(?:\[[^\[\]();=?]*\][^\[\]();=?]*)*\])+'
                    r'|(?<![\w.>])[a-z_]\w*\s*\([^()]*\)')


def intro_variants(text, m, bs, be, lines, n, seen):
    out = []
    ls = set(lines)
    for x in PATHRE.finditer(m, bs, be):
        o = x.start()
        ln = line_of(text, o)
        if ln not in ls:
            continue
        E = text[o:x.end()]
        ME = m[o:x.end()]
        if re.match(ASSIGN, m[x.end():x.end() + 4]) or re.search(r'(?:&|\+\+|--)\s*$', m[o - 4:o]):
            continue  # a store, an increment or an address: not a read
        if re.search(r'\+\+|--|(?<![=!<>])=(?!=)', ME):
            continue
        if re.match(r'\s*(?:\.|->|\[|\()', m[x.end():]):
            continue  # part of a longer chain / a call through it
        head = re.match(r'([a-z_]\w*)\s*\(', ME)
        if head and head.group(1) in KW:
            continue
        key = re.sub(r'\s+', '', ME)
        if key in seen:
            continue
        seen.add(key)
        p = stmt_start(m, o, bs)
        kw = re.match(r'(\w+)', m[p:p + 12])
        if kw and kw.group(1) in ('else', 'case', 'default', 'do', 'while', 'for', 'return') and kw.group(1) != 'return':
            continue
        # block end of the insertion point
        d = 0
        q = p
        while q < be:
            if m[q] == '{':
                d += 1
            elif m[q] == '}':
                d -= 1
                if d < 0:
                    break
            q += 1
        blk_end = q
        ids = idents(ME)
        occ = []
        pat = re.compile(r'(?<![\w.>])' + r'\s*'.join(re.escape(tok) for tok in re.findall(r'\w+|->|\S', ME)) +
                         r'(?![\w\[]|\s*(?:\.|->|\())')
        stop = blk_end
        for idn in ids:
            mm = re.search(r'(?<![\w.$>:])%s%s|(?:\+\+|--)\s*%s(?!\w)' % (re.escape(idn), ASSIGN, re.escape(idn)),
                           m[x.end():blk_end])
            if mm:
                stop = min(stop, x.end() + mm.start())
        for y in pat.finditer(m, o, stop):
            if re.match(ASSIGN, m[y.end():y.end() + 4]) or re.search(r'(?:&|\+\+|--)\s*$', m[y.start() - 4:y.start()]):
                stop = y.start()  # the value changes here: later occurrences read another value
                break
            occ.append((y.start(), y.end()))
        if not occ or occ[0][0] != o:
            continue
        nm = 'spill_%d' % n
        ind = re.match(r'[ \t]*', text[text.rfind('\n', 0, p) + 1:]).group(0)
        decl = 'int %s = %s;\n%s' % (nm, E.strip(), ind)
        kshort = key[:40]
        for tag, sel in (('INTRO', occ[:1]), ('INTROALL', occ)):
            if tag == 'INTROALL' and len(occ) < 2:
                continue
            t = text
            for s, e in reversed(sel):
                t = t[:s] + nm + t[e:]
            t = t[:p] + decl + t[p:]
            out.append(('%s:%s@L%d' % (tag, kshort, ln), t, 'int'))
            n += 1
    return out


def gen_variants(text, addr, census):
    bs, be, _ = armwo.locate(text, '0x%08X' % addr)
    m = rs.mask(text)
    deck = []
    done = set()
    iseen = set()
    n = 0
    for s in census['slots']:
        if s['side'] == 'OURS':
            for nm in s['names']:
                v = nm.split('#')[0]
                if v.startswith('$') or v.startswith('tv') or v.startswith('T') and re.match(r'T-?\d', v) or v in done:
                    continue
                if v == 'this':
                    continue
                done.add(v)
                deck += [(k, t, note, s) for k, t, note in local_variants(text, m, bs, be, v)]
        else:
            vs = intro_variants(text, m, bs, be, s['lines'], n, iseen)
            n += len(vs)
            deck += [(k, t, note, s) for k, t, note in vs]
    # dedupe by text
    seen = set()
    out = []
    for k, t, note, s in deck:
        h = hashlib.md5(t.encode('latin-1', 'replace')).hexdigest()
        if h in seen or t == text:
            continue
        seen.add(h)
        out.append((k, t, note, s))
    return out


def key_of(unit, addr, text, pfx):
    path = '%s/v%s.cpp' % (SCR, pfx)
    open(path, 'w', encoding='latin-1').write(text)
    c, err = fe.compile_unit(unit, path, str(pfx))
    if c is None:
        return None
    r = fe.evaluate(c, text, addr)
    if 'error' in r:
        return None
    sym, lo, hi = fe.ident(text, addr)
    s = c.function(sym)
    sec = c.sections[s.section - 1]
    b = [i.mnemonic for i in fe.md.disasm(sec.data, 0) if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    a = [i.mnemonic for i in fe.md.disasm(fe.imgbytes(lo, hi), lo) if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    ca = collections.Counter(sdeck.toks(a))
    cb = collections.Counter(sdeck.toks(b))
    cnt = sum(abs(ca[k] - cb[k]) for k in set(ca) | set(cb))
    h = sum(1 for op in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if op[0] != 'equal')
    d = CL.diff(c, text, addr)
    named = sum(((d[0] - d[1]) + (d[1] - d[0])).values()) if d else 99
    I = [x for k, x, y in r['rows'] if x is not None]
    O = [y for k, x, y in r['rows'] if y is not None]
    fr = lambda L: FS.frame([(x[0], x[1].partition(' ')[0], x[1].partition(' ')[2], 0) for x in L])[0]
    fd = abs(fr(I) - fr(O))
    return (sdeck.ehdist(lo, c, sym), named, fd, cnt + h, count_onesided(r), r['diff'])


def run_deck(unit, addr, deck):
    res = {}

    def lane(k):
        for i in range(k, len(deck), JOBS):
            try:
                res[i] = key_of(unit, addr, deck[i][1], PB + k)
            except Exception as e:  # noqa
                res[i] = None
    with ThreadPoolExecutor(JOBS) as ex:
        list(ex.map(lane, range(JOBS)))
    return [res.get(i) for i in range(len(deck))]


def do_fn(unit, addr, show=None, write=None, list_only=False, quiet=False):
    src = R + '/' + unit
    text = open(src, encoding='latin-1').read()
    cs = census_unit(unit, [addr], PB)
    if not cs:
        print('no census for %s %08X' % (unit, addr))
        return None
    cen = cs[0]
    if not quiet:
        print_census(cs, verbose=True)
    deck = gen_variants(text, addr, cen)
    if list_only:
        for k, t, note, s in deck:
            print(k, note)
        return None
    if show:
        for k, t, note, s in deck:
            if k == show:
                for l in difflib.unified_diff(text.split('\n'), t.split('\n'), lineterm='', n=1):
                    print(l)
        return None
    if write:
        for k, t, note, s in deck:
            if k == write:
                open(src, 'w', encoding='latin-1').write(t)
                print('wrote', k)
        return None
    if not deck:
        return dict(unit=unit, addr='%08X' % addr, base=None, variants=[], census=cen)
    keys = run_deck(unit, addr, [(None, text)] + [(k, t) for k, t, n_, s in deck])
    base = keys[0]
    out = []
    for (k, t, note, s), kk in zip(deck, keys[1:]):
        out.append(dict(key=k, note=note, slot=s['slot'], side=s['side'], res=kk,
                        better=bool(kk and base and kk < base)))
    out.sort(key=lambda d: (d['res'] is None, d['res'] or ()))
    print('BASE %s %08X %s %s' % (unit, addr, cen['sym'][:40], base))
    for d in out[:25 if not quiet else 8]:
        if quiet and not d['better']:
            continue
        print('  %s %-5s %-44s %s %s' % ('WIN ' if d['better'] else '    ', d['note'], d['key'][:44], d['res'],
                                      '%s %s' % (d['side'], d['slot'])))
    return dict(unit=unit, addr='%08X' % addr, sym=cen['sym'], base=base, variants=out, census=cen)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cmd', choices=['census', 'fn', 'tree'])
    ap.add_argument('args', nargs='*')
    ap.add_argument('--from', dest='frm')
    ap.add_argument('--addr')
    ap.add_argument('--json')
    ap.add_argument('--out')
    ap.add_argument('--skip', default='')
    ap.add_argument('--only', default='')
    ap.add_argument('--max-rows', type=int)
    ap.add_argument('--show')
    ap.add_argument('--write')
    ap.add_argument('--list', action='store_true')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    skip = set(x.upper().replace('0X', '').zfill(8) for x in a.skip.split(',') if x)
    only = set(x.upper().replace('0X', '').zfill(8) for x in a.only.split(',') if x) or None
    if a.cmd == 'census':
        if a.frm:
            by = from_feall(a.frm, skip, only, a.max_rows)
            if a.args:
                by = {u: v for u, v in by.items() if any(x in u for x in a.args)}
        else:
            unit = a.args[0] if a.args[0].startswith(('game/', 'libs/')) else 'game/' + a.args[0]
            by = {unit: [int(x, 16) for x in a.addr.split(',')]}
        res = run_census(by)
        print_census(res, a.v)
        if a.json:
            json.dump(res, open(a.json, 'w'), indent=1)
    elif a.cmd == 'fn':
        unit = a.args[0] if a.args[0].startswith(('game/', 'libs/')) else 'game/' + a.args[0]
        do_fn(unit, int(a.args[1], 16), a.show, a.write, a.list)
    else:
        by = from_feall(a.frm, skip, only, a.max_rows)
        todo = sorted(((u, x) for u, xs in by.items() for x in xs))
        rows = {e['addr']: e['diff'] for e in json.load(open(a.frm)) if 'diff' in e}
        todo.sort(key=lambda ux: -rows.get('%08X' % ux[1], 0))
        allres = []
        if a.out and os.path.exists(a.out):
            allres = json.load(open(a.out))
        done = {d['addr'] for d in allres}
        for u, x in todo:
            if '%08X' % x in done:
                continue
            try:
                d = do_fn(u, x, quiet=True)
            except SystemExit:
                d = None
            except Exception as e:  # noqa
                print('ERR', u, '%08X' % x, e)
                d = None
            if d:
                d.pop('census', None)
                allres.append(d)
                if a.out:
                    json.dump(allres, open(a.out, 'w'), indent=1)
        wins = [(d, v) for d in allres for v in d['variants'] if v['better']]
        print('\nWINS %d over %d functions' % (len(wins), len({d['addr'] for d, v in wins})))
        for d, v in wins:
            print('%s %s %s base=%s %s %s' % (d['addr'], d['unit'], v['key'], d['base'], v['res'], v['note']))


if __name__ == '__main__':
    main()
