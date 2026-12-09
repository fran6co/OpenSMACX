#!/usr/bin/env python3
"""addrweb.py: address CSE webs (`lea R, [B + K]` kept in a register and used later through R) on both sides of a
corpus (corpus.py pickles), for the BACKEND 62 question (nj r105): when does VC6 keep a member / frame address in a
register across a stretch of the function, and when does it re-form it at each use?

  addrweb.py census CORPUS_DIR [--only 0xA,..] [--json OUT] [--min-uses N]
        every lea-formed address on either side, paired by (base, displacement); per pair the web on each side
        (uses through R, calls crossed, span in instructions) and the direct occurrences `[B + K ...]` that a
        re-formed address leaves instead. Summary by class: both / ours-only / image-only long webs.
  addrweb.py show CORPUS_DIR 0xADDR      the pairs of one function, with the instructions of each web

A web is read in straight-line order from the lea: its uses are the later instructions that read R (as a memory
base, a pushed value, a copied value or an operand) until R is written again. That ignores branches, so a web
that ends on one arm and continues on the other is read as one; it is a census, not a liveness proof.
A web is `long` when R is callee-saved (ebx/esi/edi/ebp) and it is used after at least one call.
Screens only: nothing here edits src/ or banks claims."""
import sys, os, re, json, pickle, argparse, glob
from collections import Counter, defaultdict

REGS32 = ('eax', 'ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp', 'esp')
SUB = {'eax': ('eax', 'ax', 'al', 'ah'), 'ebx': ('ebx', 'bx', 'bl', 'bh'), 'ecx': ('ecx', 'cx', 'cl', 'ch'),
       'edx': ('edx', 'dx', 'dl', 'dh'), 'esi': ('esi', 'si'), 'edi': ('edi', 'di'), 'ebp': ('ebp', 'bp'),
       'esp': ('esp', 'sp')}
SAVED = ('ebx', 'esi', 'edi', 'ebp')
LEA = re.compile(r'^lea (e[a-z]{2}), \[(e[a-z]{2}) ([+-]) (0x[0-9a-f]+|\d+)\]$')
WRITERS = ('mov', 'movsx', 'movzx', 'lea', 'xor', 'add', 'sub', 'and', 'or', 'imul', 'shl', 'shr', 'sar', 'inc',
           'dec', 'neg', 'not', 'pop', 'sbb', 'adc', 'cdq', 'setne', 'sete', 'xchg')
CALL_CLOBBER = ('eax', 'ecx', 'edx')


def _tok(text):
    m = text.split(' ', 1)
    return m[0], (m[1] if len(m) > 1 else '')


def _ops(rest):
    out, depth, cur = [], 0, ''
    for ch in rest:
        if ch == '[':
            depth += 1
        elif ch == ']':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur.strip())
            cur = ''
        else:
            cur += ch
    if cur.strip():
        out.append(cur.strip())
    return out


def _names(op, reg):
    return any(re.search(r'\b%s\b' % s, op) for s in SUB[reg])


def writes(text, reg):
    mn, rest = _tok(text)
    if mn == 'call':
        return reg in CALL_CLOBBER
    if mn == 'cdq':
        return reg == 'edx'
    if mn.startswith('rep') or mn in ('movsd', 'movsb', 'stosd', 'stosb'):
        return reg in ('ecx', 'esi', 'edi')
    ops = _ops(rest)
    if not ops or mn not in WRITERS:
        return False
    return ops[0] in SUB[reg] and '[' not in ops[0]


def reads(text, reg):
    mn, rest = _tok(text)
    ops = _ops(rest)
    if not ops:
        return False
    if mn in ('mov', 'movsx', 'movzx', 'lea', 'pop') and ops[0] in SUB[reg]:
        return any(_names(o, reg) for o in ops[1:])
    return any(_names(o, reg) for o in ops)


def leas(seq):
    """[(index, R, base, K)] for `lea R, [B +- K]` with one base register and no index."""
    out = []
    for i, t in enumerate(seq):
        m = LEA.match(t)
        if m and m.group(1) != m.group(2):
            k = int(m.group(4), 0) * (-1 if m.group(3) == '-' else 1)
            out.append((i, m.group(1), m.group(2), k))
    return out


def web(seq, i, reg):
    uses, calls, last, callsin = [], 0, i, 0
    for j in range(i + 1, len(seq)):
        t = seq[j]
        if t.startswith('ret'):
            break
        if reads(t, reg):
            uses.append(j)
            last = j
            calls += callsin
            callsin = 0
        if t.startswith('call'):
            callsin += 1
        if writes(t, reg):
            break
    return dict(at=i, reg=reg, uses=len(uses), use_at=uses, calls=calls, span=last - i,
                long=reg in SAVED and calls > 0 and len(uses) >= 2)


