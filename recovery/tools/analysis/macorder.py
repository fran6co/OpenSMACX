#!/usr/bin/env python3
"""macorder.py [--rungs RUNGS.json] [--rung 5,6,7] [--addr A,..] [--unit U,..] [--max-rows N] [--list] [--show]
               [--json OUT] [--emit DIR] [--no-combine]

Mac twin local/statement order screen (2026-11-27). For every non-exact function of a rungs.py report
(default rungs 5-7: slots, registers, bytes) with a Mac twin (CodeWarrior PPC, `acx/Alien Crossfire`),
it recovers the order in which the twin first computes each of our locals and offers our source the same
order where only independent statements or declarations have to move.

Mac side: a linear data-flow pass over the twin's PPC code (capstone). Every GPR/FPR carries the pc of the
instruction that produced its value (copies `mr`/`addi rD,rS,0`/`or`/`fmr` keep the origin; `addi rD,r1,K`
is the address of stack slot K; `lwz rD,K(r1)` reloads the value last stored to K; `bl` defines r3/r4/f1 at
its pc and clobbers the volatiles). Each `bl` records the origins of its argument registers.

Mapping: our source's calls (in text order, last name component, normalized) are aligned with the twin's
`bl` names (difflib). At an aligned pair, a plain local argument `x` at position i gets the origin of
r(3+i) (r(4+i) for member calls) as an anchor; `&x` gives x's stack slot and x's anchor is the first store
into it (RECT/POINT field names give per-field store anchors for `x.left = ..` statements); the local an
assignment `x = f(..)` defines gets the `bl` pc. A local's Mac anchor is the earliest of its candidates.

Variants (only semantics-preserving moves):
  D  a declaration (no initializer, or a literal one) moved before the declaration of a local the twin
     computes later; declarators of one declaration reordered; DALL every pure declaration run sorted.
  S  a single-line first definition (or field store) moved past its Mac-later partner in the same block:
     `S b>a` moves b's statement down after a's, `S a<b` moves a's statement up before b's. Every crossed
     statement must be independent: no shared local written, not two calls, nothing that reads or writes
     memory (globals, members, `->`, `[]`, `*`, escaped locals) crossed with a call or a memory write.
  C  the screened winners combined (greedy, non-overlapping lines).
Screened with sdeck's structural key (EH, named calls, jcc/jmp/call/ret counts, hunks, rows); a WIN is a
key below the base. `--emit DIR` writes each WIN's whole-file text (`<addr>_<n>.cpp`) for review; apply by
hand, then confirm with `recover measure` and prove data flow with `ssaaudit.py fn --new-file`.
`--list` prints the anchors and inversions without compiling. Lanes FE_PFX_BASE..+FE_JOBS-1."""
import argparse, bisect, collections, difflib, json, os, re, struct, sys, threading
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
T = os.path.dirname(H)
sys.path.insert(0, T)
sys.path.insert(0, H)
import fe  # noqa: E402
import callees  # noqa: E402
import sdeck  # noqa: E402
from witness.pef import Pef, demangle  # noqa: E402
from witness.w1 import msvc_name, norm  # noqa: E402
import maccalldiff as MCD  # noqa: E402

R = fe.R
KW = set('''if else for while do switch case default return break continue goto sizeof new delete throw try catch
this const static unsigned signed int char short long float double void bool struct class union enum typedef
operator volatile register extern inline __int64 __cdecl __stdcall __fastcall true false NULL'''.split())
TYPES = set('''int char short long float double void bool unsigned signed BOOL BYTE WORD DWORD UINT LONG
uint8_t uint16_t uint32_t int8_t int16_t int32_t size_t HWND HDC RECT POINT LPSTR LPCSTR'''.split())
FIELD_OFF = {'left': 0, 'top': 4, 'right': 8, 'bottom': 12}
STORES = ('stw', 'stb', 'sth', 'stfs', 'stfd', 'stwu', 'stmw', 'stwx', 'stbx', 'sthx', 'stfsx', 'stfdx')
IMM_OPS = {'li', 'addi', 'subfic', 'mulli', 'cmpwi', 'cmplwi', 'ori', 'andi', 'xori', 'addic'}
NODEST = ('cmp', 'b', 'mt', 'tw', 'crxor', 'creqv', 'cror', 'sync', 'isync', 'dcb', 'icb', 'fcmp')


