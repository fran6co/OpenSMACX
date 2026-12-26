#!/usr/bin/env python3
"""macmaskscan.py [--from FEALL.json | --census SUMMARY.md] [--addr A,..] [unit ..] [--all-tests] [--json F]

Mac-twin bit-test shape vs our source (BACKEND §134 lever, mt r70). VC6 folds `(x & A) != 0 || (x & B) != 0`
into one `test x,A|B`, yet the folded test's IL shape is an allocation input (give_hints 530 -> 128). The
Mac twin (CodeWarrior PPC) does not fold: each source test stays one `andi.`/`andis.`/`rlwinm.`/`and.`. So the
Mac's test groups show the original condition structure where the image cannot.

Mac side: for every twin, each record-form mask test (`andi.`, `andis.`, `rlwinm.`/`clrlwi.`/`clrrwi.` with
shift 0, `and.` with a register whose constant is tracked through li/lis/ori/addi) is keyed by its source
register and that register's defining instruction; tests of one load are a group.
Source side: every integer constant used as an `&` operand in the function body (`x & K`, `x & (A | B)`,
`x & ~K` skipped), names resolved through src enums/#defines/static consts.

Leads:
  SPLIT  a Mac group tests masks m1..mk separately (k >= 2) on one load and our body has one mask equal to
         the OR of two or more of them: write the Mac's separate tests (`(x & m1) != 0 || (x & m2) != 0`).
  MERGE  a Mac test uses one multi-bit mask M and our body has no M but two or more masks whose OR is M:
         write one combined test.
  PART   a Mac group tests m1..mk on one load and our body tests a mask equal to one mi together with a mask
         that is the OR of the others (a partly split condition): check the grouping.
SPLIT/PART skip a mask the Mac twin also tests as one mask anywhere in the function (the combined spelling
exists there). Screen only: the 2003 Mac source can differ from the 1999 Windows one; fe decides."""
import argparse, collections, glob, json, os, re, sys
H = os.path.dirname(os.path.abspath(__file__))
T = os.path.dirname(H)
sys.path.insert(0, T)
sys.path.insert(0, H)
import fe  # noqa: E402
from witness.pef import Pef, demangle  # noqa: E402
from witness.w1 import msvc_name, norm  # noqa: E402
import callees  # noqa: E402

R = fe.R
MAC = os.path.join(fe.MAIN, '.opensmacx/witness/mac/acx/Alien Crossfire')
MARK = re.compile(r'// ORIGINAL: 0x([0-9A-F]{8}) (\S+) 0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)')
M32 = 0xFFFFFFFF


def nm(sym):
    return norm(msvc_name(callees.norm_ours(sym)))


def ppc_mask(mb, me):
    """PPC rlwinm mask MB..ME (bit 0 = MSB), wrapping when mb > me"""
    def rng(a, b):
        return sum(1 << (31 - i) for i in range(a, b + 1))
    return rng(mb, me) if mb <= me else (rng(mb, 31) | rng(0, me)) & M32


def imm(s):
    s = s.strip()
    return int(s, 16) if s.lower().lstrip('-').startswith('0x') else int(s)


def mac_tests(mac, fn):
    """[(pc, srcreg, defpc, mask, insn)] of record-form mask tests in one Mac function"""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_PPC, capstone.CS_MODE_32 | capstone.CS_MODE_BIG_ENDIAN)
    const = {}          # reg -> constant value or None
    defpc = {}          # reg -> pc of last definition
    out = []
    for i in md.disasm(bytes(mac.code[fn[0]:fn[0] + fn[1]]), fn[0]):
        mn, ops = i.mnemonic, [o.strip() for o in i.op_str.split(',')]
        test = None
        if mn == 'andi.' and len(ops) == 3:
            test = (ops[1], imm(ops[2]) & 0xFFFF)
        elif mn == 'andis.' and len(ops) == 3:
            test = (ops[1], (imm(ops[2]) & 0xFFFF) << 16)
        elif mn == 'rlwinm.' and len(ops) == 5 and imm(ops[2]) == 0:
            test = (ops[1], ppc_mask(imm(ops[3]), imm(ops[4])))
        elif mn == 'clrlwi.' and len(ops) == 3:
            test = (ops[1], M32 >> imm(ops[2]))
        elif mn == 'clrrwi.' and len(ops) == 3:
            test = (ops[1], (M32 << imm(ops[2])) & M32)
        elif mn == 'and.' and len(ops) == 3:
            for a, b in ((ops[1], ops[2]), (ops[2], ops[1])):
                if const.get(b) is not None:
                    test = (a, const[b])
                    break
        if test and test[1]:
            out.append((i.address, test[0], defpc.get(test[0]), test[1], '%s %s' % (mn, i.op_str)))
        # register definitions (first operand of most integer instructions)
        if not ops or not ops[0].startswith('r') or mn.startswith(('st', 'cmp', 'b', 'tw', 'mt')):
            continue
        d = ops[0]
        v = None
        try:
            if mn == 'li':
                v = imm(ops[1]) & M32
            elif mn == 'lis':
                v = (imm(ops[1]) << 16) & M32
            elif mn == 'ori' and ops[1] == d and const.get(d) is not None:
                v = const[d] | (imm(ops[2]) & 0xFFFF)
            elif mn == 'addi' and ops[1] == d and const.get(d) is not None:
                v = (const[d] + imm(ops[2])) & M32
        except ValueError:
            v = None
        if mn in ('andi.', 'andis.', 'rlwinm.', 'clrlwi.', 'clrrwi.', 'and.') and d == (test or ('',))[0]:
            pass
        const[d] = v
        defpc[d] = i.address
    return out


