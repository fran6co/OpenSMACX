#!/usr/bin/env python3
"""ssaaudit.py: behaviour safety net for source rewrites that must not change data flow (renames, role splits
and merges, statement moves that should be neutral).

    ssaaudit.py range REV.. | A..B | REV [REV ..] [--only SUBSTR,..] [--json OUT] [--diffs DIR] [--jobs N]
    ssaaudit.py fn FILE ADDR [--old REV] [--new REV | --new-file PATH] [--pairs [--cum] [--show PAIR]] [--stub]

Each function body is compiled twice in the same unit with clang-cl (i686 MSVC mode, /Od, then only `opt
-passes=mem2reg`): once with the old body and once with the new one, everything else of the unit identical.
mem2reg turns every non-address-taken local into SSA values, so two bodies that differ only in which C++
variable carries a value compile to the same SSA graph; a rename that sends any read to another definition (a
merge whose target is still live, a split that leaves one read or write on the old name) changes an operand
and shows as DIFF.  The comparison is on a canonical form (irhash: Weisfeiler-Lehman hashes of each value's
operand tree, phi order and SSA numbering ignored), so a pure rename is SAME.  Every function of the unit is
compared, so an inline helper that changes is seen too.

Verdicts: SAME (data flow identical), DIFF (it changed: read the diff, or bisect with `fn --pairs`), NOCOMPILE
(clang rejected the unit; `--stub` empties every other marked body, which often gets past a VC6-only spelling).
DIFF is conservative: an address-taken variable stays in memory and any change to its allocas or stores
shows; statement reorders and real edits (kind EDIT) are DIFF unless they are no-ops.  SAME on a RENAME is a
proof of unchanged data flow under clang's front end; it says nothing about VC6 code generation.

range: every first-parent commit of the range (`A..B`; `REV..` = REV..HEAD; a single REV = that commit), every
changed body of a changed src/*.cpp (bodies located by their `// ORIGINAL: 0x...` marker): the child's unit
with the parent's body put back.  `--json` appends one row per body (resumable by hand: rows carry commit and
addr); unified diffs of the canonical SSA go to --diffs (default build/recovery/ssaaudit/diffs).

fn: one function between two revisions: --old (default HEAD) against --new (default: the working tree) or
--new-file (a candidate whole-file variant, e.g. a rolesplit/perm output); the rest of the unit and every header
come from the new side.  --pairs bisects a RENAME-only change: per renamed identifier pair (x -> y, from the
token alignment of the two bodies) the old body with only that pair's tokens renamed (y declared at the body's
top when it is new) is compiled and compared with the old body; --cum applies the pairs cumulatively in sorted
order; --show PAIR (`x>y`) prints the first differing SSA instructions with source lines.  A pair that is DIFF
alone is the unsafe rename.

Trees are exported with `git archive` into build/recovery/ssaaudit/ (the working tree for the new side of `fn`:
HEAD plus every changed or untracked file under src/), VC6 for-init leaks rewritten (forscope) and ternary
string arms cast so clang accepts them.  Run from the repo root with `uv run python`; needs clang-cl and opt on
PATH.  About 2-6 s per body (base_build 4 s)."""
import sys, os, re, subprocess, json, shutil, argparse, difflib, hashlib, collections
from concurrent.futures import ThreadPoolExecutor

H = os.path.dirname(os.path.abspath(__file__))
R = os.path.dirname(os.path.dirname(os.path.dirname(H)))
sys.path.insert(0, os.path.dirname(H))
from rules import mask, match  # noqa: E402

WORK = os.path.join(R, 'build', 'recovery', 'ssaaudit')
TERRAIN = os.path.join(R, 'build', 'recovery', 'preparation', 'terrain-data')
VC6INC = os.environ.get('VC6_INCLUDE', os.path.expanduser('~/.cache/opensmacx/toolchain/vc6/INCLUDE'))
PASSES = os.environ.get('SSAAUDIT_PASSES', 'mem2reg')
# --opt: inline and simplify first, so an edit that only respells an expression (a helper written out, a guard
# folded) can compare SAME; sound up to clang's UB-based folds, weaker evidence than the mem2reg-only default
OPT = ('cgscc(inline),sroa,early-cse,instcombine<no-verify-fixpoint>,simplifycfg,gvn,'
       'instcombine<no-verify-fixpoint>,simplifycfg')
