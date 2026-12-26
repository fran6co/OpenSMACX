#!/usr/bin/env python3
"""rrinv.py: the source-side inverse of regasg's round robin (census gap G4; BACKEND 60, 104, 108.g4; README rrinv).

invtemps.py names the first temporary whose register differs and searches class edits (cand / temp / tempc / free)
around it.  This tool answers the question after that: WHERE in the compiler's order the image's pick count differs
from ours and by HOW MUCH, and WHICH source construct in that window supplies exactly that change.

  rrinv.py need   TRACE_DIR CORPUS_DIR --only 0xADDR [--src UNIT=ALT.cpp] [--json OUT] [--show]
        Viterbi over the pointer offset d (image pointer = ours shifted by d over eax/ecx/edx, carried against OUR
        pointer after each temporary).  Every temporary tied to an image register constrains d.  Events, cost 1 each:
        shift+1 / shift+2 (one more / one fewer pick, mod 3, before a temporary), cand (a pick of ours is not a pick
        in the image), hintfail, ffpick, free R (a register blocked on our side is free in the image), hold R (the
        image register is outside the rotation), other R (a non-pick of ours has another register without a pick).
        Every co-optimal explanation is printed with the window each event slides over.  Also says when the first fe
        difference precedes the first differing temporary (structure first) or when no tied temporary differs.
  rrinv.py levers UNIT 0xADDR --trace TRACE_DIR --corpus CORPUS_DIR --out DIR [--src ALT.cpp] [--pairs N] [--cap N]
        Per pick event, constructs on the window's lines by nominal pick delta (the need is mod 3):
          -1  name / nameall (rotsearch), nameplain (a plain member / global argument, typed from the headers),
              namesub (an operand of an assignment / test), wrap (the call through a one-level inline template
              forwarder: every argument an inline parameter), tabletext, labelget, say_num(StringTemp, v)
          +1  dename, atcall, labeltext, vread (diagnostic only, never landed)
        then two constructs in one window whose deltas sum to the need, and one construct per event of a two-event
        explanation.  One variant per construct in DIR, with DIR/levers.json.
  rrinv.py screen UNIT 0xADDR --out DIR [--lanes 10-14] [--trace] [--only v004,v017]
        fe rows (FE_SLIM=0) per variant and, with --trace, a traced compile that MEASURES the pointer shift before
        the event's temporary (aligned by line and opcode against a re-trace of the base) and the change in
        temporaries on their image register (`tied`).  Read rows and tied first: a construct often removes two picks
        where one was asked (-2 = +1 mod 3), and that can be the image's change.
  rrinv.py combine DIR vA vB ...   apply several screened constructs together as a new variant (then screen --only).
  rrinv.py greedy UNIT 0xADDR --out DIR [--lanes] [--trace]   the best single per event, combined best first while
        the rows drop (multi-site explanations: Console::upgrade's two draw_tile sites).

Screens only: nothing here edits src/ or banks claims."""
import sys, os, re, json, argparse, collections, subprocess, shutil, pickle
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)))
sys.path.insert(0, os.path.dirname(H))
sys.path.insert(0, H)
import truth
import invtemps as IT

SCR = IT.SCR
IDX = IT.IDX
NXT = IT.NXT
INF = 1 << 30


def pick(P, blocked):
    r = P
    for _ in range(3):
        if r not in blocked:
            return r
        r = NXT[r]
    return None   # all three held: first fit outside the rotation


def load(trace, corpus, addr, srcs=()):
    T = truth.load_trace(trace)
    alt = dict(x.split('=', 1) for x in srcs)
    for unit, a, f in truth.corpus_iter(corpus, False):
        if a != addr:
            continue
        tr = T.get((unit, f['sym']))
        if tr is None:
            raise SystemExit('no trace for %s' % f['sym'])
        seq, off, Xo = IT.temp_seq(f, tr)
        tie_outside(seq, f, Xo)
        if seq and Xo is not None:
            code = Xo['code']
            for x in seq:   # who holds what across each definition (for free / hold readings)
                x['holders'] = [(u['reg'], code.lines.get(u['first']), Xo['texts'][u['first']][:40], u['cls'])
                                for u in x.get('livent', ())] + \
                               [(seq[k]['t']['reg'], seq[k]['line'], seq[k]['text'], 'T') for k in x.get('live', ())]
        import fe
        try:
            src = open(alt.get(unit) or fe.R + '/' + unit, encoding='latin-1').read().split('\n')
        except OSError:
            src = None
        return unit, f, tr, seq, off, Xo, src
    raise SystemExit('0x%X not in the corpus (exact, or not traced)' % addr)


def blocked_of(seq, x):
    """registers a pick at x cannot take: what the trace saw (tried occupied / conflict, busy), and for registers the
    trace never tried, the listing webs live across x's definition (candidates of ours: conflict; temporaries:
    occupied)"""
    t = x['t']
    tried = {r for k, r, s in t.get('tries', [])}
    b = set(x['blocked'])
    un = set()   # (invtemps' served-range `held` is too coarse over a switch: on_key_click's edx)
    un |= {u['reg'] for u in x.get('livent', ()) if u['reg'] in SCR}
    un |= {seq[k]['t']['reg'] for k in x.get('live', ())}
    return b | (un - tried)


REG = r'\b(e[abcd]x|e[sd]i|ebp)\b'


def tie_outside(seq, f, Xo):
    """invtemps ties a temporary to the image only through e[acd]x; an image register outside the rotation (on_status'
    t16fa: ours edx, image edi, same instruction form) is a held-rotation fact worth tying too"""
    if not seq or Xo is None:
        return
    code = Xo['code']
    c2i = {c[0]: o[1] for flag, o, c in f['rows'] if c is not None and o is not None}
    # a temporary invtemps could not bind to a listing web (the scheduler moved its instruction into a later
    # statement's lines: draw_sat's `button = &flatButtonsD_[i]` lea listed at L7686): the one unclaimed instruction
    # of its defining form and register between its bound neighbours' instructions
    claimed = {x['d'] for x in seq if x.get('d') is not None}
    for i, x in enumerate(seq):
        if x.get('d') is not None or x['t']['reg'] not in SCR or x['path'] != 'rr':
            continue
        lo = next((seq[k]['d'] for k in range(i - 1, -1, -1) if seq[k].get('d') is not None), None)
        hi = next((seq[k]['d'] for k in range(i + 1, len(seq)) if seq[k].get('d') is not None), None)
        if lo is None or hi is None or hi <= lo:
            continue
        want = IT.OPCLS.get(x['t'].get('op'))
        hits = [j for j in range(lo + 1, hi) if j not in claimed and want is not None and IT.icls(Xo['texts'][j]) in want and
                re.match(r'\w+ %s,' % x['t']['reg'], Xo['texts'][j])]
        if len(hits) == 1:
            j = hits[0]
            claimed.add(j)
            x.update(d=j, text=Xo['texts'][j][:40], bound='neighbourhood')
    for x in seq:
        if x['img'] is not None or x.get('d') is None:
            continue
        ot = Xo['texts'][x['d']]
        it = c2i.get(code.ins[x['d']][0])
        if not it or it.split(' ')[0] != ot.split(' ')[0]:
            continue
        mo, mi = re.match(r'\w+ ' + REG + ',', ot), re.match(r'\w+ ' + REG + ',', it)
        if mo and mi and mo.group(1) == x['t']['reg'] and re.sub(REG, 'R', it) == re.sub(REG, 'R', ot):
            x['img'] = mi.group(1)


