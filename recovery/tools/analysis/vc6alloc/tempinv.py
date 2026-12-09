#!/usr/bin/env python3
"""tempinv.py: the register rows step2's "outside the targets" report files as `temp`, read against the trace's own
regasg temporaries, and the source lever each one needs (rg r105, BACKEND "(next) rg").

step2.outside_facts calls a listing web `temp` when binmodel classes it T (a load-and-use web). That is a listing
shape, not the compiler's class. Against the trace a T web is one of:

  regasg   the trace's regasg pass (tracecorpus `temps`, BACKEND 4 / 104) defined it: invtemps.temp_seq ties the
           web to a traced temporary. Its register is the round-robin / hint / first-fit pick, and rrinv's Viterbi
           names the pick event (shift / cand / hold / free / hintfail / ffpick / other) that gives the image's.
  piece    no traced temporary, but match_side binds it to a served piece of the same register: the global
           allocator coloured it (a CSE temporary `tmpNNN#id` or a local). Its image register is an allocator
           target the vote missed (NSP's `lea eax,[ecx+ecx*4]`: tmp26b#21, eax in ours, edx in the image) -> fed to
           `step2.py solve` as an extra target (STEP2_TPIECE, default on).
  other    neither: a value made after regasg (an edge reload, a re-split copy, a scheduler-made copy); not a
           regasg or allocator fact.

  tempinv.py census TRACE_DIR CORPUS_DIR [--only 0xA,..] [--json OUT]   per function: rows by kind, each regasg row
        with its rrinv event (the minimal explanation's event at or before that temporary) and its lever class,
        each piece row with the allocator target it implies
  tempinv.py explain TRACE_DIR CORPUS_DIR 0xADDR [--src UNIT=ALT.cpp]  the same for one function, with the source
        lines, the image instruction and the concrete source levers (below); also the allocator targets the row
        pairing misses (`piece` T webs, scheduler-shifted definitions: step2 solve takes both)
  tempinv.py levers TRACE_DIR CORPUS_DIR 0xADDR --out DIR [--lanes 35-38]   statement-order variants for `hold`
        events (holdmove: a value the image keeps in R across the pick has its last statement moved below the pick's
        statement) screened with fe (FE_SLIM=0); the trace must be of the working tree

  tempinv.py splitcopy TRACE_DIR CORPUS_DIR 0xADDR --s2 S2.pkl [--line L] [--src UNIT=ALT.cpp]   split-boundary
        copies (gt r105): a named web's reference that the allocator served as its own piece after a re-split, so the
        value reaches it by an edge copy from a sibling piece (`mov rB,rA`, draw_status 0x4B66DA). Per piece at the
        line: its siblings, the re-split that cut the parent (trigger serve, starved webs, the parent's cut markers
        between the pieces) and the piece's own pick (avail / score / own / neighbours), with the two flips: the
        piece takes the sibling's register, or the cut between them goes. Flip B is replayed on the traced partition
        (passmodel.region_rule / region_markers): the boundary block's successor regions in predecessor-edge order,
        and with `--free B=REG,..` the same partition with REG not held at block B (what a source change must free)

Lever classes (what a source change must do to the state regasg reads at the pick, BACKEND 104):
  count  shift+1 / shift+2: one more / one fewer round-robin pick between two temporaries. Levers: name a value of
         the window in a local (-1 pick), write a named local's value in place (+1), table_text/label_get forms,
         inline forwarder of a call (rrinv levers: nameplain / namesub / wrap / dename / atcall)
  class  cand: the temporary is a candidate of the global allocator in the image (no pick): name it (a local that
         is read twice, or an inline parameter), or make the expression a CSE (read the same field twice)
  held   hold R / free R: the image's free set differs at the pick: a candidate live across the definition holds R
         in the image (hold) or does not hold it (free). This is an ALLOCATOR fact: the piece that holds R is named
         (ours) and becomes a step2 target (piece -> R / piece -> not R). Statement order (move a load past a
         store) changes which values are live there.
  hint   hintfail / other: the hint source (a copy from a register, a lea base) is held in the image or the value
         copies from another register: copy direction / operand order.
Screens only: nothing here edits src/ or banks claims."""
import sys, os, re, json, argparse, collections
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)))
sys.path.insert(0, os.path.dirname(H))
sys.path.insert(0, H)

SCR = ('eax', 'ecx', 'edx')
LEVER = {'shift+1': 'count', 'shift+2': 'count', 'cand': 'class', 'hold': 'held', 'free': 'held',
         'hintfail': 'hint', 'other': 'hint', 'ffpick': 'count'}


