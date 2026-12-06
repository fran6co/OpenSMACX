#!/usr/bin/env python3
"""dslevers.py: deltasearch / step-2 deltas turned into source spellings (dl r1, 2026-12-06; README "dslevers.py").

deltasearch.py (and step2.py solve) name the allocation decision that must change as a per-piece delta: prio +-N,
drop, pass, apart i j, block R, unfix R, unnote / unown, serve / order / lift.  rrinv.py does the source side for
round-robin pick events; this does it for those deltas:

  dslevers.py deltas UNIT 0xADDR --trace T --corpus C [--ds DS.json | --deltas 'prio tmpfb6#ef -37; apart a#1 b#2']
        each delta mapped to its piece, the source name behind it (a local, global or a temporary), the focus lines
        (the blocks the delta's reading acts on: prio -> its referenced blocks and range ends, apart -> the overlap,
        block / unfix -> the range, drop -> the blocks carrying its benefit, pass / order -> its own references)
  dslevers.py levers UNIT 0xADDR --trace T --corpus C --out DIR [--src ALT.cpp] [--ds ..|--deltas ..] [--cap N]
        constructs on the focus lines, from the catalogue of landed recipes (LEARNINGS B.5, MATCHING_GUIDE 3.9):
          inline    a named single-definition local written out at its uses (a CSE temporary; base_terraform value)
          dename    a single-use local folded into its use (rotsearch)
          merge     a copy / alias / result local removed: `r = v;` -> v throughout (can_terraform result)
          split     one local's later role given its own local from a reassignment (goody_box roles)
          name / nameall / nameplain / namesub   a named intermediate (a new candidate; rotsearch, rrinv)
          narrow    a named intermediate's type: int <-> unsigned char / short / unsigned (editor_edit_veh)
          shift     definition kind `*= 2^k` <-> `<<= k`, `* 2^k` <-> `<< k` (air_power, enemy_strategy)
          move      a statement moved past up to 3 neighbours, comments skipped (diplomacy_check fight)
          cf        a code-identical control-flow split (cfsplit.py operators at an `if` on the line)
          pad       a code-free named local (`int dsl_pad = v;`, WORKAROUND(decl) count fact)
        one variant per construct in DIR, DIR/levers.json.
  dslevers.py screen UNIT 0xADDR --out DIR [--lanes 10-14] [--trace-top N] [--only v001,..]
        fe rows (FE_SLIM=0) for every variant; a traced compile for the N best by rows (or --only): the served
        pieces aligned with the base trace (deltasearch.align) and, per delta, whether the targeted decision moved
        (prio / worklist / register / conflict / exclusion as measured), the image targets agreeing before -> after,
        and how many other pieces changed register.
  dslevers.py combine DIR v004 v010 ...   several screened constructs together as a new variant
  dslevers.py greedy UNIT 0xADDR --out DIR [--lanes]   the best single per delta, combined best first while rows drop

Screens only: nothing here edits src/ or banks claims."""
import sys, os, re, json, argparse, collections, subprocess, pickle, difflib
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)))
sys.path.insert(0, os.path.dirname(H))
sys.path.insert(0, H)
if 'OPENSMACX_MAIN' not in os.environ:
    # the traced toolchains live under the main checkout's .opensmacx (a worktree has none)
    try:
        _g = subprocess.run(['git', 'rev-parse', '--git-common-dir'], capture_output=True, text=True, cwd=H).stdout.strip()
        os.environ['OPENSMACX_MAIN'] = os.path.dirname(os.path.abspath(os.path.join(H, _g)))
    except OSError:
        pass
import truth
import passmodel
import deltasearch as DS
import rrinv as RR
import rotsearch as RS

R = RR.R


# ------------------------------------------------------------------------------------------------ loading
def load(trace, corpus, addr):
    f = None
    for unit, ad, g in truth.corpus_iter(corpus, False):
        if ad == addr:
            f = g
            break
    if f is None:
        raise SystemExit('dslevers: 0x%X not in the corpus (exact, or not traced)' % addr)
    (unit, sym), tr = DS.load_fn(trace, f['sym'])
    F = passmodel.PFn(tr)
    off = DS.line_offset(f, tr)
    return unit, f, tr, F, off


def parse_deltas(F, text=None, ds=None):
    """-> [(kind, i, value)] on F's pieces. text: 'prio LABEL +-N; drop LABEL; apart LABEL LABEL; block LABEL REG;
    unfix LABEL REG; pass LABEL P; order LABEL; serve LABEL B; unown LABEL REG; unnote LABEL WHO'"""
    out = []
    items = []
    if ds:
        for d in json.load(open(ds))['deltas']:
            items.append((d['kind'], d['piece'], d.get('value')))
    for part in (text or '').split(';'):
        w = part.split()
        if not w:
            continue
        items.append((w[0], w[1], ' '.join(w[2:]) or None))
    for k, lab, v in items:
        i = F.lab2i.get(lab) if hasattr(F, 'lab2i') else None
        if i is None:
            i = next((n for n, s in enumerate(F.S) if s['label'] == lab), None)
        if i is None:
            print('  (delta %s %s: no served piece with that label; skipped)' % (k, lab))
            continue
        if k == 'apart':
            j = next((n for n, s in enumerate(F.S) if s['label'] == v), None)
            if j is None:
                print('  (apart %s %s: partner not served; skipped)' % (lab, v))
                continue
            v = j
        elif k == 'prio' and v is not None:
            v = int(str(v).split()[0])
        elif k == 'pass' and v is not None:
            v = int(str(v).split()[0].lstrip('->'))
        out.append((k, i, v))
    return out


