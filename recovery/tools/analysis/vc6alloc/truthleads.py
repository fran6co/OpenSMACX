#!/usr/bin/env python3
"""truthleads.py (through `truth.py leads TRACE_DIR CORPUS [--json OUT] [--only 0xADDR,..]`)
Non-exact functions: the back end's TRUE decisions for our compile (tracecorpus.py) against the image listing.

  our listing webs (binmodel.extract) <-> traced candidates (per register, by position, where the counts agree)
  our webs <-> image webs (aligned fe rows)
  walk our serving order; the first candidate whose image web sits in another register R is the lead, classified
  as BACKEND.md section 8:
    order   R was not available because an earlier-served candidate holds it: gap = holder priority - ours
            (true units: one reference in block b adds 2 * n_b * 2^depth, spanning a block costs n_b * 2^depth);
            the blocks of the candidate with their n are listed
    pick    R was available: the scores of R and of the register taken (one copy preference = 1)
    avail   R not available and no earlier candidate holds it: a fixed-register tuple or a byte use
    temp    every matched candidate agrees: the first temporary (listing T/fixed web) in another register;
            `rotation k` when the following temporaries are shifted by the same k in eax -> ecx -> edx, with the
            one-side temporaries just before it (the extra or missing unhinted temporary)
    none    no matched register decision differs (shape, slots, scheduling, or unmatched webs)"""
import sys, os, re, json, pickle, collections
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import binmodel
import truth

SCR = ('eax', 'ecx', 'edx')


def match_webs(Xo, Xi, rows):
    """our web index -> image web index by aligned references"""
    o2i = {c[0]: o[0] for k, o, c in rows if o is not None and c is not None}
    iidx = {off: j for j, (off, t, g) in enumerate(Xi['code'].ins)}
    owner = collections.defaultdict(list)
    for w in Xi['webs']:
        for i in w['defs']:
            owner[(i, 'd')].append(w['k'])
        for i in w['uses']:
            owner[(i, 'u')].append(w['k'])
    out = {}
    for w in Xo['webs']:
        cnt = collections.Counter()
        for role, lst in (('d', w['defs']), ('u', w['uses'])):
            for i in lst:
                off = o2i.get(Xo['code'].ins[i][0])
                j = iidx.get(off) if off is not None else None
                for q in owner.get((j, role), ()):
                    cnt[q] += 1
        if cnt:
            q, n = cnt.most_common(1)[0]
            v = Xi['webs'][q]
            if n * 2 > min(len(w['refs']), len(v['refs'])) and max(len(w['refs']), len(v['refs'])) <= 2 * min(len(w['refs']), len(v['refs'])) + 1:
                out[w['k']] = q
    return out


def cand_blocks(tr, label, npass):
    """blocks of a candidate in its weight pass: (n, number, depth, weights or None when only spanned)"""
    out = []
    for b in tr['blocks']:
        if b['npass'] != npass:
            continue
        n = b['nb'] * b['factor']
        if label in b['refs']:
            out.append((n, b['num'], b['depth'], [w for w, d, op in b['refs'][label]]))
        elif any(u[0] == label and u[1] == '-' for u in b['upd']):
            out.append((n, b['num'], b['depth'], None))
    return out


def wtxt(X, w):
    ln = X['code'].lines.get(w['first'])
    return '%s `%s`%s' % (w['reg'], X['texts'][w['first']][:40], (' L%d' % ln) if ln else '')


