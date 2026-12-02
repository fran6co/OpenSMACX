#!/usr/bin/env python3
"""swaps.py: macro / helper / expansion choices as a slot lever (r-w4 round 6, 2026-12-02).

    uv run python swaps.py S UNIT 0xADDR [--jobs 5] [--lane 34] [--kinds wrap,max,tern] [--max-sites N] [--out DIR]

SLOTS.md "Counted but not emitted": stack.c counts references that leave no instruction, and which ones exist
is a source choice: an expanded helper whose arms assign the variable, a macro that reads an argument twice,
a written-out form instead of the helper.  For one function this tool rewrites one site at a time:

  wrap  `wrap_map_x(e)` <-> `xrange(e)` (the ?: helper and the if-chain helper, same value)
  max   `v = max(v, e);` / `v = min(v, e);` (windows.h macro, reads v twice) -> `if (v <= e) v = e;`
        (`>=` for min; the macro stores e on equality), with e in a temporary when it is not a name or a constant
  tern  `v = c ? a : b;` -> `if (c) v = a; else v = b;`
  range `v = range(e, lo, hi);` (inline function, three return arms) -> written out as one store and two
        conditional stores
  ifmax `if (v < e) v = e;` (one line or a braced block) -> `v = max(v, e);` (`>` -> min)

and compares each variant with the unchanged source: the function's instructions with frame operands masked
(must be identical: then only counts moved), slotmodel.py inverse's replay rows off the image and membership
pairs off.  A line `KEEP` is an identical-instruction variant that lowers membership, or keeps it and lowers
rows.  Variants are written under --out (default .opensmacx/work/w4/swaps)."""
import sys, os, re, argparse, subprocess, concurrent.futures

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../../..'))


def body_range(lines, addr):
    a = '0x%08X' % int(addr, 16)
    i = next(k for k, l in enumerate(lines) if l.startswith('// ORIGINAL: ') and a.lower() in l.lower())
    while lines[i].startswith('//') or not re.search(r'\{\s*(//.*)?$', lines[i]):
        i += 1
    j = i + 1
    while lines[j] != '}':
        j += 1
    return i, j


def sites(lines, lo, hi, kinds):
    out = []
    for k in range(lo, hi):
        l = lines[k]
        if l.lstrip().startswith('//'):
            continue
        if 'wrap' in kinds:
            for m in re.finditer(r'\b(wrap_map_x|xrange)\(', l):
                other = 'xrange' if m.group(1) == 'wrap_map_x' else 'wrap_map_x'
                out.append((k, 'wrap', l[:m.start()] + other + l[m.start() + len(m.group(1)):], k))
        if 'max' in kinds:
            m = re.match(r'^(\s*)(\w+) = (max|min)\(\2, (.+)\);(\s*//.*)?$', l)
            if m:
                ind, v, f, e, c = m.groups()
                op = '<=' if f == 'max' else '>='   # the macro keeps v only when v > e (max) / v < e (min)
                if re.fullmatch(r'\w+', e):
                    new = '%sif (%s %s %s) %s = %s;%s' % (ind, v, op, e, v, e, c or '')
                else:
                    new = '%s{ int bound = %s; if (%s %s bound) %s = bound; }%s' % (ind, e, v, op, v, c or '')
                out.append((k, 'max', new, k))
        if 'range' in kinds and re.match(r'^\s*(int )?\w+ = range\(', l):
            # one statement, possibly over several lines: v = range(e, lo, hi);
            k2 = k; st = l
            while not st.rstrip().endswith(';') and k2 + 1 < hi:
                k2 += 1; st += ' ' + lines[k2].strip()
            m = re.match(r'^(\s*)(int )?(\w+) = range\((.*)\);\s*$', st)
            if m:
                ind, decl, v, args = m.groups(); parts = []; dep = 0; cur = ''
                for ch in args:
                    if ch == ',' and dep == 0:
                        parts.append(cur.strip()); cur = ''; continue
                    dep += ch in '(['; dep -= ch in ')]'; cur += ch
                parts.append(cur.strip())
                if len(parts) == 3 and not re.search(r'\b%s\b' % v, args):
                    e, lo_, hi_ = parts
                    out.append((k, 'range', '%s%s%s = %s; if (%s < %s || %s < %s) %s = %s; else if (%s > %s) %s = %s;' % (
                        ind, decl or '', v, e, v, lo_, hi_, lo_, v, lo_, v, hi_, v, hi_), k2))
        if 'ifmax' in kinds:
            m = re.match(r'^(\s*)if \((\w+) (<|<=|>|>=) (\w+|-?\d+)\) \2 = \4;(\s*//.*)?$', l)
            k2 = k
            if not m and k + 2 < hi and re.match(r'^\s*\}\s*$', lines[k + 2]):
                m2 = re.match(r'^(\s*)if \((\w+) (<|<=|>|>=) (\w+|-?\d+)\) \{\s*$', l)
                if m2 and re.match(r'^\s*%s = %s;\s*$' % (re.escape(m2.group(2)), re.escape(m2.group(4))), lines[k + 1]):
                    m = m2; k2 = k + 2
            if m:
                ind, v, op, e = m.group(1), m.group(2), m.group(3), m.group(4)
                f = 'max' if op in ('<', '<=') else 'min'
                out.append((k, 'ifmax', '%s%s = %s(%s, %s);' % (ind, v, f, v, e), k2))
        if 'tern' in kinds:
            m = re.match(r'^(\s*)(\w+) = ([^?;]+?) \? ([^:;?]+) : ([^;?]+);(\s*//.*)?$', l)
            if m and l.count('(') == l.count(')'):
                ind, v, c, a, b, cm = m.groups()
                out.append((k, 'tern', '%sif (%s) %s = %s; else %s = %s;%s' % (ind, c, v, a, v, b, cm or ''), k))
    return out