def web_rows(f, Xo):
    """per listing web of ours: {image register: rows} where a paired row of the same shape names another register at
    the web's operand position (step2.outside_facts' rule)"""
    import inverse
    pair = {c[0]: o[1] for fl, o, c in f['rows'] if o is not None and c is not None}
    out = {}
    for w in Xo['webs']:
        rv = collections.Counter()
        for j in w['refs']:
            ot = Xo['code'].ins[j][1]
            it = pair.get(Xo['code'].ins[j][0])
            if it is None or it == ot or inverse._shape(it) != inverse._shape(ot):
                continue
            to = [inverse.R32.get(x, x) for x in inverse._REGRX.findall(ot)]
            ti = [inverse.R32.get(x, x) for x in inverse._REGRX.findall(it)]
            if len(to) != len(ti):
                continue
            for x, y in zip(to, ti):
                if x == w['reg'] and y != x:
                    rv[y] += 1
        if rv:
            out[w['k']] = rv
    return out


def classify(f, tr, seq, Xo):
    """T webs with differing rows -> [dict(kind, k, reg, img, rows, line, seq=index|None, piece=served index|None)]"""
    import truth
    m, _ = truth.match_side(Xo, tr)
    S = tr['served']
    bysk = {x['w']['k']: i for i, x in enumerate(seq or ()) if x.get('w') is not None}
    off = tr.get('_lineoff') or 0
    rows = web_rows(f, Xo)
    out = []
    for w in Xo['webs']:
        if w['cls'] != 'T' or w['k'] not in rows:
            continue
        rv = rows[w['k']]
        img = rv.most_common(1)[0][0]
        ln = Xo['code'].lines.get(w['first'])
        d = dict(k=w['k'], reg=w['reg'], img=img, rows=sum(rv.values()), line=ln, text=Xo['texts'][w['first']][:44],
                 seq=None, piece=None)
        if w['k'] in bysk:
            d.update(kind='regasg', seq=bysk[w['k']])
        elif m.get(w['k']) is not None and S[m[w['k']]]['reg'] == w['reg'] and \
                ln is not None and any(l + off == ln for l, _ in S[m[w['k']]]['lines']):
            d.update(kind='piece', piece=m[w['k']], label=S[m[w['k']]]['label'])
        else:
            d.update(kind='other', piece=m.get(w['k']))
        out.append(d)
    return out


def event_for(sol, i):
    """the event of one explanation that explains temporary i: the event at i, else the nearest shift whose window
    covers i (a pointer shift explains every later temporary until the next event)"""
    best = None
    for e in sol['events']:
        if e['at'] == i:
            return e
        if e['kind'].startswith('shift') and e['lo'] <= i and (best is None or e['lo'] > best['lo']):
            best = e
    return best


def src_at(rev, unit):
    import subprocess, fe
    r = subprocess.run(['git', '-C', fe.R, 'show', '%s:%s' % (rev, unit)], capture_output=True)
    return r.stdout.decode('latin-1').split('\n') if r.returncode == 0 else None


def trace_rev(trace):
    """the tree stamp of a fidelity.py trace directory (DIR/tc -> DIR/meta.json head)"""
    for d in (trace, os.path.dirname(os.path.abspath(trace))):
        p = os.path.join(d, 'meta.json')
        if os.path.exists(p):
            return json.load(open(p)).get('head')
    return None


def analyse(trace, corpus, addr, srcs=(), quiet=True, rev=None):
    import rrinv
    unit, f, tr, seq, off, Xo, src = rrinv.load(trace, corpus, addr, srcs)
    rev = rev or (None if srcs else trace_rev(trace))
    if rev:
        src = src_at(rev, unit) or src   # the corpus' lines are the traced tree's
    if Xo is None:
        return None
    rows = classify(f, tr, seq, Xo)
    need = None
    if seq and any(r['kind'] == 'regasg' for r in rows):
        import io, contextlib
        with contextlib.redirect_stdout(io.StringIO()):
            need = rrinv.need(seq, src, f=f, Xo=Xo)
    for r in rows:
        if r['kind'] != 'regasg':
            continue
        x = seq[r['seq']]
        r.update(path=x['path'], ptr=x['t']['ptr'], tied=x['img'],
                 tries=' '.join('%s:%s:%s' % z for z in x['t'].get('tries', [])))
        evs = []
        if need and need.get('solutions'):
            for s in need['solutions']:
                e = event_for(s, r['seq'])
                if e is not None:
                    evs.append((e['kind'], e.get('detail'), e['lo'], e['hi']))
        r['events'] = sorted(set(evs))
        r['lever'] = sorted({LEVER.get(k, k) for k, *_ in r['events']}) or (
            ['untied'] if x['img'] is None else ['none'])
        r['holders'] = [h for h in x.get('holders', ()) if h[0] in (SCR + (r['img'],))]
    return dict(unit=unit, sym=f['sym'], addr=addr, diff=f['diff'], rows=rows, need=need, seq=seq, src=src, off=off,
                tr=tr, f=f, Xo=Xo)