def src_name(lab):
    """a piece label -> (kind, source name): _x#26 -> ('local', 'x'); ?Foo@@3HA#8f -> ('global', 'Foo');
    tmpXXX / symXXX / localXXX -> ('temp', None); const N -> ('const', N)"""
    nm = lab.split('#')[0]
    if nm.startswith('const'):
        return 'const', nm[6:]
    if nm.startswith('?'):
        return 'global', nm[1:].split('@')[0]
    if nm.startswith('_'):
        return 'local', nm[1:]
    return 'temp', None


def ref_lines(F, lab, q=None, off=0):
    out = set()
    for b in F.tr['blocks']:
        if q is not None and b['npass'] != q:
            continue
        for x in b['refs'].get(lab, ()):
            if len(x) > 3 and x[3] is not None and x[3] < 60000:
                out.add(x[3] + off)
    return out


def blines(bs, off):
    return {l + off for b in bs if b for l in b['lines'] if l < 60000}


def focus(F, kind, i, v, off):
    """(focus lines, own reference lines, reading) of one delta"""
    S = F.S
    lab = S[i]['label']
    q = F.q[i]
    own = ref_lines(F, lab, q, off) or ref_lines(F, lab, None, off)
    bl = [b for b in (F.passes.get(q, []) if q is not None else []) if b['num'] != 65535]
    if kind == 'prio':
        refd = [b for b in bl if lab in b['R']]
        rng = [b for b in bl if lab in b['R'] or lab in b['L']]
        ends = (rng[:1] + rng[-1:]) if rng else []
        fl = blines(refd + ends, off)
        reading = 'prio %+d: %s refs in %d blocks (lines %s), range %s' % (v, 'fewer' if v < 0 else 'more', len(refd),
                                                                           rng_txt(blines(refd, off)), rng_txt(blines(rng, off)))
    elif kind == 'apart':
        ov = sorted(F.mb[i] & F.mb[v])
        bs = [F.block_info(n) for n in ov]
        fl = blines(bs, off)
        o2 = ref_lines(F, S[v]['label'], F.q[v], off)
        # the ends of the overlap: the two pieces' own references next to it
        fl |= {l for l in own | o2 if fl and min(fl) - 6 <= l <= max(fl) + 6}
        reading = 'apart from %s over %d blocks (lines %s)' % (S[v]['label'], len(ov), rng_txt(blines(bs, off)))
    elif kind in ('block', 'unfix'):
        bs = [F.block_info(n) for n in sorted(DS.blocks_of(F, i))]
        fl = blines(bs, off)
        reading = '%s %s over its range (lines %s)' % (kind, v, rng_txt(fl))
    elif kind == 'drop':
        bs = [b for b in bl if lab in b.get('ben', {})]
        fl = blines(bs, off)
        reading = 'drop (benefit %d): uses on lines %s' % (S[i]['benefit'], rng_txt(fl))
    else:
        fl = set(own)
        reading = '%s %s: own references (lines %s)' % (kind, v, rng_txt(own))
    return fl, own, reading


def rng_txt(ls):
    ls = sorted(ls)
    if not ls:
        return '-'
    return '%d-%d' % (ls[0], ls[-1]) if ls[0] != ls[-1] else str(ls[0])


# ------------------------------------------------------------------------------------------------ catalogue
TYPE = r'(?:const\s+)?(?:unsigned\s+(?:int|char|short)|signed\s+char|int|short|char|BOOL|uint8_t|uint16_t|uint32_t|int8_t|int16_t|int32_t|unsigned|bool|[A-Z]\w*\s*\*|char\s*\*)'
DECLX = re.compile(r'^(\s*)(%s)\s+(\w+)\s*=\s*(.+?);\s*(//.*)?$' % TYPE)
DECL0 = re.compile(r'^(\s*)(%s)\s+(\w+)\s*;\s*(//.*)?$' % TYPE)
ASSIGN = re.compile(r'^(\s*)(\w+)\s*=\s*(?!=)(.+?);\s*(//.*)?$')


def code(l):
    return re.sub(r'//.*$', '', l)


def sub_code(rx, rep, line):
    """rename in the code part of a line only (comments keep their words)"""
    c = code(line)
    return rx.sub(rep, c) + line[len(c):]


def block_end(L, i, hi):
    """index of the line closing the brace block that contains line i (or hi)"""
    d = 0
    for k in range(i, hi):
        c = code(L[k])
        for ch in c:
            if ch == '{':
                d += 1
            elif ch == '}':
                d -= 1
                if d < 0:
                    return k
    return hi


def block_start(L, i, lo):
    d = 0
    for k in range(i, lo - 1, -1):
        c = code(L[k])
        for ch in reversed(c):
            if ch == '}':
                d += 1
            elif ch == '{':
                d -= 1
                if d < 0:
                    return k
    return lo


def writes(name, t):
    return re.search(r'(?<![\w.>])%s\s*(=(?!=)|\+\+|--|[-+*/|&^%%]=|<<=|>>=)|(\+\+|--)\s*%s\b|&\s*%s\b(?!\s*[&)])' % ((re.escape(name),) * 3), code(t))


def reads(name, t):
    return re.search(r'(?<![\w.>])%s\b' % re.escape(name), code(t))


def gen_inline(L, i, span):
    """`T v = E;` at i, v never written again in the function: every use of v in its block -> (E) (a named local
    whose value the back end then shares as a CSE temporary: base_terraform's fungus `value`, BACKEND 107.11)"""
    m = DECLX.match(L[i])
    if not m:
        return
    v, E = m.group(3), m.group(4).strip()
    if '(' in E and re.search(r'\w\s*\(', E) and not re.match(r'^\(?\s*\w+\s*\)?$', E):
        calls = True
    else:
        calls = False
    end = block_end(L, i + 1, span[1])
    uses = [k for k in range(i + 1, end) if reads(v, L[k])]
    if not uses or any(writes(v, L[k]) for k in range(i + 1, end)):
        return
    if calls and len(uses) > 1:
        return   # a call duplicated changes the call multiset
    # E's operands unchanged between the definition and the last use
    ids = set(re.findall(r'(?<![\w.>])([A-Za-z_]\w*)\b', E)) - {'sizeof', 'int', 'char', 'unsigned'}
    if any(writes(x, L[k]) for k in range(i + 1, uses[-1]) for x in ids):
        return
    ex = '(%s)' % E if re.search(r'[-+*/|&<>?^%]', E) else E
    out = L[:i] + L[i + 1:]
    for k in uses:
        out[k - 1] = re.sub(r'(?<![\w.>])%s\b' % re.escape(v), lambda _: ex, out[k - 1])
    yield 'inline L%d `%s` at %d use%s' % (i + 1, v, len(uses), '' if len(uses) == 1 else 's'), out


