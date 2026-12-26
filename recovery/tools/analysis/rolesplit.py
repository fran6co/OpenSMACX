#!/usr/bin/env python3
"""rolesplit.py <unit> <0xADDR> [--vars v1,..] [--merge] [--into w1,..] [--src ALT.cpp] [--max-seg K]
                [--greedy | --beam W --depth D] [--rank sum|slot] [--max-evals N] [--unsafe] [--list]
                [--apply SPEC,..] [--write] [--out FILE]
rolesplit.py <unit> <0xADDR> --singles LOG.jsonl [--prior OLD.jsonl --limit N] [--top N] [--merge] [--write]
rolesplit.py --from FEALL.json [--units u,..] [--skip-units u,..] [--skip-addrs a,..] [--min-slot N]
                [--merge] [--max-moves N] [--rounds N] --out RESULTS.json

Role splits and merges of frame scalars, ranked by the slot map (MATCHING_GUIDE 3.3, "Role splits and merges:
the def-use web screen").  A variable the original used for several roles shows up as light slot units where
ours has one heavy founder (split it); two names the original kept in one variable show up as two homes where
the image has one (merge them).

  1. Variables.  Without --vars every scalar of the function is a candidate: parameters, function-scope and
     block-scope declarations (pointers, the integer/BOOL/handle typedefs, float/double; arrays, references,
     volatile and for-init declarations are left out; --types adds type names).
  2. Webs.  Every reference is classified on comment/string-masked text: a DEF is `v = E;` at statement start
     (after `;`, `{`, `}`, a label or `for (`) with no `v` in E; everything else is a USE (`v += 1` too).  A
     segment starts at a DEF and runs to the reference before the next DEF.  Split moves are, from each DEF,
     the smallest run of consecutive segments that passes the safety check and up to K-1 longer ones
     (--max-seg, default 3), never the whole variable.
  3. Safety (textual, conservative; refused moves are kept out unless --unsafe):
       - the run's uses are covered by a DEF of the run (same block or nested in it);
       - the run's value does not leak: walking forward from its end (and from the target of every goto
         inside it, and around every loop enclosing it) the first reference reached is a covering DEF;
       - no goto from outside the run lands inside it before a covering DEF;
       - address-taken variables (`&v`) are skipped;
       - and, measured: the candidate compiled at /W4 must not add a C4700/C4701 (uninitialised use)
         warning naming any variable.
     Text order stands in for flow: read every kept move (dominance, gotos, loops, reuse notes) before landing
     it.
  4. Moves.  A split renames the run to `v_L<line>` declared right after v's declaration (same scope, same
     type, on the same line so line numbers stay put).  --merge adds, for every pair of same-typed scalars,
     the run-merges `v@L>w` (the run renamed into an existing w that has no reference in it, is in scope and is
     dead across it) and the whole-variable merges `v>w` (every reference of v renamed into w; v's first
     reference must be a DEF, w dead across v's span, no loop shared; v's sole declaration is removed).
  5. Search.  Key = (frame != image frame, slot diff + rows, slot diff) with --rank sum (default) or
     (frame, slot diff, rows) with --rank slot.  Slot diff counts aligned rows that both address one
     [ebp +- N] slot and name different offsets.  Ranking by slot diff alone accepts moves that buy one slot
     row with many rows elsewhere (a split that opens a new slot reorders the whole frame); use it only to
     look.  --greedy (default) adds, per round, the best compatible move while the key strictly drops;
     --beam W --depth D keeps the W best states per depth even when flat (pairs whose single moves are flat).
     Emitted-code duplicates are dropped.
--list prints the moves and their safety.  --apply SPEC,.. evaluates (with --write writes) a combination:
SPEC = var@line (run from that DEF; `+N` = N segments), var@line>w (run-merge), var>w (whole merge).
--from runs the greedy search over every non-exact function of a feall report whose base has slot rows and
writes the per-function results (nothing is written to the sources).  Lanes FE_PFX_BASE..+FE_JOBS-1.
--singles LOG.jsonl (large functions): every safe move is compiled once, alone, and its key appended to LOG as
soon as it lands (resumable: rerun the same command after an interruption; entries are bound to the function's
body text and first line, so a log written against another body is not reused).  Then a greedy search runs over the improving
warning-free singles only (--top best, default 80), adding per round the best compatible one while the key drops;
the best combination is kept in LOG.best.json.  --prior OLD.jsonl orders the screen by an older log's keys (specs
matched with line numbers and `_L<n>` suffixes dropped) and --limit N screens only the first N moves: the old
rows' ranking survives small source edits even where their keys do not.  --greedy-only skips the screen.
Screen only; confirm with `recover measure`."""
import sys, os, re, argparse, hashlib, json, subprocess, time
from concurrent.futures import ProcessPoolExecutor
import multiprocessing
H = os.path.dirname(os.path.abspath(__file__)); T_ = os.path.dirname(H)
R = os.path.dirname(os.path.dirname(T_))
sys.path.insert(0, T_)
os.chdir(R)
import fe
from rules import mask, match

