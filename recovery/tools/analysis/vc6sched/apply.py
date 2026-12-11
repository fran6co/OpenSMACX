#!/usr/bin/env python3
"""apply.py <corpus dir> <feall.json> [--unit U] [--addr A,..] [--max-diff N] [--json OUT] [-v] [--src ALT --tracer S]

For each non-exact function of the traced corpus: align our compile with the image (fe), map every scheduler
window's instructions to the image's, and where the image orders them differently, search single changes to the
scheduler's inputs that make the exact /G5 replay (model.replay_g5) give the image's order:
  pos     the instruction's tuple position moved before/after another one (statement / operand evaluation order,
          the code generator's emission order)
  h+d     its height (dependent chain below it) changed by d: one more/fewer dependent instruction or latency
  +edge   a dependence a -> b the image has and ours lacks (memory that may alias, a shared register)
  -edge   a dependence of ours the image lacks (its kind says which: register anti/output = a register choice,
          mem = aliasing of two references)
  load    the load flag flipped
A window whose instructions differ in text (registers, operands) is reported as text-different first: its order
may follow from the register choice, not the scheduler. Screen only; fe.py / recover measure decide."""
import sys, os, re, json, argparse, collections
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
TOOLS = os.path.dirname(os.path.dirname(HERE)); sys.path.insert(0, TOOLS)
import data, model

SCRATCH = re.compile(r'\b(e?[acd]x|[acd][lh])\b')


SLOT = re.compile(r'\[e[bs]p [-+] 0x[0-9a-f]+\]')
STORE = re.compile(r'^(mov\s+.+\[[^]]+\],\s*)(eax|ebx|ecx|edx|esi|edi)$')
COPY = re.compile(r'^mov\s+(eax|ebx|ecx|edx|esi|edi),\s*(eax|ebx|ecx|edx|esi|edi)$')


def norm_r(t): return SCRATCH.sub('R', t)


def norm_s(t): return SLOT.sub('[S]', t)


def norm_store(t):
    # Match a source-register substitution without equating different addresses,
    # widths, or arbitrary callee-saved-register uses elsewhere in the window.
    return STORE.sub(r'\1R', t)


def our_rows(unit, addr, pfx, src=None):
    import fe
    from match_recovery.pe_coff import Coff
    path = src or os.path.join(fe.R, unit)
    c, err = fe.compile_unit(unit, path, pfx)
    if c is None: return None, err
    res = fe.evaluate(c, open(path, encoding='latin-1').read(), int(addr, 16))
    return res, None


def match_window(nodes, rows, pos_of):
    """-> {node index: image offset}, textdiff flag. Aligned (equal) rows map directly; a node on a differing row
    takes the nearest unused image instruction of the same text (then the same text up to eax/ecx/edx) within the
    window's row span"""
    idxs = [pos_of[x['off']] for x in nodes if x['off'] in pos_of]
    if len(idxs) < 2: return {}, False
    lo, hi = min(idxs), max(idxs) + 1
    m = {}; used = set(); textdiff = False
    pend = []
    for x in nodes:
        k = pos_of.get(x['off'])
        if k is None: continue
        r = rows[k]
        if r[0] != '!!' and r[1] is not None: m[x['i']] = r[1][0]; used.add(k)
        elif r[1] is not None and (norm_s(r[1][1]) == norm_s(r[2][1]) or norm_r(r[1][1]) == norm_r(r[2][1]) or norm_store(r[1][1]) == norm_store(r[2][1])):
            m[x['i']] = r[1][0]; used.add(k); textdiff = True   # a substitution in place (frame slot or scratch register), not a move
        else: pend.append((x['i'], k, r[2][1]))
    for strict in (True, False):
        for i, k, t in pend:
            if i in m: continue
            best = None
            for q in range(max(0, lo - 3), min(len(rows), hi + 3)):
                r = rows[q]
                if q in used or r[1] is None: continue
                if not lo <= q < hi and r[0] != '!!': continue   # outside the span: image-only rows
                if (r[1][1] == t) if strict else (norm_r(r[1][1]) == norm_r(t)):
                    if best is None or abs(q - k) < abs(best - k): best = q
            if best is not None:
                m[i] = rows[best][1][0]; used.add(best); textdiff |= not strict
    return m, textdiff