def local_decl(L, v, span):
    """(line index, type) of v's declaration in the function"""
    for k in range(span[0], span[1]):
        m = DECLX.match(L[k]) or DECL0.match(L[k])
        if m and m.group(3) == v:
            return k, m.group(2)
        mm = re.search(r'\bfor\s*\(\s*(%s)\s+(\w+)\s*=' % TYPE, code(L[k]))
        if mm and mm.group(2) == v:
            return k, mm.group(1)
    return None


def gen_merge(L, i, span):
    """`r = v;` or `T r = v;` at i, r and v locals: r removed, v used in its place (a copy / alias / result local:
    can_terraform's `result = order`, BACKEND 107.21).  Also drops a now-empty `else { }`."""
    c = code(L[i])
    m = ASSIGN.match(c) or DECLX.match(c)
    if not m:
        return
    if m.re is ASSIGN:
        r, src = m.group(2), m.group(3).strip()
    else:
        r, src = m.group(3), m.group(4).strip()
    if not re.fullmatch(r'[A-Za-z_]\w*', src) or src == r:
        return
    dr, dv = local_decl(L, r, span), local_decl(L, src, span)
    if dr is None or dv is None:
        return
    out = list(L)
    rx = re.compile(r'(?<![\w.>])%s\b' % re.escape(r))
    for k in range(span[0], span[1]):
        if k == i:
            continue
        out[k] = sub_code(rx, src, out[k])
    out[i] = None
    k0 = dr[0]
    if k0 != i:
        dm = DECL0.match(out[k0])
        if dm and dm.group(3) == src:
            out[k0] = None   # `T r;` -> `T v;`: v is declared already
        else:
            dx = DECLX.match(out[k0])
            if dx and dx.group(3) == src:
                out[k0] = '%s%s = %s;' % (dx.group(1), src, dx.group(4))
    out = [x for x in out if x is not None]
    out = drop_empty_else(out)
    yield 'merge L%d `%s` into `%s`' % (i + 1, r, src), out


def drop_empty_else(L):
    out = []
    k = 0
    while k < len(L):
        if re.match(r'^\s*\}\s*else\s*\{\s*$', L[k]) and k + 1 < len(L) and re.match(r'^\s*\}\s*$', L[k + 1]):
            out.append(re.sub(r'else\s*\{\s*$', '', L[k]).rstrip())
            k += 2
            continue
        out.append(L[k])
        k += 1
    return out


def gen_split(L, i, span):
    """`v = E;` at i (a reassignment of a local declared earlier): v's role from here to the next write of v in the
    enclosing block becomes a new local `T v_2 = E;` (one long-lived variable split in two webs: goody_box,
    base_terraform altitude/temperature/elevation, draw_production column)"""
    c = code(L[i])
    m = ASSIGN.match(c)
    if not m:
        return
    v = m.group(2)
    d = local_decl(L, v, span)
    if d is None or d[0] >= i:
        return
    ty = d[1].replace('const ', '')
    if re.search(r'(?<![\w.>])%s\b' % re.escape(v), m.group(3)):
        return   # v = f(v): not a new role
    end = block_end(L, i + 1, span[1])
    stop = end
    for k in range(i + 1, end):
        if writes(v, L[k]) and ASSIGN.match(code(L[k])) and not reads(v, ASSIGN.match(code(L[k])).group(3)):
            stop = k
            break
        if writes(v, L[k]) and not ASSIGN.match(code(L[k])):
            return   # v += .. inside the role: keep it simple
    # v must not be read after the block before its next plain write, nor inside a loop that carries it back
    for k in range(end, span[1]):
        if reads(v, L[k]):
            mm = ASSIGN.match(code(L[k]))
            if mm and mm.group(2) == v and not reads(v, mm.group(3)):
                break
            if stop == end:
                return
            break
    bs = block_start(L, i, span[0])
    if re.search(r'\b(for|while|do)\b', code(L[bs])) and any(reads(v, L[k]) for k in range(bs + 1, i)):
        return   # loop-carried
    nv = v + '_2'
    if any(re.search(r'\b%s\b' % nv, l) for l in L[span[0]:span[1]]):
        return
    out = list(L)
    out[i] = '%s%s %s = %s;' % (m.group(1), ty, nv, m.group(3).strip())
    rx = re.compile(r'(?<![\w.>])%s\b' % re.escape(v))
    for k in range(i + 1, stop):
        out[k] = sub_code(rx, nv, out[k])
    yield 'split L%d `%s` -> `%s` to L%d' % (i + 1, v, nv, stop + 1), out


NARROW = ['unsigned char', 'short', 'unsigned', 'int', 'uint8_t']


def gen_narrow(L, i, span):
    m = DECLX.match(L[i])
    if not m:
        return
    ty = m.group(2)
    base = ty.replace('const ', '').strip()
    if '*' in base or base in ('BOOL', 'bool'):
        return
    if base in ('int', 'unsigned', 'unsigned int') and not re.search(r'&|>>|%', m.group(4)):
        return   # a narrow intermediate is a masked / shifted value (editor_edit_veh); a full-range int stays
    for t in NARROW:
        if t == base:
            continue
        new = L[i].replace(ty, ('const ' if ty.startswith('const ') else '') + t, 1)
        yield 'narrow L%d `%s` %s -> %s' % (i + 1, m.group(3), base, t), L[:i] + [new] + L[i + 1:]