def viterbi(seq, limit=40):
    """-> (cost, [(i, kind, detail)]) minimal events; kinds:
       shift+1 / shift+2   the image has one more / one fewer pick (mod 3) just before temporary i
       hintfail            temporary i's hint fails in the image: it picks by round robin
       ffpick              temporary i (first fit / hint on our side) is a round-robin pick in the image
       cand                temporary i is not a pick in the image (a candidate: no pointer move)
       free R              register R blocked for i on our side is free in the image
       hold                the image register of i is outside the rotation / unreachable: a held-register fact"""
    n = len(seq)
    # state: d in 0..2 ; dp[d] = (cost, back)
    dp = {0: (0, None)}
    hist = []
    for i, x in enumerate(seq):
        t = x['t']
        tp = t['ptr'] if t['ptr'] in IDX else 'eax'
        nxt = seq[i + 1]['t']['ptr'] if i + 1 < n else None
        nxt = nxt if nxt in IDX else None
        img = x['img'] if x['img'] in SCR else (x['img'] or None)
        tied = x['img'] is not None
        blocked = blocked_of(seq, x)
        path = x['path']
        our_after = NXT[t['reg']] if path == 'rr' and t['reg'] in IDX else tp
        new = {}

        def put(d2, cost, back):
            if d2 not in new or cost < new[d2][0]:
                new[d2] = (cost, [back])
            elif cost == new[d2][0] and back not in new[d2][1]:
                new[d2][1].append(back)
        for d, (c, _) in dp.items():
            # events before this temporary: shift by e
            for e in (0, 1, 2):
                de = (d + e) % 3
                ce = c + (1 if e else 0)
                ev = [] if not e else [(i, 'shift+%d' % e, '')]
                P = IT.shift(tp, de)
                opts = []   # (register given, image pointer after, extra cost, events)
                if path == 'rr':
                    r = pick(P, blocked)
                    opts.append((r, NXT[r] if r else P, 0, []))
                    # a register we found blocked is free in the image
                    for fr in sorted(blocked & set(SCR)):
                        r2 = pick(P, blocked - {fr})
                        if r2 != r:
                            opts.append((r2, NXT[r2] if r2 else P, 1, [(i, 'free', fr)]))
                    # not a pick in the image: register by the global allocator
                    opts.append((img if tied else t['reg'], P, 1, [(i, 'cand', '')]))
                else:
                    opts.append((t['reg'], P, 0, []))
                    if path in ('hint', 'ff'):
                        b2 = blocked | ({t['reg']} if path == 'hint' else set())
                        r2 = pick(P, b2)
                        if r2:
                            opts.append((r2, NXT[r2], 1, [(i, 'hintfail' if path == 'hint' else 'ffpick', t['reg'])]))
                    if tied and img != t['reg']:
                        # the image gives it another register without a pick (another hint / first fit / candidate)
                        opts.append((img, P, 1, [(i, 'other', img)]))
                for r, Pa, xc, xev in opts:
                    if tied and r != img:
                        if img in SCR or r is None:
                            continue
                        # image outside the rotation: an occupied-rotation fact; keep the pointer of our pick
                        xc += 1
                        xev = xev + [(i, 'hold', img)]
                    # the shift is carried against OUR pointer after this temporary (a traced pointer that then
                    # jumps - a funclet reset, a deleted temporary left out of seq - moves both sides alike)
                    d2 = (IDX[Pa] - IDX[our_after]) % 3
                    put(d2, ce + xc, (d, ev + xev))
        hist.append(new)
        dp = new
    # back-track every co-optimal path (up to `limit`)
    if not dp:
        return INF, []
    cost = min(c for c, _ in dp.values())
    sols = []

    # iterative (a function of 700+ temporaries is deeper than Python's recursion limit)
    stack = [(n - 1, d, []) for d in sorted(dp, reverse=True) if dp[d][0] == cost]
    while stack and len(sols) < limit:
        i, d, acc = stack.pop()
        if i < 0:
            sols.append(acc)
            continue
        for pd, ev in reversed(hist[i][d][1]):
            stack.append((i - 1, pd, ev + acc))
    # the same event set reached through several final states counts once
    seen, out = set(), []
    for s in sols:
        k = tuple(s)
        if k not in seen:
            seen.add(k)
            out.append(s)
    return cost, out


def run_with(seq, events):
    """registers given under a fixed event list (for the slide check)"""
    ev = collections.defaultdict(list)
    for i, k, dt in events:
        ev[i].append((k, dt))
    d = 0
    out = []
    n = len(seq)
    for i, x in enumerate(seq):
        t = x['t']
        tp = t['ptr'] if t['ptr'] in IDX else 'eax'
        nxt = seq[i + 1]['t']['ptr'] if i + 1 < n else None
        blocked = blocked_of(seq, x)
        for k, dt in ev.get(i, ()):
            if k.startswith('shift+'):
                d = (d + int(k[6:])) % 3
            elif k == 'free':
                blocked.discard(dt)
        P = IT.shift(tp, d)
        ks = {k for k, dt in ev.get(i, ())}
        if 'cand' in ks:
            r, Pa = (x['img'] if x['img'] else t['reg']), P
        elif x['path'] == 'rr' or ks & {'hintfail', 'ffpick'}:
            b = blocked | ({t['reg']} if 'hintfail' in ks else set())
            r = pick(P, b)
            Pa = NXT[r] if r else P
        else:
            r, Pa = t['reg'], P
        if 'hold' in ks or 'other' in ks:
            r = x['img']
        out.append(r)
        our_after = NXT[t['reg']] if x['path'] == 'rr' and t['reg'] in IDX else tp
        d = (IDX[Pa] - IDX[our_after]) % 3
    return out


def tied_ok(seq, regs):
    return all(x['img'] is None or r == x['img'] for x, r in zip(seq, regs))


def windows(seq, events):
    """per shift event: the range of positions it can sit at without changing any tied register"""
    out = []
    for j, e in enumerate(events):
        if not e[1].startswith('shift+'):
            out.append((e, e[0], e[0]))
            continue
        lo = hi = e[0]
        for p in range(e[0] - 1, -1, -1):
            ev2 = events[:j] + [(p, e[1], e[2])] + events[j + 1:]
            if tied_ok(seq, run_with(seq, ev2)):
                lo = p
            else:
                # a position whose pick is not tied may break and recover; keep scanning only over untied picks
                if seq[p]['img'] is not None and seq[p]['path'] == 'rr':
                    break
        for p in range(e[0] + 1, len(seq)):
            ev2 = events[:j] + [(p, e[1], e[2])] + events[j + 1:]
            if tied_ok(seq, run_with(seq, ev2)):
                hi = p
            else:
                if seq[p - 1]['img'] is not None and seq[p - 1]['path'] == 'rr':
                    break
        out.append((e, lo, hi))
    return out


