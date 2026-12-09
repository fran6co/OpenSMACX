#!/usr/bin/env python3
"""copyshape.py: census of kept register copies (the "a-copy" class: a second piece or a copy of one value).

    uv run python copyshape.py CORPUS [--exact|--all] [--only ADDR,..] [--kind KIND] [--show N] [--json F]

CORPUS is a corpus.py directory (one pickle per unit, rows + our /FAsc listing). For every function it scans the
image side (for exact functions the image equals ours, so the listing's source lines apply) for register copies
`mov rB, rA` (32-bit general registers) and classifies each by what happens to both registers after it, in
straight-line order up to the next label, jump or return:

  live      rA is read again before it is written: the copy did not coalesce (two pieces of one value, or a
            copy kept because both names are live).  Sub-kinds by the uses of rB before its next write:
              live:1op   rB is read once, as the second operand of an ALU/compare instruction (decode_frame's
                         `mov ebp,eax; sub edi,ebp`)
              live:dst   rB's first use is the destination of a two-operand ALU instruction: the left operand
                         copied because the value stays live (`mov edx,eax; sub edx,ecx` with eax read later);
                         this shows only liveness (a CSE or variable used again), not a second piece
              live:push  rB is only pushed
              live:N     rB read N times otherwise

Measured mechanisms (BACKEND "(next) rs"): every exact `live:1op` copy read is the forwarded value of a field the
function already holds in a register, re-read either inside an inline expansion (rect_width(&member) after the
caller read member.left) or after a store to it in the caller (`client_rect_.left += dx; right - client_rect_.left`).
The copy's destination is a code-generator temporary, not an allocator candidate (no serve, no piece). A re-read
of a field the caller only loaded, written in the caller's own statements, merges into one CSE web (no copy).
  dead      rA is written (or the window ends) before any read: an ordinary move (coalescing refused or a
            different home), not a kept copy.

For exact functions it prints, per kind, the source line of each copy (from our listing), so the constructs that
produce a kind can be read off the corpus; with --all it lists the non-exact functions' image copies that ours
lacks at the aligned row (the a-copy rows), by kind.
"""
import sys, os, re, glob, pickle, argparse, collections, json

REGS = ('eax', 'ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp')
SUB = {'eax': ('ax', 'al', 'ah'), 'ebx': ('bx', 'bl', 'bh'), 'ecx': ('cx', 'cl', 'ch'), 'edx': ('dx', 'dl', 'dh'),
       'esi': ('si',), 'edi': ('di',), 'ebp': ('bp',)}
TOK = re.compile(r'[a-z]+')
WRITE1 = {'mov', 'movsx', 'movzx', 'lea', 'pop', 'xor', 'sub', 'add', 'and', 'or', 'imul', 'shl', 'shr', 'sar',
          'neg', 'not', 'inc', 'dec', 'sbb', 'adc', 'setne', 'sete', 'setg', 'setl', 'setge', 'setle', 'xchg'}
PURE_WRITE = {'mov', 'movsx', 'movzx', 'lea', 'pop'}
END = re.compile(r'^(j[a-z]+|ret|jmp)\b')
COPY = re.compile(r'^mov (e[a-z]{2}), (e[a-z]{2})$')
ALU2 = ('sub', 'add', 'and', 'or', 'xor', 'imul', 'sbb', 'adc', 'shl', 'shr', 'sar')


def regs_in(s):
    out = set()
    for t in TOK.findall(s):
        for r, subs in SUB.items():
            if t == r or t in subs:
                out.add(r)
    return out


def split(text):
    m = text.split(None, 1)
    op = m[0]
    args = [a.strip() for a in m[1].split(',')] if len(m) > 1 else []
    return op, args


def effects(text):
    """-> (reads, writes) register sets of one instruction (approximate x86 semantics for VC6 code)."""
    op, args = split(text)
    reads, writes = set(), set()
    if op == 'call':
        return regs_in(text) | {'esp'}, {'eax', 'ecx', 'edx'}
    if op in ('push',):
        return regs_in(text), set()
    if op in ('cdq',):
        return {'eax'}, {'edx'}
    if op in ('idiv', 'div'):
        return {'eax', 'edx'} | regs_in(text), {'eax', 'edx'}
    if op == 'imul' and len(args) == 1:
        return {'eax'} | regs_in(text), {'eax', 'edx'}
    if op.startswith('rep') or op in ('movsd', 'stosd', 'movsb', 'stosb'):
        return {'esi', 'edi', 'ecx', 'eax'}, {'esi', 'edi', 'ecx'}
    if not args:
        return regs_in(text), set()
    dst = args[0]
    rest = ','.join(args[1:])
    if '[' in dst:
        return regs_in(text), set()
    dr = regs_in(dst)
    if op in ('cmp', 'test'):
        return regs_in(text), set()
    if op in PURE_WRITE or (op in ('xor', 'sub', 'sbb') and len(args) == 2 and args[0] == args[1]):
        # sub-register writes (mov al, ..) keep the rest of the register: a read too
        partial = dst not in REGS
        return regs_in(rest) | (dr if partial else set()), dr
    if op in WRITE1 or op.startswith('set') or op.startswith('cmov'):
        return regs_in(text), dr
    return regs_in(text), dr


