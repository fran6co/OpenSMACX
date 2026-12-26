#!/usr/bin/env python3
"""hdrtype.py: header field-type screen (sg r108, 2026-12-09; user: "header changes are always good, as they can unlock
other functions").

    uv run python recovery/tools/analysis/hdrtype.py run FEALL.json OUTDIR [--lanes 4-7] [--only A,..] [--skip A,..]
        [--max-rows N] [--cap 120]
    uv run python recovery/tools/analysis/hdrtype.py list <unit> <0xADDR>

For every non-exact function of a feall report (smallest rows first): the struct/class fields it touches (`->f` /
`.f` in its body) whose declaration in a src/ header is a plain scalar get one candidate each with the same width and
the other signedness (int <-> unsigned int, int32_t <-> uint32_t, DWORD -> int, int16_t <-> uint16_t, short <->
unsigned short, uint8_t <-> int8_t, char <-> unsigned char, BYTE -> signed char, WORD -> short, BOOL -> unsigned int).
Globals are not touched (their type is in the mangled name, so the definition and binding would change too).
Each candidate is compiled in a private shadow copy of src/ per lane (OUT/shadow<lane>: src, recovery/tools,
packages/match-recovery/src; the worktree is never edited): fe on the function itself; a candidate that lowers its
rows or closes it gets a whole-tree `feall.py --all --root SHADOW` against the shadow's base pass (GAINED / LOST
exact functions over every unit that includes the header). Writes OUT/<addr>.json and OUT/hits.md; a hit keeps its
header diff (OUT/<addr>.<n>.diff). Screen only: landing stays with the coordinator.
"""
import argparse
import difflib
import json
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

os.environ['FE_SLIM'] = '0'
H = os.path.dirname(os.path.abspath(__file__))
T = os.path.dirname(H)
R = os.path.dirname(os.path.dirname(T))
sys.path.insert(0, T)
sys.path.insert(0, H)
import standin as SI   # noqa: E402

FLIP = {'int': 'unsigned int', 'unsigned int': 'int', 'unsigned': 'int', 'signed int': 'unsigned int', 'long': 'unsigned long',
        'unsigned long': 'long', 'int32_t': 'uint32_t', 'uint32_t': 'int32_t', 'DWORD': 'int', 'LONG': 'unsigned long',
        'ULONG': 'long', 'UINT': 'int', 'BOOL': 'unsigned int', 'int16_t': 'uint16_t', 'uint16_t': 'int16_t', 'short': 'unsigned short',
        'unsigned short': 'short', 'WORD': 'short', 'USHORT': 'short', 'uint8_t': 'int8_t', 'int8_t': 'uint8_t', 'char': 'unsigned char',
        'unsigned char': 'char', 'signed char': 'unsigned char', 'BYTE': 'signed char', 'UCHAR': 'signed char'}
TYPES = sorted(FLIP, key=len, reverse=True)
FIELD = re.compile(r'(?m)^([ \t]+)(%s)([ \t]+)([A-Za-z_]\w*)([ \t]*(?:\[[^\]\n]*\][ \t]*)*;)' % '|'.join(re.escape(t) for t in TYPES))


def headers():
    out = []
    for d, _, fs in os.walk(R + '/src'):
        for f in fs:
            if f.endswith('.h'):
                out.append(os.path.relpath(os.path.join(d, f), R))
    return sorted(out)


_DECLS = None


def decls():
    """field name -> [(header, offset of the type, type)] (indented declarations only: members)"""
    global _DECLS
    if _DECLS is None:
        _DECLS = {}
        for h in headers():
            t = open(R + '/' + h, encoding='latin-1').read()
            m = SI.code_mask(t)
            for d in FIELD.finditer(m):
                if 'extern' in m[SI.line_start(m, d.start()):d.start()] or 'static' in m[SI.line_start(m, d.start()):d.start()]:
                    continue
                _DECLS.setdefault(d.group(4), []).append((h, d.start(2), d.group(2)))
    return _DECLS


def candidates(unit, addr):
    text = open(R + '/' + unit, encoding='latin-1').read()
    loc = SI.locate(text, addr)
    if not loc:
        return []
    m = SI.code_mask(text)[loc[1]:loc[2]]
    names = []
    for x in re.finditer(r'(?:->|\.)\s*([A-Za-z_]\w*)\b(?!\s*\()', m):
        if x.group(1) not in names:
            names.append(x.group(1))
    D = decls()
    out = []
    for nm in names:
        for h, off, ty in D.get(nm, ()):
            out.append(dict(field=nm, header=h, off=off, type=ty, new=FLIP[ty]))
    return out


def shadow(out, lane):
    d = '%s/shadow%d' % (out, lane)
    if not os.path.isdir(d):
        for sub in ('src', 'recovery/tools', 'packages/match-recovery/src'):
            shutil.copytree(R + '/' + sub, d + '/' + sub, symlinks=True, ignore=shutil.ignore_patterns('__pycache__'))
        for f in ('AGENTS.md',):
            shutil.copy(R + '/' + f, d + '/' + f)
    return d


def fe_one(sh, unit, addr, lane):
    p = subprocess.run([sys.executable, sh + '/recovery/tools/fe.py', '--quiet', unit, '0x%08X' % addr, '--pfx', str(lane)],
                       cwd=sh, capture_output=True, text=True)
    mm = re.search(r'FE \w{8} \S+ exact=(\w+) diff=(-?\d+)', p.stdout)
    return (mm.group(1) == 'True', int(mm.group(2))) if mm else (False, None)