def srcline(src, ln):
    return src[ln - 1].strip()[:90] if src and ln and 0 < ln <= len(src) else ''


def first_rows(f, Xo):
    """the first differing fe row with an instruction of ours: (our listing index, line, ours, image)"""
    code = Xo['code']
    o2i = {ins[0]: j for j, ins in enumerate(code.ins)}
    for flag, o, c in f['rows']:
        if flag == '!!' and c is not None:
            j = o2i.get(c[0])
            if j is not None:
                return j, code.lines.get(j), c[1], o[1] if o else '-'
    return None


def need(seq, src, verbose=3, f=None, Xo=None):
    base = run_with(seq, [])
    fr = first_rows(f, Xo) if f is not None and Xo is not None else None
    tied = [i for i, x in enumerate(seq) if x['img'] is not None]
    bad = [i for i in tied if base[i] != seq[i]['img']]
    if not bad:
        why = ''
        if fr is not None:
            at = [k for k, x in enumerate(seq) if x.get('d') == fr[0]]
            web = None
            if Xo is not None:
                web = next((w for w in Xo['webs'] if fr[0] in w['defs'] or fr[0] in w['uses']), None)
            why = ('\nfirst fe difference: L%s ours `%s` image `%s`: %s' % (
                fr[1], fr[2], fr[3], ('defines temporary #%d (untied: the image instruction is not the same form)' % at[0]) if at else
                ('a %s web of ours in %s (class %s) - a global-allocator / order fact, not the pointer' % (
                    'candidate' if web and web['cls'] == 'V' else 'listing', web['reg'] if web else '?', web['cls'] if web else '?'))))
        return dict(cost=0, solutions=[], first_row=fr, text=why.lstrip('\n') + '\n' + 'no tied temporary differs (%d tied of %d): not a rotation case on the '
                    'tied temporaries (a class / order / constant fact; read the first fe register row instead)' % (len(tied), len(seq)))
    cost, allevs = viterbi(seq)
    pre = []
    if fr is not None and seq[bad[0]].get('d') is not None and fr[0] < seq[bad[0]]['d']:
        pre = ['FIRST fe difference precedes the first differing temporary: L%s ours `%s` image `%s` - the rotation may '
               'be downstream of it (fix that first: structure before rotation)' % (fr[1], fr[2], fr[3])]
    L = pre + ['%d temporaries, %d tied, %d differ now (first #%d line %d); minimal events %d, %d co-optimal explanations' % (
        len(seq), len(tied), len(bad), bad[0], seq[bad[0]]['line'], cost, len(allevs))]
    sols = []
    seenw = set()
    for si, evs in enumerate(allevs):
        regs = run_with(seq, evs)
        ok = tied_ok(seq, regs)
        W = windows(seq, evs)
        key = tuple((e[1], e[2], lo, hi) for e, lo, hi in W)
        if key in seenw:
            continue
        seenw.add(key)
        L.append('EXPLANATION %d%s' % (len(sols) + 1, '' if ok else ' (REPLAY MISMATCH)'))
        res = explain(seq, src, W, L)
        sols.append(dict(events=res, replay_ok=ok))
    return dict(cost=cost, solutions=sols, first=bad[0], pre=pre[0] if pre else None, first_row=fr, text='\n'.join(L))


def explain(seq, src, W, L):
    res = []
    for (i, k, dt), lo, hi in W:
        x = seq[i]
        lines = sorted({seq[p]['line'] for p in range(max(lo - 1, 0), min(hi, len(seq) - 1) + 1)})
        cands = []
        ctx = x.get('ctx') or {}
        for c in ctx.get('cands', ()):
            if lo <= c['pos'] <= hi and k.startswith('shift'):
                cands.append(c)
        if k == 'shift+1':
            what = 'the image has ONE MORE pick (or one fewer candidate made a pick) between #%d and #%d' % (lo - 1, hi)
        elif k == 'shift+2':
            what = 'the image has ONE PICK FEWER between #%d and #%d (a temporary of ours is a candidate there)' % (lo - 1, hi)
        elif k == 'cand':
            what = '#%d is not a pick in the image (candidate / inline parameter / named local)' % i
        elif k == 'hintfail':
            what = "#%d's hint %s fails in the image (its base/source register is held or in conflict there): it picks" % (i, dt)
        elif k == 'ffpick':
            what = '#%d is a round-robin pick in the image (first fit %s here)' % (i, dt)
        elif k == 'free':
            what = '#%d: %s is free in the image (a candidate of ours holds it there)' % (i, dt)
        elif k == 'other':
            what = '#%d (no pick on our side) has %s in the image without a pick (hint source / first fit / candidate)' % (i, dt)
        else:
            what = '#%d: image register %s outside the rotation (held-register fact)' % (i, dt)
        if k == 'free':
            hs = [h for h in x.get('holders', ()) if h[0] == dt]
            what += '; holders of ours: ' + ('; '.join('L%s `%s` (%s)' % (h[1], h[2], 'temporary' if h[3] == 'T' else 'candidate') for h in hs) or
                                           'none in the listing (a conflict-set member: a candidate coloured %s over its range)' % dt)
        elif k == 'hold':
            fr = [r for r in SCR if r not in blocked_of(seq, x)]
            what += '; free on our side there: %s (the image holds them: a value live across this definition that ours ' \
                    'has dead or in another register)' % (', '.join(fr) or 'none')
        L.append('  EVENT %-9s %s' % (k, what))
        L.append('        lines %s' % ', '.join(map(str, lines[:12])))
        for p in range(max(lo - 1, 0), min(hi + 1, len(seq))):
            y = seq[p]
            L.append('      %s #%-4d L%-5d %-4s img %-4s ptr %-4s %-4s `%s` | %s' % (
                '>' if p == i else ' ', p, y['line'], y['t']['reg'], y['img'] or '?', y['t']['ptr'], y['path'], y['text'],
                srcline(src, y['line'])[:60]))
        for c in cands:
            L.append('        candidate of ours in the window: L%s `%s` (%s, image %s) | %s' % (
                c['line'], c['text'], c['w']['reg'], c['img'] or '?', srcline(src, c['line'] or 0)[:60]))
        res.append(dict(at=i, kind=k, detail=dt, lo=lo, hi=hi, lines=lines,
                        cands=[dict(line=c['line'], text=c['text'], reg=c['w']['reg'], img=c['img']) for c in cands]))
    return res


def cmd_need(a):
    addr = int(a.only, 16)
    unit, f, tr, seq, off, Xo, src = load(a.trace, a.corpus, addr, a.src)
    if not seq:
        print('no temporaries')
        return
    r = need(seq, src, f=f, Xo=Xo)
    print('%08X %s %s rows %s' % (addr, unit, f['sym'][:60], f['diff']))
    print(r['text'])
    if a.show:
        for p, y in enumerate(seq):
            print('  #%-4d L%-5d %-4s img %-4s ptr %-4s %-4s tries %-32s `%s`' % (p, y['line'], y['t']['reg'], y['img'] or '?', y['t']['ptr'], y['path'],
                  ' '.join('%s:%s:%s' % z for z in y['t'].get('tries', [])), y['text']))
    if a.json:
        json.dump(dict(addr=addr, unit=unit, sym=f['sym'], **{k: v for k, v in r.items() if k != 'text'}), open(a.json, 'w'), indent=1, default=str)


