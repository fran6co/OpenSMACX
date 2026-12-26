#!/usr/bin/env python3
"""seq.py <unit> <addr> <spec> [<spec> ...] [--src ALT] [--pfx P]: the order of loads of chosen global operands in our
compile of a function vs the image (relocated operands are masked by fe/measure, so a swapped pair of loads reads
equal). A spec is SYMSUBSTR:OFF@IMGADDR (OFF hex addend, IMGADDR the image address of SYM+OFF); each spec gets a
letter A, B, .. in the given order. Prints ours, image and the differing positions (image addresses)."""
import sys, os, struct, argparse
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))))
import fe

def run(unit, addr, specs, src=None, pfx=None):
    unit = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
    src = os.path.abspath(src) if src else fe.R + '/' + unit
    c, err = fe.compile_unit(unit, src, pfx or fe.PFX)
    if c is None: return None, None, 'COMPILE FAIL ' + str(err)
    text = open(src, encoding='latin-1').read()
    sym, lo, hi = fe.ident(text, addr)
    s = c.function(sym); sec = c.sections[s.section - 1]
    ours = []
    for r in sorted(sec.relocations):
        sy = c.symbols.get(r[1])
        if sy is None: continue
        add = struct.unpack('<I', sec.data[r[0]:r[0] + 4])[0]
        for k, (ss, off, ia) in enumerate(specs):
            if ss in sy.name and add == off: ours.append((r[0], chr(65 + k)))
    img = []
    for ins in fe.md.disasm(fe.imgbytes(lo, hi), lo):
        for kk in range(ins.size - 3):
            v = struct.unpack('<I', ins.bytes[kk:kk + 4])[0]
            hit = [k for k, (ss, off, ia) in enumerate(specs) if v == ia]
            if hit: img.append((ins.address, chr(65 + hit[0]))); break
    return ours, img, None

def main():
    ap = argparse.ArgumentParser(); ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('specs', nargs='+')
    ap.add_argument('--src'); ap.add_argument('--pfx')
    a = ap.parse_args()
    specs = []
    for sp in a.specs:
        ss, rest = sp.rsplit(':', 1); off, ia = rest.split('@')
        specs.append((ss, int(off, 16), int(ia, 16)))
    ours, img, err = run(a.unit, int(a.addr, 16), specs, a.src, a.pfx)
    if err: sys.exit(err)
    o = ''.join(x[1] for x in ours); i = ''.join(x[1] for x in img)
    print('ours', o); print('img ', i)
    if len(o) == len(i):
        d = [k for k in range(len(o)) if o[k] != i[k]]
        print('diff', len(d), ' '.join('%d:%x' % (k, img[k][0]) for k in d))
    else: print('length differs', len(o), len(i))

if __name__ == '__main__': main()