def piece_targets(res):
    """allocator targets implied by `piece` rows: {served index: image register} (majority of rows per piece)"""
    v = collections.defaultdict(collections.Counter)
    for r in res['rows']:
        if r['kind'] == 'piece':
            v[r['piece']][r['img']] += r['rows']
    return {i: c.most_common(1)[0][0] for i, c in v.items() if len(c) == 1 or c.most_common(2)[0][1] > c.most_common(2)[1][1]}


_DST = re.compile(r'^(\w+) (e[abcd]x|e[sd]i|ebp)(,|$)')


def shifted_targets(f, tr, Xo, window=6):
    """allocator targets the row pairing cannot see because the scheduler moved the definition (on_status' frame.left:
    ours `lea eax, [ecx + 0x4b]` paired with a store, the image's `lea edx, [ecx + 0x4b]` two rows on): for each
    candidate web (cls V) bound to a served piece whose defining row differs, the image instructions within `window`
    fe rows of it that equal our definition with the destination register masked; a unique one names the image's
    register. -> {served index: (image register, our text, image text)}; pieces with conflicting defs are dropped"""
    import truth
    m, _ = truth.match_side(Xo, tr)
    S = tr['served']
    rows = f['rows']
    at = {c[0]: n for n, (fl, o, c) in enumerate(rows) if c is not None}
    used = {o[0] for fl, o, c in rows if fl == '  ' and o is not None}
    votes = collections.defaultdict(collections.Counter)
    why = {}
    for w in Xo['webs']:
        i = m.get(w['k'])
        if w['cls'] != 'V' or i is None or not S[i]['reg']:
            continue
        for j in w['defs']:
            n = at.get(Xo['code'].ins[j][0])
            if n is None or rows[n][0] == '  ':
                continue
            ot = Xo['texts'][j]
            mo = _DST.match(ot)
            if not mo or mo.group(2) != w['reg']:
                continue
            key = _DST.sub(lambda q: q.group(1) + ' R' + q.group(3), ot)
            hits = []
            for k in range(max(0, n - window), min(len(rows), n + window + 1)):
                o = rows[k][1]
                if o is None or o[0] in used:
                    continue
                mi = _DST.match(o[1])
                if mi and _DST.sub(lambda q: q.group(1) + ' R' + q.group(3), o[1]) == key:
                    hits.append(mi.group(2))
            if len(set(hits)) == 1 and hits[0] != w['reg']:
                votes[i][hits[0]] += 1
                why[i] = (ot[:40], key)
    return {i: (c.most_common(1)[0][0],) + why[i] for i, c in votes.items() if len(c) == 1}


def image_regs(f, Xo):
    """our web k -> the image's register for it (truthleads web match; else the web's own register when every row
    it touches is an equal fe row)"""
    import binmodel, truthleads
    Xi = binmodel.extract(f, 'image')
    if Xi is None:
        return {}
    o2i = truthleads.match_webs(Xo, Xi, f['rows'])
    eq = {c[0] for fl, o, c in f['rows'] if fl == '  ' and c is not None and o is not None}
    out = {}
    for w in Xo['webs']:
        if w['k'] in o2i:
            out[w['k']] = Xi['webs'][o2i[w['k']]]['reg']
        elif all(Xo['code'].ins[j][0] in eq for j in w['refs']):
            out[w['k']] = w['reg']
    return out


def hold_holders(res, back=8):
    """statement-order levers for `hold` events (rg r105, on_status L5516): the image keeps R busy at the pick and
    ours has R free. A value that is in R in the image and whose last reference of ours falls in the `back` source
    lines before the pick's line is one the image keeps live across the pick: the statement of that last reference
    belongs after the pick's statement. -> [(regasg row, R, web, last line)]"""
    import rrinv, truth
    seq, Xo = res['seq'], res['Xo']
    ir = image_regs(res['f'], Xo)
    code = Xo['code']
    # IL lines, not listing lines: the /FAsc listing gives a scheduled run of statements one line (on_status
    # L5515-5518 all read 5518). A candidate web takes its served piece's tuple lines, a temporary its traced line.
    il_lines = _il_fn(res)
    out = []
    for r in res['rows']:
        if r['kind'] != 'regasg' or not any(e[0] == 'hold' for e in r['events']):
            continue
        x = seq[r['seq']]
        lp = r['line']
        need = [R for R in SCR if R not in rrinv.blocked_of(seq, x)]
        for w in Xo['webs']:
            R = ir.get(w['k'])
            if R not in need:
                continue
            ls = il_lines(w)
            if not ls or lp is None or not (min(ls) <= lp and lp - back <= max(ls) < lp):
                continue
            out.append((r, R, w, max(ls)))
    return out


