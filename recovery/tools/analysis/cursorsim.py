#!/usr/bin/env python3
"""cursorsim.py <unit> <0xADDR[,..]> [--src ALT.cpp] [--show] | --validate [unit ..] [--from FEALL.json] [--max N]

Scratch-cursor simulator (MATCHING_GUIDE 3.2 S1, "Two passes"). Replays the refined S1/S7 model over a
function's listing, separately for the image and for ours, and flags every value whose register the
model does not predict from that side's own preceding code. Model (probes in analysis/probes/rotation):

  value      an instruction that writes a scratch register without reading it (mov/movzx/movsx/lea r, ..
             not naming r, mov r,[r+k] counts as a new value too, xor r,r). Tied two-operand forms
             (inc/add/shl/neg/imul r,..) continue the value: no new register.
  excluded   call results, thiscall receivers (mov ecx,X; call), return values (eax reaching ret),
             fixed registers (shift count in cl, cdq/idiv/div/mul operands, rep counts).
  pass 1     a value used twice or more, tested against zero (test r,r / cmp r,0 / or r,r), or used only
             as the second operand of a cmp: allocated first, lowest free register over its live range,
             the cursor does not move.
  cursor     every other value (single use): the first register after the cursor, in eax->ecx->edx order,
             that no overlapping value holds (pass-1 values defined later count, cursor values defined
             later do not); the cursor moves to it.

The cursor runs through the listing in layout order (then arm, else arm, return arms included; joins,
labels and loops do not reset it). After every cursor value it is re-synchronised to the actual register,
so each flag is local: `+k` = the side's register is k steps past the prediction, i.e. that side
allocated k cursor values more than the listing shows since the previous cursor value (a value removed
after allocation: a cross-jumped or head-merged copy, a forwarded reload), or the value is of another
class than the listing suggests (a named value at the cursor's register, S7). A flag on the image side
with none on ours at the same row is the hidden allocation the original had and ours lacks.

--validate replays the model over the image listings of fe-exact functions (accuracy of the cursor
prediction; liveness is linear and approximate).
"""
import sys, os, re, json, argparse
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
sys.path.insert(0, HERE)
import fe
from schedscan import owner, RX

ORDER = ['eax', 'ecx', 'edx']
KEY = os.environ.get('CURSOR_KEY', 'def')  # 'use' (order by first use) measured worse: 64.6% against 66.9%
TIED = re.compile(r'(add|sub|adc|sbb|and|or|xor|inc|dec|neg|not|shl|shr|sar|sal|rol|ror|imul|setn?\w+) ')
EPI = re.compile(r'(pop |leave|ret|mov esp, |mov dword ptr fs:|jmp L)')


def regs_read(ins):
    """scratch owners read by ins (destination of mov/lea/movzx/movsx/set excluded unless in an address)"""
    m = re.match(r'(\w+)\s*(.*)', ins)
    if not m:
        return set()
    op, rest = m.group(1), m.group(2)
    ops = [o.strip() for o in rest.split(',')] if rest else []
    rd = set()
    for k, o in enumerate(ops):
        for r in RX.findall(o):
            ow = owner(r)
            if k == 0 and '[' not in o and op in ('mov', 'lea', 'movzx', 'movsx', 'pop') or k == 0 and '[' not in o and op.startswith('set'):
                continue
            rd.add(ow)
    if re.match(r'xor (e[acd]x), \1$', ins) or re.match(r'sub (e[acd]x), \1$', ins):
        rd.discard(owner(ops[0]))
    if op in ('cdq',):
        rd.add('eax')
    if op in ('idiv', 'div') or (op in ('mul', 'imul') and len(ops) == 1):
        rd |= {'eax', 'edx'} if op in ('idiv', 'div') else {'eax'}
    if op == 'call':
        rd |= {'ecx'}  # thiscall receiver / fastcall
    if op.startswith('rep') or op in ('movsd', 'stosd', 'movsb', 'stosb'):
        rd |= {'ecx'}
    return rd


def reg_written(ins):
    """scratch owner written by ins as its first operand (None if none)"""
    m = re.match(r'(\w+)\s+([^,]+)', ins)
    if not m:
        return None
    op, d = m.group(1), m.group(2).strip()
    if op in ('cmp', 'test', 'push', 'call') or op.startswith('j') or '[' in d:
        return None
    r = RX.fullmatch(d)
    return owner(d) if r else None