# ------------------------------------------------------------------------------------------------ levers
# nominal pick deltas of the string / overload forms (BACKEND 83, 102.6, 56): picks the argument value costs at the call
STRFORMS = [
    # (regex, replacement builder, label, delta)
    (re.compile(r'\btable_text\('), lambda m: 'StringTable.get(', 'atcall: table_text(E) -> StringTable.get(E)', +1),
    (re.compile(r'\bStringTable\.get\((?!Labels)'), lambda m: 'table_text(', 'tabletext: StringTable.get(E) -> table_text(E)', -1),
    (re.compile(r'\blabel_get\('), lambda m: 'label_text(', 'labeltext: label_get(k) -> label_text(k)', +1),
    (re.compile(r'\blabel_text\('), lambda m: 'label_get(', 'labelget: label_text(k) -> label_get(k)', -1),
    # say_num's destination overload binds StringTemp as an inline parameter (pop_click, w4 r77)
    (re.compile(r'\bsay_num\((?!StringTemp)'), lambda m: 'say_num(StringTemp, ', 'overload: say_num(v) -> say_num(StringTemp, v)', -1),
    (re.compile(r'\bsay_num\(StringTemp,\s*'), lambda m: 'say_num(', 'overload: say_num(StringTemp, v) -> say_num(v)', +1),
]


def gen_strforms(L, i):
    c = L[i]
    for rx, rep, label, delta in STRFORMS:
        for m in rx.finditer(IT_code(c)):
            new = c[:m.start()] + rep(m) + c[m.end():]
            yield delta, '%s L%d' % (label, i + 1), L[:i] + [new] + L[i + 1:]


def IT_code(l):
    return re.sub(r'//.*$', '', l)


def gen_vread(L, i, sym):
    """diagnostic: exactly one pick, as a volatile read before the statement (never a landing form)"""
    ind = re.match(r'\s*', L[i]).group(0)
    yield +1, 'vread before L%d (diagnostic)' % (i + 1), L[:i] + [ind + '(void)*(volatile int *)&%s;' % sym] + L[i:]


def src_line(seq, p):
    """the source line of temporary p; a header line (an inline body's tuple) -> the statement line of its nearest
    neighbours in the function"""
    if seq[p]['line'] < 60000:
        return [seq[p]['line']]
    a = next((seq[q]['line'] for q in range(p - 1, -1, -1) if seq[q]['line'] < 60000), None)
    b = next((seq[q]['line'] for q in range(p + 1, len(seq)) if seq[q]['line'] < 60000), None)
    return sorted({x for x in (a, b) if x is not None})


_TYPES = {}


def member_types(name):
    """the declared types of a member / global (last component) in src/ headers, most frequent first; ['int'] if none"""
    last = re.split(r'\.|->', name)[-1]
    if last in _TYPES:
        return _TYPES[last]
    import glob
    rx = re.compile(r'^\s*(?:static\s+|extern\s+)?((?:const\s+)?(?:unsigned\s+)?[A-Za-z_][\w:]*(?:\s*\*+)?)\s*\b%s\s*(?:;|\[|=)' % re.escape(last), re.M)
    c = collections.Counter()
    for h in sorted([q for d in ('/game/', '/libs/') for q in glob.glob(R + d + '**/*.h', recursive=True)]):
        try:
            for m in rx.finditer(open(h, encoding='latin-1').read()):
                if m.group(1) not in ('return', 'case', 'goto'):
                    # an array is not a value to name
                    c[' '.join(m.group(1).split()) + ('[]' if m.group(0).rstrip().endswith('[') else '')] += 1
        except OSError:
            continue
    # `int` always closes the list: windows.h members (RECT's LONG edges) are not in src/
    _TYPES[last] = [t for t, n in c.most_common()][:2] + ['int']
    return _TYPES[last]


def member_type(name):
    return member_types(name)[0]


def gen_nameplain(L, i, nm='rr_plain'):
    """a plain member / global argument of a call (`faction_id_`, `ConsoleGlobal.x_`) named in a local just before the
    statement, in a block (temporary -> candidate; Console::on_key_click's `fid`, BACKEND 104.11)"""
    import rotsearch as RS
    sp = RS.stmt_span(L, i)
    if not sp:
        return
    a, b = sp
    text = '\n'.join(L[a:b + 1])
    if re.match(r'\s*(else|for|while|do|case|default|switch|\}|if|return)\b', text):
        return
    for m in re.finditer(r'[\w\]>.]\(', text):
        args, end = RS.split_args(text, m.end() - 1)
        for (s0, e0) in args:
            arg = text[s0:e0].strip()
            if not re.fullmatch(r'(?:[A-Za-z_]\w*(?:\.|->))*[A-Za-z_]\w*_|[A-Z]\w*(?:\.\w+)*', arg) or arg in ('NULL', 'TRUE', 'FALSE'):
                continue
            new = text[:s0] + (' ' if text[s0] == ' ' else '') + nm + text[e0:]
            ind = re.match(r'\s*', L[a]).group(0)
            for ty in [t for t in member_types(arg)[:3] if not t.endswith('[]')][:3] if not any(t.endswith('[]') for t in member_types(arg)[:1]) else []:
                out = L[:a] + ['%s{ %s %s = %s;' % (ind, ty, nm, arg)] + new.split('\n') + [ind + '}'] + L[b + 1:]
                yield 'nameplain L%d `%s` (%s)' % (a + 1, arg, ty), out


def event_lines(seq, ev):
    lo, hi = ev['lo'], ev['hi']
    L = {l for p in range(max(lo - 1, 0), min(hi, len(seq) - 1) + 1) for l in src_line(seq, p)}
    L |= {c['line'] for c in ev.get('cands', ()) if c.get('line')}
    return sorted(L)