LABEL = re.compile(r'(?m)^[ \t]*([A-Za-z_]\w*)[ \t]*:(?!:)')
NOTLABEL = {'default', 'public', 'private', 'protected', 'case'}
GOTO = re.compile(r'\bgoto\s+([A-Za-z_]\w*)\s*;')
SLOT = re.compile(r'\[ebp ([-+]) (0x[0-9a-f]+|\d+)\]')
KEYWORDS = {'return', 'goto', 'else', 'case', 'delete', 'throw', 'new', 'do', 'sizeof', 'typedef', 'using',
            'break', 'continue', 'default', 'struct', 'class', 'enum', 'union', 'static', 'extern', 'if',
            'while', 'for', 'switch'}
SCALAR = {'int', 'unsigned', 'signed', 'short', 'long', 'char', 'BOOL', 'DWORD', 'WORD', 'BYTE', 'UINT', 'LONG',
          'ULONG', 'USHORT', 'UCHAR', 'uint8_t', 'int8_t', 'uint16_t', 'int16_t', 'uint32_t', 'int32_t', 'size_t',
          'float', 'double', 'bool', 'HWND', 'HDC', 'HANDLE', 'HGDIOBJ', 'HBITMAP', 'HPALETTE', 'HFONT', 'HMENU',
          'HRESULT', 'LPARAM', 'WPARAM', 'LRESULT', 'MMRESULT', 'UINT_PTR', 'ptrdiff_t'}
TYPE = r'(?:const\s+)?(?:unsigned\s+|signed\s+)?(?:long\s+|short\s+)?[A-Za-z_][\w:]*(?:\s+int\b)?'


class Decl:
    def __init__(self, name, ty, ptr, at, scope, param=False, init=False, sole=None):
        self.name, self.ty, self.ptr, self.at, self.scope = name, ty, ptr, at, scope
        self.param, self.init, self.sole = param, init, sole   # sole: (s, e) of a one-declarator statement

    @property
    def type(self):
        return self.ty + (' ' + self.ptr if self.ptr else '')


def split_top(s):
    out, d, cur = [], 0, ''
    for ch in s:
        if ch in '([{':
            d += 1
        elif ch in ')]}':
            d -= 1
        if ch == ',' and d == 0:
            out.append(cur); cur = ''
        else:
            cur += ch
    out.append(cur)
    return out


