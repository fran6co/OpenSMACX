"""tiescreen.py <work.json> [--only decl|split] [--mode2] [--K 3] [--out OUT.jsonl] [--addr A,..]
<work.json>: [[unit, addr, sym, rung, rows, canary, claimed], ...] (e.g. the rung 5-7 rows of rungs.json).
Two register-tie screens (round 47):
  decl  : every single-line named local initialised from a member/field expression moved +-1..K
          statements among same-indent simple statements of its block (blank/comment lines skipped).
  split : every parameter stepped/reassigned in place gets a fresh local from its first top-level
          assignment on (`T P_f = P op E;`, later uses renamed); singly and in pairs. --mode2 adds a
          whole-function copy (`T P_f = P;` first, every use renamed) and a function-scope `T P_f;` taking
          the first plain `P = E` on.
One JSON row per variant (rows None = compile failure, mostly a move past a use). Rows only: a hit that
moves a load or a call against the image's order is not a lever (MATCHING_GUIDE 2.7, round 47).
Run from the worktree root. Lanes FE_PFX_BASE..+FE_JOBS-1."""
import sys, os, re, json, threading, itertools, argparse
from concurrent.futures import ThreadPoolExecutor
R = os.getcwd()
sys.path.insert(0, R + '/recovery/tools'); import fe
SCR = os.environ.get('FE_SCRATCH', R + '/build/recovery/fe') + '/tiescreen'
os.makedirs(SCR, exist_ok=True)
ap = argparse.ArgumentParser()
ap.add_argument('work'); ap.add_argument('--only'); ap.add_argument('--K', type=int, default=3)
ap.add_argument('--out', default=SCR + '/screen.jsonl'); ap.add_argument('--addr')
ap.add_argument('--mode2', action='store_true')
a = ap.parse_args()
MODE2 = a.mode2
base = int(os.environ.get('FE_PFX_BASE', '10')); jobs = int(os.environ.get('FE_JOBS', '5'))
lock = threading.Lock(); free = list(range(base, base + jobs))

def span(lines, addr):
    mk = next(i for i, l in enumerate(lines) if l.startswith('// ORIGINAL: 0x%08X' % addr))
    st = None
    for i in range(mk, len(lines)):
        l = lines[i]
        if l and not l[0].isspace() and not l.startswith('//') and not l.startswith('/*') and '(' in l and not l.startswith('#'):
            st = i; break
    ob = next(i for i in range(st, len(lines)) if lines[i].rstrip().endswith('{'))
    en = next(i for i in range(ob + 1, len(lines)) if lines[i].startswith('}'))
    return st, ob, en

def indent(l): return len(l) - len(l.lstrip())
def blank(l):
    s = l.strip(); return s == '' or s.startswith('//')
def simple(lines, i):
    l = lines[i].strip()
    if not l.endswith(';') or '{' in l or '}' in l or l.startswith('//'): return False
    if re.match(r'(return|break|continue|goto|case|default|if|else|for|while|do)\b', l): return False
    j = i - 1
    while blank(lines[j]): j -= 1
    p = lines[j].rstrip()
    if '//' in p: p = p[:p.index('//')].rstrip()
    if not (p.endswith(';') or p.endswith('{') or p.endswith('}') or p.endswith(':')): return False
    return True

DECL = re.compile(r'^\s*(?:const\s+)?(?:unsigned\s+|signed\s+)?[A-Za-z_][\w:<>]*(?:\s*\*+\s*|\s+)(?:const\s+)?\**\s*([A-Za-z_]\w*)\s*=\s*(.+);\s*(//.*)?$')
KW = ('return', 'delete', 'goto', 'case', 'throw')
def member_init(init):
    if '->' in init or re.search(r'[A-Za-z_\]\)]\.[A-Za-z_]', init): return True
    if re.search(r'\b[a-z]\w*_\b(?!\s*\()', init): return True   # this-member field (trailing underscore)
    if '[' in init: return True
    return False