MARK = re.compile(r'// ORIGINAL: (0x[0-9A-F]{8}) ')
TOK = re.compile(r'[A-Za-z_]\w*|\d[\w.]*|\S')
IDENT = re.compile(r'[A-Za-z_]')


def git(*a, check=False):
    r = subprocess.run(['git', '-C', R] + list(a), capture_output=True, text=True, encoding='latin-1')
    if check and r.returncode:
        sys.exit('git %s: %s' % (' '.join(a), r.stderr.strip()))
    return r.stdout


# ---------------------------------------------------------------- clang front-end fixes (VC6 spellings)
FOR = re.compile(r'\bfor\s*\(')
KW = {'return', 'goto', 'else', 'case', 'delete', 'new', 'sizeof', 'struct', 'class'}
DECL = re.compile(r'\s*((?:const\s+)?(?:unsigned\s+|signed\s+)?(?:long\s+|short\s+)?[A-Za-z_][\w:]*(?:\s+int\b)?)'
                  r'(\s*\*+\s*|\s+)([A-Za-z_]\w*)\s*=(?!=)')


def _split_top(s):
    out, d, cur = [], 0, ''
    for ch in s:
        if ch in '([{':
            d += 1
        elif ch in ')]}':
            d -= 1
        if ch == ',' and d == 0:
            out.append(cur)
            cur = ''
        else:
            cur += ch
    out.append(cur)
    return out


def forscope(t):
    """`for (T v = e; ..)` -> `T v; for (v = e; ..)` (VC6's leaking for-init scope); cast ternary string arms."""
    mt = mask(t)
    edits = []
    for m in FOR.finditer(mt):
        p0 = m.end() - 1
        p1 = match(mt, p0, '(', ')')
        semi = mt.find(';', p0)
        if p1 < 0 or semi < 0 or semi > p1:
            continue
        init = t[p0 + 1:semi]
        dm = DECL.match(mt[p0 + 1:semi])
        if not dm or dm.group(1).split()[0] in KW:
            continue
        ty = dm.group(1)
        names, assigns, first, ok = [], [], True, True
        for part in _split_top(init):
            if first:
                part = part[part.index(ty) + len(ty):]
                first = False
            pm = re.match(r'\s*(\**)\s*([A-Za-z_]\w*)\s*(=(?!=).*)?$', part, re.S)
            if not pm:
                ok = False
                break
            names.append(pm.group(1) + pm.group(2))
            if pm.group(3):
                assigns.append(pm.group(2) + ' ' + pm.group(3))
        if not ok:
            continue
        j = m.start() - 1
        while j >= 0 and mt[j] in ' \t\r\n':
            j -= 1
        decl = '%s %s; ' % (ty, ', '.join(names))
        if mt[j] in ';{}' or (mt[j] == ':' and mt[j - 1] != ':'):
            edits += [(m.start(), m.start(), decl), (p0 + 1, semi, ', '.join(assigns))]
        else:
            b = p1 + 1
            while b < len(mt) and mt[b] in ' \t\r\n':
                b += 1
            if b < len(mt) and mt[b] == '{':
                be = match(mt, b, '{', '}')
                edits += [(m.start(), m.start(), '{ ' + decl), (p0 + 1, semi, ', '.join(assigns)),
                          (be + 1, be + 1, ' }')]
    for s, e, x in sorted(edits, key=lambda z: (z[0], z[1]), reverse=True):
        t = t[:s] + x + t[e:]
    t = re.sub(r'(\?\s*)(")', r'\1(char *)\2', t)
    t = re.sub(r'((?<!:):(?!:)\s*)("(?:[^"\\\n]|\\.)*"\s*[;),])', r'\1(char *)\2', t)
    return t


def fix_tree(root):
    for dp, _, fs in os.walk(os.path.join(root, 'src')):
        for x in fs:
            if x.endswith(('.h', '.cpp', '.inc', '.hpp')):
                q = os.path.join(dp, x)
                t0 = open(q, encoding='latin-1').read()
                t1 = forscope(t0)
                if t1 != t0:
                    open(q, 'w', encoding='latin-1').write(t1)