# ------------------------------------------------------------------ function text
class Fn:
    def __init__(self, text, addr, types=()):
        self.text = text
        self.mt = mt = mask(text)
        m = re.search(r'// ORIGINAL: 0x%08X ' % addr, text)
        if not m:
            raise ValueError('no ORIGINAL marker for 0x%08X' % addr)
        p = m.end()
        while True:
            b0 = mt.find('{', p)
            if b0 < 0:
                raise ValueError('no body')
            if ')' in mt[p:b0] or 'const' in mt[p:b0]:
                break
            p = b0 + 1
        self.b0, self.b1 = b0, match(mt, b0, '{', '}')
        self.blocks = []
        st = []
        for i in range(b0, self.b1 + 1):
            if mt[i] == '{':
                st.append(i)
            elif mt[i] == '}':
                s = st.pop()
                self.blocks.append((s, i, self._loopkw(s)))
        self.labels = {}
        for lm in LABEL.finditer(mt, b0, self.b1):
            if lm.group(1) not in NOTLABEL:
                self.labels[lm.group(1)] = lm.start(1)
        self.gotos = [(g.start(), g.group(1)) for g in GOTO.finditer(mt, b0, self.b1)]
        self.scalar = SCALAR | set(types)
        self.decls = self._decls()
        self._refs = {}

    def _loopkw(self, s):
        j = s - 1
        mt = self.mt
        while j > 0 and mt[j] in ' \t\r\n':
            j -= 1
        if mt[j - 1:j + 1] == 'do' and not (mt[j - 2].isalnum() or mt[j - 2] == '_'):
            return 'do'
        if mt[j] != ')':
            return None
        d = 0
        while j > 0:
            if mt[j] == ')':
                d += 1
            elif mt[j] == '(':
                d -= 1
                if d == 0:
                    break
            j -= 1
        k = mt[:j].rstrip()
        for kw in ('for', 'while'):
            if k.endswith(kw) and not (k[-len(kw) - 1].isalnum() or k[-len(kw) - 1] == '_'):
                return kw
        return None

    def line(self, p):
        return self.text.count('\n', 0, p) + 1

    def block_of(self, p):
        best = (self.b0, self.b1)
        for s, e, _ in self.blocks:
            if s < p < e and s > best[0]:
                best = (s, e)
        return best

    def loops_around(self, p):
        return [(s, e) for s, e, kw in self.blocks if kw and s < p < e]

    def is_scalar(self, ty, ptr):
        if ptr:
            return True
        words = [w for w in ty.split() if w != 'const']
        return bool(words) and all(w in self.scalar for w in words)

    def _decls(self):
        mt = self.mt
        out = {}
        # parameters
        j = self.b0 - 1
        while j > 0 and mt[j] != ')':
            j -= 1
        d, k = 0, j
        while k > 0:
            if mt[k] == ')':
                d += 1
            elif mt[k] == '(':
                d -= 1
                if d == 0:
                    break
            k -= 1
        for prm in split_top(mt[k + 1:j]):
            pm = re.fullmatch(r'\s*(' + TYPE + r')\s*([*\s]*?)\s*([A-Za-z_]\w*)\s*', prm)
            if pm and pm.group(1).split()[-1] not in KEYWORDS:
                ty, ptr = ' '.join(pm.group(1).split()), pm.group(2).replace(' ', '')
                if '&' not in prm and self.is_scalar(ty, ptr):
                    out.setdefault(pm.group(3), []).append(
                        Decl(pm.group(3), ty, ptr, self.b0 + 1, (self.b0, self.b1), param=True))
        # declarations: statements at block level that start with a type and parse as declarators
        for m in re.finditer(r'[;{}]\s*(' + TYPE + r')\s+(?=[*A-Za-z_])', mt[self.b0:self.b1]):
            s = self.b0 + m.start(1)
            ty = ' '.join(m.group(1).split())
            if ty.split()[0] in KEYWORDS or ty.split()[-1] in KEYWORDS or 'volatile' in ty:
                continue
            q = self.b0 + m.end()
            # statement end at depth 0
            d, e = 0, q
            while e < self.b1:
                c = mt[e]
                if c in '([{':
                    d += 1
                elif c in ')]}':
                    if d == 0:
                        break
                    d -= 1
                elif c == ';' and d == 0:
                    break
                e += 1
            if e >= self.b1 or mt[e] != ';':
                continue
            parts = split_top(mt[q:e])
            ds = []
            for part in parts:
                dm = re.match(r'\s*(\**)\s*([A-Za-z_]\w*)\s*(\[)?\s*(=)?', part)
                if not dm or (dm.end() < len(part.rstrip()) and not dm.group(4) and not dm.group(3)):
                    ds = None
                    break
                ds.append(dm)
            if not ds:
                continue
            scope = self.block_of(s)
            for dm in ds:
                if dm.group(3):
                    continue
                if self.is_scalar(ty, dm.group(1)):
                    sole = (s, e + 1) if len(ds) == 1 and not dm.group(4) else None
                    out.setdefault(dm.group(2), []).append(
                        Decl(dm.group(2), ty, dm.group(1), e + 1, scope, init=bool(dm.group(4)), sole=sole))
        return out

    def decl_for(self, v, positions):
        """the declaration of v in scope at every position (nearest preceding)"""
        best = None
        for dc in self.decls.get(v, []):
            if dc.at <= positions[0] and all(dc.scope[0] < p < dc.scope[1] for p in positions):
                if best is None or dc.at > best.at:
                    best = dc
        return best

    def refs(self, v):
        if v in self._refs:
            return self._refs[v]
        mt = self.mt
        pat = re.compile(r'(?<![\w.>:])' + re.escape(v) + r'(?![\w])')
        out = []
        declpos = set()
        for dc in self.decls.get(v, []):
            if not dc.param:
                declpos.add(dc)
        for m in pat.finditer(mt, self.b0, self.b1):
            p = m.start()
            st = max(mt.rfind(';', 0, p), mt.rfind('{', 0, p), mt.rfind('}', 0, p))
            head = mt[st + 1:p]
            if re.fullmatch(r'\s*' + TYPE + r'(?:\s*\*)*\s+(?:[\w\[\]* ]+,\s*)*\**\s*', head) \
                    and not re.match(r'\s*(return|goto|else|case|delete)\b', head):
                continue
            if mt[m.end():m.end() + 1] == ':' and mt[m.end():m.end() + 2] != '::':
                continue      # a label of the same name
            pre = mt[st + 1:p].rstrip()
            if pre.endswith('&') and not pre.endswith('&&') and \
                    (not pre[:-1].rstrip() or pre[:-1].rstrip()[-1] in '(,=?:!{;'):
                self._refs[v] = None
                return None
            after = mt[m.end():m.end() + 3]
            kind = 'USE'
            if re.match(r'\s*=(?!=)', after):
                e = mt.find(';', m.end())
                rhs = mt[m.end():e]
                if not pat.search(rhs):
                    j = p - 1
                    while mt[j] in ' \t\r\n':
                        j -= 1
                    c = mt[j]
                    if c in ';{}':
                        kind = 'DEF'
                    elif c == ':' and mt[j - 1] != ':':
                        kind = 'DEF'
                    elif c == '(' and re.search(r'\bfor\s*$', mt[:j]):
                        kind = 'DEF'
                    else:
                        kind = 'UDEF'
            out.append((p, kind))
        self._refs[v] = out
        return out


# ------------------------------------------------------------------ safety
def covered(fn, p_def, p_use):
    s, e = fn.block_of(p_def)
    return p_def < p_use < e


def walk_leak(fn, refs, start):
    kill = None
    for p, k in refs:
        if p < start:
            continue
        if kill is not None and covered(fn, kill, p):
            continue
        if k == 'DEF':
            kill = p
            continue
        return p
    return None