def gen_shift(L, i, span):
    c = code(L[i])
    rest = L[i][len(c):]
    for mm in re.finditer(r'\*=\s*(\d+)\b', c):
        n = int(mm.group(1))
        if n >= 2 and n & (n - 1) == 0:
            new = c[:mm.start()] + '<<= %d' % (n.bit_length() - 1) + c[mm.end():]
            yield 'shift L%d `*= %d` -> `<<=`' % (i + 1, n), L[:i] + [new + rest] + L[i + 1:]
    for mm in re.finditer(r'<<=\s*(\d+)\b', c):
        new = c[:mm.start()] + '*= %d' % (1 << int(mm.group(1))) + c[mm.end():]
        yield 'shift L%d `<<= %s` -> `*=`' % (i + 1, mm.group(1)), L[:i] + [new + rest] + L[i + 1:]
    for mm in re.finditer(r'(?<![*<])\*\s*(\d+)\b(?!\s*=)', c):
        n = int(mm.group(1))
        if n >= 2 and n & (n - 1) == 0:
            new = c[:mm.start()] + '<< %d' % (n.bit_length() - 1) + c[mm.end():]
            # `a + b << k` binds differently: only when the left operand is atomic
            left = c[:mm.start()].rstrip()
            if re.search(r'[\w\])]$', left) and not re.search(r'[-+]\s*[\w.\[\]>]+$', left):
                yield 'shift L%d `* %d` -> `<<`' % (i + 1, n), L[:i] + [new + rest] + L[i + 1:]
    for mm in re.finditer(r'<<\s*(\d+)\b(?!=)', c):
        new = c[:mm.start()] + '* %d' % (1 << int(mm.group(1))) + c[mm.end():]
        yield 'shift L%d `<< %s` -> `*`' % (i + 1, mm.group(1)), L[:i] + [new + rest] + L[i + 1:]


STMT = re.compile(r'^(\s*)[^{}]*;\s*(//.*)?$')


def gen_move(L, i, span, reach=3):
    """a one-line statement moved up or down past up to `reach` one-line statements of the same indent (comment and
    blank lines carried past), when neither writes what the other reads (textual): diplomacy_check's fight read after
    the zero-store chain (8a69820782)"""
    if not STMT.match(L[i]) or re.match(r'\s*(if|for|while|return|case|break|continue|else|do|switch)\b', code(L[i])):
        return
    ind = STMT.match(L[i]).group(1)
    me = set(re.findall(r'[A-Za-z_]\w*', code(L[i])))
    lhs = set(re.findall(r'[A-Za-z_]\w*', code(L[i]).split('=')[0])) if '=' in code(L[i]) else me
    for d in (-1, +1):
        k = i
        n = 0
        while n < reach:
            k += d
            if not (span[0] <= k < span[1]):
                break
            if not code(L[k]).strip():
                continue   # comment / blank: carried past
            mk = STMT.match(L[k])
            if not mk or mk.group(1) != ind or re.match(r'\s*(return|case|break|continue|goto)\b', code(L[k])):
                break
            other = set(re.findall(r'[A-Za-z_]\w*', code(L[k])))
            olhs = set(re.findall(r'[A-Za-z_]\w*', code(L[k]).split('=')[0])) if '=' in code(L[k]) else other
            if (lhs & other) or (olhs & me):
                # a declaration's own type names are not values
                if (lhs & other) - {'int', 'unsigned', 'char', 'short', 'const'} or (olhs & me) - {'int', 'unsigned', 'char', 'short', 'const'}:
                    break
            n += 1
            out = list(L)
            line = out.pop(i)
            out.insert(k if d < 0 else k, line)
            yield 'move L%d %s%d `%s`' % (i + 1, '+' if d > 0 else '-', n, L[i].strip()[:50]), out


def gen_cf(L, i, span):
    import cfsplit as CF
    t = '\n'.join(L)
    lo = sum(len(x) + 1 for x in L[:i])
    hi = lo + len(L[i])
    for s, e, rep, kind in CF.sites(t, lo, hi, None):
        if not (lo <= s <= hi):
            continue
        yield 'cf %s L%d' % (kind, i + 1), (t[:s] + rep + t[e:]).split('\n')


def gen_pad(L, i, span, names=()):
    """a code-free named local after the statement at i: `int dsl_pad = v;` (n_b +1 in the block; the WORKAROUND(decl)
    count facts of social_ai / tour / diplomacy_check)"""
    if not STMT.match(L[i]) or re.match(r'\s*(return|break|continue|goto|case)\b', code(L[i])):
        return
    ind = STMT.match(L[i]).group(1)
    for v in names:
        if v and reads(v, L[i]) and local_decl(L, v, span):
            yield 'pad L%d `%s`' % (i + 1, v), L[:i + 1] + ['%sint dsl_pad = %s; // WORKAROUND(decl): dslevers pad' % (ind, v)] + L[i + 1:]


def gen_unpad(L, i, span):
    """a one-line statement under a WORKAROUND(decl) comment (or a dsl pad) removed with its comment: a stand-in
    count fact retired (can_terraform's has_farm redefinition, 7ea24201ef)"""
    if not STMT.match(L[i]):
        return
    k = i
    while k > span[0] and L[k - 1].strip().startswith('//'):
        k -= 1
    blk = '\n'.join(L[k:i + 1])
    if 'WORKAROUND(decl)' not in blk:
        return
    yield 'unpad L%d `%s`' % (i + 1, L[i].strip()[:50]), L[:k] + L[i + 1:]