def mac_groups(tests):
    g = collections.OrderedDict()
    for pc, r, dp, m, ins in tests:
        g.setdefault((r, dp), []).append((pc, m, ins))
    return list(g.values())


def load_consts():
    """name -> int from src enums, #defines and integer consts (best effort)"""
    raw = {}
    for f in [q for d in ('/game/', '/libs/') for q in glob.glob(R + d + '**/*.h', recursive=True)] + [q for d in ('/game/', '/libs/') for q in glob.glob(R + d + '**/*.cpp', recursive=True)]:
        t = open(f, encoding='latin-1').read()
        t = re.sub(r'//[^\n]*', '', t)
        for m in re.finditer(r'#define\s+([A-Za-z_]\w*)\s+([^\n]+)', t):
            raw.setdefault(m.group(1), m.group(2).strip())
        for m in re.finditer(r'enum\b[^{;]*\{([^}]*)\}', t):
            prev = None
            for item in m.group(1).split(','):
                item = item.strip()
                if not item:
                    continue
                if '=' in item:
                    n, v = item.split('=', 1)
                    raw.setdefault(n.strip(), v.strip())
                    prev = n.strip()
                elif re.fullmatch(r'[A-Za-z_]\w*', item):
                    raw.setdefault(item, '(%s)+1' % prev if prev else '0')
                    prev = item
        for m in re.finditer(r'const\s+(?:unsigned\s+)?(?:int|long|DWORD|uint32_t)\s+([A-Za-z_]\w*)\s*=\s*([^;]+);', t):
            raw.setdefault(m.group(1), m.group(2).strip())
    vals = {}

    def ev(n, depth=0):
        if n in vals:
            return vals[n]
        if depth > 20 or n not in raw:
            return None
        e = raw[n]
        vals[n] = None
        v = const_eval(e, lambda k: ev(k, depth + 1))
        vals[n] = v
        return v
    for n in list(raw):
        ev(n)
    return {k: v for k, v in vals.items() if v is not None}


def const_eval(e, lookup):
    e = re.sub(r'(0[xX][0-9A-Fa-f]+|\d+)[uUlL]+', r'\1', e.strip())
    names = set(re.findall(r'[A-Za-z_]\w*', re.sub(r'0[xX][0-9A-Fa-f]+', '', e)))
    env = {}
    for n in names:
        if n in ('unsigned', 'int', 'long', 'DWORD'):
            e = re.sub(r'\(\s*%s\s*\)' % n, '', e)
            continue
        v = lookup(n)
        if v is None:
            return None
        env[n] = v
    if re.search(r'[^\w\s()|&^~<>+\-*/x]', e) or '//' in e:
        return None
    try:
        v = eval(e, {'__builtins__': {}}, env)
    except Exception:
        return None
    return v & M32 if isinstance(v, int) else None