def decl_variants(lines, st, ob, en, K):
    out = []
    for i in range(ob + 1, en):
        if not simple(lines, i): continue
        m = DECL.match(lines[i])
        if not m or lines[i].strip().startswith(KW): continue
        if not member_init(m.group(2)): continue
        ind = indent(lines[i])
        for d in (-1, 1):
            j = i; moved = 0
            while moved < K:
                j += d
                while ob < j < en and blank(lines[j]): j += d
                if not (ob < j < en) or not simple(lines, j) or indent(lines[j]) != ind: break
                moved += 1
                new = lines[:]
                ln = new.pop(i)
                tgt = j if d < 0 else j  # after pop, inserting at j places it after old line j for d>0
                if d < 0: new.insert(j, ln)
                else: new.insert(j, ln)
                out.append(('decl L%d %s%d %s' % (i + 1, '+' if d > 0 else '-', moved, m.group(1)), new))
    return out

def params(lines, st, ob):
    sig = ' '.join(l.strip() for l in lines[st:ob + 1])
    sig = sig[sig.index('(') + 1: sig.rindex(')')]
    ps = []
    depth = 0; cur = ''
    for ch in sig:
        if ch == '(' : depth += 1
        if ch == ')': depth -= 1
        if ch == ',' and depth == 0: ps.append(cur); cur = ''
        else: cur += ch
    ps.append(cur)
    res = []
    for p in ps:
        p = p.split('=')[0].strip()
        m = re.match(r'^(.*?[\s\*&])([A-Za-z_]\w*)$', p)
        if not m or '(' in p or '[' in p: continue
        t = m.group(1).strip()
        if t.startswith('const ') and '*' not in t: continue
        if '&' in t: continue
        res.append((t, m.group(2)))
    return res

def occ(name): return re.compile(r'(?<![\w.>])(?<!::)%s\b' % re.escape(name))
OPS = r'(\+|-|\*|/|%|&|\||\^|<<|>>)?='
def split_one(lines, ob, en, t, P):
    """-> (new lines, desc) or None"""
    o = occ(P)
    asg = re.compile(r'^(\s*)%s\s*%s(?!=)\s*(.+);\s*(//.*)?$' % (re.escape(P), OPS))
    inc = re.compile(r'^(\s*)(?:\+\+%s|%s\+\+|--%s|%s--)\s*;\s*$' % ((re.escape(P),) * 4))
    for i in range(ob + 1, en):
        l = lines[i]
        if not o.search(l): continue
        m = asg.match(l); mi = inc.match(l)
        anywrite = re.search(r'(?<![\w.>])%s\s*%s(?!=)' % (re.escape(P), OPS), l) or re.search(r'(\+\+|--)\s*%s\b|(?<![\w.>])%s\s*(\+\+|--)' % (P, P), l)
        if not anywrite: continue
        if not (m or mi) or not simple(lines, i): return None
        # enclosing blocks must not be loops; S must dominate later uses: later uses at indent >= S's indent
        ind = indent(l)
        k = i; cur = ind
        while k > ob:
            k -= 1
            if blank(lines[k]): continue
            if indent(lines[k]) < cur:
                cur = indent(lines[k])
                if re.match(r'\s*(for|while|do)\b', lines[k]) or re.match(r'\s*\}\s*while', lines[k]): return None
        last = max([k for k in range(i + 1, en) if o.search(lines[k]) and not blank(lines[k])] or [i])
        for k in range(i + 1, last + 1):
            if not blank(lines[k]) and indent(lines[k]) < ind:
                return None
        new = lines[:]
        nm = P + '_f'
        tt = t.replace('const ', '') if not t.endswith('const') else t
        if m:
            op = m.group(2); rhs = m.group(3)
            if op: rhs = '%s %s (%s)' % (P, op, rhs) if any(c in rhs for c in '+-*/%&|^<>?') else '%s %s %s' % (P, op, rhs)
            new[i] = '%s%s %s = %s;' % (m.group(1), tt, nm, rhs)
        else:
            s = l.strip(); d = '+' if '++' in s else '-'
            new[i] = '%s%s %s = %s %s 1;' % (mi.group(1), tt, nm, P, d)
        for k in range(i + 1, en):
            if blank(new[k]) and new[k].strip().startswith('//'): continue
            new[k] = o.sub(nm, new[k])
        return new, 'split %s@L%d' % (P, i + 1)
    return None

def writes(lines, ob, en, P):
    for i in range(ob + 1, en):
        l = lines[i]
        if blank(l): continue
        if re.search(r'(?<![\w.>])%s\s*%s(?!=)' % (re.escape(P), OPS), l) or re.search(r'(\+\+|--)\s*%s\b|(?<![\w.>])%s\s*(\+\+|--)' % (P, P), l):
            return i
    return None