def export(rev):
    """a fixed tree of REV's src/ and cmake/ (cached by commit); rev None = the working tree"""
    os.makedirs(WORK, exist_ok=True)
    if rev is None:
        head = git('rev-parse', 'HEAD', check=True).strip()
        changed = [f for f in git('diff', '--name-only', 'HEAD', '--', 'src', 'cmake').split()
                   + git('ls-files', '--others', '--exclude-standard', '--', 'src').split()]
        tag = hashlib.md5((head + ''.join(sorted(changed)) + ''.join(
            open(os.path.join(R, f), 'rb').read().hex() if os.path.exists(os.path.join(R, f)) else '-'
            for f in sorted(changed))).encode()).hexdigest()[:12]
        root = os.path.join(WORK, 'wt_' + tag)
    else:
        head = git('rev-parse', rev, check=True).strip()
        changed = []
        root = os.path.join(WORK, 'rev_' + head[:12])
    if os.path.exists(os.path.join(root, '.ok')):
        return root
    if os.path.exists(root):
        shutil.rmtree(root)
    os.makedirs(root)
    subprocess.run('git -C %s archive %s src cmake | tar -x -C %s' % (R, head, root), shell=True, check=True)
    for f in changed:
        src, dst = os.path.join(R, f), os.path.join(root, f)
        if os.path.exists(src):
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            shutil.copyfile(src, dst)
        elif os.path.exists(dst):
            os.remove(dst)
    fix_tree(root)
    open(os.path.join(root, '.ok'), 'w').close()
    return root


# ---------------------------------------------------------------- bodies, compile, IR
def bodies(text):
    """{'0x...': (open brace, end)} of every marked function definition"""
    mt = mask(text)
    out = {}
    for m in MARK.finditer(text):
        p = m.end()
        while True:
            b0 = mt.find('{', p)
            if b0 < 0 or ')' in mt[p:b0] or 'const' in mt[p:b0]:
                break
            p = b0 + 1
        if b0 < 0:
            continue
        b1 = match(mt, b0, '{', '}')
        if b1 >= 0:
            out.setdefault(m.group(1), (b0, b1 + 1))
    return out


def classify(o, n, locals_=None):
    """RENAME (token streams equal up to local variable names) with its pairs, SWAP (equal up to identifiers, at
    least one not a local of the function: a callee, global or type), or EDIT"""
    a, b = TOK.findall(mask(o)), TOK.findall(mask(n))
    if len(a) != len(b):
        return 'EDIT', []
    pairs = set()
    for x, y in zip(a, b):
        if x != y:
            if not (IDENT.match(x) and IDENT.match(y)):
                return 'EDIT', []
            pairs.add((x, y))
    if locals_ is not None and any(x not in locals_ or y not in locals_ for x, y in pairs):
        return 'SWAP', sorted(pairs)
    return 'RENAME', sorted(pairs)


def stub_others(txt, keep):
    """empty every marked body but the one starting at `keep` (outermost bodies only)"""
    spans = sorted({v for k, v in bodies(txt).items() if v[0] != keep}, reverse=True)
    last = None
    for s, e in spans:
        if last is not None and e > last:
            continue
        txt = txt[:s] + '{}' + txt[e:]
        last = s
    return txt