def body_of(text, pos):
    """the function body starting at the first '{' after pos (braces matched, comments/strings skipped)"""
    i, n = pos, len(text)
    while i < n and text[i] != '{':
        if text.startswith('//', i):
            i = text.find('\n', i)
            i = n if i < 0 else i
        elif text.startswith('/*', i):
            i = text.find('*/', i) + 2
        else:
            i += 1
    depth, j = 0, i
    while j < n:
        c = text[j]
        if text.startswith('//', j):
            j = text.find('\n', j)
            j = n if j < 0 else j
            continue
        if text.startswith('/*', j):
            j = text.find('*/', j) + 2
            continue
        if c in '"\'':
            k = j + 1
            while k < n and text[k] != c:
                k += 2 if text[k] == '\\' else 1
            j = k + 1
            continue
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                return i, j + 1
        j += 1
    return i, n


OPND = re.compile(r'(?<![&|])&(?![&=])\s*(\((?:[^()]|\([^()]*\))*\)|~?\s*[A-Za-z_0-9]\w*)')


LEFT = re.compile(r'([A-Za-z_]\w*(?:\s*(?:\.|->)\s*\w+|\s*\[[^\[\]]*\]|\s*\([^()]*\))*)\s*$')


def src_masks(text, lo, hi, consts):
    """[(line, mask, spelling, left operand)] of constant `&` operands in text[lo:hi]"""
    out = []
    body = text[lo:hi]
    clean = re.sub(r'//[^\n]*', lambda m: ' ' * len(m.group(0)), body)
    for m in OPND.finditer(clean):
        s = m.group(1).strip()
        if s.startswith('~'):
            continue
        # unary address-of: preceded by an operator, '(' or ','
        k = m.start() - 1
        while k >= 0 and clean[k] in ' \t\n':
            k -= 1
        if k < 0 or clean[k] in '(,=!?:;{}+-*/<>|&':
            continue
        v = const_eval(s.strip('()') if s.startswith('(') else s, lambda n: consts.get(n))
        if v is None or v == 0:
            continue
        line = text.count('\n', 0, lo + m.start()) + 1
        lm = LEFT.search(clean[max(0, m.start() - 200):m.start()])
        out.append((line, v, s, re.sub(r'\s+', '', lm.group(1)) if lm else '?'))
    return out


def subsets_or(masks, target):
    """a combination (>= 2) of distinct masks whose OR is target, smallest first"""
    ms = sorted(set(masks))
    best = None
    n = len(ms)
    if n > 16:
        ms = [x for x in ms if x & target == x]
        n = len(ms)
    for bits in range(1, 1 << min(n, 16)):
        pick = [ms[i] for i in range(n) if bits >> i & 1]
        if len(pick) < 2:
            continue
        acc = 0
        for x in pick:
            acc |= x
        if acc == target and all(x & target == x for x in pick):
            if best is None or len(pick) < len(best):
                best = pick
    return best


def scan(addr, sym, path, text, pos, mac, mac_by, consts, span=None):
    tw = mac_by.get(nm(sym))
    if not tw:
        return None, []
    lo, hi = body_of(text, pos)
    ours = src_masks(text, lo, hi, consts)
    our_vals = collections.defaultdict(list)
    for ln, v, s, left in ours:
        our_vals[v].append((ln, s, left))
    leads = []
    singles = set()
    for fn in tw:
        singles |= {m for _, _, _, m, _ in mac_tests(mac, fn)}
    for fn in tw:
        tests = mac_tests(mac, fn)
        groups = mac_groups(tests)
        for g in groups:
            ms = [m for _, m, _ in g]
            if len(set(ms)) >= 2:
                for v, where in our_vals.items():
                    sub = subsets_or(ms, v)
                    if sub and v not in singles:
                        leads.append(('SPLIT', v, where, ['%x %s' % (pc, ins) for pc, _, ins in g]))
                    elif v in ms:
                        rest = [x for x in ms if x != v]
                        for w, wh in our_vals.items():
                            if w != v and len(rest) >= 2 and subsets_or(rest, w) and w not in singles:
                                leads.append(('PART', w, wh, ['%x %s' % (pc, ins) for pc, _, ins in g]))
        for pc, r, dp, m, ins in tests:
            if bin(m).count('1') < 2 or m in our_vals:
                continue
            by_left = collections.defaultdict(set)
            for v, wh in our_vals.items():
                if v & m == v:
                    for w in wh:
                        by_left[w[2]].add(v)
            for left, vs in by_left.items():
                sub = subsets_or(list(vs), m)
                if sub and left != '?':
                    leads.append(('MERGE', m, [w for x in sub for w in our_vals[x] if w[2] == left],
                                  ['%x %s' % (pc, ins)]))
    # image side: a multi-bit `test` immediate the image uses but our source never spells as one mask
    # (ours writes separate tests that VC6 folded, or a different grouping); FOLD when the Mac twin tests the
    # same bits separately (the split may be original), IMGONLY when the Mac twin also has the one mask.
    if span:
        singles_all = set()
        for fn in tw:
            singles_all |= {m for _, _, _, m, _ in mac_tests(mac, fn)}
        for ins in fe.md.disasm(fe.imgbytes(*span), span[0]):
            if ins.mnemonic != 'test' or ',' not in ins.op_str:
                continue
            src = ins.op_str.split(',')[-1].strip()
            if not re.fullmatch(r'0x[0-9a-f]+|\d+', src):
                continue
            v = int(src, 0) & M32
            dst = ins.op_str.split(',')[0].strip()
            if dst in ('ah', 'bh', 'ch', 'dh'):
                v <<= 8           # high-byte register: the mask's second byte
            elif dst.startswith('byte ptr') and re.search(r'\+ 0x[0-9a-f]*[1-3]\]$', dst):
                continue          # byte at an odd displacement: the mask's byte lane is unknown
            if v in (0xFF, 0xFFFF, M32) or bin(v).count('1') < 2 or v in our_vals or (~v & M32) in our_vals:
                continue
            sub = subsets_or([w for w in our_vals if w & v == w], v)
            if sub:
                kind = 'IMGONLY' if v in singles_all else 'FOLD'
                leads.append((kind, v, [w for x in sub for w in our_vals[x]], ['img %x %s %s' % (ins.address, ins.mnemonic, ins.op_str)]))
    # dedupe
    seen, uniq = set(), []
    for L in leads:
        k = (L[0], L[1], tuple(L[3]))
        if k not in seen:
            seen.add(k)
            uniq.append(L)
    return tw, uniq


