#!/usr/bin/env python3
"""callsites.py FE_FILE... : every image call site in fe `--all` listings, with its callee and
whether the call's window (the rows since the previous call) differs.

Generalises W6's sites.py (StringTable::get only) to any callee. For each listing it disassembles
the image span, names each call target from the source ORIGINAL markers (else the raw operand:
imports, vtable slots, CRT), and classes the window as
  ok     no differing row
  REG    every differing row is the same instruction with other registers (a round-robin step,
         first fit against round robin: look for an inline overload or a named local, MATCHING_GUIDE
         "A round-robin step off at a call")
  shape  anything else
Prints the non-ok sites per listing, then the ok / REG / shape counts per callee.

Produce the listings with `fe.py <unit> <addr> --all > X.fe` (one per function). Run from the repo
root; OPENSMACX_MAIN (default: cwd) locates src/ and .opensmacx/game/terranx_original.exe.
"""
import collections, glob, os, re, subprocess, sys

ROOT = os.environ.get('OPENSMACX_MAIN', os.getcwd())
IMG = os.path.join(ROOT, '.opensmacx/game/terranx_original.exe')
REGS = r'\b(e[abcd]x|e[sd]i|ebp|[abcd][lh])\b'


def names():
    out = {}
    for f in [q for d in ('game', 'libs') for q in glob.glob(os.path.join(ROOT, d, '**/*.cpp'), recursive=True)]:
        for line in open(f, encoding='latin-1'):
            m = re.match(r'// ORIGINAL: 0x([0-9A-F]+) (\S+)', line)
            if m:
                out[int(m.group(1), 16)] = m.group(2)
    return out


def parse(row):
    left = row[3:].split('|')[0]
    right = row.split('|', 1)[1] if '|' in row else ''
    m = re.match(r'\s*([0-9a-f]+)\s+(.*)', left)
    m2 = re.match(r'\s*([0-9a-f]+)\s+(.*)', right)
    return (row[:2], int(m.group(1), 16) if m else None,
            m.group(2).strip() if m else '', m2.group(2).strip() if m2 else '')


def image_calls(lo, hi, nm):
    dis = subprocess.run(['llvm-objdump', '-d', '-M', 'intel', '--no-show-raw-insn',
                          '--start-address=%#x' % lo, '--stop-address=%#x' % hi, IMG],
                         capture_output=True, text=True).stdout
    calls = {}
    for line in dis.split('\n'):
        m = re.match(r'\s*([0-9a-f]+):\s+call\s+(.*)', line)
        if m:
            t = m.group(2).strip()
            mm = re.match(r'0x([0-9a-f]+)', t)
            calls[int(m.group(1), 16)] = nm.get(int(mm.group(1), 16), t) if mm else t
    return calls


def main():
    nm = names()
    agg = collections.defaultdict(lambda: [0, 0, 0])
    for fe in sys.argv[1:]:
        rows = [parse(r) for r in open(fe).read().split('\n') if re.match(r'^(!!|!>|  ) ', r)]
        addrs = [r[1] for r in rows if r[1]]
        if not addrs:
            continue
        calls = image_calls(min(addrs), max(addrs) + 16, nm)
        prev, out = 0, []
        for j, r in enumerate(rows):
            if r[1] not in calls:
                continue
            bad = [x for x in rows[prev:j + 1] if x[0] != '  ']
            prev = j + 1
            if not bad:
                kind = 0
            elif all(x[0] == '!!' and x[2] and x[3] and
                     re.sub(REGS, 'R', x[2]) == re.sub(REGS, 'R', x[3]) for x in bad):
                kind = 1
            else:
                kind = 2
            agg[calls[r[1]]][kind] += 1
            if kind:
                out.append('  %s %x %s (%d rows)' % (('REG', 'shape')[kind - 1], r[1], calls[r[1]], len(bad)))
        if out:
            print(fe)
            print('\n'.join(out))
    print('\n== per callee: ok / REG / shape')
    for k, v in sorted(agg.items(), key=lambda kv: -(kv[1][1] * 10 + kv[1][2])):
        if v[1] or v[2]:
            print('%4d %4d %4d  %s' % (v[0], v[1], v[2], k))


if __name__ == '__main__':
    main()