def compile_ll(root, src, out, dbg=False, passes=None):
    cmd = ['clang-cl', '--target=i686-pc-windows-msvc', '-fms-compatibility-version=12.00', '-fms-extensions',
           '-fms-compatibility', '-fdelayed-template-parsing', '-w', '/TP',
           '/I' + root + '/cmake/vc6-include', '/I' + root + '/src', '/I' + TERRAIN, '/I' + root + '/src/uv',
           '/I' + root + '/src/jackal', '/I' + root + '/src/caviar', '/I' + root + '/src/vendor/zlib-1.0.2',
           '/I' + VC6INC, '/DWIN32', '/D_WINDOWS', '/DNDEBUG', '/EHsc', '/Zc:forScope-',
           '/FI' + root + '/cmake/vc6-include/vc6_compat.h', '/Od', '-Xclang', '-disable-O0-optnone', '-Xclang', '-emit-llvm',
           '-S', '/c', src, '/Fo' + out + '.0'] + (['-gline-tables-only'] if dbg else [])
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        return None, (r.stdout + r.stderr)[-3000:]
    r = subprocess.run(['opt', '-S', '-passes=' + (passes or PASSES), out + '.0', '-o', out], capture_output=True, text=True)
    os.remove(out + '.0')
    if r.returncode:
        return None, r.stderr[-2000:]
    ll = open(out, encoding='latin-1').read()
    os.remove(out)
    if not dbg:
        return (funcs(ll), {}, {}), None
    lines = {m.group(1): int(m.group(2)) for m in re.finditer(r'(?m)^!(\d+) = !DILocation\(line: (\d+)', ll)}
    return (funcs(ll), lines, funcs(ll, raw=True)), None


FDEF = re.compile(r'(?m)^define [^\n]*?@("[^"]+"|[\w.$?@]+)\(.*?\n}\n', re.S)
TMPTAG = re.compile(r'_ssa[a-z]+\d+_')
META = re.compile(r', !(?!dbg)[\w.]+ !\d+|, !dbg !\d+')  # instruction metadata (numbering differs per compile)


def funcs(ll, raw=False):
    out = {}
    for m in FDEF.finditer(ll):
        body = m.group(0)
        if not raw:
            body = META.sub('', body)
            body = re.sub(r'#\d+', '#A', body)
        out[TMPTAG.sub('', m.group(1))] = TMPTAG.sub('', body)
    return out


# canonical SSA (Weisfeiler-Lehman hashes; phi order and value numbering do not matter)
REF = re.compile(r'%("[^"]+"|[-\w.$]+)')


def _h(*a):
    return hashlib.md5(repr(a).encode()).hexdigest()[:16]


def parse(fn):
    lines = fn.split('\n')
    head = lines[0]
    args = [m.group(1) for m in REF.finditer(head[head.index('('):])]
    blocks, cur = [], None
    for ln in lines[1:]:
        if not ln.strip() or ln.startswith('}'):
            continue
        m = re.match(r'^([-\w.$]+|"[^"]+"):', ln)
        if m:
            cur = (m.group(1), [])
            blocks.append(cur)
            continue
        if cur is None:
            cur = ('__entry', [])
            blocks.append(cur)
        s = ln.strip()
        s = re.sub(r';.*$', '', s).strip() if not s.startswith('; ') else ''
        if not s:
            continue
        m = re.match(r'^%("[^"]+"|[-\w.$]+) = (.*)$', s)
        cur[1].append((m.group(1), m.group(2)) if m else (None, s))
    return args, blocks


def _hashes(fn, rounds=8, lines=None):
    """[(block, hash, text, source line)] per instruction"""
    args, blocks = parse(fn)
    kind = {a: 'arg%d' % i for i, a in enumerate(args)}
    kind.update({lab: 'bb%d' % i for i, (lab, _) in enumerate(blocks)})
    insts = []
    for bi, (lab, ins) in enumerate(blocks):
        for name, text in ins:
            ln = None
            if lines is not None:
                m = re.search(r', !dbg !(\d+)', text)
                ln = lines.get(m.group(1)) if m else None
                text = re.sub(r'#\d+', '#A', META.sub('', text))
                if text.startswith('#dbg'):
                    continue
            insts.append((bi, name, REF.sub('%_', text), [m.group(1) for m in REF.finditer(text)], text, ln))
    h = {n: _h(t, bi) for bi, n, t, o, _, _ in insts if n}
    for _ in range(rounds):
        h = {n: _h(t, bi, [kind.get(x) or h.get(x, '?' + x) for x in o]) for bi, n, t, o, _, _ in insts if n}
    return [(bi, _h(t, [kind.get(x) or h.get(x, '?' + x) for x in o]), text, ln) for bi, n, t, o, text, ln in insts]