def population(a):
    want = {int(x, 16) for x in (a.addr or '').split(',') if x}
    if want:
        return want
    if a.census:
        return {int(m.group(1), 16) for m in re.finditer(r'^\| 0x([0-9A-F]{8}) ', open(a.census).read(), re.M)}
    rows = json.load(open(a.frm))
    return {int(r['addr'], 16) for r in rows if not r.get('exact') and (not a.units or r['unit'] in a.units)}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('units', nargs='*')
    ap.add_argument('--from', dest='frm', default=os.path.join(T, 'feall.json'))
    ap.add_argument('--census')
    ap.add_argument('--addr')
    ap.add_argument('--mac', default=MAC)
    ap.add_argument('--all-tests', action='store_true', help='also print every Mac test group and our masks')
    ap.add_argument('--json')
    a = ap.parse_args()
    want = population(a)
    mac = Pef(a.mac)
    mac_by = collections.defaultdict(list)
    for f in mac.functions:
        mac_by[norm(demangle(f[2]))].append(f)
    consts = load_consts()
    res = []
    for f in sorted([q for d in ('/game/', '/libs/') for q in glob.glob(R + d + '**/*.cpp', recursive=True)]):
        text = open(f, encoding='latin-1').read()
        for m in MARK.finditer(text):
            ad = int(m.group(1), 16)
            if ad not in want:
                continue
            tw, leads = scan(ad, m.group(2), f, text, m.end(), mac, mac_by, consts,
                             (int(m.group(3), 16), int(m.group(4), 16)))
            rel = os.path.relpath(f, R)
            res.append({'addr': '0x%08X' % ad, 'sym': m.group(2), 'file': rel, 'twin': bool(tw),
                        'leads': [{'kind': k, 'mask': '0x%X' % v, 'ours': [list(x) for x in w], 'mac': g} for k, v, w, g in leads]})
            print('== 0x%08X %s %s%s: %d lead(s)' % (ad, m.group(2), rel, '' if tw else ' (no Mac twin)', len(leads)))
            for k, v, w, g in leads:
                print('  %-5s 0x%X ours %s | mac %s' % (k, v, ', '.join('L%d %s' % x[:2] for x in w[:4]), '; '.join(g[:4])))
            if a.all_tests and tw:
                for fn in tw:
                    for g in mac_groups(mac_tests(mac, fn)):
                        print('   mac %s' % '; '.join('%x %s =0x%X' % (pc, ins, msk) for pc, msk, ins in g))
                lo, hi = body_of(text, m.end())
                for ln, v, s, left in src_masks(text, lo, hi, consts):
                    print('   src L%d %s & %s =0x%X' % (ln, left, s, v))
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