def gen_hoist(L, i, span):
    """`for (int v = ..` at i -> one function-scope `int v;` shared by every loop that declares v (later loops reuse the
    first loop's index: proposal_menu, SocialWin::init), or the reverse: a `for (v = ..` of a function-scope v gets its
    own `for (int v = ..`"""
    c = code(L[i])
    m = re.search(r'\bfor\s*\(\s*int\s+(\w+)\s*=', c)
    if m:
        v = m.group(1)
        body = next((k for k in range(span[0], span[1]) if code(L[k]).rstrip().endswith('{')), None)
        if body is None or local_decl(L, v, (span[0], i)) and not re.search(r'\bfor\b', code(L[local_decl(L, v, (span[0], i))[0]])):
            return
        out = list(L)
        for k in range(span[0], span[1]):
            out[k] = re.sub(r'\bfor\s*\(\s*int\s+%s\s*=' % re.escape(v), 'for (%s =' % v, out[k])
        out.insert(body + 1, '    int %s;' % v)
        yield 'hoist L%d `%s` (function scope, every loop)' % (i + 1, v), out
        return
    m = re.search(r'\bfor\s*\(\s*(\w+)\s*=', c)
    if m and local_decl(L, m.group(1), span):
        v = m.group(1)
        yield 'own L%d `%s` (loop-scoped)' % (i + 1, v), L[:i] + [L[i].replace(m.group(0), 'for (int %s =' % v, 1)] + L[i + 1:]


IDX = re.compile(r'(?<![\w.>])([A-Za-z_]\w*(?:(?:\.|->)\w+)*\[[^\[\]]+\](?:(?:\.|->)\w+(?:\[[^\[\]]+\])?)*)')


def gen_nameidx(L, i, span):
    """an indexed read (`RadiusOffsetX[i]`, `Bases[id].x`) on a one-line statement named in a local just before it
    (a new candidate; the index's temporary loses references in the block)"""
    c = code(L[i])
    if not STMT.match(L[i]) and not re.match(r'\s*if\s*\(', c):
        return
    if re.match(r'\s*(return|case|for|while|else|\})\b', c):
        return
    ind = re.match(r'\s*', L[i]).group(0)
    eq = re.search(r'(?<![=!<>+\-*/|&^])=(?!=)', c)
    start = eq.end() if eq else 0
    seen = set()
    for m in IDX.finditer(c, start):
        e = m.group(1)
        if e in seen:
            continue
        seen.add(e)
        ty = RR.member_type(e.split('[')[0]) if '.' not in e and '->' not in e else RR.member_type(e)
        ty = 'int' if ty.endswith('[]') or '*' in ty else ty
        new = c[:m.start(1)] + 'dsl_idx' + c[m.end(1):] + L[i][len(c):]
        yield 'nameidx L%d `%s` (%s)' % (i + 1, e, ty), L[:i] + ['%s%s dsl_idx = %s;' % (ind, ty, e)] + [new] + L[i + 1:]


def g_rs(fn):
    def g(L, i, span):
        for lab, o in fn(L, i):
            yield lab, o
    return g


GENS = [
    ('inline', gen_inline), ('dename', lambda L, i, s: ((lab, o) for lab, o in RS.gen_dename(L, i, 0))),
    ('merge', gen_merge), ('split', gen_split), ('narrow', gen_narrow), ('shift', gen_shift), ('move', gen_move),
    ('cf', gen_cf), ('unpad', gen_unpad), ('nameidx', gen_nameidx), ('hoist', gen_hoist), ('name', g_rs(lambda L, i: RS.gen_name(L, i, 'dsl_value'))),
    ('nameall', g_rs(lambda L, i: RS.gen_nameall(L, i, 'dsl_all'))),
    ('nameplain', g_rs(lambda L, i: RR.gen_nameplain(L, i, 'dsl_plain'))),
    ('namesub', g_rs(lambda L, i: RR.gen_namesub(L, i, 'dsl_sub'))),
]

# which constructs a delta kind asks for first (all are generated; this orders them and the cap)
PREF = {
    'prio-': ['inline', 'unpad', 'hoist', 'dename', 'merge', 'split', 'move', 'cf', 'shift', 'narrow', 'pad', 'name', 'nameidx', 'namesub', 'nameplain', 'nameall'],
    'prio+': ['hoist', 'unpad', 'name', 'nameidx', 'namesub', 'nameplain', 'nameall', 'narrow', 'pad', 'shift', 'split', 'move', 'cf', 'inline', 'dename', 'merge'],
    'apart': ['hoist', 'unpad', 'split', 'move', 'inline', 'merge', 'cf', 'dename', 'name', 'nameidx', 'namesub', 'narrow', 'pad', 'shift', 'nameplain', 'nameall'],
    'block': ['hoist', 'unpad', 'name', 'nameidx', 'namesub', 'nameplain', 'narrow', 'split', 'move', 'pad', 'nameall', 'cf', 'inline', 'dename', 'merge', 'shift'],
    'drop': ['inline', 'unpad', 'hoist', 'dename', 'merge', 'move', 'cf', 'split', 'shift', 'narrow', 'name', 'nameidx', 'namesub', 'pad', 'nameplain', 'nameall'],
}


def kind_key(kind, v):
    if kind == 'prio':
        return 'prio-' if v < 0 else 'prio+'
    if kind in ('apart',):
        return 'apart'
    if kind in ('block', 'unfix'):
        return 'block'
    if kind == 'drop':
        return 'drop'
    return 'apart'


def constructs(L, i, span, gids=None, names=()):
    for gid, g in GENS:
        if gids and gid not in gids:
            continue
        try:
            for lab, o in g(L, i, span):
                yield gid, lab, o
        except (IndexError, ValueError, re.error):
            continue
    if not gids or 'pad' in gids:
        for lab, o in gen_pad(L, i, span, names):
            yield 'pad', lab, o


def strip_l(lab):
    return re.sub(r'\bL\d+\b', 'L', re.sub(r'to L\d+', 'to L', lab))