def canon(fn):
    nb = len(parse(fn)[1])
    out = [([], []) for _ in range(nb)]
    for bi, x, text, _ in _hashes(fn):
        out[bi][0 if text.startswith('phi ') else 1].append(x)
    return [(tuple(sorted(p)), tuple(r)) for p, r in out]


def differs(a, b):
    """None when the canonical SSA is equal, else where it first differs"""
    if a == b:
        return None
    if a is None or b is None:
        return 'missing'
    ca, cb = canon(a), canon(b)
    if len(ca) != len(cb):
        return 'block count %d vs %d' % (len(ca), len(cb))
    for i, (x, y) in enumerate(zip(ca, cb)):
        if x != y:
            return 'block %d' % i
    return None


def show(ra, rb, la, lb, maxn=40):
    """differing instructions (canonical hash missing on the other side) with their source lines"""
    A, B = _hashes(ra, lines=la), _hashes(rb, lines=lb)
    ca = collections.Counter((bi, x) for bi, x, _, _ in A)
    cb = collections.Counter((bi, x) for bi, x, _, _ in B)
    n = 0
    for tag, L, other, mine in (('old', A, cb, ca), ('new', B, ca, cb)):
        for bi, x, text, ln in L:
            if other[(bi, x)] < mine[(bi, x)]:
                print('  %-3s L%-5s bb%-4d %s' % (tag, ln, bi, text[:150]))
                n += 1
                if n > maxn:
                    return


def compare(fa, fb):
    return sorted(k for k in set(fa) | set(fb) if differs(fa.get(k), fb.get(k)))


def write_diff(path, fa, fb, names):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w') as fd:
        for k in names:
            fd.writelines(difflib.unified_diff((fa.get(k) or '').splitlines(1), (fb.get(k) or '').splitlines(1),
                                               'old', 'new', n=2))


def variant(root, rel, text, tag, dbg=False, stub_keep=None, passes=None):
    """compile `text` as unit `rel` of tree `root` (written beside the original so includes resolve)"""
    if stub_keep is not None:
        text = stub_others(text, stub_keep)
    d = os.path.dirname(os.path.join(root, rel))
    tag = '%s%d' % (tag, os.getpid())  # concurrent runs share the cached tree
    p = os.path.join(d, '_ssa%s_' % tag + os.path.basename(rel))
    open(p, 'w', encoding='latin-1').write(forscope(text))
    try:
        return compile_ll(root, p, os.path.join(root, '_ssa%s.ll' % tag), dbg=dbg, passes=passes)
    finally:
        os.remove(p)


# ---------------------------------------------------------------- range mode
def audit_commit(c, only, jobs, diffs, stub):
    par = c + '^'
    files = [f for f in git('diff', '--name-only', par, c, '--', 'src').split() if f.endswith('.cpp')]
    files = [f for f in files if not only or any(o in f for o in only)]
    tasks = []
    for f in files:
        old, new = git('show', '%s:%s' % (par, f)), git('show', '%s:%s' % (c, f))
        if not old or not new:
            continue
        bo, bn = bodies(old), bodies(new)
        for addr, (s, e) in bn.items():
            if addr in bo and old[bo[addr][0]:bo[addr][1]] != new[s:e]:
                ob = old[bo[addr][0]:bo[addr][1]]
                kind, pairs = classify(ob, new[s:e], set(declared(old, addr)) | set(declared(new, addr)))
                if kind != 'EDIT':
                    pairs = sorted(rename_pairs(ob, new[s:e])[0])
                tasks.append((f, addr, kind, pairs, new, new[:s] + old[bo[addr][0]:bo[addr][1]] + new[e:], s))
    if not tasks:
        return []
    root = export(c)

    def one(it):
        i, (f, addr, kind, pairs, new, oldv, s) = it
        keep = s if stub else None
        rn, en = variant(root, f, new, 'n%d' % i, stub_keep=keep)
        ro, eo = variant(root, f, oldv, 'o%d' % i, stub_keep=keep)
        row = dict(commit=c[:10], file=f, addr=addr, kind=kind, pairs=['%s>%s' % p for p in pairs][:20])
        if rn is None or ro is None:
            row.update(verdict='NOCOMPILE', err=(en or eo or '')[-400:])
            return row
        d = compare(ro[0], rn[0])
        if d:
            write_diff(os.path.join(diffs, '%s_%s.diff' % (c[:10], addr)), ro[0], rn[0], d)
        row.update(verdict='DIFF' if d else 'SAME', fns=d[:6])
        return row

    with ThreadPoolExecutor(jobs) as ex:
        return list(ex.map(one, enumerate(tasks)))