def analyse(f, tr):
    Xo = binmodel.extract(f, 'ours')
    Xi = binmodel.extract(f, 'image')
    if Xo is None or Xi is None:
        return None
    m, st = truth.match_side(Xo, tr)
    o2i = match_webs(Xo, Xi, f['rows'])
    S = tr['served']
    by_served = collections.defaultdict(list)
    for k, i in m.items():
        by_served[i].append(k)
    off = tr.get('_lineoff', 0)
    res = dict(sym=f['sym'], diff=f['diff'], matched=len(by_served), served=sum(1 for s in S if s['reg']), cls='none', text='')
    lines = []
    for i, s in enumerate(S):
        if not s['reg'] or i not in by_served:
            continue
        wo = wi = None
        for k in sorted(by_served[i], key=lambda k: Xo['webs'][k]['first']):
            q = o2i.get(k)
            if q is not None and Xi['webs'][q]['reg'] != s['reg']:
                wo, wi = Xo['webs'][k], Xi['webs'][q]
                break
        if wo is None:
            continue
        res['lines'] = sorted({l + off for l, _ in s.get('lines', [])})
        R = wi['reg']
        res['cand'] = s['label']
        res['ours_reg'] = s['reg']
        res['image_reg'] = R
        res['where'] = wtxt(Xo, wo)
        head = '%s (ours %s, image %s; source lines %s): priority %d benefit %d key %x, available %s' % (
            s['label'], wtxt(Xo, wo), R, ' '.join(map(str, res['lines'][:8])), s['prio'], s['benefit'], s['key'], ' '.join(s['avail']))
        if R in s['avail']:
            res['cls'] = 'pick'
            sr, so = s['score'].get(R, 0), s['score'].get(s['reg'], 0)
            res['margin'] = sr - so + (1 if binmodel.ORDER.index(R) > binmodel.ORDER.index(s['reg']) else 0)
            lines.append('PICK  ' + head)
            lines.append('      score %s = %d, %s = %d: %s must score %d lower (own preferences %s; neighbours: %s)' % (
                R, sr, s['reg'], so, R, res['margin'], s['own'] or '-', '; '.join('%s %s %s %+d' % n for n in s['nb'][:6]) or '-'))
        else:
            mine = set(s['mblocks'])
            holders = [t for t in S[:i] if t['reg'] == R and (set(t['mblocks']) & mine)]
            if holders:
                res['cls'] = 'order'
                h = max(holders, key=lambda t: len(set(t['mblocks']) & mine))
                hws = [k for k in by_served.get(S.index(h), []) if k in o2i]
                himg = '/'.join(sorted({Xi['webs'][o2i[k]]['reg'] for k in hws})) or '?'
                gap = h['prio'] - s['prio']
                res['gap'] = gap
                res['holder'] = h['label']
                res['same_pass'] = h['npass'] == s['npass']
                lines.append('ORDER ' + head)
                lines.append('      %s is held by %s (priority %d key %x, served earlier%s; its image register: %s). gap %d%s' % (
                    R, h['label'], h['prio'], h['key'], '' if h['npass'] == s['npass'] else ', in an earlier pass', himg, gap,
                    ' (a tie goes to the larger key: %s)' % ('ours' if s['key'] > h['key'] else 'the holder')))
                cb = cand_blocks(tr, s['label'], s['npass'])
                refd = sorted([b for b in cb if b[3] is not None], reverse=True)[:5]
                thru = sorted([b for b in cb if b[3] is None], reverse=True)[:5]
                lines.append('      its referenced blocks (one more reference adds 2n): %s' % ', '.join('block %d n=%d refs %d' % (b[1], b[0], len(b[3])) for b in refd))
                if thru:
                    lines.append('      blocks it only spans (each costs n; a reference there gains 3n): %s; total spanned penalty %d' % (
                        ', '.join('block %d n=%d' % (b[1], b[0]) for b in thru), sum(b[0] for b in cb if b[3] is None)))
                hb = cand_blocks(tr, h['label'], h['npass'])
                lines.append('      the holder: %s' % ', '.join('block %d n=%d refs %d' % (b[1], b[0], len(b[3])) for b in sorted([b for b in hb if b[3] is not None], reverse=True)[:5]))
            else:
                res['cls'] = 'avail'
                lines.append('AVAIL ' + head)
                lines.append('      %s is not available and no earlier candidate holds it: a fixed-register tuple inside the range (call, shift count, division, string instruction) or a byte use' % R)
        break
    if res['cls'] == 'none':
        # temporaries: listing webs T and F of the scratch registers, matched, in our definition order
        seq = []
        Tm = [w for w in Xo['webs'] if w['cls'] == 'T']
        Tm.sort(key=lambda w: w['first'])
        matched_i = set()
        for w in Tm:
            q = o2i.get(w['k'])
            if q is not None and Xi['webs'][q]['reg'] in SCR and w['reg'] in SCR:
                seq.append((w, Xi['webs'][q]))
                matched_i.add(q)
        first = next((x for x, (w, v) in enumerate(seq) if w['reg'] != v['reg']), None)
        if first is not None:
            w, v = seq[first]
            k = (SCR.index(w['reg']) - SCR.index(v['reg'])) % 3
            run = 0
            for w2, v2 in seq[first:]:
                if (SCR.index(w2['reg']) - SCR.index(v2['reg'])) % 3 == k:
                    run += 1
                else:
                    break
            total_diff = sum(1 for w2, v2 in seq[first:] if w2['reg'] != v2['reg'])
            prev_o = seq[first - 1][0]['first'] if first else -1
            prev_i = seq[first - 1][1]['first'] if first else -1
            extra_o = [x for x in Tm if x['k'] not in o2i and prev_o < x['first'] < w['first']]
            extra_i = [x for x in Xi['webs'] if x['cls'] == 'T' and x['k'] not in matched_i and prev_i < x['first'] < v['first']]
            pure = run == total_diff and run >= 1
            res['cls'] = 'temp'
            res['rotation'] = k
            res['run'] = run
            res['pure'] = pure
            res['where'] = wtxt(Xo, w)
            res['extra_ours'] = [wtxt(Xo, x) for x in extra_o]
            res['extra_image'] = [wtxt(Xi, x) for x in extra_i]
            lines.append('TEMP  first temporary in another register: ours %s, image %s; shift %d, kept for %d of the %d later differing temporaries%s' % (
                wtxt(Xo, w), v['reg'], k, run, total_diff, ' (PURE ROTATION)' if pure else ''))
            if extra_o:
                lines.append('      ours has one-side temporaries just before it: ' + '; '.join(res['extra_ours']))
            if extra_i:
                lines.append('      the image has one-side temporaries just before it: ' + '; '.join('%s `%s`' % (x['reg'], Xi['texts'][x['first']][:40]) for x in extra_i))
            if not extra_o and not extra_i:
                lines.append('      no one-side temporary between the last agreeing one and this one: an order (scheduling) or hint difference, or a variable/temporary class difference')
            rr = [t for t in tr['temps'] if not t.get('direct')]
            lines.append('      traced: %d temporaries asked for a register in our compile' % len(rr))
    res['text'] = '\n'.join(lines)
    return res