def stmt_end(L, i):
    """index of the line that ends the statement starting at line index i (balanced parentheses, a `;`)"""
    depth = 0
    for k in range(i, min(len(L), i + 12)):
        t = re.sub(r'//.*', '', L[k])
        depth += t.count('(') - t.count(')')
        if depth <= 0 and t.rstrip().endswith(';'):
            return k
    return None


_KW = {'if', 'while', 'for', 'switch', 'return', 'sizeof', 'else', 'int', 'char', 'const', 'unsigned', 'this'}


def _names(t):
    return set(re.findall(r'[A-Za-z_]\w*', re.sub(r'//.*', '', t))) - _KW


def _lhs(t):
    """the written lvalue path (`frame.bottom`, `Vehs[i].x`, `odds`), spaces removed; an index's names stay apart"""
    import rrinv
    m = rrinv.SIMPLE.match(t)
    if not m:
        return set()
    lv = re.sub(r'\s+', '', m.group(2))
    lv = re.sub(r'^(?:(?:const|unsigned|signed|int|char|short|long|BOOL|LPSTR|uint\w*|int\w*)\b\**)+', '', lv)
    return {re.sub(r'\[[^\]]*\]', '[]', lv)}


def _mentions(path, text):
    """does text name the lvalue path (`frame.bottom` against `frame.top + 20`: no; against `frame.bottom`: yes)"""
    raw = re.sub(r'\s+', '', re.sub(r'//.*', '', text))
    t = re.sub(r'\[[^\]]*\]', '[]', raw)
    rx = r'(?<![\w.>])' + re.escape(path) + r'(?![\w])'
    # the collapsed form matches an indexed path; the raw form keeps index reads visible (`plan[faction_bit]`)
    return re.search(rx, t) is not None or ('[]' not in path and re.search(rx, raw) is not None)


def stmt_start(L, i):
    """index of the first line of the statement that line index i belongs to"""
    k = i
    while k > 0:
        t = re.sub(r'//.*', '', L[k - 1]).rstrip()
        if not t or t.endswith((';', '{', '}', ':')) or t.lstrip().startswith('#'):
            break
        k -= 1
    return k


def move_stmt(src, i, dst):
    """move the single-line simple statement at index i so that it sits before line index dst (dst > i: after the
    lines i+1 .. dst-1; dst < i: before line dst). Same block only, and a loose textual dependency check: the moved
    statement's written names must not appear in the crossed lines, nor the crossed lines' written names in it.
    -> (variant lines, crossed calls) | None"""
    import rrinv
    if not rrinv.SIMPLE.match(src[i]) or dst == i or dst == i + 1:
        return None
    lo, hi = (i + 1, dst) if dst > i else (dst, i)
    crossed = src[lo:hi]
    if not crossed or any(re.search(r'[{}]|\b(continue|break|return|goto)\b', re.sub(r'//.*', '', t)) or re.match(r'\s*(case\b|default\s*:|\w+\s*:\s*$)', t)
                          for t in crossed):
        return None
    me_w = _lhs(src[i])
    cw = set().union(*[_lhs(t) for t in crossed])
    if any(_mentions(pth, t) for pth in me_w for t in crossed) or any(_mentions(pth, src[i]) for pth in cw):
        return None
    calls = sorted({c for t in crossed for c in re.findall(r'([A-Za-z_]\w*)\s*\(', re.sub(r'//.*', '', t)) if c not in _KW})
    out = list(src)
    line = out.pop(i)
    out.insert(dst - 1 if dst > i else dst, line)
    return out, calls


def _il_fn(res):
    import truth
    Xo, seq = res['Xo'], res['seq']
    code = Xo['code']
    m, _ = truth.match_side(Xo, res['tr'])
    S = res['tr']['served']
    off = res['tr'].get('_lineoff') or 0
    tl = {x['w']['k']: [x['line']] for x in seq if x.get('w') is not None}

    def il_lines(w):
        if w['k'] in tl:
            return tl[w['k']]
        i = m.get(w['k'])
        if i is not None and S[i]['reg'] == w['reg']:
            return [l + off for l, _ in S[i]['lines'] if l < 60000]
        return [code.lines[j] for j in w['refs'] if j in code.lines]
    return il_lines