def check(fn, v, refs, a, b):
    pa, pb = refs[a][0], refs[b][0]
    end = pb + len(v)
    for p, k in refs[a + 1:b + 1]:
        if not covered(fn, pa, p) and k != 'DEF':
            prev = [q for q, kk in refs[a:b + 1] if q < p and kk == 'DEF' and covered(fn, q, p)]
            if not prev:
                return 'use L%d not covered by the run\'s DEF' % fn.line(p)
    after = [r for r in refs if r[0] > end]
    lk = walk_leak(fn, after, end)
    if lk is not None:
        return 'value reaches L%d after the run' % fn.line(lk)
    for gp, lab in fn.gotos:
        lp = fn.labels.get(lab)
        if lp is None:
            continue
        inside_g = pa < gp < end
        inside_l = pa < lp < end
        if inside_g and not inside_l:
            lk = walk_leak(fn, refs, lp)
            if lk is not None and not (pa <= lk <= end):
                return 'goto %s (L%d) carries the value to L%d' % (lab, fn.line(gp), fn.line(lk))
        if inside_l and not inside_g:
            nxt = [r for r in refs if r[0] > lp]
            if nxt and nxt[0][0] <= end and nxt[0][1] != 'DEF':
                return 'goto %s from L%d enters the run before its DEF' % (lab, fn.line(gp))
    # Every loop around the run's DEF, also one that ends inside the run: its back edge takes the run's value to
    # the references before the DEF in that loop (enemy_move best_score@4579+5, 2026-11-27: the loop's
    # `dist < best_score` test kept the old name and lost the running minimum).
    for s, e in fn.loops_around(pa):
        body = [r for r in refs if s < r[0] < pa]
        lk = walk_leak(fn, body, s)
        if lk is not None:
            return 'loop L%d carries the value to L%d' % (fn.line(s), fn.line(lk))
    # A loop that starts after the run's DEF and ends after the run: a reference of v later in that loop (a DEF
    # outside the run) reaches the run's uses through the back edge (base_build `weight = 1` in the l_50 loop,
    # 2026-11-26: renaming only the `weight = 0; .. !weight` run dropped the flag's loop-carried value).
    for p, _ in refs[a:b + 1]:
        for s, e in fn.loops_around(p):
            if s <= pa or e < end:
                continue
            later = [r for r in refs if end < r[0] < e]
            if later:
                return 'loop L%d brings L%d back to the run' % (fn.line(s), fn.line(later[0][0]))
    return None


def dead_across(fn, w, a_pos, b_pos, positions=None):
    refs = fn.refs(w)
    if refs is None:
        return 'address-taken'
    if any(a_pos <= p <= b_pos for p, _ in refs):
        return 'referenced in the run'
    lk = walk_leak(fn, [r for r in refs if r[0] > b_pos], b_pos)
    if lk is not None:
        return 'live across (read L%d)' % fn.line(lk)
    # every loop around any reference of the run, not only its first: w written later in a loop that the run's
    # use shares reaches that use through the back edge (base_build l_150>mod_id, 2026-11-26: the colony-site
    # count read at L1246 in the l_14 loop got the L1968 mod_id scan's 128 on every pass after the first)
    for q in positions or (a_pos,):
        for s, e in fn.loops_around(q):
            body = [r for r in refs if s < r[0] < e]
            if body:
                return 'shares loop L%d (L%d)' % (fn.line(s), fn.line(body[0][0]))
    # a goto inside the run that leaves it carries the run's value of w to the label
    for gp, lab in fn.gotos:
        lp = fn.labels.get(lab)
        if lp is None or not (a_pos <= gp <= b_pos) or a_pos <= lp <= b_pos:
            continue
        lk = walk_leak(fn, [r for r in refs if r[0] > lp], lp)
        if lk is not None:
            return 'goto %s (L%d) carries the run to L%d' % (lab, fn.line(gp), fn.line(lk))
    return None


# ------------------------------------------------------------------ moves
class Move:
    def __init__(self, var, refs, a, b, nseg, target, fn, whole=False):
        self.var, self.a, self.b, self.nseg, self.target, self.whole = var, a, b, nseg, target, whole
        self.pos = [p for p, _ in refs[a:b + 1]]
        self.l0, self.l1 = fn.line(self.pos[0]), fn.line(self.pos[-1])
        self.new = target is None
        self.name = target or '%s_L%d' % (var, self.l0)
        self.decl = fn.decl_for(var, self.pos)
        self.why = None

    @property
    def spec(self):
        if self.whole:
            return '%s>%s' % (self.var, self.target)
        s = '%s@%d' % (self.var, self.l0) + ('+%d' % self.nseg if self.nseg > 1 else '')
        return s + ('>' + self.target if self.target else '')

    def names(self):
        return {self.var, self.name}

    def conflicts(self, o):
        if self.whole or o.whole:
            return bool(self.names() & o.names())
        if self.var == o.var and not (self.pos[-1] < o.pos[0] or o.pos[-1] < self.pos[0]):
            return True
        for x, y in ((self, o), (o, self)):
            if x.target and (x.target == y.var or x.target == y.name) and \
                    not (x.pos[-1] < y.pos[0] or y.pos[-1] < x.pos[0]):
                return True
        return False


def same_type(fn, v, w, pos):
    dv, dw = fn.decl_for(v, pos), fn.decl_for(w, pos)
    if dv is None or dw is None:
        return False
    return dv.type.replace(' ', '') == dw.type.replace(' ', '')


