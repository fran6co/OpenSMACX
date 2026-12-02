#!/usr/bin/env python3
"""reginverse.py: the register analogue of slotmodel.py's inverse. For one function it finds the FIRST
colouring decision (in serving order) whose register differs from the image's, and the smallest change of the
priority terms (BACKEND 3.2 weights, 16 passes, 21 tie key) that would flip it, as source facts.

    uv run python reginverse.py UNIT 0xADDR [--src ALT.cpp] [--scratch S] [--lane N] [--min-votes 2] [--all] [--json OUT]

S is a vc6trace scratch directory (build.sh; default the w3 scratch); the lane comes from --lane or
VC6TRACE_LANE. Steps:

  (a) image register per piece: vc6trace logs every reference of every candidate with its tuple (refs/refd
      hooks); the emission walk maps a tuple to our final offset, fe's alignment maps that to the image row.
      Where the two rows have the same shape (registers masked), the image register at the operand where ours
      has the piece's register is one vote. A piece's image register is the majority of its votes.
  (b) the serving order with priority, benefit, key, the registers available and the holders of the others
      (vc6trace's report), plus each piece's per-block weight terms (block multiplier A = n_b x loop factor;
      a referenced block adds A * sum of weights, a live-through block subtracts A).
  (c) the first served piece whose image register (by votes) differs from ours. If the image's register was
      held, the holder served before it is named with the margin (priority difference, +1 when the key
      tie-break goes the holder's way); the flip is either the piece gaining that margin or the holder losing
      it, expressed per block with its source lines: one more use in block b (weight 2) adds 2*A_b; dropping a
      live-through block b from the range saves A_b. If the image's register was free, the choice was the
      register score (preferences, neighbours): that is printed instead.

No replay of the colouring (the margins are exact for the first decision only; later decisions can move).
Exact functions report `exact`; pieces without enough votes are skipped (--min-votes)."""
import sys, os, re, json, argparse, collections, types, math
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../../..'))
sys.path.insert(0, os.path.join(HERE, '../vc6trace')); sys.path.insert(0, os.path.join(ROOT, 'recovery/tools'))
import vc6trace as T  # noqa: E402

SCRATCH = '/tmp/claude-1000/-home-fran6co-code-OpenSMACX/be235c8c-71b6-49f3-abea-875f51ac16da/scratchpad/w3/l22'
REGS32 = {'eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp'}


def full(r): return T.FULL.get(r, r)


def shape(t): return T.REGRE.sub('R', t)


def trace(unit, addr, src, scratch):
    a = types.SimpleNamespace(file=None, unit=unit, func=addr, refs=False, sp3=False, flags='', src=src)
    work = scratch + '/trace'; os.makedirs(work, exist_ok=True)
    tag = 'ri_' + os.path.basename(unit).split('.')[0] + '_' + re.sub(r'\W', '', addr)[:24]
    text, stream, log = T.run_trace(a, scratch, work, src, tag, [])
    return a, work, tag, text, log


def weights(text):
    """label -> list of (pass, block, ptr, A, kind, value) from the weight-pass section of the report"""
    out = collections.defaultdict(list); npass = 0; blk = None
    for l in text.splitlines():
        m = re.match(r'== register class \d+: weight pass (\d+)', l.strip())
        if m: npass = int(m.group(1)); continue
        m = re.match(r' block (\d+) \(([0-9a-f]+)\) depth (\d+): n_b=(\d+) x factor (\d+)', l)
        if m: blk = (int(m.group(1)), m.group(2), int(m.group(3)), int(m.group(4)) * int(m.group(5))); continue
        m = re.match(r'    \+ (\S+)\s+priority (-?\d+) \+ (-?\d+)\*(-?\d+) = (-?\d+)( \(live in\))?', l)
        if m and blk: out[m.group(1)].append((npass, blk[0], blk[1], int(m.group(3)), 'ref', int(m.group(3)) * int(m.group(4)))); continue
        m = re.match(r'    - (\S+)\s+priority (-?\d+) - (-?\d+) = (-?\d+)', l)
        if m and blk: out[m.group(1)].append((npass, blk[0], blk[1], int(m.group(3)), 'thru', -int(m.group(3))))
    return out