def replay(gid, label, text, i, span, names=()):
    for g, lab, o in constructs(text, i, span, [gid], names):
        if strip_l(lab) == strip_l(label):
            return o
    return None


# ------------------------------------------------------------------------------------------------ commands
def setup(a):
    addr = int(a.addr, 16)
    unit, f, tr, F, off = load(a.trace, a.corpus, addr)
    D = parse_deltas(F, a.deltas, a.ds)
    if not D:
        raise SystemExit('dslevers: no deltas (give --ds or --deltas)')
    path = a.src or (R + '/' + unit)
    L = open(path, encoding='latin-1').read().split('\n')
    span = RR.fn_span(L, addr)
    return addr, unit, f, tr, F, off, D, path, L, (span[0] - 1, span[1])


def describe(F, D, off, L, span):
    rows = []
    for k, i, v in D:
        s = F.S[i]
        fl, own, reading = focus(F, k, i, v, off)
        fl = {l for l in fl if span[0] < l <= span[1]}
        own = {l for l in own if span[0] < l <= span[1]}
        sk, nm = src_name(s['label'])
        names = [nm] if sk in ('local', 'global') and nm else []
        if k == 'apart':
            sk2, nm2 = src_name(F.S[v]['label'])
            if sk2 in ('local', 'global') and nm2:
                names.append(nm2)
        # names of the locals referenced on the piece's own lines (a temporary's operands)
        if sk == 'temp':
            for l in sorted(own)[:6]:
                for x in re.findall(r'(?<![\w.>])([a-z_]\w*)\b', code(L[l - 1])):
                    if x not in names and local_decl(L, x, span):
                        names.append(x)
        rows.append(dict(kind=k, i=i, value=(F.S[v]['label'] if k == 'apart' else v), label=s['label'], src=sk, names=names,
                         reg=s['reg'], npass=s['npass'], prio=s['prio'], focus=sorted(fl), own=sorted(own), reading=reading))
    return rows


def show(rows, L):
    for r in rows:
        print('DELTA %s %s %s  (%s %s; ours %s, worklist %d, prio %d)' % (r['kind'], r['label'], r['value'], r['src'],
                                                                           ','.join(r['names']) or '-', r['reg'], r['npass'], r['prio']))
        print('    %s' % r['reading'])
        print('    own lines %s; focus %d lines %s' % (rng_txt(r['own']), len(r['focus']), rng_txt(r['focus'])))
        for l in r['own'][:6]:
            print('      L%d  %s' % (l, L[l - 1].strip()[:100]))


def cmd_deltas(a):
    addr, unit, f, tr, F, off, D, path, L, span = setup(a)
    print('%s 0x%08X %s: fe rows %s, line offset %d' % (unit, addr, f['sym'][:60], f['diff'], off))
    show(describe(F, D, off, L, span), L)


def cmd_levers(a):
    addr, unit, f, tr, F, off, D, path, L, span = setup(a)
    os.makedirs(a.out, exist_ok=True)
    rows = describe(F, D, off, L, span)
    show(rows, L)
    out, seen = [], {hash('\n'.join(L))}
    for di, r in enumerate(rows):
        pref = PREF[kind_key(r['kind'], r['value'] if r['kind'] == 'prio' else 0)]
        # own reference lines first (they carry the piece), then the rest of the focus, nearest the own lines first
        own = r['own']
        rest = [l for l in r['focus'] if l not in own]
        if own:
            rest.sort(key=lambda l: min(abs(l - o) for o in own))
        if a.radius and own:
            rest += [l for o in own for l in range(o - a.radius, o + a.radius + 1)
                     if span[0] < l <= span[1] and l not in own and l not in rest]
        lines = (own + rest)[:a.lines]
        got = []
        for ln in lines:
            for gid, lab, o in constructs(L, ln - 1, span, None, r['names']):
                got.append((pref.index(gid) if gid in pref else 99, ln, gid, lab, o))
        got.sort(key=lambda t: (t[0], lines.index(t[1])))
        n = 0
        for rank, ln, gid, lab, o in got:
            h = hash('\n'.join(o))
            if h in seen:
                continue
            seen.add(h)
            out.append(dict(delta=di, dkind=r['kind'], dlabel=r['label'], gid=gid, construct=lab, line=ln, src=o))
            n += 1
            if n >= a.cap:
                break
    if a.wide:
        # function-wide structural constructs, off the focus: a copy / result local or a stand-in elsewhere in the
        # function changes the live-through candidates of the piece's blocks (can_terraform's `result`: the delta
        # is `unfix _crop eax` at L2310-2318, the landed fix merges `result = order` at L2361-2387). Tagged to the
        # first delta; the screen's per-delta columns say which delta each one moves.
        for ln in range(span[0] + 1, span[1] + 1):
            for gid, lab, o in constructs(L, ln - 1, span, a.wide.split(','), ()):
                h = hash('\n'.join(o))
                if h in seen:
                    continue
                seen.add(h)
                out.append(dict(delta=0, dkind='wide', dlabel=rows[0]['label'], gid=gid, construct=lab, line=ln, src=o))
    meta = []
    for n, v in enumerate(out):
        p = '%s/v%03d.cpp' % (a.out, n)
        open(p, 'w', encoding='latin-1').write('\n'.join(v.pop('src')))
        v['path'] = p
        meta.append(v)
    base = '%s/base.cpp' % a.out
    open(base, 'w', encoding='latin-1').write('\n'.join(L))
    json.dump(dict(unit=unit, addr=addr, sym=f['sym'], rows=f['diff'], base=base, trace=os.path.abspath(a.trace),
                   corpus=os.path.abspath(a.corpus), off=off, deltas=rows, variants=meta), open(a.out + '/levers.json', 'w'), indent=1, default=str)
    print('%d variants in %s' % (len(meta), a.out))
    c = collections.Counter((v['delta'], v['gid']) for v in meta)
    for di, r in enumerate(rows):
        print('  delta %d %s %s: %s' % (di, r['kind'], r['label'], ', '.join('%s %d' % (g, n) for (d, g), n in sorted(c.items()) if d == di)))