def split_top(lines, ob, en, t, P, mode):
    i = writes(lines, ob, en, P)
    if i is None: return None
    o = occ(P); nm = P + '_f'
    tt = t.replace('const ', '') if not t.endswith('const') else t
    ind = ' ' * 4
    new = lines[:]
    if mode == 'copy':
        for k in range(ob + 1, en):
            if not new[k].strip().startswith('//'): new[k] = o.sub(nm, new[k])
        new.insert(ob + 1, '%s%s %s = %s;' % (ind, tt, nm, P))
        return new, 'copy %s' % P
    if not re.match(r'^\s*%s\s*=(?!=)' % re.escape(P), lines[i]): return None
    for k in range(i, en):
        if not new[k].strip().startswith('//'): new[k] = o.sub(nm, new[k])
    new.insert(ob + 1, '%s%s %s;' % (ind, tt, nm))
    return new, 'topdecl %s@L%d' % (P, i + 1)
def split_variants(lines, st, ob, en):
    ps = params(lines, st, ob)
    singles = []
    for t, P in ps:
        r = split_one(lines, ob, en, t, P)
        if r: singles.append((t, P, r))
        if MODE2:
            for mode in ('copy', 'topdecl'):
                r2 = split_top(lines, ob, en, t, P, mode)
                if r2 and not (mode == 'topdecl' and r): singles.append((t, P, r2))
    out = [(r[1], r[0]) for t, P, r in singles]
    for (t1, P1, r1), (t2, P2, r2) in itertools.combinations(singles, 2):
        if P1 == P2: continue
        k2 = r2[1].split(' ')[0]
        off = 1 if r1[1].startswith(('copy', 'topdecl')) else 0
        if k2 == 'split': r = split_one(r1[0], ob + off, en + off, t2, P2)
        else: r = split_top(r1[0], ob + off, en + off, t2, P2, k2)
        if r: out.append((r1[1] + '+' + r[1], r[0]))
    return out

def ev(unit, text, addr, lane):
    p = SCR + '/v%d_%s' % (lane, os.path.basename(unit))
    open(p, 'w', encoding='latin-1').write(text)
    c, err = fe.compile_unit(unit, p, str(lane))
    if c is None: return None
    r = fe.evaluate(c, text, addr)
    if 'error' in r: return None
    return r['diff'], r['exact']

def run(job):
    unit, text, addr = job
    with lock: lane = free.pop()
    try: return ev(unit, text, addr, lane)
    finally:
        with lock: free.append(lane)

work = json.load(open(a.work))
only = set(int(x, 16) for x in a.addr.split(',')) if a.addr else None
outf = open(a.out, 'a')
with ThreadPoolExecutor(jobs) as ex:
    for unit, addr_s, sym, rung, diff, canary, claimed in work:
        addr = int(addr_s, 16)
        if only and addr not in only: continue
        u = unit
        text = open(R + '/' + unit, encoding='latin-1').read()
        lines = text.split('\n')
        try: st, ob, en = span(lines, addr)
        except Exception as e: print('SKIP', addr_s, e, flush=True); continue
        vs = []
        if a.only in (None, 'decl'): vs += decl_variants(lines, st, ob, en, a.K)
        if a.only in (None, 'split'): vs += split_variants(lines, st, ob, en)
        b = run((u, text, addr))
        if b is None: print('BASEFAIL', addr_s, flush=True); continue
        res = list(ex.map(run, [(u, '\n'.join(v[1]), addr) for v in vs]))
        best = None
        for (key, _), r in zip(vs, res):
            rec = dict(unit=unit, addr=addr_s, sym=sym, rung=rung, base=b[0], key=key, rows=None if r is None else r[0], exact=None if r is None else r[1])
            outf.write(json.dumps(rec) + '\n')
            if r is not None and r[0] < b[0] and (best is None or r[0] < best[0]): best = (r[0], key)
        outf.flush()
        nf = sum(1 for r in res if r is None)
        print('%s %-40s base=%d variants=%d fail=%d best=%s' % (addr_s, sym[:40], b[0], len(vs), nf, best), flush=True)