def gen_holdmoves(src, res, back=8):
    """statement moves per regasg event of the function (rg r105-r106):
      hold   the image keeps R busy at the pick, ours has R free: a statement between the R-holder's last reference
             and the pick moves below the pick's statement (the image's IL runs it later)
      free   the image has R free, a web of ours holds R across the pick: its last-reference statement (after the
             pick) moves above the pick's statement, or its first statement (before) moves below it
      count  shift+1 / shift+2 (the image has one more / one fewer round-robin pick before the temporary): a simple
             statement with c round-robin picks, c = need (mod 3), crosses the temporary's statement: from after it
             to before it adds c picks, from before it (inside the event window) to after it removes c
    -> (label, variant lines)"""
    import rrinv
    seq, Xo = res['seq'], res['Xo']
    il_lines = _il_fn(res)
    rrat = collections.Counter(x['line'] for x in seq if x['path'] == 'rr' and x['line'] < 60000)
    seen = set()

    def emit(kind, i, dst, why):
        if (i, dst) in seen or not (0 <= i < len(src)) or not (0 <= dst <= len(src)):
            return None
        mv = move_stmt(src, i, dst)
        if mv is None:
            return None
        seen.add((i, dst))
        out, calls = mv
        return ('%s L%d -> %s L%d (%s)%s `%s`' % (kind, i + 1, 'after' if dst > i else 'before', dst if dst > i else dst + 1, why,
                (' CROSSES %s: check it does not touch the moved statement' % ','.join(calls[:3])) if calls else '',
                src[i].strip()[:50]), out)

    for r, R, w, ll in hold_holders(res, back):
        p = stmt_start(src, r['line'] - 1)
        pe = stmt_end(src, r['line'] - 1)
        if pe is None:
            continue
        for i in range(ll - 1, p):
            v = emit('holdmove', i, pe + 1, 'keeps %s live across #%d L%d' % (R, r['seq'], r['line']))
            if v: yield v
    for r in res['rows']:
        if r['kind'] != 'regasg':
            continue
        x = seq[r['seq']]
        lp = r['line']
        p, pe = stmt_start(src, lp - 1), stmt_end(src, lp - 1)
        if pe is None:
            continue
        for k, dt, lo, hi in r['events']:
            if k == 'free' and dt:
                for w in Xo['webs']:
                    if w['reg'] != dt:
                        continue
                    ls = [l for l in il_lines(w) if l is not None]
                    if not ls or not (min(ls) <= lp <= max(ls)):
                        continue
                    why = 'frees %s at #%d L%d' % (dt, r['seq'], lp)
                    last = max(ls) - 1
                    if pe < last <= pe + back:
                        v = emit('freemove', last, p, why)
                        if v: yield v
                    first = min(ls) - 1
                    if p - back <= first < p:
                        v = emit('freemove', first, pe + 1, why)
                        if v: yield v
            elif k.startswith('shift'):
                need = 1 if k == 'shift+1' else 2   # picks to add, mod 3
                a0 = seq[lo - 1]['line'] if lo > 0 else lp - back
                # after -> before: adds c picks before the temporary
                for i in range(pe + 1, min(len(src), pe + 1 + back)):
                    c = rrat.get(i + 1, 0)
                    if c and c % 3 == need:
                        v = emit('countmove+%d' % c, i, p, 'one more pick before #%d L%d' % (r['seq'], lp))
                        if v: yield v
                # inside the window, before -> after: removes c picks
                for i in range(max(0, min(a0, lp) - 1), p):
                    c = rrat.get(i + 1, 0)
                    if c and (-c) % 3 == need:
                        v = emit('countmove-%d' % c, i, pe + 1, 'one pick fewer before #%d L%d' % (r['seq'], lp))
                        if v: yield v


def srcline(src, ln):
    return src[ln - 1].strip()[:80] if src and ln and 0 < ln <= len(src) else ''


def report(res, verbose=True):
    L = []
    c = collections.Counter()
    for r in res['rows']:
        c[r['kind']] += r['rows']
    L.append('%08X %s %s fe %s: T-web register rows %s' % (res['addr'], res['unit'], res['sym'][:50], res['diff'],
             ', '.join('%s %d' % x for x in c.most_common()) or 'none'))
    S = res['tr']['served']
    for r in sorted(res['rows'], key=lambda r: (r['kind'], r['line'] or 0)):
        if r['kind'] == 'regasg':
            x = res['seq'][r['seq']]
            L.append('  regasg #%-4d L%-5s ours %s -> image %s x%d  %s ptr %s tries %s  `%s`' % (
                r['seq'], r['line'], r['reg'], r['img'], r['rows'], r['path'], r['ptr'], r['tries'], r['text']))
            for k, dt, lo, hi in r['events'][:4]:
                L.append('         event %-8s %-4s window #%d..#%d -> lever %s' % (k, dt or '', lo, hi, LEVER.get(k, k)))
            if not r['events']:
                L.append('         no rrinv event (%s): the pick itself is the same; the row is downstream (scheduler / '
                         'a re-read of a held value)' % ('untied' if x['img'] is None else 'tied, replays to %s' % x['img']))
            hs = [h for h in r['holders'] if h[0] in (r['img'],)]
            if hs:
                L.append('         ours holds image %s across it: %s' % (r['img'], '; '.join('L%s `%s` %s' % h[1:] for h in hs[:3])))
        elif r['kind'] == 'piece':
            s = S[r['piece']]
            L.append('  piece  %-22s L%-5s ours %s -> image %s x%d  (served %s, prio %s, avail %s)  `%s`' % (
                r['label'], r['line'], r['reg'], r['img'], r['rows'], s['kind'], s['prio'], ','.join(s['avail']), r['text']))
        else:
            L.append('  other  L%-5s ours %s -> image %s x%d  `%s`' % (r['line'], r['reg'], r['img'], r['rows'], r['text']))
        if verbose and res['src']:
            L.append('         | %s' % srcline(res['src'], r['line']))
    return '\n'.join(L)