def defs(seq):
    """list of value records over one side's instruction list"""
    vals = []
    for i, ins in enumerate(seq):
        w = reg_written(ins)
        if w is None:
            continue
        op = ins.split()[0]
        rd = regs_read(ins)
        new = False
        if op in ('mov', 'movzx', 'movsx', 'lea'):
            dst = ins.split()[1].rstrip(',')
            if dst[-1] in 'lh' and op == 'mov':
                # byte load into a register zeroed by xor just before: same value; otherwise new
                j = i - 1
                while j >= 0 and owner(reg_written(seq[j]) or '') != w and not seq[j].startswith(('call', 'L')):
                    j -= 1
                if j >= 0 and re.match(r'xor (e[acd]x), \1$', seq[j]) and owner(seq[j].split()[1].rstrip(',')) == w:
                    continue
            src_owners = [owner(x) for x in RX.findall(ins.split(',', 1)[1])]
            if w in src_owners and os.environ.get('REUSE_NEW') != '1':
                continue  # lea eax,[eax+eax*8] / mov eax,[eax+4]: the register is reused (tied)
            new = True
        elif re.match(r'(xor|sub) (e[acd]x), \2$', ins):
            new = True
        if not new:
            continue
        vals.append(dict(i=i, reg=w, ins=ins))
    # liveness and uses (linear)
    for v in vals:
        r, i = v['reg'], v['i']
        uses, last, zt, cmp2, fixed, tied_seen = 0, i, False, False, False, False
        first = None
        phi = False
        j = i + 1
        while j < len(seq):
            s = seq[j]
            rd = regs_read(s)
            w = reg_written(s)
            op = s.split()[0] if s.split() else ''
            if op == 'call':
                if r == 'ecx' and uses == 0 and 'ecx' not in ''.join(seq[i + 1:j]).replace('ecx', 'ecx'):
                    v['receiver'] = True
                last = j if r in rd and op != 'call' else last
                break
            if r in rd:
                if re.match(r'(test (e[acd]x|[acd]l), (\2|(-?0x[0-9a-f]+|\d+))$|or (e[acd]x), \5$|cmp (e[acd]x|[acd]l), 0$)', s) and owner(s.split()[1].rstrip(',')) == r:
                    zt = True
                    uses += 1
                elif re.match(r'(shl|shr|sar|rol|ror) \S+, cl$', s) and r == 'ecx':
                    fixed = True
                    uses += 1
                elif op in ('idiv', 'div', 'cdq', 'mul') or re.match(r'imul \S+$', s):
                    fixed = True
                    uses += 1
                elif w == r and TIED.match(s):
                    tied_seen = True  # continues the value
                else:
                    m = re.match(r'cmp ([^,]+), (\S+)$', s)
                    if m and owner(m.group(2)) == r and owner(m.group(1)) != r:
                        cmp2 = True
                    uses += 1
                last = j
                if first is None:
                    first = j
                if w == r and not TIED.match(s):
                    break
            elif w == r:
                break
            if op in ('ret',) or op == 'jmp':
                if op == 'jmp' and uses == 0:
                    phi = True
                break
            j += 1
        # magic-constant division: the edx/eax shuffle after a one-operand imul/mul is fixed
        if any(re.match(r'(i?mul) \S+$', seq[k]) for k in range(max(0, i - 4), i)) and 'edx' in v['ins'].split(',', 1)[-1]:
            fixed = True
        v.update(uses=uses, last=last, zt=zt, cmp2=cmp2 and uses == 1, fixed=fixed, first=first if first is not None else i, phi=phi)
        # return value: eax followed only by epilogue
        if r == 'eax':
            k = last + 1 if uses else i + 1
            k = i + 1
            while k < len(seq) and EPI.match(seq[k]):
                if seq[k].startswith(('ret', 'jmp')):
                    v['retval'] = True
                    break
                k += 1
        if r == 'ecx' and v['uses'] == 0 and i + 1 < len(seq):
            # mov ecx, X; ... call (receiver) with no other ecx use
            for k in range(i + 1, min(len(seq), i + 6)):
                if seq[k].startswith('call'):
                    v['receiver'] = True
                    break
                if 'ecx' in seq[k] or ' cl' in seq[k]:
                    break
        if v.get('receiver') or v.get('retval') or v['fixed'] or (v['uses'] == 0 and not v['phi']):
            v['cls'] = 'x'
        elif v['phi']:
            v['cls'] = '1'
        elif v['uses'] >= 2 or v['zt'] or v['cmp2']:
            v['cls'] = '1'
        else:
            v['cls'] = 'c'
    # call results are not values here (eax written by call), fine
    return vals


def simulate(seq):
    vals = defs(seq)
    cur = None
    out = []
    order = sorted((v for v in vals if v['cls'] == 'c'), key=lambda v: (v['first'] if KEY == 'use' else v['i'], v['i']))
    for k, v in enumerate(order):
        lo, hi = v['i'], v['last']
        busy = set()
        for u in vals:
            if u is v:
                continue
            if u['cls'] == 'c' and (u['first'] if KEY == 'use' else u['i'], u['i']) > (v['first'] if KEY == 'use' else v['i'], v['i']):
                continue
            if u['i'] <= hi and u['last'] > lo and not (u['i'] >= hi):
                busy.add(u['reg'])
        # a register read by the defining instruction stays usable (it may die there)
        if cur is None:
            pred = next((r for r in ORDER if r not in busy), None)
        else:
            s = ORDER.index(cur)
            pred = next((ORDER[(s + d) % 3] for d in range(1, 4) if ORDER[(s + d) % 3] not in busy), None)
        step = None
        if pred is not None:
            step = (ORDER.index(v['reg']) - ORDER.index(pred)) % 3
        out.append(dict(i=v['i'], ins=v['ins'], reg=v['reg'], pred=pred, step=step, busy=sorted(busy)))
        cur = v['reg']
    return vals, out