def gen_wrap(L, i, fn_first):
    """route a plain out-of-line call statement `f(a, b, ..);` through a one-level inline forwarder (a function
    template written just above the function, deduced types): every argument becomes an inline parameter, a candidate
    of the global allocator instead of a round-robin temporary (BACKEND 56 BaseWin::production, 107.20 join_session's
    join_append).  A screen: a hit names the original helper's shape, not its name (WORKAROUND(inline))."""
    import rotsearch as RS
    sp = RS.stmt_span(L, i)
    if not sp:
        return
    a, b = sp
    text = '\n'.join(L[a:b + 1])
    m = re.match(r'(\s*)([A-Za-z_]\w*)\(', text)
    if not m or m.group(2) in ('if', 'while', 'for', 'switch', 'return', 'sizeof', 'else', 'case') or not text.rstrip().endswith(';'):
        return
    args, end = RS.split_args(text, m.end() - 1)
    if not args or text[end + 1:].strip() != ';' or not any(text[a0:e0].strip() for a0, e0 in args):
        return   # no call statement, or no arguments to bind
    n = len(args)
    f = m.group(2)
    nm = 'rr_wrap_%s' % f
    tmpl = ['template <%s>' % ', '.join('class T%d' % k for k in range(n)),
            'inline void %s(%s) { %s(%s); }' % (nm, ', '.join('T%d a%d' % (k, k) for k in range(n)), f, ', '.join('a%d' % k for k in range(n)))]
    new = text[:m.start(2)] + nm + text[m.end(2):]
    k = fn_first - 1
    # above the marker / comment block of the function
    while k > 0 and (L[k - 1].startswith('//') or L[k - 1].startswith(' *') or L[k - 1].startswith('/*')):
        k -= 1
    out = L[:k] + ([] if any(l.startswith('inline void %s(' % nm) for l in L) else tmpl) + L[k:a] + new.split('\n') + L[b + 1:]
    yield 'wrap L%d `%s(...)`' % (a + 1, f), out


SUBX = re.compile(r'(?<![\w.>&])((?:[A-Za-z_]\w*(?:\.|->))+[A-Za-z_]\w*(?:\[[^\[\]]+\])?|[A-Za-z_]\w*\([^()]*\))')


def gen_namesub(L, i, nm='rr_sub'):
    """an operand of an assignment or test statement (member read `panel.right`, call `rect_width(&panel)`) named in a
    local just before the statement (temporary -> candidate where the statement is not a call: ReportIF::on_status)"""
    import rotsearch as RS
    sp = RS.stmt_span(L, i)
    if not sp:
        return
    a, b = sp
    text = '\n'.join(L[a:b + 1])
    if re.match(r'\s*(else|for|while|do|case|default|switch|\}|return)\b', text) or not text.rstrip().endswith(';'):
        return
    eq = re.search(r'(?<![=!<>])=(?!=)', text)
    if not eq:
        return   # a call statement: name / nameall / nameplain / wrap cover its arguments
    start = eq.end() if eq else 0
    ind = re.match(r'\s*', L[a]).group(0)
    seen = set()
    for m in SUBX.finditer(text, start):
        e = m.group(1)
        if e in seen or e.split('(')[0] in ('sizeof', 'static_cast', 'reinterpret_cast'):
            continue
        seen.add(e)
        tys = member_types(e) if '(' not in e else ['int']
        if tys and tys[0].endswith('[]'):
            continue
        tys = [t for t in tys if not t.endswith('[]')]
        for ty in tys[:3]:
            new = text[:m.start(1)] + nm + text[m.end(1):]
            out = L[:a] + ['%s%s %s = %s;' % (ind, ty, nm, e)] + new.split('\n') + L[b + 1:]
            yield 'namesub L%d `%s` (%s)' % (a + 1, e, ty), out


SIMPLE = re.compile(r'^(\s*)([^;{}()]*?(?:\.|->|\b)\w+(?:\[[^\]]*\])?)\s*(?:[-+*/|&^]?=)(?!=)[^;{}]*;\s*(?://.*)?$')


def gen_move(L, i, span=3):
    """liveness lever for hold / free events: move a simple single-line assignment at line i up or down past up to
    `span` neighbouring simple assignments of the same block (statement order decides which values are live at a
    pick: ReportIF::on_status' width read).  Skips a move past a statement that writes what this one reads or reads
    what it writes (textual names); a screen, read the variant."""
    m = SIMPLE.match(L[i])
    if not m:
        return
    ind = m.group(1)

    def names(t):
        return set(re.findall(r'[A-Za-z_]\w*', re.sub(r'//.*', '', t)))

    def lhs(t):
        mm = SIMPLE.match(t)
        return names(mm.group(2)) if mm else set()
    me_l, me = lhs(L[i]), names(L[i])
    for d in (-1, +1):
        j = i
        for _ in range(span):
            k = j + d
            if not (0 <= k < len(L)):
                break
            mk = SIMPLE.match(L[k])
            if not mk or mk.group(1) != ind:
                break
            other_l, other = lhs(L[k]), names(L[k])
            # a write of one that the other reads or writes: keep the order (member names are compared loosely)
            if (me_l & (other - {'this'})) - {'frame', 'panel', 'rect', 'r'} or (other_l & me) - {'frame', 'panel', 'rect', 'r'}:
                if (me_l & other_l) or any(re.search(r'\b%s\b' % re.escape(x), L[k]) for x in me_l if x not in ('frame', 'panel', 'rect', 'r')):
                    break
            j = k
            out = list(L)
            line = out.pop(i)
            out.insert(j if d > 0 else j, line)
            yield 'move L%d %s%d `%s`' % (i + 1, '+' if d > 0 else '-', abs(j - i), L[i].strip()[:50]), out


def constructs(src, i, need_d, fn_first, vsym=None):
    """[(generator id, nominal delta, label, variant)] at source line index i"""
    import rotsearch as RS
    g = []
    if need_d < 0:
        g += [('name', -1, lab, o) for lab, o in RS.gen_name(src, i, 'rr_value')]
        g += [('nameall', -1, lab, o) for lab, o in RS.gen_nameall(src, i, 'rr_all')]
        g += [('nameplain', -1, lab, o) for lab, o in gen_nameplain(src, i)]
        g += [('wrap', -1, lab, o) for lab, o in gen_wrap(src, i, fn_first)]
        g += [('namesub', -1, lab, o) for lab, o in gen_namesub(src, i)]
    else:
        g += [('dename', +1, lab, o) for lab, o in RS.gen_dename(src, i, 0)]
        if vsym:
            g += [('vread', d, lab, o) for d, lab, o in gen_vread(src, i, vsym)]
    g += [('str', d, lab, o) for d, lab, o in gen_strforms(src, i) if d == need_d]
    return g


def replay(gid, label, text, i, fn_first, vsym=None):
    """re-apply construct (gid, label) at line index i of another text (label compared without its line number)"""
    strip = lambda l: re.sub(r'\bL\d+\b', 'L', l)
    if gid == 'move':
        for lab, o in gen_move(text, i):
            if strip(lab) == strip(label):
                return o
        return None
    for need_d in (-1, +1):
        for g, d, lab, o in constructs(text, i, need_d, fn_first, vsym):
            if g == gid and strip(lab) == strip(label):
                return o
    return None


M3 = {0: 0, 1: +1, 2: -1}