def prio(load, h): return (load << 16) + (h << 13)


def run(nodes, M, mod=None):
    if mod: nodes = mod
    return [i for i, c, u in model.replay_g5(nodes, M)]


def clone(nodes):
    out = []
    for x in nodes:
        y = dict(x); y['preds'] = list(x['preds']); y['succs'] = list(x['succs']); out.append(y)
    return out


def with_heights(nodes, hedges, extra=(), drop=()):
    h = model.heights(nodes, hedges, extra, drop); y = clone(nodes)
    for x in y: x['h'] = h[x['i']]; x['prio'] = prio(max(0, x['load']), x['h'])
    return y


def copy_sources(w, image_text):
    """Proven local aliases for an adjacent register-copy / frame-store pair.

    Substitute the image's source, move the true dependence to the copy's
    producer, and protect the new source from the same later clobbers as the
    copy. Both height and release graphs must carry the pure true edges;
    unsupported soft/mixed edges refuse this diagnostic.
    """
    nodes = w['nodes']; idx = {x['n']: x['i'] for x in nodes}
    hedges = {(idx.get(e[0]), idx.get(e[1])): e for e in w['edges']}
    for store in nodes:
        i = store['i']; sm = STORE.fullmatch(store['text'] or '')
        im = STORE.fullmatch(image_text.get(i, ''))
        if not sm or not im or sm[2] == im[2]: continue
        # A stack home store has no address dependence on the copied registers.
        if not re.search(r'\[ebp(?:\s*[-+]\s*(?:0x[0-9a-f]+|[0-9]+))?\]', sm[1]): continue
        if len(store['preds']) != 1: continue
        # Removing the old source's anti edges needs a wider register-use model.
        if any(s[2] & 2 or s[3] for s in store['succs']): continue
        c, lat, kind, soft = store['preds'][0]
        copy = nodes[c]; cm = COPY.fullmatch(copy['text'] or '')
        if not cm or (cm[1], cm[2]) != (sm[2], im[2]): continue
        if c + 1 != i or cm[1] == cm[2] or kind != 1 or soft: continue
        if len(copy['preds']) != 1: continue
        p, source_lat, kind, soft = copy['preds'][0]
        if kind != 1 or soft: continue
        if any(hedges.get(pair, [None] * 4)[3] != 1 for pair in ((p, c), (c, i))): continue
        # Avoid assuming that the height and release passes use equal latency.
        if hedges[p, c][2] != source_lat or hedges[c, i][2] != lat: continue
        anti = [(j, delay, k, s) for j, delay, k, s in copy['succs'] if k & 2]
        if any(s or delay != 0 or j <= i for j, delay, k, s in anti): continue
        if any((c, j) not in hedges or not hedges[c, j][3] & 2 or hedges[c, j][2] != 0 for j, _, _, _ in anti): continue
        extra = [(p, i, source_lat)]
        for j, _, _, _ in anti:
            if not any(s[0] == j for s in store['succs']): extra.append((i, j, 0))
        ns = with_heights(nodes, w['edges'], extra=extra, drop={(c, i)})
        ns[c]['succs'] = [s for s in ns[c]['succs'] if s[0] != i]
        ns[i]['preds'] = []
        for a, b, delay in extra:
            k = 1 if a == p else 2
            ns[a]['succs'].append((b, delay, k, 0)); ns[b]['preds'].append((a, delay, k, 0))
        ns[i]['text'] = sm[1] + im[2]
        yield ('copy-source', i, c, p, sm[2], im[2]), ns