# ------------------------------------------------------------------------------------------------ screen
def measure(J, FA, tgt, path, lane, out):
    """traced compile of a variant -> per-delta measured movement and the image-target agreement"""
    T = RR.traced(J['unit'], path, lane, out)
    sym = J['sym']
    if not T or sym not in T:
        return None
    FB = passmodel.PFn(T[sym])
    lm = DS.line_map(J['base'], path)
    m = DS.align(FA.S, FB.S, lm)
    res = []
    for r in J['deltas']:
        i, k, v = r['i'], r['kind'], r['value']
        j = m.get(i)
        if j is None:
            # no aligned piece: the variable / temporary is gone (an inlined or merged local) or renumbered
            res.append(dict(kind=k, label=r['label'], moved=None, note='piece gone (not aligned)'))
            continue
        a, b = FA.S[i], FB.S[j]
        d = dict(kind=k, label=r['label'], dprio=b['prio'] - a['prio'], npass=(a['npass'], b['npass']), reg=(a['reg'], b['reg']),
                 benefit=(a['benefit'], b['benefit']))
        if k == 'prio':
            d['moved'] = (d['dprio'] < 0) == (v < 0) and d['dprio'] != 0
        elif k == 'apart':
            iv = next((n for n, s in enumerate(FA.S) if s['label'] == v), None)
            jv = m.get(iv)
            d['moved'] = jv is None or (jv not in FB.conf[j] and iv in FA.conf[i])
        elif k == 'block':
            d['moved'] = b['reg'] != a['reg'] and b['reg'] != v
        elif k == 'unfix':
            d['moved'] = FB.base[j] is not None and v in FB.base[j]
        elif k == 'drop':
            d['moved'] = b['reg'] is None and a['reg'] is not None
        elif k == 'pass':
            d['moved'] = b['npass'] != a['npass']
        else:
            d['moved'] = b['reg'] != a['reg']
        res.append(d)
    agree0 = sum(1 for i, r in tgt.items() if FA.S[i]['reg'] == r)
    agree = sum(1 for i, r in tgt.items() if m.get(i) is not None and FB.S[m[i]]['reg'] == r)
    changed = sum(1 for i, j in m.items() if FA.S[i]['reg'] != FB.S[j]['reg'])
    return dict(deltas=res, agree=(agree0, agree, len(tgt)), changed=changed, aligned=(len(m), len(FA.S), len(FB.S)))


def cmd_screen(a):
    J = json.load(open(a.out + '/levers.json'))
    unit, addr = J['unit'], J['addr']
    lo, hi = map(int, a.lanes.split('-'))
    import queue
    Q = queue.Queue()
    for l in range(lo, hi + 1):
        Q.put(l)
    todo = [v for v in J['variants'] if not a.only or os.path.basename(v['path'])[:-4] in a.only.split(',')]
    old = {}
    if os.path.exists(a.out + '/screen.json'):
        old = {r['variant']: r for r in json.load(open(a.out + '/screen.json'))}

    def rows_of(v):
        if v['path'] in old and old[v['path']].get('rows') is not None and not a.only:
            return v, old[v['path']]['rows']
        l = Q.get()
        try:
            return v, RR.fe_rows(unit, addr, v['path'], l)
        finally:
            Q.put(l)
    with ThreadPoolExecutor(hi - lo + 1) as ex:
        RS_ = list(ex.map(rows_of, todo))
    RS_.sort(key=lambda t: (t[1] if t[1] is not None else 1 << 20))
    meas = {}
    ntr = len(RS_) if a.only else a.trace_top
    if ntr:
        f = None
        for u, ad, g in truth.corpus_iter(J['corpus'], False):
            if ad == addr:
                f = g
        (u_, s_), tr = DS.load_fn(J['trace'], J['sym'])
        FA = passmodel.PFn(tr)
        tt = __import__('inverse').targets(f, tr) if f else None
        tgt = {i: r for i, r in (tt[0] if tt else {}).items() if r and FA.S[i]['reg']}
        pick = [v for v, r in RS_ if r is not None][:ntr]

        def one(v):
            l = Q.get()
            try:
                return v['path'], measure(J, FA, tgt, v['path'], l, a.out + '/tr_' + os.path.basename(v['path'])[:-4])
            finally:
                Q.put(l)
        with ThreadPoolExecutor(hi - lo + 1) as ex:
            meas = dict(ex.map(one, pick))
    print('%08X %s base rows %s' % (addr, J['sym'][:60], J['rows']))
    res = []
    for v, rows in RS_:
        md = meas.get(v['path']) or (old.get(v['path'], {}).get('measured'))
        txt = ''
        if md:
            mv = md['deltas'][v['delta']] if v['delta'] < len(md['deltas']) else {}
            txt = 'targets %d->%d/%d, %d regs moved; delta%d %s %s' % (md['agree'][0], md['agree'][1], md['agree'][2], md['changed'], v['delta'],
                                                                     'MOVED' if mv.get('moved') else 'not moved',
                                                                     ('dprio %+d reg %s->%s wl %s->%s' % (mv['dprio'], mv['reg'][0], mv['reg'][1], mv['npass'][0], mv['npass'][1])) if 'dprio' in mv else mv.get('note', ''))
            others = [x for n, x in enumerate(md['deltas']) if n != v['delta'] and x.get('moved')]
            if others:
                txt += '; also moved: ' + ', '.join('%s %s' % (x['kind'], x['label']) for x in others)
        print('  %-5s rows %-5s [d%d %s %s] %-60s %s' % (os.path.basename(v['path'])[:-4], rows, v['delta'], v['dkind'], v['dlabel'][:14],
                                                       v['construct'][:60], txt))
        res.append(dict(variant=v['path'], rows=rows, measured=md, delta=v['delta'], gid=v['gid'], construct=v['construct'], line=v['line']))
    old.update({r['variant']: r for r in res})
    json.dump(sorted(old.values(), key=lambda r: r['variant']), open(a.out + '/screen.json', 'w'), indent=1, default=str)