def norm_listing(asm, sym):
    on = False; ins = []
    for l in open(asm, errors='replace'):
        if not on and ' PROC' in l and sym in l.split(' PROC')[0] and not l.startswith(';'):
            on = True; continue
        if on and ' ENDP' in l:
            break
        m = re.match(r'  [0-9a-f]{5}\t[^\t]*\t(.*)', l) if on else None
        if m:
            t = re.sub(r'\s+', ' ', m.group(1)).strip()
            t = re.sub(r'[$_\w]*\$\d*\[ebp\]|\$T\d+\[ebp\]|-?\d+\+\[ebp\]|\[ebp[-+]\d+\]', 'F', t)
            t = re.sub(r'\$L\d+', 'L', t); t = re.sub(r'\$T\d+', 'T', t)
            ins.append(t)
    return ins


def run(S, unit, addr, src, lane):
    env = dict(os.environ, VC6TRACE_LANE=str(lane), FE_PFX_BASE=str(lane))
    out = subprocess.run(['uv', 'run', 'python', os.path.join(HERE, 'slotmodel.py'), 'inverse', S, unit, addr,
                          '--src', src, '--max-delta', '1', '--pairs', '1'], capture_output=True, text=True,
                         env=env, cwd=HERE).stdout
    rows = re.search(r'replay rows off the image: (\d+)', out)
    mem = re.search(r'membership pairs off: (\d+)', out)
    fe = re.search(r'^FE \S+ (\S+) .*diff=(\d+)', out, re.M)
    tag = os.path.splitext(os.path.basename(src))[0] + '_' + addr
    asm = os.path.join(S, 'trace', tag + '.asm')
    if not (rows and mem and fe and os.path.exists(asm)):
        return None
    return dict(rows=int(rows.group(1)), mem=int(mem.group(1)), diff=int(fe.group(2)), ins=norm_listing(asm, fe.group(1)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('S'); ap.add_argument('unit'); ap.add_argument('addr')
    ap.add_argument('--jobs', type=int, default=5); ap.add_argument('--lane', type=int, default=34)
    ap.add_argument('--kinds', default='wrap,max,tern,range,ifmax'); ap.add_argument('--max-sites', type=int, default=40)
    ap.add_argument('--out', default=os.path.join(ROOT, '.opensmacx/work/w4/swaps'))
    ap.add_argument('--variants', help='comma-separated hand-written variant sources to screen instead of the generated sites')
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    path = os.path.join(ROOT, a.unit)
    lines = open(path).read().split('\n')
    lo, hi = body_range(lines, a.addr)
    ss = [] if a.variants else sites(lines, lo, hi, a.kinds.split(','))[:a.max_sites]
    stem = os.path.splitext(os.path.basename(a.unit))[0] + '_' + a.addr.lower().replace('0x', '')
    base_src = os.path.join(a.out, stem + '_base.cpp')
    open(base_src, 'w').write('\n'.join(lines))
    jobs = [('base', None, None, base_src)]
    for n, (k, kind, new, k2) in enumerate(ss):
        m = list(lines); m[k] = new
        for j in range(k + 1, k2 + 1):
            m[j] = ''
        p = os.path.join(a.out, '%s_s%d.cpp' % (stem, n))
        open(p, 'w').write('\n'.join(m))
        jobs.append(('s%d' % n, k + 1, kind, p))
    for n, p in enumerate(a.variants.split(',') if a.variants else []):
        jobs.append(('v%d' % n, 0, 'hand', os.path.abspath(p)))
    res = {}
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        fut = {ex.submit(run, a.S, a.unit, a.addr, j[3], a.lane + i % a.jobs): j for i, j in enumerate(jobs)}
        for f in concurrent.futures.as_completed(fut):
            res[fut[f][0]] = f.result()
    b = res.get('base')
    if not b:
        print('%s %s: base run failed' % (a.unit, a.addr)); return
    print('%s %s base: rows %d membership %d diff %d (%d sites)' % (a.unit, a.addr, b['rows'], b['mem'], b['diff'], len(ss)))
    for name, ln, kind, p in jobs[1:]:
        r = res.get(name)
        if not r:
            print('  L%-5d %-4s failed' % (ln, kind)); continue
        same = r['ins'] == b['ins']
        keep = same and (r['mem'] < b['mem'] or (r['mem'] == b['mem'] and r['rows'] < b['rows']))
        print('  L%-5d %-4s instr %-9s rows %3d (%+d) membership %2d (%+d) diff %4d%s  %s' % (
            ln, kind, 'identical' if same else 'CHANGED', r['rows'], r['rows'] - b['rows'], r['mem'], r['mem'] - b['mem'],
            r['diff'], '  KEEP' if keep else '', os.path.basename(p)))


if __name__ == '__main__':
    main()