def direct(seq, base, k):
    """occurrences of the address re-formed in an operand: [B + K], [B + K + x], [x + B + K] (folded), excluding
    the leas themselves."""
    pat = re.compile(r'\[[^\]]*\b%s\b[^\]]*\]' % base)
    n = 0
    for t in seq:
        if t.startswith('lea') and LEA.match(t):
            continue
        for m in pat.finditer(t):
            disp = sum(int(x.replace(' ', ''), 0) for x in re.findall(r'[+-] ?(?:0x[0-9a-f]+|\d+)(?![\w*])', m.group(0)))
            if disp == k or (k > 0x40 and k <= disp < k + 0x400):
                n += 1
    return n


def analyse(f):
    img = [r[1][1] for r in f['rows'] if r[1]]
    our = [r[2][1] for r in f['rows'] if r[2]]
    pairs = defaultdict(lambda: {'img': [], 'ours': []})
    for side, seq in (('img', img), ('ours', our)):
        for i, r, b, k in leas(seq):
            pairs[(b, k)][side].append(web(seq, i, r))
    out = []
    for (b, k), v in sorted(pairs.items(), key=lambda x: (x[0][0], x[0][1])):
        ci = max((w['calls'] for w in v['img'] if w['long']), default=0)
        co = max((w['calls'] for w in v['ours'] if w['long']), default=0)
        # `ours` / `img`: that side's web crosses at least 3 more calls (one side function-wide, the other local)
        cls = ('short' if not ci and not co else 'ours' if co >= ci + 3 else 'img' if ci >= co + 3 else 'both')
        out.append(dict(base=b, k=k, cls=cls, img=v['img'], ours=v['ours'],
                        direct=[direct(img, b, k), direct(our, b, k)]))
    return out, img, our