def cmd_combine(a):
    J = json.load(open(a.out + '/levers.json'))
    V = {os.path.basename(v['path'])[:-4]: v for v in J['variants']}
    base = open(J['base'], encoding='latin-1').read().split('\n')
    first = V[a.names[0]]
    if first['gid'] == 'combo':
        raise SystemExit('combine: name single constructs')
    text = open(first['path'], encoding='latin-1').read().split('\n')
    lab = [first['construct']]
    names = sorted({n for r in J['deltas'] for n in r['names']})
    for nm in a.names[1:]:
        v = V[nm]
        sm = difflib.SequenceMatcher(None, base, text, autojunk=False)
        mp = {}
        for op, i1, i2, j1, j2 in sm.get_opcodes():
            if op == 'equal':
                for k in range(i2 - i1):
                    mp[i1 + k] = j1 + k
        i = mp.get(v['line'] - 1)
        sp = RR.fn_span(text, J['addr'])
        o = replay(v['gid'], v['construct'], text, i, (sp[0] - 1, sp[1]), names) if i is not None else None
        if o is None:
            raise SystemExit('%s does not replay on the combination' % nm)
        text = o
        lab.append(v['construct'])
    n = len(J['variants'])
    p = '%s/v%03d.cpp' % (a.out, n)
    open(p, 'w', encoding='latin-1').write('\n'.join(text))
    J['variants'].append(dict(delta=first['delta'], dkind='combo', dlabel=first['dlabel'], gid='combo', construct=' & '.join(lab),
                              line=first['line'], parts=a.names, path=p))
    json.dump(J, open(a.out + '/levers.json', 'w'), indent=1, default=str)
    print(p)


def cmd_greedy(a):
    J = json.load(open(a.out + '/levers.json'))
    S = json.load(open(a.out + '/screen.json'))
    base = J['rows']
    by = {}
    for r in S:
        if r.get('rows') is None or r.get('gid') == 'combo' or r['rows'] >= base:
            continue
        by.setdefault(r['delta'], []).append(r)
    picks = sorted((x for v in by.values() for x in sorted(v, key=lambda r: r['rows'])[:a.per_delta]), key=lambda r: r['rows'])
    if not picks:
        print('no single construct improves on %d rows' % base)
        return
    me = [sys.executable, os.path.abspath(__file__)]
    name = lambda r: os.path.basename(r['variant'])[:-4]
    cur, cur_rows = [name(picks[0])], picks[0]['rows']
    print('start %s %d rows (%s)' % (cur[0], cur_rows, picks[0]['construct'][:70]))
    for r in picks[1:]:
        trial = cur + [name(r)]
        o = subprocess.run(me + ['combine', a.out] + trial, capture_output=True, text=True)
        if o.returncode:
            print('  skip %s: %s' % (name(r), (o.stderr or o.stdout).strip().splitlines()[-1:]))
            continue
        vn = os.path.basename(o.stdout.strip().splitlines()[-1])[:-4]
        subprocess.run(me + ['screen', J['unit'], '0x%08X' % J['addr'], '--out', a.out, '--lanes', a.lanes, '--only', vn, '--trace-top', '0'],
                       capture_output=True, text=True)
        rr = next((x for x in json.load(open(a.out + '/screen.json')) if name(x) == vn), None)
        rows = rr['rows'] if rr else None
        keep = rows is not None and rows < cur_rows
        print('  %s + %s -> %s rows%s' % ('+'.join(cur), name(r), rows, '  KEEP' if keep else ''))
        if keep:
            cur, cur_rows = trial, rows
    print('best: %s, %d rows (base %d)' % (' + '.join(cur), cur_rows, base))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    for nm in ('deltas', 'levers'):
        p = sub.add_parser(nm)
        p.add_argument('unit')
        p.add_argument('addr')
        p.add_argument('--trace', required=True)
        p.add_argument('--corpus', required=True)
        p.add_argument('--ds', help='a deltasearch --json result (census fn/<addr>/ds.json)')
        p.add_argument('--deltas', help="deltas by hand: 'prio tmpfb6#ef -37; apart a#1 b#2; block t#3 edi'")
        p.add_argument('--src', help='the source the trace was made from (default: the unit)')
        if nm == 'levers':
            p.add_argument('--out', required=True)
            p.add_argument('--cap', type=int, default=60, help='constructs per delta')
            p.add_argument('--lines', type=int, default=40, help='focus lines per delta (own references first)')
            p.add_argument('--radius', type=int, default=0, help='also lines within N of the own references')
            p.add_argument('--wide', default='', help='function-wide constructs too (e.g. merge,unpad,inline,hoist)')
    sc = sub.add_parser('screen')
    sc.add_argument('unit')
    sc.add_argument('addr')
    sc.add_argument('--out', required=True)
    sc.add_argument('--lanes', default='10-14')
    sc.add_argument('--trace-top', type=int, default=8, help='traced compiles for the N best by rows')
    sc.add_argument('--only', default='')
    cb = sub.add_parser('combine')
    cb.add_argument('out')
    cb.add_argument('names', nargs='+')
    gr = sub.add_parser('greedy')
    gr.add_argument('unit')
    gr.add_argument('addr')
    gr.add_argument('--out', required=True)
    gr.add_argument('--lanes', default='10-14')
    gr.add_argument('--per-delta', type=int, default=2)
    a = ap.parse_args(argv)
    dict(deltas=cmd_deltas, levers=cmd_levers, screen=cmd_screen, combine=cmd_combine, greedy=cmd_greedy)[a.cmd](a)


if __name__ == '__main__':
    main()