def revs_of(spec):
    out = []
    for s in spec:
        if '..' in s:
            a, b = s.split('..', 1)
            out += git('rev-list', '--first-parent', '--reverse', '%s..%s' % (a, b or 'HEAD'), check=True).split()
        else:
            out.append(git('rev-parse', s, check=True).strip())
    return out


def cmd_range(a):
    only = [x for x in a.only.split(',') if x]
    n = collections.Counter()
    fo = open(a.json, 'a') if a.json else None
    for c in revs_of(a.revs):
        for r in audit_commit(c, only, a.jobs, a.diffs, a.stub):
            n[(r['kind'], r['verdict'])] += 1
            if fo:
                fo.write(json.dumps(r) + '\n')
                fo.flush()
            print('%s %s %-28s %-6s %-9s %s %s' % (r['commit'], r['addr'], r['file'], r['kind'], r['verdict'],
                                                  ' '.join(r['pairs'][:6]), r.get('err', '')[-200:].replace('\n', ' ')),
                  flush=True)
    print(' '.join('%s/%s=%d' % (k[0], k[1], v) for k, v in sorted(n.items())))
    return 1 if any(k[1] == 'DIFF' and k[0] == 'RENAME' for k in n) else 0


# ---------------------------------------------------------------- fn mode
def rename_pairs(ob, nb):
    ta = [(m.group(0), m.start()) for m in TOK.finditer(mask(ob))]
    tb = [(m.group(0), m.start()) for m in TOK.finditer(mask(nb))]
    sm = difflib.SequenceMatcher(None, [x for x, _ in ta], [x for x, _ in tb], autojunk=False)
    pairs, other = {}, []
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        if op == 'equal':
            continue
        if op == 'replace' and i2 - i1 == j2 - j1 and all(
                IDENT.match(ta[i][0]) and IDENT.match(tb[j][0]) for i, j in zip(range(i1, i2), range(j1, j2))):
            for i, j in zip(range(i1, i2), range(j1, j2)):
                if ta[i][0] != tb[j][0]:
                    pairs.setdefault((ta[i][0], tb[j][0]), []).append(ta[i][1])
        else:
            other.append((op, ' '.join(x for x, _ in ta[i1:i2])[:80], ' '.join(x for x, _ in tb[j1:j2])[:80]))
    return pairs, other


def declared(text, addr):
    """{name: type} of the function's scalars (rolesplit's declaration parser)"""
    sys.path.insert(0, H)
    import rolesplit
    try:
        return {k: v[0].type for k, v in rolesplit.Fn(text, int(addr, 16)).decls.items() if v}
    except Exception:
        return {}