# ---------------------------------------------------------------- source side
def mask(t):
    """comments and string/char literal contents -> spaces (same length, newlines kept)"""
    out = list(t)
    i, n = 0, len(t)
    while i < n:
        c = t[i]
        if t.startswith('//', i):
            j = t.find('\n', i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = ' '
            i = j
        elif t.startswith('/*', i):
            j = t.find('*/', i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != '\n':
                    out[k] = ' '
            i = j
        elif c in '"\'':
            j = i + 1
            while j < n and t[j] != c:
                j += 2 if t[j] == '\\' else 1
            for k in range(i + 1, min(j, n)):
                if out[k] != '\n':
                    out[k] = ' '
            i = j + 1
        else:
            i += 1
    return ''.join(out)


def body_span(text, m, addr, name=None):
    """(sig_start, open_brace, close_brace) of the first top-level definition after the marker whose
    signature names `name` (any first one when name is None)"""
    k = text.find('// ORIGINAL: 0x%08X' % addr)
    if k < 0:
        return None
    i, prev = k, k
    while i < len(m):
        c = m[i]
        if c == ';':
            prev = i + 1
        elif c == '{':
            j = matching(m, i, '{', '}')
            if j is None:
                return None
            sig = prev
            while sig < i and m[sig] in ' \n\t':
                sig += 1
            st = m[sig:i]
            if '(' in st and (name is None or re.search(r'(?<![\w])~?%s\s*\(' % re.escape(name), st)):
                return sig, i, j
            i = prev = j + 1
            continue
        i += 1
    return None


def matching(m, i, o='(', c=')'):
    d = 0
    for j in range(i, len(m)):
        if m[j] == o:
            d += 1
        elif m[j] == c:
            d -= 1
            if not d:
                return j
    return None


def split_top(s, sep=','):
    out, d, cur = [], 0, ''
    for ch in s:
        if ch in '([{':
            d += 1
        elif ch in ')]}':
            d -= 1
        if ch == sep and d == 0:
            out.append(cur)
            cur = ''
        else:
            cur += ch
    if cur.strip():
        out.append(cur)
    return out


DECL = re.compile(r'^(?:const\s+|static\s+|register\s+)*(?:(?:unsigned|signed)\s+)?(?:struct\s+|class\s+|enum\s+)?'
                  r'([A-Za-z_]\w*(?:::\w+)*(?:\s*<[^;=]*?>)?)((?:\s*[*&]+\s*|\s+)(?:const\s+)?)([A-Za-z_]\w*)\s*(\[[^\]]*\])?\s*(=|;|,)')


def parse_decl(s, orig=None):
    """'T a, *b = 1;' -> (type, [(name, init, decl_text, ptr, array)]) or None. `s` is the masked
    statement; with `orig` (the same statement unmasked) the init and decl texts are the original's."""
    s = s.strip()
    o = orig.lstrip()[:len(s)] if orig is not None else s
    m = DECL.match(s)
    if not m or m.group(1) in KW - TYPES - {'const', 'static', 'unsigned', 'signed', 'struct', 'class', 'enum'}:
        return None
    if m.group(1) in ('return', 'delete', 'goto', 'case', 'else', 'new', 'throw', 'using'):
        return None
    head = o[:m.start(2)]
    b0 = m.start(2)
    rest = s[b0:].rstrip(';')
    out, d, st = [], 0, 0
    spans = []
    for i, ch in enumerate(rest):
        if ch in '([{':
            d += 1
        elif ch in ')]}':
            d -= 1
        elif ch == ',' and d == 0:
            spans.append((st, i))
            st = i + 1
    spans.append((st, len(rest)))
    for a, b in spans:
        part = rest[a:b]
        if not part.strip():
            continue
        q = re.match(r'^\s*([*&\s]*(?:const\s+)?)([A-Za-z_]\w*)\s*(\[[^\]]*\])?\s*(?:=\s*(.*))?$', part, re.S)
        if not q:
            return None
        op = o[b0 + a:b0 + b]
        init = op[q.start(4):q.end(4)] if q.group(4) is not None else None
        out.append((q.group(2), init, op, q.group(1).strip(), q.group(3)))
    return head.strip(), out


def roots(s):
    """identifier roots (not after . or ->), with positions"""
    out = []
    for q in re.finditer(r'[A-Za-z_]\w*', s):
        a = q.start()
        pre = s[:a].rstrip()
        if pre.endswith('.') or pre.endswith('->') or pre.endswith('::'):
            continue
        out.append((q.group(0), a))
    return out


def calls_in(s):
    """[(name, open_paren_index)] of calls in s"""
    out = []
    for q in re.finditer(r'([A-Za-z_]\w*)\s*\(', s):
        n = q.group(1)
        if n in KW or n in TYPES:
            continue
        out.append((n, q.end() - 1, q.start()))
    return out


class Fn:
    def __init__(self, text, addr, name=None):
        self.text = text
        self.m = mask(text)
        sp = body_span(text, self.m, addr, name)
        if not sp:
            raise ValueError('no body')
        self.sig, self.ob, self.cb = sp
        sigt = self.m[self.sig:self.ob]
        self.cls = None
        q = re.search(r'([A-Za-z_]\w*)::~?[A-Za-z_]\w*\s*\(', sigt)
        if q:
            self.cls = q.group(1)
        self.params = {}
        p0 = sigt.find('(')
        p1 = matching(sigt, p0) if p0 >= 0 else None
        if p1:
            for part in split_top(sigt[p0 + 1:p1]):
                q = re.search(r'([*&]?)\s*([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*(?:=.*)?$', part.strip())
                if q and q.group(2) not in TYPES and q.group(2) != 'void':
                    self.params[q.group(2)] = dict(ref='&' in part, ptr='*' in part)
        # lines of the body (absolute line numbers)
        self.lstart = [0] + [i + 1 for i, c in enumerate(text) if c == '\n']
        self.l0 = bisect.bisect_right(self.lstart, self.ob) - 1
        self.l1 = bisect.bisect_right(self.lstart, self.cb) - 1
        self.lines = text.split('\n')
        self.mlines = self.m.split('\n')
        # block id of each line: innermost open brace at line start
        self.block = {}
        stack = []
        for ln in range(self.l0, self.l1 + 1):
            s = self.mlines[ln]
            st = s.lstrip()
            k = 0
            while k < len(st) and st[k] == '}':
                if stack:
                    stack.pop()
                k += 1
            self.block[ln] = stack[-1] if stack else None
            for ch in st[k:]:
                if ch == '{':
                    stack.append(ln)
                elif ch == '}':
                    if stack:
                        stack.pop()
        self.body = self.m[self.ob:self.cb + 1]
        self.locals = {}
        self.ndecl = collections.Counter()
        self.cache = {}
        self.stmts = {}
        for ln in range(self.l0 + 1, self.l1):
            if self.simple(ln):
                self.stmts[ln] = self.analyse(ln)
        self.escaped = set(re.findall(r'&\s*([A-Za-z_]\w*)\b(?!\s*\()', self.body))
        for n, d in self.locals.items():
            if d['array'] or d['ref'] or d['cls']:
                self.escaped.add(n)
        for n, d in self.params.items():
            if d['ref']:
                self.escaped.add(n)

    def indent(self, ln):
        s = self.lines[ln]
        return len(s) - len(s.lstrip())

    def simple(self, ln):
        s = self.mlines[ln].strip()
        if not s.endswith(';') or '{' in s or '}' in s or not s:
            return False
        if re.match(r'(return|break|continue|goto|case|default|else|if|for|while|do|switch)\b', s):
            return False
        if s.count('(') != s.count(')'):
            return False
        p = ln - 1
        while p > self.l0 and not self.mlines[p].strip():
            p -= 1
        ps = self.mlines[p].strip()
        if not (ps.endswith(';') or ps.endswith('{') or ps.endswith('}') or ps.endswith(':') or p == self.l0):
            return False
        if re.match(r'^(if|else|for|while)\b', ps) and not ps.endswith('{') and not ps.endswith(';'):
            return False
        return True

    def analyse(self, ln):
        s = self.mlines[ln].strip()
        d = parse_decl(s, self.lines[ln])
        st = dict(line=ln, text=s, decl=None, lhs=None, writes=set(), reads=set(), calls=calls_in(s),
                  memw=False, memr=False, field=None)
        if d:
            head, parts = d
            st['decl'] = (head, parts)
            for name, init, _, ptr, arr in parts:
                self.ndecl[name] += 1
                self.locals.setdefault(name, dict(line=ln, type=head, ptr=ptr, array=bool(arr), ref='&' in ptr,
                                                  init=init, cls=bool(re.search(r'\(', name)) or False))
                st['writes'].add(name)
                if init:
                    st['reads'] |= {r for r, _ in roots(init)}
                    if re.search(r'->|\[|(^|[^\w)\]])\*', init):
                        st['memr'] = True
            if not parts:
                st['decl'] = None
            return st
        q = re.match(r'^(.*?[^=!<>+\-*/%&|^])(=|\+=|-=|\*=|/=|%=|&=|\|=|\^=|<<=|>>=)([^=].*);$', s)
        if q and q.group(1).count('(') == q.group(1).count(')'):
            lhs, op, rhs = q.group(1).strip(), q.group(2), q.group(3)
            r0 = roots(lhs)
            root = r0[0][0] if r0 else None
            st['lhs'] = lhs
            if root and re.fullmatch(r'[A-Za-z_]\w*', lhs):
                st['writes'].add(root)
                if op != '=':
                    st['reads'].add(root)
            elif root and re.fullmatch(r'[A-Za-z_]\w*\.([A-Za-z_]\w*)', lhs):
                st['writes'].add(root)
                st['reads'].add(root)
                st['field'] = (root, lhs.split('.')[1])
            else:
                st['memw'] = True
                st['reads'] |= {r for r, _ in r0}
            st['reads'] |= {r for r, _ in roots(rhs)}
            if re.search(r'->|\[|(^|[^\w)\]])\*', rhs):
                st['memr'] = True
            return st
        q = re.match(r'^(\+\+|--)?\s*([A-Za-z_]\w*)\s*(\+\+|--)?;$', s)
        if q and (q.group(1) or q.group(3)):
            st['writes'].add(q.group(2))
            st['reads'].add(q.group(2))
            return st
        st['memw'] = True    # a call statement or anything else
        st['reads'] |= {r for r, _ in roots(s)}
        return st

    def is_local(self, n):
        return (n in self.locals or n in self.params) and n not in self.escaped

    def mem(self, st):
        """(reads memory, writes memory)"""
        r = st['memr'] or any(not self.is_local(x) and x not in KW and x not in TYPES and not x.isupper()
                              and not x[0].isdigit() and x not in {c[0] for c in st['calls']} for x in st['reads'])
        w = st['memw'] or any(not self.is_local(x) for x in st['writes'])
        return r, w

    def compound(self, ln):
        """analysis of the compound statement (if/else chain, loop, block) starting at line ln in its block:
        dict like a statement plus 'end' (last line), or None when it holds a jump (return/break/continue/
        goto/case/label) or does not start one"""
        key = ('cp', ln)
        if key in self.cache:
            return self.cache[key]
        b = self.block.get(ln)
        s = self.mlines[ln].strip()
        res = None
        if s and not s.startswith('}') and ln not in self.stmts:
            end = ln
            k = ln + 1
            if s.count('(') > s.count(')'):
                # a statement or header continued on the next lines
                txt = s
                while k < self.l1 and txt.count('(') > txt.count(')'):
                    txt += self.mlines[k]
                    end = k
                    k += 1
                s = txt.strip()
            if not s.endswith('{') and not s.endswith(';'):
                end = k     # brace-less body on the next line
                k += 1
            elif s.endswith(';'):
                k = self.l1     # a multi-line simple statement: done
            while k < self.l1:
                t = self.mlines[k].strip()
                if not t:
                    k += 1
                    continue
                bk = self.block.get(k)
                deeper = bk != b and b in ([bk] + self.ancestors(k))
                if not deeper and bk != b:
                    break
                if deeper or t.startswith('}') or (t.startswith('else') and end == k - 1):
                    end = k
                    k += 1
                    continue
                break
            # balance check
            txt = '\n'.join(self.mlines[ln:end + 1])
            if txt.count('{') == txt.count('}') and txt.count('(') == txt.count(')'):
                w = set()
                for q in re.finditer(r'(?<![\w.>])([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)?(?:[-+*/%&|^]|<<|>>)?=(?!=)'
                                     r'|(?:\+\+|--)\s*([A-Za-z_]\w*)|([A-Za-z_]\w*)\s*(?:\+\+|--)', txt):
                    w.add(q.group(1) or q.group(2) or q.group(3))
                c = calls_in(txt)
                res = dict(line=ln, end=end, text=txt, decl=None, lhs=None, writes=w,
                           reads={r for r, _ in roots(txt)}, calls=c, memw=bool(c) or bool(re.search(
                               r'(->|\]|\.)\s*\w*\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)|\*\s*\w+\s*=(?!=)', txt)),
                           memr=bool(re.search(r'->|\[|(^|[^\w)\]])\*', txt)), field=None,
                           barrier=bool(re.search(r'\b(return|break|continue|goto|case|default|throw)\b'
                                                  r'|^\s*\w+\s*:(?!:)', txt, re.M)))
        self.cache[key] = res
        return res

    def item(self, ln):
        return self.stmts.get(ln) or self.compound(ln)

    def items_between(self, x, y):
        """the statement items strictly between lines x and y of one block, or None if a line is not covered"""
        it0 = self.item(x)
        out, k = [], (it0.get('end', x) if it0 else x) + 1
        while k < y:
            if not self.mlines[k].strip():
                k += 1
                continue
            if self.block.get(k) != self.block.get(x):
                return None
            it = self.item(k)
            if not it:
                return None
            end = it.get('end', k)
            if end >= y:
                return None
            out.append(k)
            k = end + 1
        return out

    def ancestors(self, ln):
        out, b = [], self.block.get(ln)
        while b is not None:
            out.append(b)
            b = self.block.get(b)
        return out

    def items_of(self, c):
        """[(start, end)] of the statement items of the block opened on line c (None if one is unparsed)"""
        key = ('io', c)
        if key in self.cache:
            return self.cache[key]
        out, k = [], c + 1
        while k < self.l1:
            t = self.mlines[k].strip()
            if not t:
                k += 1
                continue
            if self.block.get(k) != c:
                if t.startswith('}'):
                    break
                out = None
                break
            it = self.item(k)
            if not it:
                out = None
                break
            e = it.get('end', k)
            out.append((k, e))
            k = e + 1
        self.cache[key] = out
        return out

    def cover(self, ln, c):
        """start line of the item of block c that contains line ln"""
        its = self.items_of(c)
        for a, e in its or ():
            if a <= ln <= e:
                return a
        return None

    def indep(self, a, b):
        A, B = self.item(a), self.item(b)
        if not A or not B or A.get('barrier') or B.get('barrier'):
            return False
        if A['writes'] & (B['reads'] | B['writes']) or B['writes'] & A['reads']:
            return False
        if A['calls'] and B['calls']:
            return False
        ra, wa = self.mem(A)
        rb, wb = self.mem(B)
        if A['calls'] and (rb or wb):
            return False
        if B['calls'] and (ra or wa):
            return False
        if (wa and (rb or wb)) or (wb and ra):
            return False
        return True

    def src_calls(self):
        """[(name, args, line, member?, assigned local)] in text order"""
        out = []
        body = self.body
        for n, p, a in calls_in(body):
            e = matching(body, p)
            if e is None:
                continue
            pre = body[:a].rstrip()
            member = pre.endswith('->') or pre.endswith('.')
            qual = re.search(r'([A-Za-z_]\w*)::$', pre)
            if qual:
                member = qual.group(1) == self.cls
            elif not member and self.cls:
                member = None     # unqualified inside a member function: decided by the twin's name
            ln = bisect.bisect_right(self.lstart, self.ob + a) - 1
            st = self.stmts.get(ln)
            lhs = None
            if st:
                if st['decl'] and len(st['decl'][1]) == 1 and st['decl'][1][0][1]:
                    lhs = st['decl'][1][0][0]
                elif st['lhs'] and re.fullmatch(r'[A-Za-z_]\w*', st['lhs']):
                    lhs = st['lhs']
            out.append(dict(name=n, args=[x.strip() for x in split_top(body[p + 1:e])], line=ln, member=member,
                            lhs=lhs, pos=a))
        return out


# ---------------------------------------------------------------- Mac side
_md = None


def ppc():
    global _md
    if _md is None:
        import capstone
        _md = capstone.Cs(capstone.CS_ARCH_PPC, capstone.CS_MODE_32 | capstone.CS_MODE_BIG_ENDIAN)
    return _md


def regs_of(op):
    return [x.strip() for x in op.split(',')]


def macflow(mac, fn, names):
    """-> (events [(pc, name, mangled, {reg: origin})], slot_stores {off: [(pc, origin)]})"""
    start, size, _ = fn
    st = {}
    for i in range(3, 11):
        st['r%d' % i] = ('param', 'r%d' % i)
    for i in range(1, 14):
        st['f%d' % i] = ('param', 'f%d' % i)
    slotv, stores, events = {}, collections.defaultdict(list), []
    imms = collections.defaultdict(list)
    for ins in ppc().disasm(bytes(mac.code[start:start + size]), start):
        mn, ops = ins.mnemonic, regs_of(ins.op_str)
        pc = ins.address
        if mn in ('bl', 'bctrl', 'blrl'):
            if mn == 'bl':
                t = int(ins.op_str, 16)
                f = mac._by_start.get(t)
                nm_ = demangle(f[2]) if f else (mac.glue_target(t) or '@%x' % t)
                mg = f[2] if f else ''
            else:
                nm_, mg = '<indirect>', ''
            events.append((pc, nm_, mg, {r: st.get(r) for r in ['r%d' % i for i in range(3, 11)] +
                                          ['f%d' % i for i in range(1, 9)]}))
            for r in ['r0'] + ['r%d' % i for i in range(3, 13)] + ['f%d' % i for i in range(0, 14)]:
                st[r] = None
            st['r3'] = st['r4'] = st['f1'] = pc
            continue
        if not ops or not ops[0]:
            continue
        if mn.rstrip('.') in IMM_OPS and re.fullmatch(r'-?(?:0x[0-9a-f]+|\d+)', ops[-1]):
            imms[int(ops[-1], 0)].append(pc)
        if mn.startswith(STORES):
            q = re.match(r'(-?(?:0x)?[0-9a-f]+)\(r1\)', ops[-1]) if len(ops) >= 2 else None
            if q and mn not in ('stmw', 'stwu'):
                off = int(q.group(1), 0)
                o = st.get(ops[0])
                stores[off].append((pc, o))
                slotv[off] = o
            continue
        if mn.startswith(NODEST) or mn in ('blr', 'bctr'):
            continue
        d = ops[0]
        if not re.fullmatch(r'[rf]\d+', d):
            continue
        if mn in ('mr', 'mr.', 'fmr') or (mn in ('or', 'or.') and len(ops) == 3 and ops[1] == ops[2]):
            st[d] = st.get(ops[1])
        elif mn in ('addi', 'ori') and len(ops) == 3 and ops[2] == '0' and ops[1] != 'r1':
            st[d] = st.get(ops[1])
        elif mn == 'addi' and len(ops) == 3 and ops[1] == 'r1':
            st[d] = ('slot', int(ops[2], 0))
        elif mn.startswith(('lwz', 'lha', 'lhz', 'lbz', 'lfs', 'lfd')) and len(ops) == 2 and ops[1].endswith('(r1)'):
            off = int(ops[1][:-4], 0)
            st[d] = slotv.get(off, pc)
        else:
            st[d] = pc
    return events, stores, imms


def origin_pc(o, stores):
    if isinstance(o, int):
        return o
    return None


# ---------------------------------------------------------------- anchors
def last(n):
    return norm(n.split('::')[-1])


def anchors(F, mac, fn):
    names = {g[0]: g for g in mac.functions}
    events, stores, imms = macflow(mac, fn, names)
    sc = F.src_calls()
    A = [last(c['name']) for c in sc]
    B = [last(e[1]) for e in events]
    sm = difflib.SequenceMatcher(None, A, B, autojunk=False)
    cand = collections.defaultdict(list)
    lanc = {}
    slots = {}
    pairs = 0
    for t, i1, i2, j1, j2 in sm.get_opcodes():
        if t != 'equal':
            continue
        for q in range(i2 - i1):
            c, e = sc[i1 + q], events[j1 + q]
            pairs += 1
            member = c['member']
            if member is None:
                member = '::' in e[1]
            base = 4 if member else 3
            for i, a in enumerate(c['args']):
                reg = 'r%d' % (base + i)
                if reg not in e[3]:
                    break
                o = e[3][reg]
                if re.fullmatch(r'[A-Za-z_]\w*', a) and a in F.locals:
                    p = origin_pc(o, stores)
                    if p is not None and p != e[0]:
                        cand[a].append(p)
                        dl = [k for k in deflines(F, a) if k < c['line']]
                        if dl:
                            lanc[dl[-1]] = min(lanc.get(dl[-1], (p, a)), (p, a))
                    elif p == e[0]:
                        pass
                q2 = re.fullmatch(r'&\s*([A-Za-z_]\w*)', a)
                if q2 and q2.group(1) in F.locals and isinstance(o, tuple) and o[0] == 'slot':
                    slots[q2.group(1)] = o[1]
            if c['lhs'] and c['lhs'] in F.locals:
                cand[c['lhs']].append(e[0])
                lanc[c['line']] = min(lanc.get(c['line'], (e[0], c['lhs'])), (e[0], c['lhs']))
    anc = {}
    fanc = {}
    fd = first_def(F)
    for n, v in cand.items():
        own = sorted(ln for ln, (_, x) in lanc.items() if x == n)
        dl = deflines(F, n)
        if n in fd and fd[n] in lanc and lanc[fd[n]][1] == n:
            anc[n] = lanc[fd[n]][0]
        elif own and dl and own[0] == dl[0]:
            anc[n] = lanc[own[0]][0]
        elif not dl:
            anc[n] = min(v)
    for n, off in slots.items():
        sz = 16 if re.search(r'RECT|Rect', F.locals[n]['type']) else 8 if 'POINT' in F.locals[n]['type'] else 4
        ps = [p for k, v in stores.items() if off <= k < off + sz for p, _ in v]
        if ps:
            anc[n] = min(ps + ([anc[n]] if n in anc else []))
        for fld, fo in FIELD_OFF.items():
            if sz >= 16 and stores.get(off + fo):
                fanc[(n, fld)] = stores[off + fo][0][0]
    # literal anchors: a statement holding a literal (|K| >= 2) that occurs once in our body and once as
    # an immediate in the twin
    lits = collections.Counter(int(x, 0) for x in re.findall(r'(?<![\w.])(0x[0-9a-fA-F]+|\d+)(?![\w.])', F.body))
    for ln, st in F.stmts.items():
        if ln in lanc:
            continue
        for x in re.findall(r'(?<![\w.])(0x[0-9a-fA-F]+|\d+)(?![\w.])', st['text']):
            k = int(x, 0)
            neg = re.search(r'-\s*%s(?![\w.])' % re.escape(x), st['text'])
            if abs(k) < 2 or lits[k] != 1:
                continue
            pcs = imms.get(-k if neg else k, []) + (imms.get(k, []) if neg else [])
            if len(pcs) == 1:
                who = st['lhs'] or (st['decl'][1][0][0] if st['decl'] else 'K%d' % k)
                lanc[ln] = (pcs[0], who)
                if who in F.locals and who not in anc and fd.get(who) == ln:
                    anc[who] = pcs[0]
                break
    for (n, fld), pc in fanc.items():
        for ln, st in F.stmts.items():
            if st['field'] == (n, fld):
                lanc.setdefault(ln, (pc, '%s.%s' % (n, fld)))
                break
    return anc, fanc, dict(pairs=pairs, src_calls=len(sc), mac_calls=len(events), slots=slots, lanc=lanc)


def deflines(F, n):
    """body lines that assign n (any statement form), ascending"""
    key = ('dl', n)
    if key not in F.cache:
        rx = re.compile(r'(?<![\w.>])%s\s*(?:\[[^\]]*\]\s*)?(?:[-+*/%%&|^]|<<|>>)?=(?!=)|(?:\+\+|--)\s*%s\b|\b%s\s*(?:\+\+|--)'
                        % ((re.escape(n),) * 3))
        out = [ln for ln in range(F.l0, F.l1 + 1) if rx.search(F.mlines[ln])]
        if n in F.locals and F.locals[n]['line'] not in out and F.locals[n]['init']:
            out.append(F.locals[n]['line'])
        F.cache[key] = sorted(out)
    return F.cache[key]


def first_def(F):
    """local -> line of its first definition statement (simple statements only)"""
    fd = {}
    for ln in sorted(F.stmts):
        st = F.stmts[ln]
        for w in st['writes']:
            if w in F.locals and w not in fd:
                if st['decl'] and not any(p[0] == w and p[1] for p in st['decl'][1]):
                    continue
                fd[w] = ln
    # a first definition inside a compound statement line counts as a barrier: drop it
    return fd


# ---------------------------------------------------------------- variants
def move(lines, i, j):
    """move line i to sit before line j (j may be i+..+1 past it)"""
    new = lines[:]
    ln = new.pop(i)
    new.insert(j if j < i else j - 1, ln)
    return new


def variants(F, anc, fanc, lanc=None):
    out = []
    L = F.lines
    fd = first_def(F)
    # statement anchors: first definitions of anchored locals and RECT field stores
    sa = {ln: v for ln, v in (lanc or {}).items() if ln in F.stmts}
    ks = sorted(sa)
    seen = set()
    for x in ks:
        for y in ks:
            if not x < y or y - x > 60 or not sa[y][0] < sa[x][0]:
                continue
            # our x before y; the twin computes y first. C: the deepest block holding both.
            bx = [F.block.get(x)] + ancestors(F, x)
            by_ = [F.block.get(y)] + ancestors(F, y)
            C = next((b for b in bx if b in by_), None)
            if C is None:
                continue
            xs = x if F.block.get(x) == C else F.cover(x, C)
            ys = y if F.block.get(y) == C else F.cover(y, C)
            if xs is None or ys is None or xs == ys:
                continue
            ye = F.item(ys).get('end', ys)
            between = F.items_between(xs, ys)
            if between is None:
                continue
            # move x down after y's item
            if xs == x and all(F.indep(x, k) for k in between + [ys]):
                key = 'S %s>%s L%d->L%d' % (sa[x][1], sa[y][1], x + 1, ye + 1)
                if key not in seen:
                    seen.add(key)
                    out.append((key, move(L, x, ye + 1), {x, ye}))
            # move y up before x's item
            if ys == y and all(F.indep(y, k) for k in [xs] + between):
                key = 'S %s<%s L%d->L%d' % (sa[y][1], sa[x][1], y + 1, xs + 1)
                if key not in seen:
                    seen.add(key)
                    out.append((key, move(L, y, xs), {xs, y}))
    # declarations
    dl = {}
    for n, d in F.locals.items():
        dl.setdefault(d['line'], []).append(n)
    pure = {}
    for ln, ns in dl.items():
        st = F.stmts.get(ln)
        if not st or not st['decl']:
            continue
        ok = all(not p[1] or re.fullmatch(r'-?\s*(?:0x[0-9a-fA-F]+|\d+)[uUlL]*|NULL|true|false', p[1].strip())
                 for p in st['decl'][1])
        pure[ln] = ok
    for a in F.locals:
        for b in F.locals:
            if a == b or a not in anc or b not in anc or not anc[a] < anc[b]:
                continue
            la, lb = F.locals[a]['line'], F.locals[b]['line']
            if la == lb:
                st = F.stmts.get(la)
                if not st or not st['decl'] or not pure.get(la):
                    continue
                names = [p[0] for p in st['decl'][1]]
                if names.index(a) < names.index(b):
                    continue
                parts = list(st['decl'][1])
                pa = parts.pop(names.index(a))
                parts.insert(names.index(b), pa)
                orig = L[la]
                head, _ = st['decl']
                ind = orig[:len(orig) - len(orig.lstrip())]
                cmt = orig[len(orig.split(';')[0]) + 1:] if ';' in orig else ''
                newl = ind + head + ' ' + ', '.join(p[2].strip() for p in parts) + ';' + cmt
                if parse_decl(newl.strip().split('//')[0]) is None:
                    continue
                new = L[:]
                new[la] = newl
                out.append(('D %s<%s L%d' % (a, b, la + 1), new, {la}))
            elif la > lb and F.block.get(la) == F.block.get(lb) and pure.get(la) and len(dl[la]) == 1:
                between = [k for k in range(lb, la) if F.mlines[k].strip()]
                rx = re.compile(r'\b%s\b' % re.escape(a))
                if all(k in F.stmts and F.stmts[k]['decl'] and F.block.get(k) == F.block.get(la)
                       and not rx.search(F.mlines[k]) for k in between):
                    out.append(('D %s<%s L%d->L%d' % (a, b, la + 1, lb + 1), move(L, la, lb), {la, lb}))
    # DALL: sort each run of adjacent pure single-declarator lines by anchor
    new = L[:]
    changed = False
    runs, cur = [], []
    for ln in range(F.l0 + 1, F.l1):
        if ln in pure and pure[ln] and len(dl.get(ln, ())) == 1 and (not cur or (cur[-1] == ln - 1 and F.block.get(ln) == F.block.get(cur[-1]))):
            cur.append(ln)
        else:
            if len(cur) > 1:
                runs.append(cur)
            cur = [ln] if ln in pure and pure[ln] and len(dl.get(ln, ())) == 1 else []
    if len(cur) > 1:
        runs.append(cur)
    for run in runs:
        ns = [(dl[ln][0], ln) for ln in run]
        known = [x for x in ns if x[0] in anc]
        srt = iter(sorted(known, key=lambda x: anc[x[0]]))
        order = [next(srt) if x[0] in anc else x for x in ns]
        if [x[1] for x in order] != run:
            for ln, (_, src) in zip(run, order):
                new[ln] = L[src]
            changed = True
    if changed:
        out.append(('DALL', new, set()))
    out += decl_hoists(F, anc, pure)
    return out


LITERAL = re.compile(r'-?\s*(?:0x[0-9a-fA-F]+|\d+)[uUlL]*|NULL|true|false')


def ancestors(F, ln):
    out, b = [], F.block.get(ln)
    while b is not None:
        out.append(b)
        b = F.block.get(b)
    return out


def pure_declarator(F, n):
    """(line, standalone declaration text) of a local declared once without a (non-literal) initializer"""
    d = F.locals.get(n)
    if not d or F.ndecl[n] != 1:
        return None
    st = F.stmts.get(d['line'])
    if not st or not st['decl']:
        return None
    head, parts = st['decl']
    p = [x for x in parts if x[0] == n]
    if not p or (p[0][1] and not LITERAL.fullmatch(p[0][1].strip())):
        return None
    _, init, txt, ptr, arr = p[0]
    return d['line'], '%s %s;' % (head, txt.strip())


SCALAR = re.compile(r'(?:(?:unsigned|signed)\s+)?(?:int|char|short|long|BOOL|BYTE|WORD|DWORD|UINT|LONG|u?int(?:8|16|32)_t|'
                    r'size_t|bool|float|double|[A-Z]\w*|[a-z_]\w*_t)$')


def split_declarator(F, n):
    """(line, `T n;`, residual `n = init;` line) for a scalar or pointer local declared once, alone, with a
    non-literal initializer (not const/static, not a reference, an array or a brace initializer)"""
    d = F.locals.get(n)
    if not d or F.ndecl[n] != 1:
        return None
    ln = d['line']
    st = F.stmts.get(ln)
    if not st or not st['decl'] or len(st['decl'][1]) != 1:
        return None
    head, parts = st['decl']
    name, init, txt, ptr, arr = parts[0]
    if not init or arr or '&' in ptr or re.search(r'\b(const|static|register)\b', head) or init.strip().startswith('{'):
        return None
    if not ptr and not SCALAR.match(head.split()[-1] if head.split() else ''):
        return None
    if not ptr and head.split()[-1][0].isupper() and head.split()[-1] not in TYPES:
        return None     # a class or struct type: its initializer may be a copy constructor
    orig = F.lines[ln]
    ind = orig[:len(orig) - len(orig.lstrip())]
    cmt = orig[orig.index(';', len(ind) + len(head)) + 1:] if ';' in orig else ''
    mo = F.mlines[ln]
    semi = mo.rindex(';')
    eq = mo.index('=', len(ind) + len(head))
    resid = ind + name + ' = ' + orig[eq + 1:semi].strip() + ';' + orig[semi + 1:]
    return ln, '%s %s%s;' % (head, ptr, name), resid


def remove_declarator(F, L, n, drop=None):
    """L with n (and the names in drop on the same line) dropped from its declaration (the line removed
    when no declarator is left)"""
    d = F.locals[n]
    ln = d['line']
    head, parts = F.stmts[ln]['decl']
    drop = set(drop or ()) | {n}
    rest = [x for x in parts if x[0] not in drop]
    new = L[:]
    if not rest:
        new[ln] = None
    else:
        orig = L[ln]
        ind = orig[:len(orig) - len(orig.lstrip())]
        cmt = orig[len(orig.split(';')[0]) + 1:]
        new[ln] = ind + head + ' ' + ', '.join(x[2].strip() for x in rest) + ';' + cmt
    return new


def decl_hoists(F, anc, pure):
    """D^: a Mac-earlier local's pure declaration moved (split out of its declaration if needed) to the line
    before the declaration of a Mac-later local declared before it, in the same or an enclosing block.
    DTOP: every pure declaration of the anchored locals, one per line, in Mac order before the first
    declaration of the outermost block."""
    out = []
    L = F.lines
    names = sorted((n for n in F.locals if n in anc), key=lambda n: anc[n])
    for a in names:
        pa = pure_declarator(F, a)
        sp = None if pa else split_declarator(F, a)
        if not pa and not sp:
            continue
        if sp:
            pa = sp[:2]
        for b in names:
            if not anc[a] < anc[b]:
                continue
            lb, la = F.locals[b]['line'], pa[0]
            if not lb < la:
                continue
            if F.block.get(lb) not in [F.block.get(la)] + ancestors(F, la):
                continue
            if F.block.get(lb) != F.block.get(la) and F.locals[a]['init']:
                continue
            rx = re.compile(r'\b%s\b' % re.escape(a))
            if any(rx.search(F.mlines[k]) for k in range(lb, la)):
                continue
            st = F.stmts[la]
            if la != lb and len(st['decl'][1]) == 1 and all(
                    k in F.stmts and F.stmts[k]['decl'] for k in range(lb, la) if F.mlines[k].strip()):
                continue    # plain line move: already a D variant
            if sp:
                new = L[:]
                new[la] = sp[2]
            else:
                new = remove_declarator(F, L, a)
            ind = L[lb][:len(L[lb]) - len(L[lb].lstrip())]
            new[lb] = ind + pa[1] + '\n' + (new[lb] if new[lb] is not None else '')
            out.append(('%s %s<%s L%d->L%d' % ('DS' if sp else 'D^', a, b, la + 1, lb + 1),
                        [x for x in new if x is not None], {la, lb}))
    # DTOP
    top = [ln for ln in sorted(F.stmts) if F.stmts[ln]['decl'] and F.block.get(ln) == F.l0]
    if top:
        first = top[0]
        movable = [n for n in names if pure_declarator(F, n) and F.block.get(F.locals[n]['line']) == F.l0
                   and not any(re.search(r'\b%s\b' % re.escape(n), F.mlines[k])
                               for k in range(first, F.locals[n]['line']))]
        if len(movable) > 1:
            new = L[:]
            for n in movable:
                new = remove_declarator(F, new, n, movable)
            ind = L[first][:len(L[first]) - len(L[first].lstrip())]
            block = '\n'.join(ind + pure_declarator(F, n)[1] for n in movable)
            new[first] = block + ('\n' + new[first] if new[first] is not None else '')
            out.append(('DTOP', [x for x in new if x is not None], set()))
    return out


# ---------------------------------------------------------------- driver
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--rungs', default=os.path.join(R, 'build/recovery/rungs/rungs.json'))
    ap.add_argument('--rung', default='5,6,7')
    ap.add_argument('--addr')
    ap.add_argument('--unit')
    ap.add_argument('--max-rows', type=int, default=10 ** 9)
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--show', action='store_true')
    ap.add_argument('--json')
    ap.add_argument('--emit')
    ap.add_argument('--no-combine', action='store_true')
    a = ap.parse_args()
    rows = json.load(open(a.rungs))
    want = {int(x, 16) for x in (a.addr or '').split(',') if x}
    rs = {int(x) for x in a.rung.split(',')}
    work = [r for r in rows if 'addr' in r and not r.get('exact') and (int(r['addr'], 16) in want if want else r.get('rung') in rs)
            and (r.get('diff') or 0) <= a.max_rows and (not a.unit or any(u in r['unit'] for u in a.unit.split(',')))]
    work.sort(key=lambda r: (r.get('diff') or 0))
    mac = Pef(MCD.MAC)
    by = collections.defaultdict(list)
    for f in mac.functions:
        by[norm(demangle(f[2]))].append(f)
    texts = {}
    jobs = int(os.environ.get('FE_JOBS', '5'))
    base = int(fe.PFX)
    lanes = list(range(base, base + jobs))
    lock = threading.Lock()

    def ev(unit, ad, lo, hi, text):
        with lock:
            pfx = lanes.pop()
        try:
            return sdeck.evaluate(unit[4:], ad, lo, hi, text, pfx)
        except Exception:
            return None
        finally:
            with lock:
                lanes.append(pfx)

    report = []
    for r in work:
        unit = r['unit']
        ad = int(r['addr'], 16)
        text = texts.get(unit) or open(os.path.join(R, unit), encoding='latin-1').read()
        texts[unit] = text
        idn = fe.ident(text, ad)
        if not idn:
            continue
        sym, lo, hi = idn
        tw = by.get(norm(msvc_name(callees.norm_ours(sym))))
        if not tw:
            continue
        try:
            bn = msvc_name(callees.norm_ours(sym)).split('::')
            bn = bn[-2] if bn[-1] in ('<ctor>', '<dtor>') else bn[-1]
            F = Fn(text, ad, bn)
        except Exception as e:
            print('%s %s skip: %s' % (r['addr'], msvc_name(sym), e))
            continue
        best = None
        for t in tw:
            an, fa, info = anchors(F, mac, t)
            if best is None or info['pairs'] > best[2]['pairs']:
                best = (an, fa, info, t)
        an, fa, info, t = best
        fd = first_def(F)
        inv = sorted((x, y) for x in an for y in an if an[x] < an[y] and x in fd and y in fd and fd[x] > fd[y])
        dinv = sorted((x, y) for x in an for y in an if an[x] < an[y] and F.locals[x]['line'] > F.locals[y]['line'])
        vs = variants(F, an, fa, info['lanc'])
        rec = dict(unit=unit, addr=r['addr'], sym=sym, rung=r.get('rung'), rows=r.get('diff'), mac=t[2],
                   pairs=info['pairs'], src_calls=info['src_calls'], mac_calls=info['mac_calls'],
                   anchors={k: '0x%X' % v for k, v in sorted(an.items(), key=lambda kv: kv[1])},
                   fields={'%s.%s' % k: '0x%X' % v for k, v in fa.items()},
                   inversions=['%s<%s' % p for p in inv], decl_inversions=['%s<%s' % p for p in dinv],
                   variants=len(vs))
        head = '%s %-40s r%s rows %-4s pairs %d/%d anchored %d inv %d dinv %d variants %d' % (
            r['addr'], msvc_name(sym)[:40], r.get('rung'), r.get('diff'), info['pairs'], info['src_calls'],
            len(an), len(inv), len(dinv), len(vs))
        print(head, flush=True)
        if a.show or a.list:
            print('    anchors', ' '.join('%s@%s' % kv for kv in rec['anchors'].items()))
            if inv:
                print('    first-def inversions', ' '.join(rec['inversions']))
            if dinv:
                print('    decl inversions', ' '.join(rec['decl_inversions']))
            for k, _, _ in vs:
                print('    variant', k)
        if a.list or not vs:
            report.append(rec)
            continue
        b0 = ev(unit, ad, lo, hi, text)
        res = {}
        texts_v = {k: '\n'.join(v) for k, v, _ in vs}
        with ThreadPoolExecutor(jobs) as ex:
            for k, kv in zip(texts_v, ex.map(lambda k: ev(unit, ad, lo, hi, texts_v[k]), list(texts_v))):
                res[k] = kv
        wins = sorted([(v, k) for k, v in res.items() if v is not None and b0 is not None and v < b0])
        # combine non-overlapping winners greedily
        if wins and len(wins) > 1 and not a.no_combine:
            spans = {k: s for k, _, s in vs}
            L = list(F.lines)
            cur, used, ck = None, set(), []
            for v, k in wins:
                if k == 'DALL' or spans[k] & used or not k.startswith(('S', 'D')):
                    continue
                trial = [x for x in ck] + [k]
                # re-derive by applying moves in order to the original text: use the stored variant diff
                txt = combine(F, vs, trial)
                if txt is None:
                    continue
                kv = ev(unit, ad, lo, hi, txt)
                if kv is not None and kv < (cur[0] if cur else v) or (cur is None and kv is not None and kv <= v):
                    cur, ck = (kv, txt), trial
                    used |= spans[k]
            if cur and len(ck) > 1:
                res['C ' + ' + '.join(ck)] = cur[0]
                texts_v['C ' + ' + '.join(ck)] = cur[1]
                wins = sorted([(v, k) for k, v in res.items() if v is not None and v < b0])
        rec['base'] = b0
        rec['scores'] = {k: v for k, v in res.items()}
        if a.show:
            for k, v in sorted(res.items(), key=lambda kv: (kv[1] is None, kv[1] or ())):
                print('    %s %s' % (v, k))
        rec['wins'] = [dict(key=k, score=v) for v, k in wins]
        print('    base %s  best %s' % (b0, wins[0] if wins else '-'), flush=True)
        for n, (v, k) in enumerate(wins[:6]):
            print('    WIN %s %s' % (v, k))
            if a.emit:
                os.makedirs(a.emit, exist_ok=True)
                p = os.path.join(a.emit, '%s_%d.cpp' % (r['addr'], n))
                open(p, 'w', encoding='latin-1').write(texts_v[k])
        report.append(rec)
    if a.json:
        json.dump(report, open(a.json, 'w'), indent=1)
    nw = sum(1 for r in report if r.get('wins'))
    print('MACORDER: %d functions with a twin, %d with variants, %d with wins' % (
        len(report), sum(1 for r in report if r['variants']), nw))


def combine(F, vs, keys):
    """apply several single moves (by their line maps) to the original text"""
    L = list(range(len(F.lines)))
    perm = L
    for k in keys:
        v = [x for x in vs if x[0] == k][0]
        if k.startswith('D') and '->' not in k:
            return None
        # recover the line permutation of this variant against the original
        m = re.search(r'L(\d+)->L(\d+)', k)
        if not m:
            return None
        i, j = int(m.group(1)) - 1, int(m.group(2)) - 1
        tgt = j + 1 if '>' in k.split()[1] and k.startswith('S') else j
        pi, pj = perm.index(i), perm.index(j)
        tj = pj + 1 if tgt == j + 1 else pj
        perm = move(perm, pi, tj)
    return '\n'.join(F.lines[x] for x in perm)


if __name__ == '__main__':
    main()
