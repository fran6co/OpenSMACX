#!/usr/bin/env python3
"""corpus.py FEALL.json [--show KEY]: image corpus of the push-pairing forms (MATCHING_GUIDE 3.2 S9).
For every `mov R,[m]` followed by a dependent non-push op on R and an independent `push imm` (pushed before R):
A = the push sits between the load and its op (paired with the load), B = after the op. Counted by what precedes
the load (`call`, a jump, the previous mnemonic) and by the function's fe exactness in FEALL.json (feall.py --all
--out). 2026-11-25: after a call, A in 6 fe-exact sites, B only in sub_5cb220 (2); sub_5cb6c0's two B sites have
two pushes or a second load in between and are not counted by this pattern."""
import sys, os, re, json, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE + '/../../..')
import fe, capstone
R = fe.R
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = True
feall = json.load(open(sys.argv[1]))
texts = {}
def span(u, a):
    if u not in texts: texts[u] = open(R + '/' + u, encoding='latin-1').read()
    return fe.ident(texts[u], int(a, 16))
FAM = {'al':'eax','ah':'eax','ax':'eax','bl':'ebx','bh':'ebx','bx':'ebx','cl':'ecx','ch':'ecx','cx':'ecx','dl':'edx','dh':'edx','dx':'edx','si':'esi','di':'edi','bp':'ebp'}
def fam(s): return set(FAM.get(md.reg_name(x), md.reg_name(x)) for x in s) - {'eflags', 'esp', 'eip'}
def isimm(j): return j.mnemonic == 'push' and re.match(r'^(0x[0-9a-f]+|\d+)$', j.op_str)
out = collections.Counter(); ex = collections.defaultdict(list)
for f in feall:
    sp = span(f['unit'], f['addr'])
    if not sp: continue
    sym, lo, hi = sp
    ins = list(md.disasm(fe.imgbytes(lo, hi), lo))
    for k in range(1, len(ins) - 3):
        a = ins[k]
        if a.mnemonic != 'mov' or '[' not in a.op_str or a.op_str.startswith('dword ptr ['): continue
        wa = fam(a.regs_access()[1])
        if len(wa) != 1: continue
        Rg = list(wa)[0]
        b, c = ins[k + 1], ins[k + 2]
        prev = ins[k - 1]
        def dep(j): return Rg in fam(j.regs_access()[0]) and j.mnemonic != 'push'
        if isimm(b) and dep(c):
            form = 'A'; op = c
        elif dep(b) and isimm(c):
            form = 'B'; op = b
        else: continue
        # op must keep R (write R) and push R must follow within 3
        if Rg not in fam(op.regs_access()[1]): continue
        tail = ins[k + 3:k + 6]
        if not any(t.mnemonic == 'push' and t.op_str == Rg for t in tail): continue
        ctx = 'call' if prev.mnemonic == 'call' else ('jcc' if prev.mnemonic.startswith('j') else prev.mnemonic)
        key = (ctx, form, f['exact'])
        out[key] += 1
        ex[key].append('%s %s %x: %s || %s' % (f['unit'], f['addr'], a.address, prev.mnemonic + ' ' + prev.op_str, '; '.join(x.mnemonic + ' ' + x.op_str for x in ins[k:k + 5])))
for k in sorted(out): print(k, out[k])
if '--show' in sys.argv:
    want = sys.argv[sys.argv.index('--show') + 1]
    for k, v in ex.items():
        if want in str(k):
            print(k); [print('   ', x) for x in v]