def gen_moves(fn, vars_, into, max_seg, unsafe, merge):
    moves = []
    allv = [v for v in fn.decls if v not in ('this',)]
    vars_ = vars_ or allv
    for v in vars_:
        refs = fn.refs(v)
        if refs is None:
            continue
        if not refs:
            continue
        starts = [i for i, (p, k) in enumerate(refs) if k == 'DEF']
        bounds = starts + [len(refs)]
        targets = list(into)
        if merge:
            targets = sorted(set(targets) | {w for w in allv if w != v})
        for si in range(len(starts)):
            ns, first = [], None
            for n in range(1, len(bounds) - si):
                a, b = starts[si], bounds[si + n] - 1
                if a == 0 and b == len(refs) - 1:
                    break
                why = check(fn, v, refs, a, b)
                if why is None and first is None:
                    first = n
                if first is not None and n >= first + max_seg:
                    break
                if why is None or (unsafe and first is None and n <= max_seg):
                    ns.append((n, a, b, why))
            for n, a, b, why in ns:
                for tgt in [None] + [w for w in targets if w != v]:
                    mv = Move(v, refs, a, b, n, tgt, fn)
                    if mv.decl is None:
                        continue
                    mv.why = why
                    if tgt:
                        if not same_type(fn, v, tgt, mv.pos):
                            continue
                        if why is None:
                            mv.why = dead_across(fn, tgt, mv.pos[0], mv.pos[-1] + len(v), mv.pos)
                            if mv.why:
                                mv.why = '%s: %s' % (tgt, mv.why)
                        if mv.why and not unsafe:
                            continue
                    moves.append(mv)
        # whole-variable merges
        if merge and refs and not any(d.param for d in fn.decls.get(v, [])):
            for w in targets:
                if w == v or not same_type(fn, v, w, [refs[0][0], refs[-1][0]]):
                    continue
                mv = Move(v, refs, 0, len(refs) - 1, len(starts), w, fn, whole=True)
                dv = fn.decl_for(v, mv.pos)
                if dv is None or len(fn.decls.get(v, [])) != 1:
                    continue
                why = None
                if refs[0][1] != 'DEF' or dv.init:
                    why = 'first reference of %s is not a DEF' % v
                else:
                    why = dead_across(fn, w, mv.pos[0], mv.pos[-1] + len(v), mv.pos)
                    if why:
                        why = '%s: %s' % (w, why)
                if why and not unsafe:
                    continue
                mv.why = why
                moves.append(mv)
    # splits first, then whole-variable merges, then run-merges (--max-moves truncates the tail)
    moves.sort(key=lambda m: 0 if m.new else 1 if m.whole else 2)
    return moves


def apply(fn, moves):
    t = fn.text
    edits = []          # (pos, del_len, insert)
    adds = {}
    for mv in moves:
        for p in mv.pos:
            edits.append((p, len(mv.var), mv.name))
        if mv.new:
            adds.setdefault(mv.decl.at, []).append((mv.decl.type, mv.name))
        if mv.whole:
            dv = mv.decl
            if dv.sole:
                edits.append((dv.sole[0], dv.sole[1] - dv.sole[0], ''))
    for at, lst in adds.items():
        edits.append((at, 0, ''.join(' %s %s;' % (ty, nm) for ty, nm in lst)))
    edits.sort(key=lambda x: (x[0], -x[1]), reverse=True)
    for p, n, s in edits:
        t = t[:p] + s + t[p + n:]
    return t


# ------------------------------------------------------------------ evaluation
def compile_w4(unit, src, pfx):
    """fe.compile_unit at /W4; -> (Coff|None, error, {(code, name, line)})"""
    cmd = fe.compile_cmd(unit)
    if not cmd:
        return None, 'unit not in compile_commands', set()
    tag = hashlib.md5((src + str(pfx)).encode()).hexdigest()[:8]
    obj = '%s/rs_%s.obj' % (fe.SCR, tag)
    out = []
    for t in cmd:
        if t.startswith('/Fo'):
            t = '/Fo' + obj
        elif t.startswith('/Fd') or t.startswith('--repro-root') or t in ('/W4', '/W3', '/W2', '/W1', '/W0'):
            continue
        elif t == fe.R + '/' + unit:
            t = src
        out.append(t)
    out.insert(1, '/W4')
    env = dict(os.environ, VC6_PREFIX='%s/.opensmacx/wine/worker-%s' % (fe.MAIN, pfx))
    if os.path.exists(obj):
        os.remove(obj)
    p = subprocess.run(out, cwd=fe.SCR, env=env, capture_output=True, text=True, errors='replace')
    w = set()
    for l in (p.stdout + p.stderr).split('\n'):
        m = re.search(r'\((\d+)\) : warning (C470[01]): .*\'(\w+)\'', l)
        if m:
            w.add((m.group(2), m.group(3), int(m.group(1))))
    if not os.path.exists(obj):
        return None, '\n'.join(l for l in (p.stdout + p.stderr).split('\n') if 'error' in l)[:800], w
    return fe.Coff(open(obj, 'rb').read()), None, w


def score(res, img_frame, rank):
    sd = 0
    frame = None
    for k, o, c in res['rows']:
        if c is not None and frame is None and c[1].startswith('sub esp'):
            frame = c[1].split(', ')[-1]
        if o is None or c is None:
            continue
        a, b = SLOT.findall(o[1]), SLOT.findall(c[1])
        if len(a) == 1 and len(b) == 1 and a != b:
            sd += 1
    fm = 0 if frame == img_frame else 1
    if rank == 'slot':
        return (fm, sd, res['diff']), frame, sd
    return (fm, sd + res['diff'], sd), frame, sd