def hypotheses(w, M, target, limit=12, image_text=None):
    """single input changes whose replay gives `target` (image order of the matched nodes)"""
    nodes = w['nodes']; tset = set(target); out = []

    def ok(ns):
        o = [i for i in run(ns, M) if i in tset]
        return o == target
    for h, ns in copy_sources(w, image_text or {}):
        if ok(ns): out.append(h)
    tr = {i: k for k, i in enumerate(target)}
    # positions
    for x in nodes:
        if x['i'] not in tset: continue
        for y in nodes:
            if y is x or y['i'] not in tset: continue
            for side, d in (('before', -0.5), ('after', 0.5)):
                ns = clone(nodes); ns[x['i']]['pos'] = y['pos'] + d
                if ok(ns): out.append(('pos', x['i'], y['i'], side))
    # heights
    for x in nodes:
        for d in (-3, -2, -1, 1, 2, 3):
            if x['h'] + d < 1: continue
            ns = clone(nodes); ns[x['i']]['h'] += d; ns[x['i']]['prio'] = prio(max(0, x['load']), ns[x['i']]['h'])
            if ok(ns): out.append(('h', x['i'], d))
    # load flag
    for x in nodes:
        ns = clone(nodes); l = 1 - max(0, x['load']); ns[x['i']]['prio'] = prio(l, x['h'])
        if ok(ns): out.append(('load', x['i'], l))
    # edges: add a -> b for an inverted independent pair; drop one of ours
    for a in target:
        for b in target:
            if tr[a] < tr[b] and data.indep(nodes, a, b):
                for lat in (0, 1):
                    ns = with_heights(nodes, w['edges'], extra=[(a, b, lat)])
                    ns[a]['succs'].append((b, lat, 0x80, 0)); ns[b]['preds'].append((a, lat, 0x80, 0))
                    if ok(ns): out.append(('+edge', a, b, lat)); break
    for x in nodes:
        for p in x['preds']:
            a = p[0]
            ns = with_heights(nodes, w['edges'], drop={(a, x['i'])})
            ns[a]['succs'] = [s for s in ns[a]['succs'] if s[0] != x['i']]; ns[x['i']]['preds'] = [q for q in ns[x['i']]['preds'] if q[0] != a]
            if ok(ns): out.append(('-edge', a, x['i'], p[2]))
    # window split: a label (join) in front of the k-th tuple in position order; each part scheduled alone
    byp = sorted(range(len(nodes)), key=lambda i: nodes[i]['pos'])
    for k in range(1, len(byp)):
        parts = [set(byp[:k]), set(byp[k:])]; o = []
        for part in parts:
            sub = sub_window(w, part)
            o += [sub['map'][i] for i in run(sub['nodes'], M)]
        if [i for i in o if i in tset] == target: out.append(('split', byp[k]))
    return out[:limit] if limit else out


def sub_window(w, keep):
    """the window restricted to the nodes in keep (as if a label split it): edges to dropped nodes go to the exit"""
    nodes = w['nodes']; order = sorted(keep, key=lambda i: nodes[i]['pos']); new = {i: k for k, i in enumerate(order)}
    ns = []
    for i in order:
        y = dict(nodes[i]); y['i'] = new[i]
        y['preds'] = [(new[p[0]],) + tuple(p[1:]) for p in nodes[i]['preds'] if p[0] in new]
        y['succs'] = [(new[s[0]],) + tuple(s[1:]) for s in nodes[i]['succs'] if s[0] in new]
        ns.append(y)
    idx = {x['n']: x['i'] for x in nodes}
    hed = []
    for e in w['edges']:
        a, b = idx.get(e[0]), idx.get(e[1])
        if a is not None and a not in new: continue
        if b is not None and b not in new: hed.append([e[0], None, 0] + list(e[3:]))
        else: hed.append(e)
    h = model.heights(ns, [[e[0], e[1], e[2]] for e in hed])
    for y in ns: y['h'] = h[y['i']]; y['prio'] = prio(max(0, y['load']), y['h'])
    return dict(nodes=ns, map={new[i]: i for i in order})