def cmd_fn(a):
    rel = os.path.relpath(os.path.abspath(a.file), R) if os.path.exists(a.file) else a.file
    addr = a.addr if a.addr.startswith('0x') else '0x' + a.addr
    addr = '0x' + addr[2:].upper().rjust(8, '0')
    old = git('show', '%s:%s' % (a.old, rel), check=True)
    if a.new_file:
        new, root = open(a.new_file, encoding='latin-1').read(), export(None)
    elif a.new:
        new, root = git('show', '%s:%s' % (a.new, rel), check=True), export(a.new)
    else:
        new, root = open(os.path.join(R, rel), encoding='latin-1').read(), export(None)
    bo, bn = bodies(old), bodies(new)
    if addr not in bo or addr not in bn:
        sys.exit('%s: no marked body %s on the %s side' % (rel, addr, 'old' if addr not in bo else 'new'))
    ob, nb = old[bo[addr][0]:bo[addr][1]], new[bn[addr][0]:bn[addr][1]]
    ns, ne = bn[addr]
    kind, _ = classify(ob, nb, set(declared(old, addr)) | set(declared(new, addr)))
    keep = ns if a.stub else None
    pairs, other = rename_pairs(ob, nb)
    jobs = [('old', ob), ('new', nb)]
    keys = sorted(pairs)
    if a.pairs:
        dold, dnew = declared(new[:ns] + ob + new[ne:], addr), declared(new, addr)
        for k in range(len(keys)):
            sel = keys[:k + 1] if a.cum else [keys[k]]
            body = ob
            for p, xx, yy in sorted([(p, xx, yy) for xx, yy in sel for p in pairs[(xx, yy)]], reverse=True):
                body = body[:p] + yy + body[p + len(xx):]
            have = declared(new[:ns] + body + new[ne:], addr) or dold
            adds = ['%s %s;' % (dnew[yy], yy) for _, yy in sel if yy not in have and yy in dnew]
            if adds:
                body = '{ ' + ' '.join(sorted(set(adds))) + body[1:]
            jobs.append(('p%d' % k, body))
    dbg = a.show is not None
    with ThreadPoolExecutor(a.jobs) as ex:
        res = dict(ex.map(lambda j: (j[0], variant(root, rel, new[:ns] + j[1] + new[ne:], j[0], dbg=dbg,
                                                   stub_keep=keep)), jobs))
    (bo_, eo), (bn_, en) = res['old'], res['new']
    if bo_ is None:
        print('NOCOMPILE old:', eo)
        return 3
    print('%s %s %s: %s, %d renamed pairs, %d other edits' % (rel, addr, kind,
          'NOCOMPILE' if bn_ is None else ('DIFF %s' % ' '.join(compare(bo_[0], bn_[0])[:6])
                                           if compare(bo_[0], bn_[0]) else 'SAME'), len(keys), len(other)))
    if bn_ is None:
        print(en)
    for o in other[:12]:
        print('   edit', o)
    worst = 0 if bn_ is not None and not compare(bo_[0], bn_[0]) else 1
    if dbg and not a.pairs and bn_ is not None:
        for nme in compare(bo_[0], bn_[0]):
            print('== %s' % nme)
            show(bo_[2].get(nme, ''), bn_[2].get(nme, ''), bo_[1], bn_[1])
    for k, (x, y) in enumerate(keys if a.pairs else []):
        r, e = res['p%d' % k]
        if r is None:
            v = 'NOCOMPILE ' + ' '.join(re.findall(r'error: [^\n]*', e or ''))[:200]
        else:
            d = compare(bo_[0], r[0])
            v = 'DIFF' if d else 'SAME'
            if d and a.show in (x, y, '%s>%s' % (x, y)):
                for nme in d:
                    print('== %s -> %s in %s' % (x, y, nme))
                    show(bo_[2].get(nme, ''), r[2].get(nme, ''), bo_[1], r[1])
        print('  %-9s %s -> %s (%d refs)' % (v[:120], x, y, len(pairs[(x, y)])))
    return worst


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    sub = ap.add_subparsers(dest='cmd', required=True)
    p = sub.add_parser('range')
    p.add_argument('revs', nargs='+')
    p.add_argument('--only', default='')
    p.add_argument('--json')
    p.add_argument('--diffs', default=os.path.join(WORK, 'diffs'))
    p.add_argument('--jobs', type=int, default=8)
    p.add_argument('--stub', action='store_true')
    p.add_argument('--opt', action='store_true')
    p = sub.add_parser('fn')
    p.add_argument('file')
    p.add_argument('addr')
    p.add_argument('--old', default='HEAD')
    p.add_argument('--new')
    p.add_argument('--new-file')
    p.add_argument('--pairs', action='store_true')
    p.add_argument('--cum', action='store_true')
    p.add_argument('--show', nargs='?', const='', default=None)
    p.add_argument('--stub', action='store_true')
    p.add_argument('--jobs', type=int, default=8)
    p.add_argument('--opt', action='store_true')
    a = ap.parse_args()
    if a.opt:
        global PASSES
        PASSES = OPT
    sys.exit(cmd_range(a) if a.cmd == 'range' else cmd_fn(a))


if __name__ == '__main__':
    main()