_W = {}


def _winit(lanes, scr):
    _W.update(lane=lanes.get(), scr=scr)


def _wrun(unit, addrs, text, rank):
    """-> {addr: (key, frame, hash, exact, sd, diff)} , warnings, error"""
    path = '%s/rs_%d.cpp' % (_W['scr'], _W['lane'])
    open(path, 'w', encoding='latin-1').write(text)
    c, err, warn = compile_w4(unit, path, _W['lane'])
    if c is None:
        return None, warn, err
    out = {}
    for addr in addrs:
        r = fe.evaluate(c, text, addr)
        if 'error' in r:
            out[addr] = None
            continue
        idn = fe.ident(text, addr)
        o = fe.imgdis(*idn[1:])
        img_frame = next((x[1].split(', ')[-1] for x in o if x[1].startswith('sub esp')), None)
        try:
            s = c.function(r['sym']); sec = c.sections[s.section - 1]
            h = hashlib.md5(sec.data + repr([(x[0], c.symbols.get(x[1]).name if c.symbols.get(x[1]) else x[1])
                                             for x in sec.relocations]).encode()).hexdigest()
        except Exception:
            h = None
        k, frame, sd = score(r, img_frame, rank)
        out[addr] = (k, frame, h, r['exact'], sd, r['diff'], img_frame)
    return out, warn, None


class Evaluator:
    """one worker process per lane FE_PFX_BASE..+FE_JOBS-1"""
    def __init__(self, scratch):
        base = int(os.environ.get('FE_PFX_BASE', fe.PFX)); jobs = int(os.environ.get('FE_JOBS', '5'))
        self.mgr = multiprocessing.Manager()
        lanes = self.mgr.Queue()
        for l in range(base, base + jobs):
            lanes.put(l)
        self.pool = ProcessPoolExecutor(jobs, initializer=_winit, initargs=(lanes, scratch))

    def many(self, unit, addrs, items, rank):
        futs = [(tag, self.pool.submit(_wrun, unit, addrs, text, rank)) for tag, text in items]
        return [(tag,) + f.result() for tag, f in futs]


def search(ev, unit, addr, fn, moves, rank, greedy=True, width=6, depth=3, max_evals=1500, log=print,
           max_rounds=99):
    base = ev.many(unit, [addr], [('base', fn.text)], rank)[0]
    if base[1] is None or base[1].get(addr) is None:
        return None
    b = base[1][addr]
    bwarn = base[2]
    bkey = b[0]
    log('base frame %s (image %s) key %s; %d moves' % (b[1], b[6], bkey, len(moves)))
    seen = {b[2]}
    best = ((), bkey, b)
    beam = [((), bkey)]
    evals = 0
    rows = []
    for d in range(1, (max_rounds if greedy else depth) + 1):
        items, meta, tried = [], {}, set()
        for st, _ in beam:
            for mv in moves:
                if any(mv is x or mv.conflicts(x) for x in st):
                    continue
                key = tuple(sorted(id(x) for x in st + (mv,)))
                if key in tried:
                    continue
                tried.add(key)
                ns = st + (mv,)
                tag = '+'.join(x.spec for x in ns)
                items.append((tag, apply(fn, ns))); meta[tag] = ns
        items = items[:max(0, max_evals - evals)]
        if not items:
            break
        evals += len(items)
        res = ev.many(unit, [addr], items, rank)
        kids = []
        for tag, r, warn, err in res:
            if r is None or r.get(addr) is None:
                continue
            k, frame, h, exact, sd, diff, _ = r[addr]
            if warn - bwarn:
                continue
            rows.append(dict(round=d, spec=tag, key=list(k), frame=frame, exact=exact))
            if h in seen:
                continue
            seen.add(h)
            kids.append((meta[tag], k, r[addr]))
        kids.sort(key=lambda x: x[1])
        log('round %d: %d evaluated, %d distinct and warning-free' % (d, len(items), len(kids)))
        for st, k, _ in kids[:5]:
            log('   %-16s %s' % (k, '+'.join(x.spec for x in st)))
        if not kids:
            break
        if kids[0][1] < best[1]:
            best = kids[0]
        if greedy:
            if kids[0][1] >= beam[0][1]:
                break
            beam = [kids[0][:2]]
            log('accept %s %s' % (kids[0][1], kids[0][0][-1].spec))
        else:
            beam = [x[:2] for x in kids[:width]]
        if any(x[2][3] for x in kids):
            break
    return dict(base=list(bkey), best=list(best[1]), spec='+'.join(x.spec for x in best[0]),
                frame=best[2][1], img_frame=best[2][6], exact=best[2][3], evals=evals,
                base_sd=b[4], base_rows=b[5], sd=best[2][4], rows=best[2][5])


def _norm_spec(s):
    s = re.sub(r'_L\d+\b', '', s)
    return re.sub(r'@\d+', '@L', s)


