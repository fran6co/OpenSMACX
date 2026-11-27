#!/usr/bin/env python3
"""sprobe.py FILE.spec [--grep REGEX] [--names A,B]: scratch/frame micro-probes under the game unit flags.

A spec holds probes separated by `== name` lines (text after `## ` on a `==` line is the expected outcome,
printed beside the result). Lines before the first `==` are a shared prelude prepended to every probe.
Each probe must define `probe`. Printed: the probe's listing (or the lines matching --grep).
Lanes FE_PFX_BASE.. (FE_JOBS)."""
import sys, os, re, argparse
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(H), 'regalloc'))
import run  # regalloc/run.py: compile_asm, functions


def parse(text):
    pre, probes, cur = [], [], None
    for l in text.split('\n'):
        if l.startswith('== '):
            if cur:
                probes.append(cur)
            name, _, exp = l[3:].partition('##')
            cur = [name.strip(), exp.strip(), []]
        elif cur is None:
            pre.append(l)
        else:
            cur[2].append(l)
    if cur:
        probes.append(cur)
    return '\n'.join(pre), [(n, e, '\n'.join(b)) for n, e, b in probes]


def compile_all(pre, probes):
    n = int(os.environ.get('FE_JOBS', '5'))
    base = int(os.environ.get('FE_PFX_BASE', '10'))
    scr = os.environ.get('SPROBE_DIR', os.path.join(run.R, 'build/recovery/fe/sprobe'))
    os.makedirs(scr, exist_ok=True)
    res = {}

    def work(i):
        out = {}
        for name, exp, body in probes[i::n]:
            path = '%s/sp%d.cpp' % (scr, i)
            open(path, 'w').write(pre + '\n' + body + '\n')
            try:
                asm = run.compile_asm(path, str(base + i))
            except SystemExit as e:
                out[name] = ['ERROR ' + str(e)[-300:]]
                continue
            fn = [ins for nm, ins in run.functions(asm) if re.search(r'\bprobe\b', nm)]
            frame = ['; %s = %s' % m for m in re.findall(r'^(\S*\$\S*) = (-?\d+)\s*$', asm, re.M)]
            out[name] = frame + ([x.replace('\t', ' ') for x in fn[0]] if fn else ['NO FUNCTION'])
        return out
    with ThreadPoolExecutor(n) as ex:
        for r in ex.map(work, range(n)):
            res.update(r)
    return res


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('spec')
    ap.add_argument('--grep')
    a = ap.parse_args()
    pre, probes = parse(open(a.spec).read())
    res = compile_all(pre, probes)
    for name, exp, body in probes:
        ins = res[name]
        print('== %s%s' % (name, ('   [expect: %s]' % exp) if exp else ''))
        for x in ins:
            if not a.grep or re.search(a.grep, x):
                print('     ' + re.sub(r'\s+', ' ', x))