def refs_and_blocks(log):
    """candidate ptr -> set of tuples it references; block ptr -> tuples referenced in it (any candidate)"""
    ev = T.parse(log); by = collections.defaultdict(set); blk = collections.defaultdict(set); pend = []
    for name, v in ev:
        if name in ('refd', 'refs'):
            c = T.Cand(v[3:]); by[c.ptr].add(v[1]); pend.append(v[1])
        elif name == 'blk':
            if v[0] is not None: blk['%x' % v[0]].update(pend)
            pend = []
    return by, blk


ALLREGS = ['eax', 'ecx', 'edx', 'esi', 'edi', 'ebx', 'ebp']


def scores_of(s_):
    import struct
    sc = s_.get('score')
    b = bytes.fromhex(sc.replace(' ', '')) if isinstance(sc, str) else b''
    vals = struct.unpack('<%di' % (len(b) // 4), b) if b else ()
    return {T.REGS[r]: vals[r] for r in T.ORDER if r < len(vals)}


def holders_of(s_):
    """register -> names of pieces that held it over this piece's range (statement and block level)"""
    h = collections.defaultdict(set)
    for r, ns in s_.get('sconf', {}).items(): h[r].update(ns)
    for part in (s_.get('blocked') or '').split('; '):
        if ':' not in part: continue
        r, rest = part.split(':', 1)
        h[r.strip()].update(re.findall(r'(\S+) \(blocks', rest))
    return h


def replay(served, npass, deltas):
    """re-serve one weight pass with priorities changed by deltas {name: +n}: order by (priority, key), each piece
    takes the available register with the lowest recorded score (tie: eax ecx edx esi edi ebx ebp), where
    available = the registers it had, plus those whose recorded holders are not (yet) holding them in the replay,
    minus those held by an overlapping piece already given them in the replay. Registers that were unavailable
    without a recorded holder (calls, fixed registers) stay unavailable. Scores are the recorded ones (neighbour
    terms are not recomputed): the replay reads the immediate cascade of one pass, not the whole allocation."""
    ps = npass if isinstance(npass, (set, frozenset)) else {npass}
    P = [s_ for s_ in served if s_['npass'] in ps and s_['out'] in ALLREGS]
    ov = collections.defaultdict(set)
    for s_ in P:
        for r, ns in holders_of(s_).items():
            for n in ns: ov[s_['name']].add(n); ov[n].add(s_['name'])
    fixed = {}; inP = {s_['name'] for s_ in P}
    for s_ in P:
        # a register stays unavailable unless every recorded holder of it is a piece of the replay
        av = set(s_.get('avail', '').split()); hs = holders_of(s_)
        fixed[s_['name']] = {r for r in ALLREGS if r not in av and not (hs.get(r) and hs[r] <= inP)}
    order = sorted(P, key=lambda s_: (-(s_['c'].prio + deltas.get(s_['name'], 0)), -(s_['c'].key or 0)))
    got = {}
    for s_ in order:
        taken = {got[n] for n in ov[s_['name']] if n in got}
        av = [r for r in ALLREGS if r not in taken and r not in fixed[s_['name']]]
        if not av: got[s_['name']] = None; continue
        sc = scores_of(s_)
        got[s_['name']] = min(av, key=lambda r: (sc.get(r, 0), ALLREGS.index(r)))
    return got


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('--src')
    ap.add_argument('--scratch', default=os.environ.get('REGINV_SCRATCH', SCRATCH)); ap.add_argument('--lane')
    ap.add_argument('--min-votes', type=int, default=2); ap.add_argument('--all', action='store_true'); ap.add_argument('--json'); ap.add_argument('--replay', action='append', default=[], metavar='PIECE=+N', help='re-serve the pass of the first decision with PIECE\'s priority changed by N (repeatable)')
    a = ap.parse_args()
    os.environ['VC6TRACE_LANE'] = a.lane or os.environ.get('VC6TRACE_LANE', '22')
    os.chdir(ROOT)
    import fe
    from match_recovery.pe_coff import Coff
    ta, work, tag, text, log = trace(a.unit, a.addr, a.src, os.path.abspath(a.scratch))
    src = T.run_trace.src; sym = T.run_trace.name
    res = fe.evaluate(Coff(open('%s/%s.obj' % (work, tag), 'rb').read()), open(src, errors='replace').read(), int(a.addr, 16))
    out = {'addr': a.addr, 'unit': a.unit}
    if 'error' in res: print('fe:', res['error']); return
    out['diff'] = res['diff']
    lines = T.listing_lines('%s/%s.asm' % (work, tag), sym)
    tmap = T.report.tmap; served = T.report.served
    byoff = {}
    for k, o, c in res['rows']:
        if o and c: byoff[c[0]] = (o[1], c[1])
    by, blkt = refs_and_blocks(log)
    W = weights(text)
    # (a) votes
    verdicts = []
    for i, s in enumerate(served):
        r = s['out']
        if r not in REGS32: continue
        votes = collections.Counter(); where = []
        for t in by.get(s['c'].ptr, ()):
            w = tmap.get(t)
            if not w or w.get('off') is None or w['off'] not in byoff: continue
            it, ot = byoff[w['off']]
            if shape(it) != shape(ot): continue
            ri = [full(x) for x in T.REGRE.findall(it)]; ro = [full(x) for x in T.REGRE.findall(ot)]
            got = {ri[j] for j in range(min(len(ri), len(ro))) if ro[j] == r}
            if len(got) == 1:
                g = got.pop(); votes[g] += 1; where.append((w['off'], g))
        if not votes: continue
        img, n = votes.most_common(1)[0]
        verdicts.append(dict(i=i, s=s, ours=r, img=img, n=n, total=sum(votes.values()), votes=dict(votes), where=sorted(where)))
    out['pieces_voted'] = len(verdicts)
    dis = [v for v in verdicts if v['img'] != v['ours'] and v['n'] >= a.min_votes and v['n'] * 2 > v['total']]
    out['disagree'] = len(dis)
    print('reginverse %s %s: fe diff %d; %d served pieces with image votes, %d disagree' % (a.unit, a.addr, res['diff'], len(verdicts), len(dis)))
    if res['exact']: print('exact'); out['exact'] = True
    def row(s_): c_ = s_['c']; return '%s pass %d priority %d benefit %d refs %d key %x -> %s [avail %s]' % (s_['name'], s_['npass'], c_.prio, c_.benefit, c_.refs, c_.key or 0, s_['out'], s_.get('avail', ''))
    def blines(ptr):
        ls = sorted({lines.get(tmap[t]['off'], ('?',))[0] for t in blkt.get(ptr, ()) if t in tmap and tmap[t].get('off') is not None} - {'?'}, key=lambda x: int(x) if str(x).isdigit() else 0)
        return ','.join(map(str, ls[:6])) or '-'
    def terms(label, cap=8):
        l = [x for x in W.get(label, [])]
        if not l: return ['      (no weight terms logged)'], [], []
        last = max(x[0] for x in l); l = [x for x in l if x[0] == last]
        refs = sorted([x for x in l if x[4] == 'ref'], key=lambda x: -x[3])[:cap]; thru = sorted([x for x in l if x[4] == 'thru'], key=lambda x: -x[3])[:cap]
        o = ['      weight pass %d: referenced blocks (A, value, lines): %s' % (last, '; '.join('b%d A%d %+d L%s' % (x[1], x[3], x[5], blines(x[2])) for x in refs) or '-'),
             '      live-through blocks (A, lines): %s' % ('; '.join('b%d A%d L%s' % (x[1], x[3], blines(x[2])) for x in thru) or '-')]
        return o, refs, thru
    if a.all:
        for v in verdicts:
            print('  %s %-30s ours %-4s image %-4s votes %s' % ('!!' if v in dis else '  ', v['s']['name'], v['ours'], v['img'], v['votes']))
    # the first row whose registers differ (shape equal): whose is it?
    cands_at = collections.defaultdict(list)
    for s_ in served:
        for t in by.get(s_['c'].ptr, ()):
            w = tmap.get(t)
            if w and w.get('off') is not None: cands_at[w['off']].append(s_)
    temp_at = {t['off']: t for t in getattr(T.report, 'temps', []) if t.get('off') is not None}
    for k, o, c in res['rows']:
        if not (o and c) or k != '!!' or shape(o[1]) != shape(c[1]): continue
        ri = [full(x) for x in T.REGRE.findall(o[1])]; ro = [full(x) for x in T.REGRE.findall(c[1])]
        bad = sorted({ro[j] for j in range(min(len(ri), len(ro))) if ri[j] != ro[j]})
        own = [s_ for s_ in cands_at.get(c[0], []) if s_['out'] in bad]
        who = ', '.join('%s (%s)' % (s_['name'], s_['out']) for s_ in own) or ('regasg temporary t%x (%s)' % (temp_at[c[0]]['id'] or 0, temp_at[c[0]]['path']) if c[0] in temp_at else 'no candidate reference here (a temporary or an operand of a multi-instruction tuple)')
        print('first register row: %x L%s image "%s" | ours "%s" -> %s' % (c[0], lines.get(c[0], ('?',))[0], o[1], c[1], who))
        out['first_row'] = dict(off=c[0], img=o[1], ours=c[1], who=who, candidate=bool(own)); break
    # a shape difference (an extra copy, a reload, a spill store) before the first decision's rows usually means
    # the register reading is downstream of something the colouring does not decide (coalescing, CSE, a temp)
    first_shape_ours = next((c[0] for k, o, c in res['rows'] if k in ('!!', '!>') and c and (not o or shape(o[1]) != shape(c[1]))), None)
    if first_shape_ours is not None:
        print('first shape row (ours): %x L%s %s' % (first_shape_ours, lines.get(first_shape_ours, ('?',))[0], byoff.get(first_shape_ours, ('', ''))[1] or next((c[1] for k, o, c in res['rows'] if c and c[0] == first_shape_ours), '')))
        out['first_shape'] = first_shape_ours
    if not dis:
        print('no served piece disagrees with the image by votes'); out['first'] = None
    else:
        v = dis[0]; s = v['s']; img = v['img']
        print('FIRST differing decision (serving order #%d): %s' % (v['i'], row(s)))
        print('  image register %s (%d of %d votes; ours rows %s)' % (img, v['n'], v['total'], ' '.join('%x' % o for o, g in v['where'][:8])))
        for o, g in v['where'][:6]: print('    %4x L%-5s image %-34s | ours %s' % (o, lines.get(o, ('?',))[0], byoff[o][0], byoff[o][1]))
        f = dict(piece=s['name'], ours=v['ours'], img=img, prio=s['c'].prio, key=s['c'].key)
        if first_shape_ours is not None and first_shape_ours < v['where'][0][0]:
            print('  NOTE: a shape row precedes this decision (%x): an extra copy, reload or spill there can be the cause and this the consequence' % first_shape_ours)
            f['shape_first'] = True
        av = s.get('avail', '').split()
        if img in av:
            print('  %s was available: the register score chose %s (own preferences [%s]; scores via neighbours: %s)' % (img, v['ours'], s.get('own', ''), '; '.join(s.get('nb', [])[:6]) or 'none'))
            f['cause'] = 'score'
            # the usual reading: in the image a piece served AFTER this one in ours took our register first (an
            # order inversion), so this piece found it held and scored the image's register lowest
            def ov(h): return s['name'] in ' '.join(h.get('sconf', {}).get(v['ours'], {})) or s['name'] in h.get('blocked', '')
            inv = sorted([w for w in dis if w['i'] > v['i'] and w['img'] == v['ours']], key=lambda w: (not ov(w['s']), w['i']))
            if inv and not ov(inv[0]['s']): print('  (no later piece that overlaps this one was given %s by the image: the score itself differs, or the overlap was not recorded)' % v['ours'])
            f['inversions'] = []
            for w in inv[:2]:
                h = w['s']; need = s['c'].prio - h['c'].prio + (1 if (h['c'].key or 0) < (s['c'].key or 0) else 0)
                print('  order inversion: %s (image %s, ours %s) is served later in ours: %s' % (h['name'], w['img'], w['ours'], row(h)))
                print('    margin: it needs +%d priority over this piece (or this piece -%d) to be served first and take %s' % (need, need, v['ours']))
                if h['npass'] != s['npass']: print('    (served in weight pass %d, this piece in pass %d: a re-split pass ended pass %d after the last piece above it)' % (h['npass'], s['npass'], s['npass']))
                if not ov(h): print('    (overlap with this piece not recorded: weak reading)')
                f['inversions'].append(dict(name=h['name'], prio=h['c'].prio, key=h['c'].key, need=need))
                for nm in (h['name'], s['name']):
                    to, refs, thru = terms(nm); print('    %s:' % nm); print('\n'.join(to))
                    if nm == h['name'] and refs: print('      -> %d more use(s) (weight 2) in b%d (A%d) would do it' % (math.ceil(need / (2.0 * refs[0][3])), refs[0][1], refs[0][3]))
                    if nm == s['name'] and thru: print('      -> or this piece stops before live-through blocks worth %d (largest b%d A%d)' % (need, thru[0][1], thru[0][3]))
        else:
            st = list(s.get('sconf', {}).get(img, {}))
            holders = [h for h in served[:v['i']] if h['out'] == img and h['name'] in st] or [h for h in served[:v['i']] if h['out'] == img and h['name'] in s.get('blocked', '')]
            print('  %s was held by: %s' % (img, ', '.join(st) or s.get('blocked', '') or 'a call / fixed register (no candidate)'))
            f['cause'] = 'held'; f['holders'] = []
            for h in holders[:3]:
                d = h['c'].prio - s['c'].prio; need = d + (0 if (s['c'].key or 0) > (h['c'].key or 0) else 1)
                print('  holder ' + row(h))
                print('    margin: %s needs +%d priority (or the holder -%d) to be served first' % (s['name'], need, need))
                f['holders'].append(dict(name=h['name'], prio=h['c'].prio, key=h['c'].key, need=need))
                to, refs, thru = terms(s['name'])
                print('    %s:' % s['name']); print('\n'.join(to))
                if refs: print('      -> %d more use(s) (weight 2) in its heaviest block b%d (A%d) would do it' % (math.ceil(need / (2.0 * refs[0][3])), refs[0][1], refs[0][3]))
                if thru: print('      -> or a range that ends before live-through blocks worth %d (largest b%d A%d)' % (need, thru[0][1], thru[0][3]))
                ho, hr, hth = terms(h['name'])
                print('    %s:' % h['name']); print('\n'.join(ho))
                if hth: print('      -> the holder loses %d if its range stops before live-through blocks of that weight (largest b%d A%d)' % (need, hth[0][1], hth[0][3]))
                if hr: print('      -> or it drops uses: each use in b%d is worth %d' % (hr[0][1], 2 * hr[0][3]))
        out['first'] = f
    if a.replay or (dis and out.get('first')):
        f = out.get('first') or {}
        cands = []
        if a.replay: cands.append({k: int(v) for k, v in (x.split('=') for x in a.replay)})
        else:
            for h in f.get('holders', []): cands += [{f['piece']: h['need']}, {h['name']: -h['need']}]
            for h in f.get('inversions', []): cands += [{h['name']: h['need']}, {f['piece']: -h['need']}]
        npass = {dis[0]['s']['npass'] if dis else 1}
        for d in cands:
            for n in d: npass |= {s_['npass'] for s_ in served if s_['name'] == n}
        img = {v['s']['name']: v['img'] for v in verdicts if v['s']['npass'] in npass and v['n'] * 2 > v['total']}
        base = {s_['name']: s_['out'] for s_ in served if s_['npass'] in npass}
        b0 = replay(served, npass, {})
        sane = sum(1 for n in b0 if b0[n] == base.get(n)); okb = sum(1 for n in img if b0.get(n) == img[n])
        print('replay of weight pass(es) %s (%d pieces; the unmodified replay reproduces %d of our registers; %d of %d voted pieces agree with the image in the unmodified replay)%s:' % ('+'.join(map(str, sorted(npass))), len(b0), sane, okb, len(img), '' if sane == len(b0) else ' [UNRELIABLE: the replay does not reproduce our own colouring]'))
        out['replays'] = []
        for d in cands[:4]:
            g = replay(served, npass, d)
            ok = sum(1 for n in img if g.get(n) == img[n]); moved = sorted(n for n in g if g[n] != b0.get(n))
            print('  %-40s agree %d of %d (was %d); moved: %s' % (' '.join('%s%+d' % kv for kv in d.items()), ok, len(img), okb,
                  ', '.join('%s %s->%s%s' % (n, b0.get(n), g[n], '' if n not in img else (' (image %s)' % img[n])) for n in moved[:8]) or 'none'))
            out['replays'].append(dict(delta=d, agree=ok, was=okb, moved=moved))
    if a.json: json.dump(out, open(a.json, 'w'), indent=1, default=str)


if __name__ == '__main__':
    main()