def singles(ev, unit, addr, fn, moves, rank, logp, top=80, prior=None, limit=0, greedy_only=False,
            log=print):
    """screen every move alone (resumable log), then greedy over the improving singles; -> best dict"""
    # bound to the body text and its first line (specs carry line numbers); edits elsewhere in the unit keep
    # the log, since the greedy pass re-measures every combination anyway
    fh = hashlib.md5(('%d:' % fn.line(fn.b0) + fn.text[fn.b0:fn.b1]).encode('latin-1', 'replace')).hexdigest()
    base = ev.many(unit, [addr], [('base', fn.text)], rank)[0]
    if base[1] is None or base[1].get(addr) is None:
        return None
    b = base[1][addr]; bkey = tuple(b[0]); bwarn = base[2]
    done = {}
    if os.path.exists(logp):
        for l in open(logp):
            d = json.loads(l)
            if d.get('fn') == fh and d.get('rank') == rank:
                done[d['spec']] = d
    byspec = {m.spec: m for m in moves}
    todo = [] if greedy_only else [m for m in moves if m.spec not in done]
    if prior:
        pri = {}
        for l in open(prior):
            d = json.loads(l)
            if d.get('key') and not d.get('warn'):
                n = _norm_spec(d['spec']); pri[n] = min(pri.get(n, 1 << 30), d['key'][1])
        todo.sort(key=lambda m: pri.get(_norm_spec(m.spec), 1 << 30))
    if limit:
        todo = todo[:limit]
    log('base frame %s (image %s) key %s; %d moves, %d logged, %d to screen'
        % (b[1], b[6], bkey, len(moves), len(done), len(todo)))
    lg = open(logp, 'a')
    import collections
    q = collections.deque(); it = iter(todo); n = 0; t0 = time.time()
    while True:
        while len(q) < 24:
            m = next(it, None)
            if m is None:
                break
            q.append((m, ev.pool.submit(_wrun, unit, [addr], apply(fn, (m,)), rank)))
        if not q:
            break
        m, f = q.popleft()
        r, warn, err = f.result(); n += 1
        if r is None or r.get(addr) is None:
            d = dict(spec=m.spec, key=None)
        else:
            d = dict(spec=m.spec, key=list(r[addr][0]), warn=bool(warn - bwarn), h=r[addr][2])
        d.update(fn=fh, rank=rank)
        done[m.spec] = d
        lg.write(json.dumps(d) + '\n'); lg.flush()
        if d['key'] and tuple(d['key']) < bkey and not d['warn']:
            log('  single %s %s (%d/%d, %.0fs)' % (d['key'], m.spec, n, len(todo), time.time() - t0))
    lg.close()
    good = sorted([d for d in done.values() if d.get('key') and not d.get('warn') and tuple(d['key']) < bkey
                   and d['spec'] in byspec], key=lambda d: d['key'])[:top]
    log('improving singles %d' % len(good))
    state = (); skey = bkey; sres = b
    cand = [byspec[d['spec']] for d in good]
    while True:
        items, meta = [], {}
        for m in cand:
            if any(m is x or m.conflicts(x) for x in state):
                continue
            ns = state + (m,); tag = '+'.join(x.spec for x in ns)
            items.append((tag, apply(fn, ns))); meta[tag] = ns
        if not items:
            break
        best = None
        for tag, r, warn, err in ev.many(unit, [addr], items, rank):
            if r is None or r.get(addr) is None or (warn - bwarn):
                continue
            k = tuple(r[addr][0])
            if best is None or k < best[0]:
                best = (k, meta[tag], r[addr])
        if best is None or best[0] >= skey:
            break
        skey, state, sres = best
        log('accept %s %s' % (list(skey), state[-1].spec))
        json.dump(dict(spec='+'.join(x.spec for x in state), key=list(skey), base=list(bkey), fn=fh),
                  open(logp + '.best.json', 'w'))
        if sres[3]:
            break
    return dict(base=list(bkey), best=list(skey), spec='+'.join(x.spec for x in state), frame=sres[1],
                img_frame=b[6], exact=sres[3], evals=n, base_sd=b[4], base_rows=b[5], sd=sres[4], rows=sres[5])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit', nargs='?'); ap.add_argument('addr', nargs='?')
    ap.add_argument('--vars', default='')
    ap.add_argument('--into', default='')
    ap.add_argument('--merge', action='store_true')
    ap.add_argument('--types', default='')
    ap.add_argument('--src')
    ap.add_argument('--max-seg', type=int, default=3)
    ap.add_argument('--beam', type=int, default=0)
    ap.add_argument('--depth', type=int, default=3)
    ap.add_argument('--rounds', type=int, default=99)
    ap.add_argument('--rank', choices=('sum', 'slot'), default='sum')
    ap.add_argument('--max-evals', type=int, default=1500)
    ap.add_argument('--max-moves', type=int, default=400)
    ap.add_argument('--unsafe', action='store_true')
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--apply')
    ap.add_argument('--write', action='store_true')
    ap.add_argument('--out')
    ap.add_argument('--from', dest='frm')
    ap.add_argument('--units', default='')
    ap.add_argument('--skip-units', default='')
    ap.add_argument('--skip-addrs', default='')
    ap.add_argument('--min-slot', type=int, default=1)
    ap.add_argument('--singles', metavar='LOG.jsonl')
    ap.add_argument('--prior', metavar='OLD.jsonl')
    ap.add_argument('--limit', type=int, default=0)
    ap.add_argument('--top', type=int, default=80)
    ap.add_argument('--greedy-only', action='store_true')
    a = ap.parse_args()
    types = [t for t in a.types.split(',') if t]
    scr = os.environ.get('FE_SCRATCH', R + '/build/recovery/fe') + '/rolesplit'
    os.makedirs(scr, exist_ok=True)
    if a.frm:
        return tree(a, types, scr)
    unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    addr = int(a.addr, 16)
    srcp = a.src or unit
    fn = Fn(open(srcp, encoding='latin-1').read(), addr, types)
    moves = gen_moves(fn, [v for v in a.vars.split(',') if v], [w for w in a.into.split(',') if w],
                      a.max_seg, a.unsafe, a.merge)
    if a.list:
        for mv in moves:
            print('%-28s L%d-%d %d refs  %s' % (mv.spec, mv.l0, mv.l1, len(mv.pos), mv.why or 'SAFE'))
        return
    ev = Evaluator(scr)
    if a.apply:
        sel = []
        for sp in a.apply.split(','):
            m = [mv for mv in moves if mv.spec == sp]
            if not m:
                sys.exit('no move ' + sp + ' (see --list; add --unsafe / --merge)')
            sel.append(m[0])
        txt = apply(fn, sel)
        b = ev.many(unit, [addr], [('base', fn.text), ('apply', txt)], a.rank)
        for tag, r, warn, err in b:
            print(tag, r[addr][:2] if r and r.get(addr) else err, 'sd=%s rows=%s' % r[addr][4:6] if r and r.get(addr) else '',
                  sorted(warn - b[0][2]) if tag == 'apply' else '')
        if a.write and b[1][1]:
            open(srcp, 'w', encoding='latin-1').write(txt)
            print('written', srcp)
        return
    if a.singles:
        moves = [m for m in moves if m.why is None or a.unsafe]
        res = singles(ev, unit, addr, fn, moves, a.rank, a.singles, top=a.top, prior=a.prior, limit=a.limit,
                      greedy_only=a.greedy_only, log=lambda s: print(s, flush=True))
    else:
        moves = [m for m in moves if m.why is None or a.unsafe][:a.max_moves]
        res = search(ev, unit, addr, fn, moves, a.rank, greedy=not a.beam, width=a.beam or 6, depth=a.depth,
                     max_evals=a.max_evals, max_rounds=a.rounds, log=lambda s: print(s, flush=True))
    if res is None:
        sys.exit('base does not compile/evaluate')
    print('best %s %s (base %s)' % (res['best'], res['spec'], res['base']))
    if a.out:
        json.dump(res, open(a.out, 'w'), indent=1)
    if a.write and res['spec'] and res['best'] < res['base']:
        sel = [mv for sp in res['spec'].split('+') for mv in moves if mv.spec == sp]
        open(srcp, 'w', encoding='latin-1').write(apply(fn, sel))
        print('written', srcp)