def classify(nodes, swaps, hy, textdiff):
    """one word per window: what the residue most likely is"""
    kinds = set(h[0] for h in hy)
    if 'copy-source' in kinds: return 'copy source (register alias changes the dependence graph)'
    if textdiff: return 'registers' if not kinds else 'registers+order'
    if not hy: return 'multi' if any(data.indep(nodes, i, j) for i, j in swaps) else 'graph'
    if 'pos' in kinds:
        lead = []
        for x in sorted(nodes, key=lambda x: x['pos']):
            if x['load'] == 1 and x['text'] and x['text'].startswith('mov'): lead.append(x['i'])
            else: break
        if all(i in lead and j in lead for i, j in swaps): return 'lead-load tie (join reloads / hoisted loads: candidate-id order, BACKEND 22)'
        return 'position tie (tuple order: statement / evaluation / induction order)'
    if kinds & {'+edge', '-edge'}: return 'dependence (alias or register edge)'
    if 'split' in kinds: return 'window split (a label / block boundary in the image)'
    return 'height'


def kinds(k):
    n = []
    for bit, s in ((1, 'reg true'), (2, 'reg anti'), (4, 'reg output'), (0x20, 'mem true'), (0x40, 'mem anti'), (0x80, 'mem output'), (0x80000, 'order')):
        if k & bit: n.append(s)
    return '+'.join(n) or hex(k)