def cmd_census(a):
    import truth
    want = {int(x, 16) for x in a.only.split(',')} if a.only else None
    addrs = [ad for unit, ad, g in truth.corpus_iter(a.corpus, False) if want is None or ad in want]
    T = collections.Counter()
    LV = collections.Counter()
    js = []
    for ad in addrs:
        try:
            res = analyse(a.trace, a.corpus, ad)
        except SystemExit as e:
            print('%08X skipped: %s' % (ad, e))
            continue
        if res is None:
            continue
        print(report(res, verbose=a.verbose))
        for r in res['rows']:
            T[r['kind']] += r['rows']
            if r['kind'] == 'regasg':
                for lv in r['lever']:
                    LV[lv] += r['rows']
        pt = piece_targets(res)
        for i, R in pt.items():
            print('  => allocator target %s: %s -> %s' % (res['tr']['served'][i]['label'], res['tr']['served'][i]['reg'], R))
        js.append(dict(addr='0x%08X' % ad, sym=res['sym'], diff=res['diff'],
                       rows=[{k: v for k, v in r.items() if k not in ('holders',)} for r in res['rows']],
                       targets={res['tr']['served'][i]['label']: R for i, R in pt.items()}))
    print('TOTAL T-web rows by kind: %s' % ', '.join('%s %d' % x for x in T.most_common()))
    print('regasg rows by lever class (an explanation may offer several): %s' % ', '.join('%s %d' % x for x in LV.most_common()))
    if a.json:
        json.dump(js, open(a.json, 'w'), indent=1, default=str)


def cmd_explain(a):
    res = analyse(a.trace, a.corpus, int(a.addr, 16), a.src)
    if res is None:
        sys.exit('no listing')
    print(report(res))
    for i, R in piece_targets(res).items():
        s = res['tr']['served'][i]
        print('  => allocator target %s: %s -> %s (step2 solve takes it as an extra target)' % (s['label'], s['reg'], R))
    for i, (R, ot, key) in sorted(shifted_targets(res['f'], res['tr'], res['Xo']).items()):
        s = res['tr']['served'][i]
        print('  => shifted-def target %s: %s -> %s (`%s`: the image has `%s` with %s near it)' % (s['label'], s['reg'], R, ot, key, R))
    if res['need'] is not None:
        print(res['need']['text'])


_RX = re.compile(r'\b(e?[abcd][xlh]|e[sd]i|ebp|[sd]il?)\b')


def fe_detail(unit, addr, path, lane):
    """-> (fe rows, register-only rows: differing rows paired with an instruction equal to ours once register names are
    masked). A register fix that costs schedule rows shows as fewer register rows and more total rows"""
    import subprocess, rrinv
    r = subprocess.run(['uv', 'run', 'python', rrinv.FE, unit, '0x%08X' % addr, '--src', path], capture_output=True, text=True,
                       env=dict(os.environ, FE_PFX_BASE=str(lane), FE_SLIM='0'), cwd=rrinv.R)
    m = re.search(r'exact=(\w+) diff=(\d+)', r.stdout)
    if not m:
        return None, None
    rr = 0
    for ln in r.stdout.split('\n'):
        if not ln.startswith('!!') or '|' not in ln:
            continue
        a, b = ln[2:].split('|', 1)
        a = re.sub(r'^\s*[0-9a-f]+\s', '', a.strip() + ' ').strip()
        b = re.sub(r'^\s*[0-9a-f]+\s', '', b.strip() + ' ').strip()
        if a and b and a != b and _RX.sub('R', a) == _RX.sub('R', b):
            rr += 1
    return int(m.group(2)), rr