def tree(a, types, scr):
    rep = json.load(open(a.frm))
    units = set(u if u.startswith(('game/', 'libs/')) else 'game/' + u for u in a.units.split(',') if u)
    skipu = set(u if u.startswith(('game/', 'libs/')) else 'game/' + u for u in a.skip_units.split(',') if u)
    skipa = set(int(x, 16) for x in a.skip_addrs.split(',') if x)
    byunit = {}
    for e in rep:
        if e.get('exact') or e.get('error'):
            continue
        u = e['unit']
        if (units and u not in units) or u in skipu or int(e['addr'], 16) in skipa:
            continue
        byunit.setdefault(u, []).append(int(e['addr'], 16))
    ev = Evaluator(scr)
    results = json.load(open(a.out)) if a.out and os.path.exists(a.out) else {}
    # base of every unit at once, then the functions by slot diff, largest first
    futs = [(u, ev.pool.submit(_wrun, u, byunit[u], open(u, encoding='latin-1').read(), a.rank)) for u in sorted(byunit)]
    work = []
    for u, f in futs:
        r, warn, err = f.result()
        if r is None:
            print(u, 'base fails', err, flush=True)
            continue
        for x in byunit[u]:
            if r.get(x) and r[x][4] >= a.min_slot and '%08X' % x not in results:
                work.append((r[x][4], u, x, r[x][0]))
    work.sort(key=lambda w: -w[0])
    print('%d functions with slot rows to screen' % len(work), flush=True)
    for sd, u, addr, bkey in work:
        t0 = time.time()
        try:
            fn = Fn(open(u, encoding='latin-1').read(), addr, types)
        except Exception:
            continue
        moves = gen_moves(fn, [], [], a.max_seg, False, a.merge)
        moves = [m for m in moves if m.why is None][:a.max_moves]
        if not moves:
            results['%08X' % addr] = dict(unit=u, base=list(bkey), moves=0)
            continue
        r = search(ev, u, addr, fn, moves, a.rank, greedy=True, max_rounds=a.rounds, max_evals=a.max_evals,
                   log=lambda s: None)
        if r is None:
            continue
        r.update(unit=u, moves=len(moves))
        results['%08X' % addr] = r
        print('  %s %08X moves %3d evals %4d %4.0fs base %s best %s %s' % (
            u, addr, len(moves), r['evals'], time.time() - t0, r['base'], r['best'], r['spec']), flush=True)
        json.dump(results, open(a.out, 'w'), indent=1)


if __name__ == '__main__':
    main()
