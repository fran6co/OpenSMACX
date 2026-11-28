#!/usr/bin/env python3
"""testwidth.py <scratch> <unit> <0xADDR> [--src ALT.cpp] [--const K[,K..]] [--tag T]

Why one `test [m], K` comes out as `test byte [m+k]`, `test rh` or `test dword` (BACKEND 46): traces the
load-split pass (0x107336bb) and finlower's narrowing (0x1073da13 / 0x1074b374) for one function and prints,
per tuple the split pass offers a free register to: its final offset (from the emission walk; approximate
when a tuple expands to several listed instructions), opcode, the constant source, the register found free
at that tuple after allocation (0 = none; 1 eax 2 ecx 3 edx 4 ebx 7 esi 8 edi), the register the memory
operand was loaded into, and finlower's narrowing (byte index, size) when it narrowed.
Reading: free=0 and narrowed -> `test byte ptr [m+k]`; free=1..4 and narrowed -> `test rh/rl`; otherwise the
split is folded back -> `test dword ptr [m]`. <scratch> holds the traced toolchain copy (build.sh);
VC6TRACE_LANE selects the Wine lane. Diagnostic only."""
import sys, os, re, subprocess, argparse
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import vc6trace as V
HOOKS = [
    ('fn', 0x58355, 'g', '[[eax]+18]:s'),
    ('sp1', 0x33942, '-', 'ebp [ebp+4] [[[ebp+18]]+18] [[[ebp+18]+4]+18]'),   # tuple with a splittable opcode
    ('sp2', 0x3394d, '-', 'eax'),                                             # register found free (0 = none)
    ('split', 0x339d8, '-', 'ecx esi'),                                        # memory operand of tuple ecx loaded into esi
    ('nar1', 0x37f95, '-', 'esi [esp+34] [esp+24]'),                          # finlower narrows: byte index, size
    ('em', 0x3f36a, '-', 'esi [esi+4] [esi+8] [esi+10] [[esi+18]+28]'),
    ('emz', 0x3f35d, '-', 'esi eax'), ('emz', 0x3f31c, '-', 'esi eax'), ('emz', 0x3f336, '-', 'esi eax'), ('emz', 0x3f34d, '-', 'esi eax'),
]
def main():
    ap = argparse.ArgumentParser(); ap.add_argument('scratch'); ap.add_argument('unit'); ap.add_argument('addr')
    ap.add_argument('--src'); ap.add_argument('--const', default=''); ap.add_argument('--tag', default='tw')
    a = ap.parse_args()
    work = os.path.join(a.scratch, 'trace'); os.makedirs(work, exist_ok=True)
    src = os.path.abspath(a.src) if a.src else V.ROOT + '/' + a.unit
    name = V.decorated(open(src, errors='replace').read(), int(a.addr, 16))
    cmd = V.unit_command(a.unit, src, '%s/%s.obj' % (work, a.tag), '%s/%s.asm' % (work, a.tag))
    if V.unit_command.build != 'rtm': sys.exit('RTM back end only (the hook addresses are not mapped to SP3)')
    cfg = '%s/%s.cfg' % (work, a.tag); log = '%s/%s.log' % (work, a.tag)
    with open(cfg, 'w') as f:
        f.write('fn %s\n' % name)
        for n, rva, fl, ex in HOOKS: f.write('b %x %s %s %s\n' % (rva, n, fl, ex))
    if os.path.exists(log): os.remove(log)
    subprocess.run([HERE + '/run.sh', a.scratch, cfg] + cmd, cwd=work, capture_output=True, text=True)
    if not os.path.exists(log): sys.exit('no log: the compile did not reach the back end')
    sp, spl, nar, cur, ev = {}, {}, {}, None, []
    for l in open(log, errors='replace'):
        if not l.startswith('B '): continue
        n = l.split()[1]; d = dict(re.findall(r'(\S+)=(\S+)', l))
        if n == 'sp1': cur = d['ebp']; sp[cur] = d
        elif n == 'sp2' and cur: sp[cur]['free'] = int(d['eax'], 16)
        elif n == 'split': spl.setdefault(d['ecx'], []).append(int(d['esi'], 16))
        elif n == 'nar1': nar[d['esi']] = (int(d['[esp+34]'], 16), int(d['[esp+24]'], 16))
        if n in ('em', 'emz'):
            vals = [x.split('=', 1)[1] for x in l.split()[3:] if '=' in x][8:]
            ev.append((n, [int(x, 16) if re.fullmatch(r'[0-9a-f]+', x) else None for x in vals]))
    lt = {}
    try: lines = V.listing_lines('%s/%s.asm' % (work, a.tag), name, lt)
    except OSError: lines = {}
    tmap, _ = V.emission(ev, dict(lines=lines, text=lt))
    offs = {'%x' % t: w['off'] for t, w in tmap.items()}
    srcl = {'%x' % t: lines.get(w['off'], (0, ''))[0] for t, w in tmap.items()}
    ks = {c.lower().replace('0x', '') for c in a.const.split(',') if c}
    for t, d in sp.items():
        c0, c1 = d.get('[[[ebp+18]]+18]', '?'), d.get('[[[ebp+18]+4]+18]', '?')
        if ks and c0 not in ks and c1 not in ks: continue
        o = offs.get(t)
        print('line=%-5s off=%-6s op=%-3s const=%-8s free=%d split=%s narrowed=%s' % (srcl.get(t, '-'), '%x' % o if o is not None else '-', d['[ebp+4]'], c0 if c0 != '?' else c1,
              d.get('free', -1), spl.get(t, '-'), '(k=%d, size=%d)' % nar[t] if t in nar else '-'))
if __name__ == '__main__': main()