def cmd_levers(a):
    """write holdmove variants (DIR/vNNN.cpp + DIR/levers.json) and screen them with fe (lanes)"""
    import rrinv
    addr = int(a.addr, 16)
    res = analyse(a.trace, a.corpus, addr)
    if res is None:
        sys.exit('no listing')
    import fe
    cur = open(fe.R + '/' + res['unit'], encoding='latin-1').read().split('\n')
    if res['src'] != cur:
        sys.exit('tempinv levers: the trace is not of the working tree (%s differs); retrace first' % res['unit'])
    os.makedirs(a.out, exist_ok=True)
    J = []
    for n, (label, out) in enumerate(gen_holdmoves(cur, res)):
        pth = os.path.join(a.out, 'v%03d.cpp' % n)
        open(pth, 'w', encoding='latin-1').write('\n'.join(out))
        J.append(dict(v='v%03d' % n, label=label, path=pth))
    base = fe_detail(res['unit'], addr, fe.R + '/' + res['unit'], a.lanes[0])
    from concurrent.futures import ThreadPoolExecutor
    lanes = list(range(a.lanes[0], a.lanes[1] + 1))
    with ThreadPoolExecutor(len(lanes)) as ex:
        rows = list(ex.map(lambda q: fe_detail(res['unit'], addr, q[1]['path'], lanes[q[0] % len(lanes)]), enumerate(J)))
    for v, (n, rr) in zip(J, rows):
        v['rows'], v['regrows'] = n, rr
    json.dump(dict(unit=res['unit'], addr=addr, base=base, variants=J), open(os.path.join(a.out, 'levers.json'), 'w'), indent=1)
    print('%08X %s base rows %s (register-only %s), %d move variants' % (addr, res['sym'][:50], base[0], base[1], len(J)))
    for v in sorted(J, key=lambda v: (v['rows'] is None, v['rows'] or 0)):
        print('  %s rows %-5s reg-only %-4s %s' % (v['v'], v['rows'], v['regrows'], v['label']))


def _base(lb):
    return lb.split('#', 1)[0]


def split_pieces(tr, s2, off, line=None):
    """served pieces of named webs that follow a sibling piece of the same web key in block order, with no block
    between them (the receiving side of a split boundary); -> [dict] (see cmd_splitcopy). Block numbers are the
    serving pass' own; a starved parent is not a served label, so the re-split is found by the web's name."""
    S = tr['served']
    flat = [t for sv in s2['col'][1] for t in sv]
    out = []
    for i, p in enumerate(S):
        if p['kind'] not in ('var', 'param', 'local') or not p['reg'] or not p['mblocks']:
            continue
        if line is not None and not any(l + off == line for l, _ in p['lines']):
            continue
        lo = min(b for b in p['mblocks'] if b != 65535)
        sib = [(j, q) for j, q in enumerate(S) if j != i and q['key'] == p['key'] and _base(q['label']) == _base(p['label'])
               and q['reg'] and q['reg'] != p['reg'] and q['mblocks'] and lo - 1 in q['mblocks']]
        if not sib:
            continue
        j, q = max(sib, key=lambda jq: jq[1]['npass'])
        batch = None
        for k, names in s2['batches']:
            if k >= i:
                break
            par = [n for n in names if _base(n) == _base(p['label'])]
            if par:
                batch = (k, par)
        d = dict(i=i, piece=p, j=j, sib=q, batch=batch, cuts=[])
        if batch:
            k, par = batch
            t = flat[k] if k < len(flat) else {}
            d['trigger'] = (S[k]['label'], S[k]['reg'], t.get('starved'))
            cuts = t.get('cuts')
            if isinstance(cuts, str):
                cuts = [(a, int(b), c) for a, b, c in re.findall(r"\('([^']+)', (\d+), '([^']+)'\)", cuts)]
            d['cuts'] = sorted({(n, b, c) for n, b, c in (cuts or ()) if n in par and lo - 1 <= b <= lo})
        out.append(d)
    return out


def partition_whatif(s2, k, boundary, free=()):
    """flip B of a split boundary: the region partition of the re-split after serve k, replayed from its traced
    events with passmodel's rule (optionally with registers freed at blocks: free = [(block, reg)]). -> (markers at
    the boundary block, {block: region}, the boundary block's successors with their predecessor lists)"""
    import passmodel
    flat = [t for sv in s2['col'][1] for t in sv]
    parts = flat[k].get('parts') or []
    if not parts or isinstance(parts, str):
        return None
    num = {}; steps = []
    for e in parts[0]['ev']:
        if e[0] == 'f':
            num[e[4]] = e[1]
            steps.append(dict(b=e[4], num=e[1], held=set(e[2]), preds=e[5]))
    for st in steps:
        for b, r in free:
            if st['num'] == b:
                st['held'].discard(r)
    out = passmodel.region_rule(steps, set(passmodel.REG6) if hasattr(passmodel, 'REG6') else
                                {'eax', 'ecx', 'edx', 'ebx', 'esi', 'edi'}, lambda st: st['held'], {})
    reg = {st['b']: (d[1] if d else None) for st, d in out}
    preds = {st['b']: st['preds'] for st in steps}
    mk = passmodel.region_markers(reg, preds)
    R = {num[b]: r for b, r in reg.items()}
    at = sorted((kind, num.get(b)) for kind, b in mk if num.get(b) == boundary)
    succ = [(num[b], [num.get(x, '?') for x in ps]) for b, ps in preds.items() if any(num.get(x) == boundary for x in ps)]
    return at, R, succ


