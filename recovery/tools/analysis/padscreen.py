"""padscreen.py UNIT ADDR [--pads 1,5,...] [--line N] [--rows]: are a function's layout hunks id-order driven (BACKEND 21, 57.1)?
Diagnostic only, never source: inserts `{ extern int dbg_pad_; dbg_pad_ = K; }` after the function's opening line (one
single-use constant, which shifts the candidate-id stack of section 21) for each K, measures with fe on lanes
FE_PFX_BASE.. (9 jobs) plus jseq, and lists for each base jseq hunk (BACKEND 57.1: which reload copies share a
tail) and, with --rows, each fe hunk (consecutive `!` rows by image address, frame offsets ignored) the pads that
remove it. A hunk some pad removes is id-order class (edge-reload order, cross-jumped reload tails,
id-ordered drops); its lever is the function's single-use constant/address set or its symbol order, not the
local spelling. A hunk no pad touches is a piece/register difference decided upstream. Variants go to
build/recovery/padscreen/ (ignored); src/ is only read."""
import os, re, sys, subprocess
from concurrent.futures import ThreadPoolExecutor
R = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..')); W = R + '/build/recovery/padscreen'
unit, addr = sys.argv[1], sys.argv[2]
args = sys.argv[3:]
pads = [int(x) for x in args[args.index('--pads') + 1].split(',')] if '--pads' in args else list(range(1, 64, 2)) + [100, 1000]
os.makedirs(W, exist_ok=True)
src = open(R + '/src/' + unit, encoding='latin-1').read().split('\n')
if '--line' in args: ln = int(args[args.index('--line') + 1])
else:
    k = [i for i, l in enumerate(src) if l.startswith('// ORIGINAL: 0x%08X ' % int(addr, 16))][0]
    while not src[k].rstrip().endswith('{'): k += 1
    ln = k + 1   # 1-based line of the opening brace
def build(i, k):
    L = list(src)
    if k is not None: L.insert(ln, '    { extern int dbg_pad_; dbg_pad_ = %d; }' % k)
    p = '%s/%s_%s_%d.cpp' % (W, os.path.splitext(os.path.basename(unit))[0], addr, i); open(p, 'w', encoding='latin-1').write('\n'.join(L)); return p
def run(i):
    k = None if i == 0 else pads[i - 1]
    p = build(i, k)
    env = dict(os.environ, FE_PFX_BASE=str(int(os.environ.get('FE_PFX_BASE', '10')) + i % 9))
    out = subprocess.run(['uv', 'run', 'python', R + '/recovery/tools/fe.py', 'src/' + unit, addr, '--src', p, '--all'], cwd=R, env=env, capture_output=True, text=True).stdout
    bad = set(); allimg = set()
    for l in out.split('\n'):
        m = re.match(r'^(..) ([0-9a-f]{6,8}) ', l)
        if not m: continue
        a = int(m.group(2), 16); allimg.add(a)
        if '|' not in l: continue
        L_, R_ = l[3:l.index('|')], l[l.index('|') + 1:]
        L_ = ' '.join(L_.split()[1:]); R_ = ' '.join(R_.split()[1:])
        nz = lambda s: re.sub(r'\[ebp [-+] 0x[0-9a-f]+\]', '[ebp+S]', s)   # frame offsets: a slot rung, not layout
        if m.group(1).startswith('!') and nz(L_) != nz(R_): bad.add(a)
    d = re.search(r'diff=(\d+)', out)
    js = subprocess.run(['uv', 'run', 'python', R + '/recovery/tools/analysis/jseq.py', unit, p, addr], cwd=R, env=dict(env, SHOW='999'), capture_output=True, text=True).stdout
    hk = []; nh = None   # per hunk: (kind, image tokens, ours-only token count)
    for l in js.split('\n'):
        m = re.match(r"(insert|delete|replace) (\[.*?\]) (\[.*?\])", l)
        if m: hk.append((m.group(1), tuple(re.findall(r"'([0-9a-f]+) ", m.group(2))), len(re.findall(r"'", m.group(3))) // 2, l.strip()))
        m = re.match(r'hunks (\d+)', l)
        if m: nh = int(m.group(1))
    run.js[i] = (hk, nh)
    return i, k, bad, allimg, int(d.group(1)) if d else None
run.js = {}
with ThreadPoolExecutor(9) as ex: res = list(ex.map(run, range(len(pads) + 1)))
_, _, bad0, all0, d0 = res[0]
rows = sorted(all0); hunks = []; cur = []
for a in rows:
    if a in bad0: cur.append(a)
    elif cur: hunks.append(cur); cur = []
if cur: hunks.append(cur)
print('base fe %s, %d hunks; pads %s' % (d0, len(hunks), ','.join(str(k) for _, k, _, _, _ in res[1:])))
print('pad fe: ' + ' '.join('%s:%s' % (k, d) for _, k, _, _, d in res[1:]))
hk0, nh0 = run.js[0]
print('jseq: base %s; pads %s' % (nh0, ' '.join('%s:%s' % (k, run.js[i][1]) for i, k, _, _, _ in res[1:])))
for kind, toks, nours, text in hk0:
    if toks:
        fixed = [k for i, k, _, _, _ in res[1:] if not set(toks) & set(x for h in run.js[i][0] for x in h[1])]
    else:   # ours-only tokens: removed when the pad has fewer ours-only tokens in total
        tot = lambda H: sum(h[2] for h in H if not h[1])
        fixed = [k for i, k, _, _, _ in res[1:] if tot(run.js[i][0]) < tot(hk0)]
    print('  %s: %s' % (text[:90], ('gone with pads ' + ','.join(map(str, fixed))) if fixed else 'every pad'))
if '--rows' not in args: sys.exit(0)
for h in hunks:
    fixed = [k for _, k, bad, alli, d in res[1:] if not (set(h) & bad) and set(h) <= alli]
    print('  hunk %x-%x (%d rows): %s' % (h[0], h[-1], len(h), ('ID-ORDER, fixed by pads ' + ','.join(map(str, fixed))) if fixed else 'no pad fixes it'))