def levers(seq, src, sols, fn_lines, vsym=None, pairs=12, addr=None, cap=200):
    """-> [dict(event, need, construct, nominal, src, ...)].  Per pick event (need +1 / -1, mod 3):
      singles   constructs on the window's lines whose nominal delta is the need
      same      two constructs in the same window whose deltas sum to the need mod 3 (two candidates made = one more
                pick: join_session's two join_append sites)
      cross     one construct per event for explanations with two pick events"""
    import difflib
    out = []
    seen = set()
    per_ev = {}
    allc = {}

    def add(v):
        h = hash('\n'.join(v['src']))
        if h in seen or len(out) >= cap:
            return False
        seen.add(h)
        out.append(v)
        return True

    def combine(va, vb, tag):
        if va['line'] == vb['line'] and va['gid'] == vb['gid']:
            return None
        sm = difflib.SequenceMatcher(None, src, va['src'], autojunk=False)
        mp = {}
        for op, i1, i2, j1, j2 in sm.get_opcodes():
            if op == 'equal':
                for k in range(i2 - i1):
                    mp[i1 + k] = j1 + k
        ib = mp.get(vb['line'] - 1)
        if ib is None:
            return None
        o = replay(vb['gid'], vb['construct'], va['src'], ib, fn_span(va['src'], addr)[0] if addr else fn_lines[0], vsym)
        if o is None:
            return None
        return dict(sol=va['sol'], event=tag, at=va['at'], lo=min(va['lo'], vb['lo']), hi=max(va['hi'], vb['hi']),
                    need=None, construct='%s & %s' % (va['construct'], vb['construct']),
                    nominal=M3[(va['nominal'] + vb['nominal']) % 3], gid='pair', line=va['line'],
                    lines=sorted({va['line'], vb['line']} | set(va.get('lines', ())) | set(vb.get('lines', ()))), src=o)
    for si, sol in enumerate(sols):
        evs = []
        for ev in sol['events']:
            k = ev['kind']
            if k == 'shift+1':
                need_d = +1
            elif k in ('shift+2', 'cand'):
                need_d = -1
            elif k in ('hold', 'free'):
                # which values are live at the pick: statement order around it
                key = (k, ev['at'], ev['lo'], ev['hi'])
                if key in per_ev:
                    continue
                per_ev[key] = []
                lines = sorted({l for x in src_line(seq, ev['at']) for l in range(x - 3, x + 2) if fn_lines[0] <= l <= fn_lines[1]})
                for ln in lines:
                    for lab, var in gen_move(src, ln - 1):
                        v = dict(sol=si, event=k, at=ev['at'], lo=ev['lo'], hi=ev['hi'], need=0, construct=lab, nominal=0,
                                 gid='move', line=ln, src=var)
                        if add(v):
                            per_ev[key].append(v)
                continue
            else:
                continue   # hint facts: colouring leads, no pick construct
            lines = event_lines(seq, ev) if k != 'cand' else src_line(seq, ev['at'])
            lines = sorted({l for x in lines for l in (x - 1, x, x + 1) if fn_lines[0] <= l <= fn_lines[1]})
            key = (k, ev['at'], ev['lo'], ev['hi'])
            evs.append((key, need_d))
            if key in per_ev:
                continue
            per_ev[key] = []
            cs = []
            for ln in lines:
                for sign in (-1, +1):
                    for gid, d, lab, var in constructs(src, ln - 1, sign, fn_lines[0], vsym):
                        cs.append(dict(sol=si, event=k, at=ev['at'], lo=ev['lo'], hi=ev['hi'], need=need_d, construct=lab,
                                       nominal=d, gid=gid, line=ln, src=var))
            allc[key] = cs
            for v in cs:
                if v['nominal'] == need_d and add(v):
                    per_ev[key].append(v)
            # same window: two constructs summing to the need (mod 3)
            if pairs:
                opp = [v for v in cs if v['nominal'] != need_d][:pairs]
                for x in range(len(opp)):
                    for y in range(x + 1, len(opp)):
                        if M3[(opp[x]['nominal'] + opp[y]['nominal']) % 3] != need_d:
                            continue
                        v = combine(opp[x], opp[y], k + ' (two)')
                        if v is not None:
                            v['need'] = need_d
                            if add(v):
                                per_ev[key].append(v)
        sol['_keys'] = evs
    # cross: one construct per event of an explanation with two pick events (more events: singles and same-window
    # pairs only - read the explanation and combine by hand)
    if pairs:
        done = set()
        for sol in sols:
            ks = sol.get('_keys', [])
            if len(ks) != 2:
                continue
            for x in range(len(ks)):
                for y in range(x + 1, len(ks)):
                    (ka, na), (kb, nb) = ks[x], ks[y]
                    for va in per_ev.get(ka, [])[:pairs]:
                        for vb in per_ev.get(kb, [])[:pairs]:
                            if (id(va), id(vb)) in done:
                                continue
                            done.add((id(va), id(vb)))
                            v = combine(va, vb, '%s+%s' % (va['event'], vb['event']))
                            if v is not None:
                                v['need'] = M3[(na + nb) % 3]
                                add(v)
    return out


def fn_span(src, addr):
    k = next((i for i, l in enumerate(src) if l.startswith('// ORIGINAL: 0x%08X ' % addr)), None)
    if k is None:
        return (1, len(src))
    # the definition: the first column-0 line after the marker naming the function (a marker can sit above a long
    # comment block or other definitions, BasePop::exec)
    m = re.match(r'// ORIGINAL: 0x[0-9A-F]{8} \?(\w+)@', src[k])
    nm = m.group(1) if m else None
    d = next((i for i in range(k + 1, len(src)) if src[i][:1] not in ('', ' ', '/', '*', '\t', '#') and
              (nm is None or re.search(r'\b%s\s*\(' % re.escape(nm), src[i]))), k)
    e = next((i for i in range(d + 1, len(src)) if src[i].startswith('}')), len(src) - 1)
    return (d + 1, e + 1)


def cmd_levers(a):
    addr = int(a.addr, 16)
    unit, f, tr, seq, off, Xo, src = load(a.trace, a.corpus, addr, ['%s=%s' % (a.unit, a.src)] if a.src else [])
    r = need(seq, src, f=f, Xo=Xo)
    os.makedirs(a.out, exist_ok=True)
    print(r['text'])
    V = levers(seq, src, r.get('solutions', []), fn_span(src, addr), a.vread, a.pairs, addr, a.cap)
    meta = []
    for n, v in enumerate(V):
        p = '%s/v%03d.cpp' % (a.out, n)
        open(p, 'w', encoding='latin-1').write('\n'.join(v.pop('src')))
        v['path'] = p
        meta.append(v)
    base = '%s/base.cpp' % a.out
    open(base, 'w', encoding='latin-1').write('\n'.join(src))
    json.dump(dict(unit=unit, addr=addr, sym=f['sym'], rows=f['diff'], base=base, off=off, need={k: v for k, v in r.items() if k != 'text'},
                   seq=[dict(line=x['line'], reg=x['t']['reg'], img=x['img'], ptr=x['t']['ptr'], path=x['path'], op=x['t'].get('op')) for x in seq],
                   variants=meta), open(a.out + '/levers.json', 'w'), indent=1, default=str)
    print('%d variants in %s' % (len(meta), a.out))
    for v in meta:
        print('  %s  [%s #%d need %+d] %s (nominal %+d)' % (os.path.basename(v['path']), v['event'], v['at'], v['need'], v['construct'][:70], v['nominal']))


# ------------------------------------------------------------------------------------------------ screen
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(H))))
FE = R + '/recovery/tools/fe.py'
MAIN = os.environ.get('OPENSMACX_MAIN', R)


