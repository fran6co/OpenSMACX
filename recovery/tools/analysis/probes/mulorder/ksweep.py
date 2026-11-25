#!/usr/bin/env python3
"""ksweep.py <unit> <addr> '<text the function signature starts with>' [--max N]
Inserts K dead defs (`int ksw0 = 0, ...;`) after the function's opening brace, K = 0..N-1 (default 32), and prints
per K the `y * G` site forms of our compile (L = `mov r,[G]; imul r,y`, M = `mov r,y; imul r,[G]`, m = y already in
the destination) and the fe rows. A form string that changes with K is a local-counter tie (MATCHING_GUIDE 3.4,
"imul operand order is a local-counter tie"); check the structural key (sdeck) before using a K, the locals also
count in /Ob2 decisions (order_veh). Run from the repo root; lanes FE_PFX_BASE..+FE_JOBS-1."""
import sys, os, re, queue
from concurrent.futures import ThreadPoolExecutor
R = os.getcwd(); sys.path.insert(0, R + '/recovery/tools')
import fe
unit, addr, sig = sys.argv[1], int(sys.argv[2], 16), sys.argv[3]
N = int(sys.argv[sys.argv.index('--max') + 1]) if '--max' in sys.argv else 32
base = int(os.environ.get('FE_PFX_BASE', '21')); jobs = int(os.environ.get('FE_JOBS', '5'))
lanes = queue.Queue()
for p in range(base, base + jobs): lanes.put(p)
fe.compile_cmd(unit)
T = open(R + '/' + unit, encoding='latin-1').read()
ob = T.index('{\n', T.index(sig)) + 2


def forms(seq):
    out = ''
    for i, t in enumerate(seq):
        m = re.match(r'imul (\w+), dword ptr \[<r>\]$', t)
        if m:
            k = 'm'
            for u in seq[max(0, i - 3):i][::-1]:
                if re.match(r'mov %s, (e\w\w|dword ptr \[e[bs]p [-+] 0x\w+\])$' % m.group(1), u): k = 'M'; break
                if re.match(r'\w+ %s,' % m.group(1), u): break
            out += k; continue
        m = re.match(r'mov (\w+), dword ptr \[<r>\]$', t)
        if m and any(re.match(r'imul %s, (e\w\w|dword ptr \[e[bs]p [-+] 0x\w+\])$' % m.group(1), u) for u in seq[i + 1:i + 4]):
            out += 'L'
    return out


def run(K):
    text = T[:ob] + ('    int ' + ', '.join('ksw%d = 0' % j for j in range(K)) + ';\n' if K else '') + T[ob:]
    p = lanes.get()
    try:
        path = '%s/ksweep_%d.cpp' % (fe.SCR, p); open(path, 'w', encoding='latin-1').write(text)
        c, err = fe.compile_unit(unit, path, p)
        if c is None: return K, None, err
        r = fe.evaluate(c, text, addr)
        img = forms([o[1] for k, o, c_ in r['rows'] if o is not None])
        return K, forms([c_[1] for k, o, c_ in r['rows'] if c_ is not None]), r['diff'], img
    finally:
        lanes.put(p)


with ThreadPoolExecutor(jobs) as ex:
    for res in ex.map(run, range(N)):
        print(*res[:3], ('image ' + res[3]) if res[0] == 0 and len(res) > 3 else '')