def feall(sh, lanes, outp):
    lo, hi = lanes
    subprocess.run(['uv', 'run', 'python', sh + '/recovery/tools/feall.py', '--all', '--root', sh, '--jobs', str(hi - lo + 1),
                    '--out', outp], cwd=sh, capture_output=True, text=True, env=dict(os.environ, FE_PFX_BASE=str(lo)))
    return {x['addr']: x['exact'] for x in json.load(open(outp)) if x['addr'] != '?'}


def apply(sh, c):
    p = sh + '/' + c['header']
    t = open(R + '/' + c['header'], encoding='latin-1').read()
    t2 = t[:c['off']] + c['new'] + t[c['off'] + len(c['type']):]
    open(p, 'w', encoding='latin-1').write(t2)
    return t, t2


def restore(sh, c):
    shutil.copy(R + '/' + c['header'], sh + '/' + c['header'])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cmd', choices=['run', 'list'])
    ap.add_argument('a1')
    ap.add_argument('a2')
    ap.add_argument('--lanes', default='4-7')
    ap.add_argument('--only', default='')
    ap.add_argument('--skip', default='')
    ap.add_argument('--max-rows', type=int, default=10 ** 9)
    ap.add_argument('--cap', type=int, default=120)
    a = ap.parse_args()
    if a.cmd == 'list':
        for c in candidates(a.a1 if a.a1.startswith(('game/', 'libs/')) else 'game/' + a.a1, int(a.a2, 16)):
            print(c['field'], c['header'], c['type'], '->', c['new'])
        return 0
    lo, hi = map(int, a.lanes.split('-'))
    lanes = list(range(lo, hi + 1))
    out = a.a2
    os.makedirs(out, exist_ok=True)
    shs = {ln: shadow(out, ln) for ln in lanes}
    basep = out + '/feall.base.json'
    base_all = json.load(open(basep)) if os.path.exists(basep) else None
    if base_all is None:
        feall(shs[lo], (lo, hi), basep)
        base_all = json.load(open(basep))
    base_ex = {x['addr']: x['exact'] for x in base_all if x['addr'] != '?'}
    rows = [x for x in base_all if not x['exact'] and 0 < x['diff'] <= a.max_rows]
    only = {x.upper().replace('0X', '').zfill(8) for x in a.only.split(',') if x}
    skip = {x.upper().replace('0X', '').zfill(8) for x in a.skip.split(',') if x}
    hits = []
    for x in sorted(rows, key=lambda x: x['diff']):
        if (only and x['addr'] not in only) or x['addr'] in skip:
            continue
        rp = '%s/%s.json' % (out, x['addr'])
        if os.path.exists(rp):
            hits += [dict(h, addr=x['addr'], sym=x['sym']) for h in json.load(open(rp)) if h.get('verdict')]
            continue
        addr = int(x['addr'], 16)
        cs = candidates(x['unit'], addr)[:a.cap]
        print('== %s %s %s rows %d: %d candidates' % (x['addr'], x['sym'][:40], x['unit'], x['diff'], len(cs)), flush=True)

        def lane_work(k):
            ln = lanes[k]
            sh = shs[ln]
            res = []
            for i in range(k, len(cs), len(lanes)):
                c = cs[i]
                apply(sh, c)
                try:
                    ex, d = fe_one(sh, x['unit'], addr, ln)
                finally:
                    restore(sh, c)
                res.append(dict(c, i=i, exact=ex, rows=d))
            return res
        with ThreadPoolExecutor(len(lanes)) as ex:
            got = [r for rs in ex.map(lane_work, range(len(lanes))) for r in rs]
        got.sort(key=lambda r: (r['rows'] if r['rows'] is not None else 10 ** 9))
        for r in got[:5]:
            print('   %s %s %s -> %s rows %s exact %s' % (r['field'], r['header'], r['type'], r['new'], r['rows'], r['exact']), flush=True)
        for r in got:
            if r['rows'] is None or (not r['exact'] and r['rows'] >= x['diff']):
                continue
            # a lead: the whole tree in the first shadow
            sh = shs[lo]
            t0, t1 = apply(sh, r)
            try:
                now = feall(sh, (lo, hi), '%s/%s.%d.feall.json' % (out, x['addr'], r['i']))
            finally:
                restore(sh, r)
            gained = sorted(k for k, v in now.items() if v and not base_ex.get(k))
            lost = sorted(k for k, v in base_ex.items() if v and not now.get(k))
            r['gained'], r['lost'] = gained, lost
            r['verdict'] = 'CLOSES' if r['exact'] and not lost else ('NET+' if len(gained) > len(lost) else 'lead')
            dp = '%s/%s.%d.diff' % (out, x['addr'], r['i'])
            open(dp, 'w').write(''.join(difflib.unified_diff(t0.splitlines(True), t1.splitlines(True), 'a/' + r['header'], 'b/' + r['header'])))
            r['diff'] = dp
            print('   LEAD %s %s -> %s: rows %s exact %s gained %s lost %s => %s' % (r['field'], r['type'], r['new'], r['rows'], r['exact'],
                  gained, lost, r['verdict']), flush=True)
            hits.append(dict(r, addr=x['addr'], sym=x['sym']))
        json.dump(got, open(rp, 'w'), indent=1)
        with open(out + '/hits.md', 'w') as f:
            f.write('| addr | function | field | header | type | rows | gained | lost | verdict | diff |\n|---|---|---|---|---|---|---|---|---|---|\n')
            for h in hits:
                f.write('| %s | %s | %s | %s | %s -> %s | %s | %s | %s | %s | %s |\n' % (h['addr'], h['sym'][:40], h['field'], h['header'], h['type'],
                        h['new'], h['rows'], ' '.join(h.get('gained', ())), ' '.join(h.get('lost', ())), h.get('verdict'), h.get('diff')))
    return 0


if __name__ == '__main__':
    sys.exit(main())