def fe_rows(unit, addr, path, lane):
    r = subprocess.run(['uv', 'run', 'python', FE, unit, '0x%08X' % addr, '--src', path, '--quiet'], capture_output=True, text=True,
                       env=dict(os.environ, FE_PFX_BASE=str(lane), FE_SLIM='0'), cwd=R)
    m = re.search(r'exact=(\w+) diff=(\d+) img=(\d+) ours=(\d+)', r.stdout)
    return int(m.group(2)) if m else None


def traced(unit, path, lane, out):
    """one traced compile of the unit from PATH -> {sym: trace}"""
    os.makedirs(out, exist_ok=True)
    scratch = '%s/.opensmacx/work/vc6trace/l%d' % (MAIN, lane)
    subprocess.run(['uv', 'run', 'python', H + '/tracecorpus.py', scratch, unit, '--out', out, '--src', '%s=%s' % (unit, path)],
                   capture_output=True, text=True, cwd=H,
                   env=dict(os.environ, FE_PFX_BASE=str(lane), VC6TRACE_LANE=str(lane), FE_JOBS='1', OPENSMACX_MAIN=MAIN))
    pk = '%s/%s.pkl' % (out, unit.replace('/', '__'))
    return pickle.load(open(pk, 'rb')) if os.path.exists(pk) else None


def line_map(a_lines, b_lines):
    """variant line (1-based) -> base line (1-based; an inserted line maps to the base line before it)"""
    import difflib
    sm = difflib.SequenceMatcher(None, a_lines, b_lines, autojunk=False)
    m = {}
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        for j in range(j1, j2):
            m[j + 1] = (i1 + (j - j1) + 1) if op in ('equal', 'replace') and i1 + (j - j1) < i2 else i1
    return m


def measured_delta(base_temps, var_temps, off, lmap, lo_line, hi_line, imgs=None, voff=None, hi_idx=None):
    """pointer shift the variant gives at the first aligned temporary after the window: aligned by (base line, op);
    -> (delta mod 3 as +1/-1/0, picks base, picks variant, anchor)"""
    import difflib
    voff = off if voff is None else voff

    def key(t, mp):
        ln = t.get('line')
        if ln is None:
            return None
        if ln >= 60000:
            return ('h', ln, t.get('op'))
        a = ln + (voff if mp else off)
        return ('s', mp(a) if mp else a, t.get('op'))
    bt = [t for t in base_temps if not t.get('direct') and t.get('line') is not None]
    vt = [t for t in var_temps if not t.get('direct') and t.get('line') is not None]
    kb = [key(t, None) for t in bt]
    kv = [key(t, lambda a: lmap.get(a, a)) for t in vt]
    sm = difflib.SequenceMatcher(None, kb, kv, autojunk=False)
    pairs = []
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        if op == 'equal':
            pairs += list(zip(range(i1, i2), range(j1, j2)))
    # target: the event's own temporary (seq index `hi` = the base list index when the base trace is the one seq was
    # read from), else the first aligned temporary after the window's lines; entry: the last aligned temporary before
    # the window's first line.  The pointer is read BEFORE the target pick (a blocked skip at the target can absorb
    # the shift right after it: join_session's #48)
    tgt = None
    if hi_idx is not None:
        tgt = next(((i, j) for (i, j) in pairs if i >= hi_idx), None)
    if tgt is None:
        inwin = [k for k, (i, j) in enumerate(pairs) if kb[i][0] == 's' and lo_line <= kb[i][1] <= hi_line]
        if not inwin:
            return None
        tgt = next(((i, j) for (i, j) in pairs[inwin[-1] + 1:]), None)
    if tgt is None:
        return None
    before = None
    for (i, j) in pairs:
        if i >= tgt[0] or (kb[i][0] == 's' and kb[i][1] >= lo_line):
            break
        before = (i, j)
    ib, jv = tgt
    d = (IDX.get(vt[jv]['ptr'], 0) - IDX.get(bt[ib]['ptr'], 0)) % 3
    d0 = 0
    if before is not None:
        d0 = (IDX.get(vt[before[1]]['ptr'], 0) - IDX.get(bt[before[0]]['ptr'], 0)) % 3
    dd = (d - d0) % 3
    tied = None
    if imgs is not None and len(imgs) == len(bt):
        # temporaries tied to an image register: how many the variant puts there, against the base
        tied = sum((vt[j]['reg'] == imgs[i]) - (bt[i]['reg'] == imgs[i]) for i, j in pairs if imgs[i])
    return dict(delta={0: 0, 1: +1, 2: -1}[dd], at_entry={0: 0, 1: +1, 2: -1}[d0], anchor_line=kb[ib][1],
                regs_changed=sum(1 for i, j in pairs if bt[i]['reg'] != vt[j]['reg']), tied=tied)


def cmd_screen(a):
    J = json.load(open(a.out + '/levers.json'))
    unit, addr, off = J['unit'], J['addr'], J['off']
    lo, hi = map(int, a.lanes.split('-'))
    lanes = list(range(lo, hi + 1))
    import queue
    Q = queue.Queue()
    for l in lanes:
        Q.put(l)
    base_src = open(J['base'], encoding='latin-1').read().split('\n')
    sym = J['sym']
    bt = None
    if a.trace:
        l = Q.get()
        T = traced(unit, J['base'], l, a.out + '/tr_base')
        Q.put(l)
        bt = T.get(sym)['temps'] if T and sym in T else None
    seq = J['seq']

    def one(v):
        l = Q.get()
        try:
            rows = fe_rows(unit, addr, v['path'], l)
            md = None
            if a.trace and bt is not None and rows is not None:
                T = traced(unit, v['path'], l, a.out + '/tr_' + os.path.basename(v['path'])[:-4])
                if T and sym in T:
                    vs = open(v['path'], encoding='latin-1').read().split('\n')
                    lm = line_map(base_src, vs)
                    lines = [l for p in range(max(v['lo'] - 1, 0), min(v['hi'], len(seq) - 1) + 1) for l in src_line(seq, p)]
                    # the constructs' own lines belong to the window (two candidates made at two sites)
                    lines += list(v.get('lines', ())) + ([v['line']] if v.get('line') else [])
                    if lines:
                        voff = off + fn_span(vs, addr)[0] - fn_span(base_src, addr)[0]
                        md = measured_delta(bt, T[sym]['temps'], off, lm, min(lines) - 1, max(lines) + 1, [x['img'] for x in seq], voff,
                                            v['hi'] if v['event'] != 'cand' else v['at'] + 1)
            return v, rows, md
        finally:
            Q.put(l)
    todo = [v for v in J['variants'] if not a.only or os.path.basename(v['path'])[:-4] in a.only.split(',')]
    with ThreadPoolExecutor(len(lanes)) as ex:
        R_ = list(ex.map(one, todo))
    print('%08X %s base rows %s' % (addr, sym[:60], J['rows']))
    R_.sort(key=lambda t: (t[1] if t[1] is not None else 1 << 20))
    res = []
    for v, rows, md in R_:
        ok = md is not None and md['delta'] == v['need']
        print('  %-5s rows %-5s %s need %+d nominal %+d measured %s  [%s #%d] %s' % (
            os.path.basename(v['path'])[:-4], rows, 'OK ' if ok else '   ', v['need'], v['nominal'],
            ('%+d (entry %+d, %d regs moved, tied %s)' % (md['delta'], md['at_entry'], md['regs_changed'],
                                                          '-' if md['tied'] is None else '%+d' % md['tied'])) if md else '-', v['event'], v['at'], v['construct'][:70]))
        res.append(dict(variant=v['path'], rows=rows, measured=md, need=v['need'], nominal=v['nominal'], construct=v['construct'], event=v['event'], at=v['at'],
                        gid=v.get('gid')))
    old = {}
    if os.path.exists(a.out + '/screen.json'):
        try:
            old = {r['variant']: r for r in json.load(open(a.out + '/screen.json'))}
        except ValueError:
            old = {}
    old.update({r['variant']: r for r in res})
    json.dump(sorted(old.values(), key=lambda r: r['variant']), open(a.out + '/screen.json', 'w'), indent=1, default=str)