def scan_copies(ins):
    """ins: list of (off, text, is_label_start). -> list of (index, rB, rA, kind, uses)"""
    out = []
    for i, (off, text, lab) in enumerate(ins):
        m = COPY.match(text)
        if not m:
            continue
        rb, ra = m.group(1), m.group(2)
        if rb == ra or rb not in REGS or ra not in REGS:
            continue
        a_state = None   # 'read' / 'dead'
        b_uses = []
        b_done = False
        for j in range(i + 1, len(ins)):
            o2, t2, lab2 = ins[j]
            if lab2:
                break
            rd, wr = effects(t2)
            if not b_done:
                if rb in rd:
                    b_uses.append(t2)
                if rb in wr and not (rb in rd and split(t2)[0] not in PURE_WRITE):
                    b_done = True
                elif rb in wr:
                    pass
            if a_state is None:
                if ra in rd:
                    a_state = 'read'
                elif ra in wr:
                    a_state = 'dead'
            if END.match(t2):
                break
            if a_state is not None and b_done:
                break
        if a_state != 'read':
            kind = 'dead'
        else:
            ops = [split(u) for u in b_uses]
            if len(b_uses) == 1 and ops[0][0] in ('sub', 'add', 'cmp', 'and', 'or', 'xor', 'imul', 'sbb', 'adc') \
                    and len(ops[0][1]) == 2 and ops[0][1][1] == rb:
                kind = 'live:1op'
            elif b_uses and ops[0][0] in ALU2 and len(ops[0][1]) == 2 and ops[0][1][0] == rb:
                kind = 'live:dst'
            elif b_uses and all(o[0] == 'push' for o in ops):
                kind = 'live:push'
            else:
                kind = 'live:%d' % len(b_uses)
        out.append((i, rb, ra, kind, b_uses))
    return out


def image_ins(rec):
    ins = []
    targets = set()
    for fl, im, ou in rec['rows']:
        if im is not None and im[3] is not None:
            targets.add(im[3])
    for fl, im, ou in rec['rows']:
        if im is None:
            continue
        ins.append((im[0], im[1], im[0] in targets))
    return ins


def our_ins(rec):
    ins = []
    targets = set()
    for fl, im, ou in rec['rows']:
        if ou is not None and ou[3] is not None:
            targets.add(ou[3])
    for fl, im, ou in rec['rows']:
        if ou is None:
            continue
        ins.append((ou[0], ou[1], ou[0] in targets))
    return ins


def load(corpus):
    for f in sorted(glob.glob(os.path.join(corpus, '*.pkl'))):
        d = pickle.load(open(f, 'rb'))
        unit = os.path.basename(f)[:-4].replace('__', '/')
        for addr, rec in d.items():
            if rec and rec.get('rows'):
                yield unit, addr, rec


def srcline(unit, line, cache={}):
    root = os.environ.get('CS_ROOT', os.getcwd())
    p = os.path.join(root, unit)
    if p not in cache:
        try:
            cache[p] = open(p, errors='replace').read().split('\n')
        except OSError:
            cache[p] = []
    L = cache[p]
    return L[line - 1].strip() if 0 < line <= len(L) else '?'


def cod_line(rec, off):
    cod = rec['cod'][0] if isinstance(rec['cod'], tuple) else rec['cod']
    best = None
    for o, ln, t in cod:
        if o <= off:
            best = ln
        else:
            break
    return best


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('corpus')
    ap.add_argument('--all', action='store_true', help='non-exact functions: image copies without a copy in ours')
    ap.add_argument('--only', default='')
    ap.add_argument('--kind', default='')
    ap.add_argument('--show', type=int, default=0)
    ap.add_argument('--json')
    a = ap.parse_args()
    only = {int(x, 16) for x in a.only.split(',') if x}
    stats = collections.Counter()
    fnk = collections.Counter()
    shown = collections.Counter()
    res = []
    for unit, addr, rec in load(a.corpus):
        if only and addr not in only:
            continue
        if not a.all and not only and not rec['exact']:
            continue
        ii = image_ins(rec)
        cps = scan_copies(ii)
        if rec['exact']:
            kinds = collections.Counter(k for _, _, _, k, _ in cps)
            for k, n in kinds.items():
                stats[k] += n
                fnk[k] += 1
            for i, rb, ra, k, uses in cps:
                if a.kind and not k.startswith(a.kind):
                    continue
                ln = cod_line(rec, ii[i][0])
                res.append(dict(unit=unit, addr='0x%08X' % addr, sym=rec['sym'], off=ii[i][0], copy=ii[i][1],
                                kind=k, uses=uses, line=ln, src=srcline(unit, ln) if ln else '?'))
                if shown[k] < a.show:
                    shown[k] += 1
                    print('%-10s %s %-40s +%x %-16s L%s %s | uses %s' % (k, '0x%08X' % addr, rec['sym'][:40], ii[i][0],
                          ii[i][1], ln, srcline(unit, ln)[:70] if ln else '?', '; '.join(uses)[:60]))
        else:
            oi = our_ins(rec)
            ocp = scan_copies(oi)
            okinds = collections.Counter(k for _, _, _, k, _ in ocp)
            ikinds = collections.Counter(k for _, _, _, k, _ in cps)
            print('%s %-44s image %s | ours %s' % ('0x%08X' % addr, rec['sym'][:44],
                  dict(ikinds), dict(okinds)))
            for i, rb, ra, k, uses in cps:
                if k.startswith('live') and (not a.kind or k.startswith(a.kind)):
                    print('    img +%x %-16s %-9s uses %s' % (ii[i][0], ii[i][1], k, '; '.join(uses)[:70]))
            for i, rb, ra, k, uses in ocp:
                if k.startswith('live') and (not a.kind or k.startswith(a.kind)):
                    ln = cod_line(rec, oi[i][0])
                    print('    our +%x %-16s %-9s uses %s  L%s %s' % (oi[i][0], oi[i][1], k, '; '.join(uses)[:50], ln,
                          srcline(unit, ln)[:60] if ln else ''))
    if stats:
        print('\nexact corpus: copies by kind (copies / functions)')
        for k, n in stats.most_common():
            print('  %-10s %6d %5d' % (k, n, fnk[k]))
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
