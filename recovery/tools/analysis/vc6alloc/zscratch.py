#!/usr/bin/env python3
"""zscratch.py CORPUS_DIR [--split train|test|all] [--gate G] [--dump fp|fn]
Scratch constant gate (v6, 2026-11-27, r93e; probes probes/s_zscr.spec) on the exact corpus.

Per straight-line call-free block of our /FAsc listing (exact functions; ours = the image) and per constant K (0
or 1 or any small value written by stores), the block's store weight is: 1 per `mov [abs|abs+idx], K` store,
0.8 per `mov [reg+disp], K` store (frame stores excluded), counting stores made through a register that holds K
as well as immediate stores.  Label: formed = K reaches a store through a scratch register (eax/ecx/edx) that the
block loaded with `xor r,r` / `mov r,K`; not formed = only immediate stores.  Prediction: formed iff weight >=
gate (2 by the probes).  Blocks whose register already held K on entry are skipped (formed elsewhere).
"""
import sys, os, re, pickle, glob, zlib, argparse, collections
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
sys.path.insert(0, os.path.dirname(H))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)))
import fe
import candset
from reloadscan import blocks, parse_ins, mem_of, SUB

SCR = ('eax', 'ecx', 'edx')


def imm(s):
    s = s.strip()
    if re.fullmatch(r'-?\d+', s):
        return int(s)
    return None


def scan(items, labels, out, gate, sym):
    for blk in blocks(items, labels):
        if any(t.startswith('call') or t.startswith('rep') for _, _, t in blk):
            continue
        regk = {}
        stores = collections.defaultdict(lambda: [0.0, False, []])   # K -> weight, formed via scratch
        for off, line, t in blk:
            op, ops = parse_ins(t)
            if op is None:
                continue
            if op == 'xor' and len(ops) == 2 and ops[0] == ops[1] and ops[0] in SUB:
                regk[ops[0]] = 0
                continue
            if op == 'mov' and len(ops) == 2 and ops[0] in SUB and imm(ops[1]) is not None:
                regk[ops[0]] = imm(ops[1])
                continue
            if op == 'mov' and len(ops) == 2 and 'PTR' in ops[0]:
                m = mem_of(ops[0])
                if m is None or m[0] == 'frame':
                    continue
                w = 1.0 if m[0] else 0.8
                k = imm(ops[1])
                if k is None and ops[1] in regk:
                    k = regk[ops[1]]
                    if ops[1] in SCR:
                        stores[k][1] = True
                    else:
                        continue     # callee-saved constant: v2's question
                if k is None:
                    continue
                stores[k][0] += w
                stores[k][2].append(t)
                continue
            if ops and ops[0] in SUB:
                regk.pop(ops[0], None)
        for k, (w, formed, ts) in stores.items():
            pred = w >= gate - 1e-9
            out[(pred, formed)].append((sym, k, w, ts))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('corpus')
    ap.add_argument('--split', default='all')
    ap.add_argument('--gate', type=float, default=2.0)
    ap.add_argument('--dump')
    a = ap.parse_args()
    out = collections.defaultdict(list)
    for p in sorted(glob.glob(os.path.join(a.corpus, '*.pkl'))):
        unit = os.path.basename(p)[:-4].replace('__', '/')
        if '/caviar/' in unit or '/vox' in unit:
            continue
        d = pickle.load(open(p, 'rb'))
        text = open(fe.R + '/' + unit, encoding='latin-1').read() if os.path.exists(fe.R + '/' + unit) else ''
        asm = candset.asm_markers(text) if text else set()
        for addr, v in d.items():
            if not v.get('exact') or not v.get('cod') or addr in asm:
                continue
            held = zlib.crc32(v['sym'].encode()) % 5 == 0
            if a.split == 'train' and held or a.split == 'test' and not held:
                continue
            scan(v['cod'][0], set(v['cod'][1].values()), out, a.gate, v['sym'])
    tp, fp, fn, tn = (len(out[(True, True)]), len(out[(True, False)]), len(out[(False, True)]),
                      len(out[(False, False)]))
    multi = [x for x in out[(False, False)] if x[2] > 1.01]
    print('gate %.1f  formed %d  not %d  precision %.3f recall %.3f  (TN with 2+ stores: %d)' % (
        a.gate, tp + fn, fp + tn, tp / max(tp + fp, 1), tp / max(tp + fn, 1), len(multi)))
    if a.dump:
        key = {'fp': (True, False), 'fn': (False, True)}[a.dump]
        for x in out[key][:40]:
            print('   ', x)


if __name__ == '__main__':
    main()