def load(corpus):
    for p in sorted(glob.glob(corpus + '/*.pkl')):
        unit = os.path.basename(p)[:-4].replace('__', '/')
        for addr, f in pickle.load(open(p, 'rb')).items():
            if f.get('rows'):
                yield unit, addr, f


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('cmd', choices=('census', 'show'))
    ap.add_argument('corpus')
    ap.add_argument('addr', nargs='?')
    ap.add_argument('--only')
    ap.add_argument('--json')
    a = ap.parse_args(argv)
    only = {int(x, 16) for x in a.only.split(',')} if a.only else None
    if a.cmd == 'show':
        only = {int(a.addr, 16)}
    tot = Counter()
    recs = []
    for unit, addr, f in load(a.corpus):
        if only and addr not in only:
            continue
        res, img, our = analyse(f)
        for p in res:
            key = p['cls'] + (':this' if p['base'] not in ('esp', 'ebp') else ':frame')
            tot[key] += 1
            tot[key + (':exact' if f['exact'] else ':diff')] += 1
            if p['cls'] != 'short':
                recs.append(dict(unit=unit, addr='%08X' % addr, sym=f['sym'], exact=f['exact'], diff=f['diff'],
                                 **{k: v for k, v in p.items()}))
            if a.cmd == 'show':
                print('%s %+#x  %-5s direct img %d ours %d' % (p['base'], p['k'], p['cls'], *p['direct']))
                for side, seq in (('img', img), ('ours', our)):
                    for w in p[side]:
                        print('   %-4s %s uses %d calls %d span %d%s' % (side, w['reg'], w['uses'], w['calls'],
                              w['span'], ' LONG' if w['long'] else ''))
                        for j in [w['at']] + w['use_at'][:6]:
                            print('        %4d %s' % (j, seq[j]))
    if a.cmd == 'census':
        for k in sorted(tot):
            print('%-24s %d' % (k, tot[k]))
        print()
        for r in recs:
            if r['cls'] in ('ours', 'img'):
                wi = max((w['uses'] for w in r['img']), default=0)
                wo = max((w['uses'] for w in r['ours']), default=0)
                print('%-5s %s %-40s exact=%d diff=%-4s %s%+#x uses img %d ours %d direct img %d ours %d  %s' % (
                    r['cls'], r['addr'], r['sym'][:40], r['exact'], r['diff'], r['base'], r['k'], wi, wo,
                    r['direct'][0], r['direct'][1], r['unit']))
        if a.json:
            json.dump(recs, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()


def late_starts(corpus, side='img'):
    """long webs with direct occurrences of the same address (`[B + K]`, the vbptr / member form) BEFORE the lea:
    the web starts late although the address node occurs earlier (the BACKEND 62 shape). -> [(unit, addr, sym,
    exact, base, k, n_before, lea_at, uses, calls)]"""
    out = []
    for unit, addr, f in load(corpus):
        seqs = {'img': [r[1][1] for r in f['rows'] if r[1]], 'ours': [r[2][1] for r in f['rows'] if r[2]]}
        seq = seqs[side]
        for i, r, b, k in leas(seq):
            w = web(seq, i, r)
            if not w['long'] or b in ('esp', 'ebp'):
                continue
            pat = re.compile(r'\[%s \+ %s\]' % (b, re.escape(hex(k))))
            before = sum(1 for t in seq[:i] if pat.search(t))
            if before:
                out.append((unit, addr, f['sym'], f['exact'], b, k, before, i, w['uses'], w['calls']))
    return out


def vbase_reads(seq, b, k):
    """indices of virtual-base accesses through the member at B+K: `mov R1, [B + K]`, then `mov R2, [R1 + n]`
    within 3 instructions, then an operand naming R2 and B (the vboff + this form)."""
    out = []
    pat = re.compile(r'^mov (e[a-z]{2}), dword ptr \[%s \+ %s\]$' % (b, re.escape(hex(k))))
    for i, t in enumerate(seq):
        m = pat.match(t)
        if not m:
            continue
        r1 = m.group(1)
        for j in range(i + 1, min(i + 4, len(seq))):
            m2 = re.match(r'^mov (e[a-z]{2}), dword ptr \[%s \+ (?:4|8|0xc)\]$' % r1, seq[j])
            if m2:
                r2 = m2.group(1)
                if any(re.search(r'\[[^\]]*\b%s\b[^\]]*\b%s\b|\[[^\]]*\b%s\b[^\]]*\b%s\b' % (r2, b, b, r2), seq[x])
                       for x in range(j + 1, min(j + 6, len(seq)))):
                    out.append(i)
                break
    return out


def vbase_webs(corpus):
    """every function (both sides) with a virtual-base access through B+K and a lea-formed B+K web: where the web
    starts relative to the first vbase access (`top` = within 6 instructions of it, `late` = after later vbase
    accesses re-read [B+K])."""
    out = []
    for unit, addr, f in load(corpus):
        seqs = {'img': [r[1][1] for r in f['rows'] if r[1]], 'ours': [r[2][1] for r in f['rows'] if r[2]]}
        res = {}
        for side, seq in seqs.items():
            for i, r, b, k in leas(seq):
                if b in ('esp', 'ebp'):
                    continue
                vb = vbase_reads(seq, b, k)
                if not vb:
                    continue
                w = web(seq, i, r)
                before = [x for x in vb if x < i]
                res.setdefault((b, k), {})[side] = dict(lea=i, reg=r, uses=w['uses'], calls=w['calls'],
                                                       vb_before=len(before), vb_total=len(vb),
                                                       start='top' if before and i - before[0] <= 6 else
                                                       'late' if before else 'first')
        for (b, k), v in res.items():
            out.append(dict(unit=unit, addr='%08X' % addr, sym=f['sym'], exact=f['exact'], diff=f['diff'],
                            base=b, k=k, **v))
    return out


def dominates(rows, i, j):
    """straight-line dominance approximation on one side's (off, text, bytes, target) list: instruction i
    dominates j (> i) when no jump before i lands in (off_i, off_j]."""
    lo, hi = rows[i][0], rows[j][0]
    return not any(r[3] is not None and lo < r[3] <= hi for r in rows[:i])


def dominated_late(corpus, any_member=False):
    """webs (lea B+K, B not a frame register) used as a value or base later, with an earlier access of the
    same address that dominates the lea: §62 predicts a web from that access on. any_member: count every
    `[B + K]` read as the earlier access, not only virtual-base reads. -> records per side."""
    out = []
    for unit, addr, f in load(corpus):
        for side, col in (('img', 1), ('ours', 2)):
            rows = [r[col] for r in f['rows'] if r[col]]
            seq = [r[1] for r in rows]
            for i, r, b, k in leas(seq):
                if b in ('esp', 'ebp'):
                    continue
                w = web(seq, i, r)
                if w['uses'] < 1:
                    continue
                if any_member:
                    pat = re.compile(r'\[%s \+ %s\]' % (b, re.escape(hex(k))))
                    acc = [x for x, t in enumerate(seq[:i]) if pat.search(t) and not t.startswith('lea')]
                else:
                    acc = [x for x in vbase_reads(seq, b, k) if x < i]
                dom = [x for x in acc if dominates(rows, x, i)]
                if dom and i - dom[-1] > 6:
                    out.append(dict(unit=unit, addr='%08X' % addr, sym=f['sym'], exact=f['exact'], side=side,
                                    base=b, k=k, lea=i, dom=dom, uses=w['uses'], calls=w['calls']))
    return out