def run(a):
    T = truth.load_trace(a.trace)
    bysym = collections.defaultdict(list)
    for (unit, sym), f in T.items():
        bysym[sym].append((unit, f))
    only = {int(x, 16) for x in a.only.split(',') if x}
    out = []
    for unit, addr, f in truth.corpus_iter(a.corpus, False):
        if only and addr not in only:
            continue
        tr = T.get((unit, f['sym']))
        if tr is None and bysym.get(f['sym']):
            tr = bysym[f['sym']][0][1]
        if tr is None:
            out.append(dict(addr=addr, unit=unit, sym=f['sym'], diff=f['diff'], cls='notrace', text=''))
            continue
        try:
            r = analyse(f, tr)
        except Exception as e:
            r = dict(sym=f['sym'], diff=f['diff'], cls='error', text=repr(e))
        if r is None:
            continue
        r.update(addr=addr, unit=unit)
        out.append(r)
    out.sort(key=lambda r: (r['diff'] if isinstance(r['diff'], int) else 1 << 20))
    cnt = collections.Counter(r['cls'] for r in out)
    print('non-exact functions: %d; first differing decision: %s' % (len(out), ', '.join('%s %d' % kv for kv in sorted(cnt.items()))))
    pure = [r for r in out if r['cls'] == 'temp' and r.get('pure')]
    print('pure temporary rotations: %d' % len(pure))
    for r in out:
        print('\n%08X %s %s  rows %s  [%s]%s' % (r['addr'], r['unit'], r['sym'][:60], r['diff'], r['cls'].upper(),
                                               ' matched %d of %d served' % (r.get('matched', 0), r.get('served', 0)) if 'matched' in r else ''))
        if r['text']:
            print(r['text'])
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=1, default=str)