def rows_of(unit, addr, src=None, pfx=None):
    unit = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
    path = os.path.abspath(src) if src else fe.R + '/' + unit
    text = open(path, encoding='latin-1').read()
    c, err = fe.compile_unit(unit, path, pfx or fe.PFX)
    if c is None:
        raise SystemExit('COMPILE FAIL\n' + err)
    return c, text


def analyse(c, text, addr):
    res = fe.evaluate(c, text, addr)
    if 'error' in res:
        return None, res['error']
    return res, None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit', nargs='?')
    ap.add_argument('addr', nargs='?')
    ap.add_argument('--src')
    ap.add_argument('--show', action='store_true')
    ap.add_argument('--validate', nargs='*')
    ap.add_argument('--from', dest='frm')
    ap.add_argument('--max', type=int, default=400)
    a = ap.parse_args()
    if a.validate is not None:
        validate(a)
        return
    c, text = rows_of(a.unit, a.addr, a.src)
    for ad in a.addr.split(','):
        res, err = analyse(c, text, int(ad, 16))
        if err:
            print(ad, err)
            continue
        report(res, a.show)


def split_rows(res):
    """fe.evaluate rows -> (img_seq, img_addr, our_seq, our_off, row_of_img, row_of_ours)"""
    I, IA, O, OA, RI, RO = [], [], [], [], [], []
    for n, r in enumerate(res['rows']):
        if r[1] is not None:
            I.append(r[1][1]); IA.append(r[1][0]); RI.append(n)
        if r[2] is not None:
            O.append(r[2][1]); OA.append(r[2][0]); RO.append(n)
    return I, IA, O, OA, RI, RO


def report(res, show=False):
    I, IA, O, OA, RI, RO = split_rows(res)
    lo = res['lo']
    _, si = simulate(I)
    _, so = simulate(O)
    print('FE %08X %s diff=%d' % (lo, res['sym'][:60], res['diff']))
    fi = {RI[x['i']]: x for x in si}
    fo = {RO[x['i']]: x for x in so}
    ni = sum(1 for x in si if x['step'] == 0)
    no = sum(1 for x in so if x['step'] == 0)
    print('  cursor values: image %d (%d predicted), ours %d (%d predicted)' % (len(si), ni, len(so), no))
    for n in sorted(set(fi) | set(fo)):
        x, y = fi.get(n), fo.get(n)
        flag = (x and x['step']) or (y and y['step'])
        if not flag and not show:
            continue
        def f(z, A, R):
            if not z:
                return '%-44s' % '-'
            return '%-6s %-30s %s' % ('+%d' % z['step'] if z['step'] else 'ok', z['ins'][:30], 'busy=' + ','.join(z['busy']) if z['busy'] else '')
        ia = '%06x' % IA[RI.index(n)] if x else '      '
        print('  %s %-58s | %s' % (ia, f(x, IA, RI), f(y, OA, RO)))


def validate(a):
    rep = json.load(open(a.frm or fe.R + '/build/recovery/fe/invb-base.json'))
    units = {}
    for r in rep:
        if r.get('exact') and (not a.validate or r['unit'] in a.validate or os.path.basename(r['unit']) in a.validate):
            units.setdefault(r['unit'], []).append(int(r['addr'], 16))
    tot = ok = 0
    byk = {}
    n = 0
    for u, addrs in sorted(units.items()):
        try:
            c, text = rows_of(u, None)
        except SystemExit:
            continue
        for ad in addrs:
            res, err = analyse(c, text, ad)
            if err or not res.get('exact'):
                continue
            I, IA, O, OA, RI, RO = split_rows(res)
            _, si = simulate(I)
            for x in si:
                if x['step'] is None:
                    continue
                if x['step'] and os.environ.get('DUMP') and tot % int(os.environ['DUMP']) == 0:
                    lo_ = max(0, x['i'] - 8)
                    print('== %s %08X +%d pred %s busy %s' % (u, ad, x['step'], x['pred'], x['busy']))
                    for q in range(lo_, min(len(I), x['i'] + 4)):
                        print('   %s %s' % ('>>' if q == x['i'] else '  ', I[q]))
                tot += 1
                ok += x['step'] == 0
                byk[x['step']] = byk.get(x['step'], 0) + 1
            n += 1
            if n >= a.max:
                break
        if n >= a.max:
            break
    print('functions %d cursor values %d predicted %d (%.1f%%) steps %s' % (n, tot, ok, 100.0 * ok / max(tot, 1), byk))


if __name__ == '__main__':
    main()