def cmd_splitcopy(a):
    import pickle, rrinv
    unit, f, tr, seq, off, Xo, src = rrinv.load(a.trace, a.corpus, int(a.addr, 16), a.src)
    s2 = pickle.load(open(a.s2, 'rb'))
    if [x['label'] for x in tr['served']] != [x['name'] for x in s2['serves']]:
        print('warning: the trace and the s2 pickle serve different sequences (trace the same source)')
    off = off or 0
    rows = split_pieces(tr, s2, off, a.line)
    if not rows:
        print('no split piece of a named web%s' % ('' if a.line is None else ' at L%d' % a.line))
    for d in rows:
        p, q = d['piece'], d['sib']
        print('%s %s pass %d blocks %s: piece of web key %s; sibling %s %s pass %d blocks %s' % (
            p['label'], p['reg'], p['npass'], p['mblocks'][:8], p['key'], q['label'], q['reg'], q['npass'], q['mblocks'][:8]))
        ls = sorted({l + off for l, _ in p['lines'] if l < 60000})
        print('  lines %s%s' % (ls[:8], ('  | ' + srcline(src, ls[0]).strip()) if ls and src else ''))
        if d['batch']:
            k, par = d['batch']
            trig, R, starved = d['trigger']
            print('  cut by the re-split after serve %d (%s -> %s) of %s; starved %s' % (k, trig, R, ','.join(par), (starved or '')[:160]))
            print('  cut markers of the parent at the boundary (web, block, kind; that partition\'s numbering): %s' % (
                d['cuts'] or 'none recorded'))
        print('  pick: avail %s score %s own %s neighbours %s' % (p['avail'], p['score'], p['own'], p['nb'][:4]))
        print('  => a split-boundary copy %s <- %s at the piece boundary, not a regasg pick, an inline-parameter copy'
              ' or a CSE piece.' % (p['reg'], q['reg']))
        print('     flip A (pick): %s takes %s: %s' % (p['label'], q['reg'], 'available; it needs the lower score '
              '(its own-preference %s and no neighbour toward %s decide it)' % (p['own'] or '{}', q['reg'])
              if q['reg'] in p['avail'] else 'not available at its serve'))
        print('     flip B (cut): no marker between the pieces (the re-split keeps the reference in %s\'s run)' % q['label'])
        if d['batch']:
            bnd = min(b for b in p['mblocks'] if b != 65535) - 1
            free = [(int(x.split('=')[0]), x.split('=')[1]) for x in (a.free.split(',') if a.free else ())]
            w = partition_whatif(s2, d['batch'][0], bnd, free)
            if w:
                at, R, succ = w
                print('     partition replay%s: markers at b%d %s' % (' with %s freed' % a.free if free else '', bnd, at or 'none'))
                for b, ps in succ:
                    print('       successor b%d region %s; its predecessors in edge order %s' % (
                        b, R.get(b), ' '.join('b%s(r%s)' % (x, R.get(x)) for x in ps)))
        print('     the piece\'s pick and its siblings are also step2 targets: S2X_TGT=%d:%s' % (d['i'], q['reg']))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest='cmd', required=True)
    p = sp.add_parser('census')
    p.add_argument('trace'); p.add_argument('corpus')
    p.add_argument('--only'); p.add_argument('--json'); p.add_argument('-v', '--verbose', action='store_true')
    p.set_defaults(fn=cmd_census)
    p = sp.add_parser('explain')
    p.add_argument('trace'); p.add_argument('corpus'); p.add_argument('addr')
    p.add_argument('--src', action='append', default=[])
    p.set_defaults(fn=cmd_explain)
    p = sp.add_parser('splitcopy')
    p.add_argument('trace'); p.add_argument('corpus'); p.add_argument('addr'); p.add_argument('--s2', required=True)
    p.add_argument('--line', type=int); p.add_argument('--src', action='append', default=[])
    p.add_argument('--free', help='B=REG,..: replay the cutting partition with REG not held at block B')
    p.set_defaults(fn=cmd_splitcopy)
    p = sp.add_parser('levers')
    p.add_argument('trace'); p.add_argument('corpus'); p.add_argument('addr'); p.add_argument('--out', required=True)
    p.add_argument('--lanes', default='35-38', type=lambda t: tuple(map(int, t.split('-'))))
    p.set_defaults(fn=cmd_levers)
    a = ap.parse_args(argv)
    a.fn(a)


if __name__ == '__main__':
    main()