def cmd_combine(a):
    """apply several screened constructs together (by variant name), as a new variant appended to levers.json"""
    J = json.load(open(a.out + '/levers.json'))
    V = {os.path.basename(v['path'])[:-4]: v for v in J['variants']}
    base = open(J['base'], encoding='latin-1').read().split('\n')
    import difflib
    first = V[a.names[0]]
    text = open(first['path'], encoding='latin-1').read().split('\n')
    lab = [first['construct']]
    for nm in a.names[1:]:
        v = V[nm]
        if v.get('gid') in (None, 'pair'):
            raise SystemExit('%s: a pair cannot be replayed; name its parts' % nm)
        sm = difflib.SequenceMatcher(None, base, text, autojunk=False)
        mp = {}
        for op, i1, i2, j1, j2 in sm.get_opcodes():
            if op == 'equal':
                for k in range(i2 - i1):
                    mp[i1 + k] = j1 + k
        i = mp.get(v['line'] - 1)
        o = replay(v['gid'], v['construct'], text, i, fn_span(text, J['addr'])[0]) if i is not None else None
        if o is None:
            raise SystemExit('%s does not replay on the combination' % nm)
        text = o
        lab.append(v['construct'])
    n = len(J['variants'])
    p = '%s/v%03d.cpp' % (a.out, n)
    open(p, 'w', encoding='latin-1').write('\n'.join(text))
    J['variants'].append(dict(sol=first['sol'], event='combo', at=first['at'], lo=min(V[x]['lo'] for x in a.names),
                              hi=max(V[x]['hi'] for x in a.names), need=M3[sum(V[x]['need'] for x in a.names) % 3],
                              construct=' & '.join(lab), nominal=M3[sum(V[x]['nominal'] for x in a.names) % 3], gid='pair',
                              line=first['line'], lines=sorted({V[x]['line'] for x in a.names}), path=p))
    json.dump(J, open(a.out + '/levers.json', 'w'), indent=1, default=str)
    print(p)


def cmd_greedy(a):
    """combine the best screened single construct of each event, best first, keeping a construct only when the
    combination's fe rows drop (Console::upgrade: the two draw_tile sites, 25 and 70 alone, 2 together)"""
    J = json.load(open(a.out + '/levers.json'))
    S = json.load(open(a.out + '/screen.json'))
    base = J['rows']
    by_ev = {}
    for r in S:
        if r.get('rows') is None or r.get('gid') in (None, 'pair') or r['rows'] >= base:
            continue
        k = (r['event'], r['at'])
        if k not in by_ev or r['rows'] < by_ev[k]['rows']:
            by_ev[k] = r
    picks = sorted(by_ev.values(), key=lambda r: r['rows'])
    if not picks:
        print('no single construct improves on %d rows' % base)
        return
    me = [sys.executable, os.path.abspath(__file__)]
    name = lambda r: os.path.basename(r['variant'])[:-4]
    cur, cur_rows = [name(picks[0])], picks[0]['rows']
    print('start %s %d rows (%s)' % (cur[0], cur_rows, picks[0]['construct'][:70]))
    for r in picks[1:]:
        trial = cur + [name(r)]
        o = subprocess.run(me + ['combine', a.out] + trial, capture_output=True, text=True)
        if o.returncode:
            print('  skip %s: %s' % (name(r), (o.stderr or o.stdout).strip().splitlines()[-1:]))
            continue
        vn = os.path.basename(o.stdout.strip().splitlines()[-1])[:-4]
        subprocess.run(me + ['screen', J['unit'], '0x%08X' % J['addr'], '--out', a.out, '--lanes', a.lanes, '--only', vn] +
                       (['--trace'] if a.trace else []), capture_output=True, text=True)
        rr = next((x for x in json.load(open(a.out + '/screen.json')) if name(x) == vn), None)
        rows = rr['rows'] if rr else None
        keep = rows is not None and rows < cur_rows
        print('  %s + %s -> %s rows%s' % ('+'.join(cur), name(r), rows, '  KEEP' if keep else ''))
        if keep:
            cur, cur_rows = trial, rows
    print('best: %s, %d rows (base %d)' % (' + '.join(cur), cur_rows, base))


def main(argv=None):
    ap = argparse.ArgumentParser(prog='rrinv.py')
    sub = ap.add_subparsers(dest='cmd')
    n = sub.add_parser('need')
    n.add_argument('trace')
    n.add_argument('corpus')
    n.add_argument('--only', required=True)
    n.add_argument('--src', action='append', default=[])
    n.add_argument('--json')
    n.add_argument('--show', action='store_true')
    lv = sub.add_parser('levers')
    lv.add_argument('unit')
    lv.add_argument('addr')
    lv.add_argument('--trace', required=True)
    lv.add_argument('--corpus', required=True)
    lv.add_argument('--out', required=True)
    lv.add_argument('--src', help='the source the trace was made from (default: the unit)')
    lv.add_argument('--vread', help='a global for the volatile-read diagnostic (+1 pick)')
    lv.add_argument('--pairs', type=int, default=12, help='constructs per event combined across two pick events (0: none)')
    lv.add_argument('--cap', type=int, default=200, help='at most this many variants (singles first)')
    sc = sub.add_parser('screen')
    sc.add_argument('unit')
    sc.add_argument('addr')
    sc.add_argument('--out', required=True)
    sc.add_argument('--lanes', default='10-14')
    sc.add_argument('--trace', action='store_true')
    sc.add_argument('--only', default='', help='screen only these variants (v004,v031)')
    cb = sub.add_parser('combine')
    cb.add_argument('out')
    cb.add_argument('names', nargs='+', help='variant names (v004 v010 ...) from levers.json')
    gr = sub.add_parser('greedy')
    gr.add_argument('unit')
    gr.add_argument('addr')
    gr.add_argument('--out', required=True)
    gr.add_argument('--lanes', default='10-14')
    gr.add_argument('--trace', action='store_true')
    a = ap.parse_args(argv)
    dict(need=cmd_need, levers=cmd_levers, screen=cmd_screen, combine=cmd_combine, greedy=cmd_greedy)[a.cmd](a)


if __name__ == '__main__':
    main()