def describe(h, nodes):
    t = lambda i: '[%s @%x L%s]' % (nodes[i]['text'], nodes[i]['off'] or 0, nodes[i]['line'])
    if h[0] == 'copy-source': return 'copy-source %s -> %s: %s (alias from %s; true dependence moves to %s, source clobbers remain ordered)' % (h[4], h[5], t(h[1]), t(h[2]), t(h[3]))
    if h[0] == 'pos': return 'pos: %s %s %s (emit it %s in the code generator: statement / evaluation order)' % (t(h[1]), h[3], t(h[2]), h[3])
    if h[0] == 'h': return 'h%+d: %s (height %d -> %d: %s dependent chain below it)' % (h[2], t(h[1]), nodes[h[1]]['h'], nodes[h[1]]['h'] + h[2], 'a longer' if h[2] > 0 else 'a shorter')
    if h[0] == 'split': return 'split before %s (the image has a label here: the window ends; a join / jump target, block layout)' % t(h[1])
    if h[0] == 'load': return 'load=%d: %s' % (h[2], t(h[1]))
    if h[0] == '+edge': return '+edge lat %d: %s -> %s (the image keeps it behind: a dependence ours lacks)' % (h[3], t(h[1]), t(h[2]))
    if h[0] == '-edge': return '-edge %s: %s -> %s (a dependence of ours the image lacks)' % (kinds(h[3]), t(h[1]), t(h[2]))


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('cdir'); ap.add_argument('feall'); ap.add_argument('--unit', action='append')
    ap.add_argument('--addr'); ap.add_argument('--max-diff', type=int, default=400); ap.add_argument('--json'); ap.add_argument('-v', action='store_true')
    ap.add_argument('--pfx', type=int, default=int(os.environ.get('FE_PFX_BASE', '32')))
    ap.add_argument('--src', help='with one --unit: trace and measure this alternative source of the unit instead (needs --tracer)')
    ap.add_argument('--tracer', help='the traced toolchain scratch (vc6trace/build.sh)')
    a = ap.parse_args()
    addrs = set(x.upper().replace('0X', '') for x in a.addr.split(',')) if a.addr else None
    cdir = a.cdir
    if a.src:
        import schedtrace as T
        cdir = os.path.join(os.path.abspath(a.tracer), 'alt'); os.makedirs(cdir, exist_ok=True)
        for old in os.listdir(cdir):
            if old.endswith('.json.gz'): os.remove(os.path.join(cdir, old))
        print(*T.trace_unit(os.path.abspath(a.tracer), a.unit[0], a.src, cdir, a.pfx))
    fns = [f for f in data.corpus(cdir, a.feall, 'nonexact', with_machine=True) if (not a.unit or f[0] in a.unit) and (not addrs or f[2]['addr'] in addrs) and 0 < f[2]['diff'] <= a.max_diff]
    rep = []; tot = collections.Counter()
    tables = {}
    for u, s, info, ws, cpu, table in sorted(fns, key=lambda f: f[2]['diff']):
        res, err = our_rows(u, info['addr'], a.pfx, a.src)
        if res is None or 'rows' not in res: print('%s %s: %s' % (info['addr'], s, err or res)); continue
        rows = res['rows']; pos_of = {r[2][0]: k for k, r in enumerate(rows) if r[2] is not None}
        frec = dict(addr=info['addr'], sym=s, unit=u, diff=res['diff'], windows=[])
        if u not in tables:
            tables[u] = model.G5(table or data.ptab(a.cdir)).for_unit(u, cpu)
        M = tables[u]
        for wi, w in enumerate(ws):
            nodes = w['nodes']
            if [i for i, c, uu in model.replay_g5(nodes, M)] != sorted(range(len(nodes)), key=lambda i: nodes[i]['seq']): tot['replay-miss'] += 1
            m, textdiff = match_window(nodes, rows, pos_of)
            if len(m) < 2: continue
            ours = sorted(m, key=lambda i: nodes[i]['off']); target = sorted(m, key=lambda i: m[i])
            if ours == target: continue
            rk = {i: k for k, i in enumerate(target)}
            swaps = [(i, j) for k, i in enumerate(ours) for j in ours[k + 1:] if rk[j] < rk[i]]
            ind = [(i, j) for i, j in swaps if data.indep(nodes, i, j)]
            image_rows = {r[1][0]: r[1][1] for r in rows if r[1] is not None}
            image_text = {}
            for i, off in m.items():
                original = STORE.fullmatch(image_rows[off])
                current = STORE.fullmatch(rows[pos_of[nodes[i]['off']]][2][1])
                if original and current and original[1] == current[1]: image_text[i] = image_rows[off]
            hy = hypotheses(w, M, target, image_text=image_text)
            tot['windows'] += 1; tot['swapped pairs'] += len(swaps); tot['independent swapped pairs'] += len(ind)
            tot['explained windows'] += bool(hy); tot['textdiff windows'] += textdiff
            for h in hy: tot['hyp ' + h[0]] += 1
            cls = classify(nodes, swaps, hy, textdiff); tot['class: ' + cls] += 1
            frec['windows'].append(dict(w=wi, textdiff=textdiff, cls=cls, swaps=[(nodes[i]['text'], nodes[j]['text'], data.indep(nodes, i, j)) for i, j in swaps],
                                        hyps=[describe(h, nodes) for h in hy], raw=[list(h) for h in hy]))
            if a.v:
                print('\n%s %s (fe %d) window %d%s: %s' % (info['addr'], s, res['diff'], wi, ' [text differs: registers/operands]' if textdiff else '', cls))
                for i in ours:
                    x = nodes[i]
                    print('   ours #%-2d image #%-2d pos %-3d h %-3d ld %d c%-3d L%-5s %s' % (ours.index(i), rk[i], x['pos'], x['h'], x['load'], x['cyc'], x['line'], x['text']))
                for i, j in swaps: print('   swapped: %s  <->  %s  (%s)' % (nodes[i]['text'], nodes[j]['text'], 'independent' if data.indep(nodes, i, j) else 'DEPENDENT in ours'))
                for h in hy: print('   flips with ' + describe(h, nodes))
                if not hy: print('   no single input change reproduces the image order')
        if frec['windows']: rep.append(frec)
        tot['functions'] += 1; tot['functions with order windows'] += bool(frec['windows'])
    print('\n' + '\n'.join('%s: %d' % kv for kv in tot.items()))
    if a.json: json.dump(rep, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
