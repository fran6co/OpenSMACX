#!/usr/bin/env python3
"""symcreate.py: which statement creates symbol #N. Every symbol record C2 numbers for one function, in creation
order: number (+0x1c), pool kind, IL line, phase (read = before the function gate 0x58355, post = inline expansion
and later), name; inline call sites and free-list returns interleaved. README "Symbol numbering".

  symcreate.py LOG [--fn NAME] [--out F] [--expansions]          read a log traced with HOOKS
  symcreate.py --run S UNIT ADDR [--src ALT] [--tag T] [--fn NAME] [...]
                                                                 trace with vc6trace.py first (VC6TRACE_LANE, scratch S)

--src ALT traces ALT instead of the unit. ALT is compiled with the include paths of the checkout it lives in: a file
inside another checkout (a worktree) is traced by that checkout's own vc6trace.py, because this tree's include path
plus ALT's directory would bring two copies of the headers (C2084 redefinitions in vc6_compat.h).

Line = IL line word [M+ac360] = source line - first line of the function + 1 (inline bodies count from their own
first line). --expansions prints one row per inline call site: callee and the numbers its expansion took."""
import sys, os, re, argparse, collections, subprocess
HERE = os.path.dirname(os.path.abspath(__file__))
RETS = ('26b8', '26d5', '2716', '2740', '2777', '27a4', '27bc', '28f9', '2905')   # returns of the allocator 0x10702677
HOOKS = ['alk 2677 a ecx [M+ac360]',               # allocator entry: pool kind in cl, IL line word
         'rst 31dcb a',                            # per-function reset of the counter
         'fre 59b9 a esi [esi+1c]',                # record pushed on the locals free list 0x1079bc84 (LIFO)
         'key 9518 - [ecx+14] [[ecx+14]+1c] [[ecx+14]+4] [[[ecx+14]]+18]:s'] + \
        ['alr %s a eax [eax+1c]' % r for r in RETS]   # (the default `inl` hook marks each /Ob call site)
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('log', nargs='?'); ap.add_argument('--run', nargs=3, metavar=('S', 'UNIT', 'ADDR'))
    ap.add_argument('--tag', default='symc'); ap.add_argument('--fn'); ap.add_argument('--out'); ap.add_argument('--src')
    ap.add_argument('--expansions', action='store_true')
    a = ap.parse_args()
    if a.run:
        S, unit, addr = a.run
        tracer = os.path.join(HERE, 'vc6trace.py')
        if a.src:
            src = os.path.abspath(a.src); tree = os.path.dirname(src)
            while tree != '/' and not os.path.exists(os.path.join(tree, 'recovery/tools/analysis/vc6trace/vc6trace.py')):
                tree = os.path.dirname(tree)
            own = os.path.join(tree, 'recovery/tools/analysis/vc6trace/vc6trace.py')
            if tree != '/' and os.path.join(tree, unit) == src:
                tracer = own; src = None          # the checkout's own unit: no --src needed
            elif tree != '/':
                tracer = own
        else:
            src = None
        cmd = [sys.executable, tracer, S, unit, addr, '--tag', a.tag] + (['--src', src] if src else [])
        for h in HOOKS: cmd += ['--hook', h]
        subprocess.run(cmd, stdout=subprocess.DEVNULL, check=True)
        a.log = os.path.join(S, 'trace', a.tag + '.log')
    L = open(a.log, errors='replace').read().split('\n')
    fn_i = next(i for i, l in enumerate(L) if l.startswith('B fn ') and (not a.fn or a.fn in l))
    start = max(i for i in range(fn_i) if L[i].startswith('B rst '))
    end = next((i for i in range(fn_i, len(L)) if L[i].startswith('B rst ')), len(L))
    ev = []; pend = None; names = collections.defaultdict(set)
    for i in range(start, end):
        l = L[i]
        if l.startswith('B alk '):
            m = re.search(r' ecx=(\w+) \[M\+ac360\]=(\w+)', l.split(' esp=', 1)[1])
            pend = (int(m.group(1), 16) & 0xff, int(m.group(2), 16), 'read' if i < fn_i else 'post')
        elif l.startswith('B alr ') and pend:
            m = re.search(r' eax=(\w+) \[eax\+1c\]=(\w+)', l.split(' esp=', 1)[1])
            if m: ev.append(('new', int(m.group(2), 16)) + pend); pend = None
        elif l.startswith('B fre '):
            m = re.search(r'\[esi\+1c\]=(\w+)', l); ev.append(('free', int(m.group(1), 16)))
        elif l.startswith('B inl '):
            m = re.search(r'"([^"]*)"', l); ev.append(('inl', m.group(1) if m else '?'))
        elif l.startswith('B key '):
            m = re.search(r'\[\[ecx\+14\]\+1c\]=([0-9a-f]+) \[\[ecx\+14\]\+4\]=([0-9a-f]+) '
                          r'\[\[\[ecx\+14\]\]\+18\]=[0-9a-f?]*"([^"]*)"', l)
            if m: names[int(m.group(1), 16)].add('k%x %s' % (int(m.group(2), 16) & 0xff, m.group(3)))
    out = open(a.out, 'w') if a.out else sys.stdout
    if a.expansions:   # records made between one inline test and the next belong to that expansion
        cur = None
        for e in ev + [('inl', None)]:
            if e[0] == 'inl':
                if cur: out.write('%-40s %s\n' % (cur[0][:40], ' '.join(cur[1])))
                cur = [e[1], []] if e[1] else None
            elif e[0] == 'new' and cur and e[2] != 3:
                cur[1].append('%x:k%d' % (e[1], e[2]))
        return
    for e in ev:
        if e[0] == 'inl': out.write('  --- inline test %s\n' % e[1])
        elif e[0] == 'free': out.write('  free %x\n' % e[1])
        else:
            _, n, k, ln, ph = e
            out.write('%5x kind%-2d line %-6d %s %s\n' % (n, k, ln, ph, ' | '.join(sorted(names.get(n, ())))))
main()
