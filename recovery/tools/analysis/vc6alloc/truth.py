#!/usr/bin/env python3
"""truth.py rules TRACE_DIR                      the binary-read rules replayed on the tracer's own inputs
   truth.py inputs TRACE_DIR CORPUS [--split S]  what the listing gets wrong: candidates, priorities, n_b
   truth.py walk TRACE_DIR SLOTS.pkl             frame packing walk against the stack.c sort key
   truth.py leads TRACE_DIR CORPUS [--json OUT]  non-exact functions: first true decision of OUR compile whose
                                                 register differs from the image's, with its margin

TRACE_DIR is tracecorpus.py's output (the back end's candidates, priorities, serving order, scores, picks,
temporaries and frame walk for every function).  `rules` answers "are BACKEND.md's rules the compiler's":
serving order = priority descending then key descending; pick = lowest score among the available registers in
the order eax ecx edx esi edi ebx ebp; temporaries = round robin.  `inputs` measures how far a listing is from
those inputs (binmodel.py's webs against the traced candidates)."""
import sys, os, re, json, pickle, argparse, collections, zlib
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
ORDER = ('eax', 'ecx', 'edx', 'esi', 'edi', 'ebx', 'ebp')
SCR = ('eax', 'ecx', 'edx')


def held_out(unit):
    return zlib.crc32(unit.encode()) % 5 == 0


def load_trace(d):
    T = {}
    for x in sorted(os.listdir(d)):
        if x.endswith('.pkl'):
            unit = x[:-4].replace('__', '/')
            for sym, f in pickle.load(open(os.path.join(d, x), 'rb')).items():
                T[(unit, sym)] = f
    return T


def pct(a, b):
    return '%5.1f%% (%d/%d)' % (100.0 * a / b, a, b) if b else '    -'


def pick_rule(s):
    best = None
    for r in ORDER:
        if r in s['avail'] and (best is None or s['score'].get(r, 0) < s['score'].get(best, 0)):
            best = r
    return best


def cmd_rules(a):
    T = load_trace(a.trace)
    c = collections.Counter()
    for (unit, sym), f in T.items():
        S = f['served']
        if not S:
            continue
        c['functions'] += 1
        okf = True
        for i, s in enumerate(S):
            c['cand'] += 1
            c['kind:' + s['kind']] += 1
            if s['reg']:
                c['served'] += 1
                p = pick_rule(s)
                c['pick_ok'] += p == s['reg']
                okf &= p == s['reg']
                if s['score']:
                    c['scored'] += 1
                    c['scored_ok'] += p == s['reg']
                    first = next((r for r in ORDER if r in s['avail']), None)
                    c['scored_notfirst'] += s['reg'] != first
                if len(s['avail']) > 1:
                    c['choice'] += 1
                    c['choice_ok'] += p == s['reg']
                c['reg:' + ('scratch' if s['reg'] in SCR else 'callee')] += 1
                c['servedkind:' + s['kind']] += 1
                # score reconstruction from the neighbour notes and own preferences
                if len(s['own']) < 3:
                    sc = collections.Counter()
                    for kind, who, r, v in s['nb']:
                        sc[r] += v * (100 if kind == 'one' else 1)
                    for r, v in s['own'].items():
                        sc[r] -= v
                    c['score_n'] += 1
                    c['score_ok'] += {k: v for k, v in sc.items() if v} == s['score']
            elif s['out'] == 'skip':
                c['skipped'] += 1
                c['skip_benefit<=0'] += s['benefit'] <= 0
            else:
                c['other:' + s['out']] += 1
            if i + 1 < len(S) and S[i + 1]['npass'] == s['npass']:
                t = S[i + 1]
                if s['reg'] and t['reg']:
                    c['adjr'] += 1
                    c['adjr_ok'] += (s['prio'], s['key']) >= (t['prio'], t['key'])
                    if s['prio'] == t['prio']:
                        c['tier'] += 1
                        c['tier_ok'] += s['key'] >= t['key']
                        c['tier_eq'] += s['key'] == t['key']
                c['adj'] += 1
                good = (s['prio'], s['key']) >= (t['prio'], t['key'])
                c['adj_ok'] += good
                if s['prio'] == t['prio']:
                    c['tie'] += 1
                    c['tie_ok'] += s['key'] >= t['key']
                    c['tie_eqkey'] += s['key'] == t['key']
        c['fn_pick_ok'] += okf
        # temporaries
        Tm = [t for t in f['temps'] if not t.get('direct')]
        prev = None
        for i, t in enumerate(Tm):
            c['temp'] += 1
            if i == 0:
                c['temp_first'] += 1
                c['temp_first_eax'] += t['ptr'] == 'eax'
            hinted = bool(t['hint']) or t['op'] in (1, 0x12)
            c['temp_hintable'] += hinted
            if t['reg'] is None:
                c['temp_noreg'] += 1
                prev = None
                continue
            if not hinted:
                c['rr'] += 1
                c['rr_scratch'] += t['reg'] in SCR
                c['rr_at_ptr'] += t['reg'] == t['ptr']
            if i + 1 < len(Tm):
                nx = Tm[i + 1]['ptr']
                if t['reg'] in SCR:
                    adv = SCR[(SCR.index(t['reg']) + 1) % 3]
                    k = 'h' if hinted else 'u'
                    c['tr_' + k] += 1
                    c['tr_%s_adv' % k] += nx == adv
                    c['tr_%s_same' % k] += nx == t['ptr']
                    c['tr_any'] += 1
                    c['tr_any_ok'] += nx == adv or nx == t['ptr']
    print('traced functions with candidates: %d; candidates %d (%s)' % (c['functions'], c['cand'], ', '.join(
        '%s %d' % (k[5:], v) for k, v in sorted(c.items()) if k.startswith('kind:'))))
    print('  given a register %d (scratch %d, callee-saved %d; by kind: %s); not served, benefit <= 0: %d (%s have benefit <= 0)' % (
        c['served'], c['reg:scratch'], c['reg:callee'], ', '.join('%s %d' % (k[11:], v) for k, v in sorted(c.items()) if k.startswith('servedkind:')),
        c['skipped'], pct(c['skip_benefit<=0'], c['skipped'])))
    print('ORDER  adjacent served pairs in (priority desc, key desc) order: %s; equal priority: %s (equal key too: %d)' % (
        pct(c['adj_ok'], c['adj']), pct(c['tie_ok'], c['tie']), c['tie_eqkey']))
    print('       both given a register: %s; equal priority %s (equal key too: %d)' % (pct(c['adjr_ok'], c['adjr']), pct(c['tier_ok'], c['tier']), c['tier_eq']))
    print('PICK   lowest score among available, table order: %s; with 2+ available %s; with a non-zero score %s (%d of those not the first available); whole functions %s' % (
        pct(c['pick_ok'], c['served']), pct(c['choice_ok'], c['choice']), pct(c['scored_ok'], c['scored']), c['scored_notfirst'], pct(c['fn_pick_ok'], c['functions'])))
    print('SCORE  = neighbours\' preferences + 100 x benefit of a one-register neighbour - own preferences: %s' % pct(c['score_ok'], c['score_n']))
    print('TEMPS  %d temporaries needing a register; pointer at eax for the first of a function: %s' % (c['temp'], pct(c['temp_first_eax'], c['temp_first'])))
    print('       no hint, not a copy: %d; in eax/ecx/edx %s; exactly at the pointer %s' % (c['rr'], pct(c['rr_scratch'], c['rr']), pct(c['rr_at_ptr'], c['rr'])))
    print('       every temporary: next pointer is the register after the pick or unchanged: %s' % pct(c['tr_any_ok'], c['tr_any']))
    print('       next pointer = register after the pick: unhinted %s (unchanged %s); copy/hinted %s (unchanged %s)' % (
        pct(c['tr_u_adv'], c['tr_u']), pct(c['tr_u_same'], c['tr_u']), pct(c['tr_h_adv'], c['tr_h']), pct(c['tr_h_same'], c['tr_h'])))


# --------------------------------------------------------------------------------------------- listing inputs
def corpus_iter(corpus, want_exact):
    import fe
    import candset
    for x in sorted(os.listdir(corpus)):
        if not x.endswith('.pkl'):
            continue
        unit = x[:-4].replace('__', '/')
        text = open(fe.R + '/' + unit, encoding='latin-1').read() if os.path.exists(fe.R + '/' + unit) else ''
        asm = candset.asm_markers(text) if text else set()
        for addr, f in pickle.load(open(os.path.join(corpus, x), 'rb')).items():
            if addr in asm or f['exact'] != want_exact:
                continue
            yield unit, addr, f


def match_side(X, tr):
    """our listing webs <-> traced candidates.  With source lines in the trace (tracecorpus.py, tuple+0x10): a web
    goes to the candidate of the same register whose reference lines overlap its own best (lines are relative to
    the function; the offset is calibrated per function).  Without lines: per register by position where the
    counts agree.  -> {web index: served index}, stats"""
    webs = X['webs']
    code = X['code']
    out = {}
    st = collections.Counter()
    S = tr['served']
    for r in X['regs']:
        k = 'scr' if r in SCR else 'cs'
        st[k + '_trace'] += sum(1 for s in S if s['reg'] == r)
        st[k + '_V'] += sum(1 for w in webs if w['reg'] == r and w['cls'] == 'V')
        st[k + '_F'] += sum(1 for w in webs if w['reg'] == r and w['cls'] == 'F')
        st[k + '_T'] += sum(1 for w in webs if w['reg'] == r and w['cls'] == 'T')
    haslines = any(s.get('lines') for s in S)
    if haslines and code.lines:
        allL = set(code.lines.values())
        first = min(allL)
        best = None
        for d in range(first - 8, first + 3):
            n = sum(1 for s in S if s['reg'] for l, _ in s['lines'] if l + d in allL)
            if best is None or n > best[0]:
                best = (n, d)
        d = best[1]
        st['line_refs'] += sum(len(s['lines']) for s in S if s['reg'])
        st['line_refs_in_listing'] += best[0]
        cl = {i: collections.Counter(l + d for l, _ in s['lines']) for i, s in enumerate(S) if s['reg']}
        for w in webs:
            wl = collections.Counter(code.lines[i] for i in w['refs'] if i in code.lines)
            if not wl:
                continue
            bestc = None
            for i, c in cl.items():
                if S[i]['reg'] != w['reg']:
                    continue
                ov = sum((wl & c).values())
                if not ov:
                    continue
                key = (len(set(wl) & set(c)) / float(len(set(wl) | set(c))), ov)
                if bestc is None or key > bestc[0]:
                    bestc = (key, i)
            if bestc and len(set(wl) & set(cl[bestc[1]])) * 2 >= len(set(wl)):
                out[w['k']] = bestc[1]
        tr['_lineoff'] = d
        return out, st
    for r in X['regs']:
        tc = [i for i, s in enumerate(S) if s['reg'] == r]
        lw = [w for w in webs if w['reg'] == r and w['cls'] == 'V']
        lf = [w for w in webs if w['reg'] == r and w['cls'] == 'F']
        cand = None
        if len(tc) == len(lw):
            cand = lw
        elif r in SCR and len(tc) == len(lw) + len(lf):
            cand = lw + lf
        if cand is None or not tc:
            continue
        tc.sort(key=lambda i: (min(S[i]['mblocks'] or [1 << 20]), -S[i]['key']))
        cand = sorted(cand, key=lambda w: w['first'])
        for w, i in zip(cand, tc):
            out[w['k']] = i
    return out, st


def cmd_inputs(a):
    import binmodel
    T = load_trace(a.trace)
    st = collections.Counter()
    dp = collections.Counter()
    for unit, addr, f in corpus_iter(a.corpus, True):
        if a.split != 'all' and held_out(unit) != (a.split == 'test'):
            continue
        tr = T.get((unit, f['sym']))
        if tr is None:
            st['no trace'] += 1
            continue
        try:
            X = binmodel.extract(f, 'ours')
        except Exception:
            continue
        if X is None:
            continue
        P = dict(binmodel.BASE)
        P.update(binmodel.VARIANTS[a.variant])
        binmodel.prepare(X, P)
        m, s = match_side(X, tr)
        st.update(s)
        st['functions'] += 1
        S = tr['served']
        webs = X['webs']
        # temporaries: traced register assignments against listing T webs
        st['temps_trace'] += sum(1 for t in tr['temps'] if t['reg'] in SCR)
        st['temps_trace_rr'] += sum(1 for t in tr['temps'] if t['reg'] in SCR and not t.get('direct') and not (t['hint'] or t['op'] in (1, 0x12)))
        # n_b: traced blocks against listing blocks (count only)
        b1 = [b for b in tr['blocks'] if b['npass'] == 1]
        st['blocks_trace'] += len(b1)
        st['blocks_listing'] += X['nb']
        st['nb_sum_trace'] += sum(b['nb'] for b in b1)
        st['nb_sum_listing'] += sum(n >> min(X['code'].depth[b], 12) for b, n in enumerate(X['Nb']))
        consts = {s['label'] for s in S if s['kind'] == 'const'}
        st['const_cands'] += len(consts)
        st['const_served'] += len({s['label'] for s in S if s['kind'] == 'const' and s['reg']})
        nbc = sum(sum(1 for l in b['refs'] if l.startswith('const ')) for b in b1)
        st['nb_const_part'] += nbc
        pairs = [(w, S[i]) for w, i in ((webs[k], i) for k, i in m.items())]
        for w, s in pairs:
            k = 'scr' if w['reg'] in SCR else 'cs'
            st[k + '_matched'] += 1
            st[k + '_prio_eq'] += w['prio'] == s['prio']
            st[k + '_benefit_eq'] += w['weight'] == s['benefit']
            st[k + '_refs_eq'] += len(w['refs']) == s['refs']
            st[k + '_refs_less'] += len(w['refs']) < s['refs']
            d = w['prio'] - s['prio']
            dp[k, 'exact' if d == 0 else 'within 10%' if abs(d) <= 0.1 * max(abs(s['prio']), 1) else 'within 50%' if abs(d) <= 0.5 * max(abs(s['prio']), 1) else 'far'] += 1
        # order agreement between the listing-derived priority and the true serving order (callee-saved pairs)
        cs = [(w, i) for w, i in ((webs[k], i) for k, i in m.items()) if w['reg'] not in SCR]
        for x in range(len(cs)):
            for y in range(x + 1, len(cs)):
                (wa, ia), (wb, ib) = cs[x], cs[y]
                if wb['k'] not in wa['inter']:
                    continue
                if S[ia]['npass'] != S[ib]['npass']:
                    continue
                st['opairs'] += 1
                true_first = ia < ib
                st['opairs_ok'] += binmodel.better(wa, wb, X, P) == true_first
                Pf = dict(P, order='fitted')
                st['opairs_fit_ok'] += binmodel.better(wa, wb, X, Pf) == true_first
    print('exact functions compared: %d (%d without a trace)' % (st['functions'], st['no trace']))
    for k, nm in (('cs', 'callee-saved'), ('scr', 'scratch')):
        print('%s registers: traced candidates %d; listing webs V %d, fixed %d, temporaries %d; (function, register) groups with equal counts %s' % (
            nm, st[k + '_trace'], st[k + '_V'], st[k + '_F'], st[k + '_T'], pct(st[k + '_groups_eq'], st[k + '_groups'])))
        n = st[k + '_matched']
        print('   matched %d: reference count equal %s (listing has fewer: %s); benefit equal %s; priority equal %s  [%s]' % (
            n, pct(st[k + '_refs_eq'], n), pct(st[k + '_refs_less'], n), pct(st[k + '_benefit_eq'], n), pct(st[k + '_prio_eq'], n),
            ', '.join('%s %d' % (kk[1], v) for kk, v in sorted(dp.items()) if kk[0] == k)))
    print('temporaries: traced register assignments in eax/ecx/edx %d (round robin, unhinted %d); listing T webs %d, fixed webs %d' % (
        st['temps_trace'], st['temps_trace_rr'], st['scr_T'], st['scr_F']))
    print('blocks: traced %d, listing %d; sum of n_b traced %d (constants %d of it), listing %d' % (
        st['blocks_trace'], st['blocks_listing'], st['nb_sum_trace'], st['nb_const_part'], st['nb_sum_listing']))
    print('constant candidates: %d, given a register %d' % (st['const_cands'], st['const_served']))
    print('interfering callee-saved pairs, listing order against the TRUE serving order: v8 %s; fitted %s' % (
        pct(st['opairs_ok'], st['opairs']), pct(st['opairs_fit_ok'], st['opairs'])))


# --------------------------------------------------------------------------------------------- frame walk
def cmd_walk(a):
    import slotorder
    T = load_trace(a.trace)
    F = pickle.load(open(a.slots, 'rb'))
    st = collections.Counter()
    for addr, fn in F.items():
        if not fn['exact']:
            continue
        tr = T.get((fn['unit'], fn['sym']))
        if tr is None or not tr['walk']:
            continue
        walk = [(n, sz, k) for n, sz, k in tr['walk'] if k != 5]
        names = collections.Counter(n for n, sz, k in walk)
        byname = collections.defaultdict(list)
        for u in fn['units']:
            m = re.match(r'_(\w+?)\$\d*$', u['name'])
            if m and u['slot'] < 0:
                byname['_' + m.group(1)].append(u)
        st['functions'] += 1
        # size ascending along the walk
        sz = [s for n, s, k in walk]
        for x in range(len(sz) - 1):
            st['adj'] += 1
            st['adj_size_asc'] += sz[x] <= sz[x + 1]
        seq = []
        uu = []
        for pos, (n, s, k) in enumerate(walk):
            if names[n] == 1 and len(byname.get(n, ())) == 1:
                u = byname[n][0]
                seq.append((pos, s, u['n'] + u['kinds'].count('rw'), u['n'], u['first'], u['last']))
                uu.append(dict(u, size=s))
        import binmodel
        dyn = binmodel.walk_order(uu)
        rk = {i: r for r, i in enumerate(dyn)}
        for x in range(len(uu)):
            for y in range(x + 1, len(uu)):
                if uu[x]['size'] == uu[y]['size']:
                    st['p_dyn'] += rk[x] < rk[y]
                    if seq[x][2] == seq[y][2]:
                        st['p_dyn_eq'] += rk[x] < rk[y]
                        st['p_last_eq'] += seq[x][5] < seq[y][5]
        for x in range(len(seq)):
            for y in range(x + 1, len(seq)):
                A_, B_ = seq[x], seq[y]
                if A_[1] != B_[1]:
                    continue
                st['pairs'] += 1
                st['p_count'] += (-A_[2], A_[4]) < (-B_[2], B_[4])
                st['p_first'] += A_[4] < B_[4]
                st['p_last'] += A_[5] < B_[5]
                st['p_countonly'] += A_[2] > B_[2]
                st['p_count_ties'] += A_[2] == B_[2]
                if A_[2] != B_[2]:
                    st['pairs_ne'] += 1
                    st['p_ne_ok'] += A_[2] > B_[2]
                else:
                    st['p_eq_first'] += A_[4] < B_[4]
    print('functions %d; adjacent walk entries with size ascending %s' % (st['functions'], pct(st['adj_size_asc'], st['adj'])))
    print('same-size local pairs (unique names): %d' % st['pairs'])
    print('   walk order = static count desc, then first reference: %s' % pct(st['p_count'], st['pairs']))
    print('   different counts: larger count first %s; equal counts (%d): earlier first reference first %s' % (
        pct(st['p_ne_ok'], st['pairs_ne']), st['p_count_ties'], pct(st['p_eq_first'], st['p_count_ties'])))
    print('   walk order = the sorted insertion replayed on listing references: %s; equal counts %s (earlier last reference first: %s)' % (
        pct(st['p_dyn'], st['pairs']), pct(st['p_dyn_eq'], st['p_count_ties']), pct(st['p_last_eq'], st['p_count_ties'])))
    print('   walk order = first reference only: %s; = last reference: %s' % (pct(st['p_first'], st['pairs']), pct(st['p_last'], st['pairs'])))


def cand_key(s):
    nm = s['name'] if s['kind'] in ('var', 'param') or s['kind'] == 'const' else s['kind']
    return (nm, tuple(sorted(set(l for l, d in s.get('lines', [])))))


def cmd_diff(a):
    """two traces of one function (base and an alternative source): candidates aligned by (name, reference
    lines; +shift for lines after --at), printed in A's serving order where register, priority or pass differ"""
    A = pickle.load(open(a.a, 'rb'))[a.sym]
    B = pickle.load(open(a.b, 'rb'))[a.sym]

    def keyb(s):
        nm, ls = cand_key(s)
        return (nm, tuple(l - a.shift if l >= a.at + a.shift else l for l in ls))
    bk = collections.defaultdict(list)
    for j, s in enumerate(B['served']):
        bk[keyb(s)].append(j)
    used = set()
    n = same = 0
    for i, s in enumerate(A['served']):
        k = cand_key(s)
        js = [j for j in bk.get(k, []) if j not in used and B['served'][j]['reg'] == s['reg']] or [j for j in bk.get(k, []) if j not in used]
        if not js:
            if s['reg'] or a.all:
                print('A only  %-22s %-5s prio %5d pass %d lines %s' % (s['label'], s['reg'], s['prio'], s['npass'], list(k[1])[:6]))
            continue
        j = js[0]
        used.add(j)
        t = B['served'][j]
        n += 1
        if t['reg'] == s['reg'] and (t['prio'] == s['prio'] or not a.all):
            same += 1
            continue
        print('%-7s %-22s A %-5s prio %5d pass %d avail %-22s score %s | B %-5s prio %5d pass %d avail %-22s score %s  lines %s' % (
            'REG' if t['reg'] != s['reg'] else 'prio', s['label'], s['reg'], s['prio'], s['npass'], ' '.join(x[1:] for x in s['avail']), s['score'] or '',
            t['reg'], t['prio'], t['npass'], ' '.join(x[1:] for x in t['avail']), t['score'] or '', list(k[1])[:6]))
    for j, t in enumerate(B['served']):
        if j not in used and (t['reg'] or a.all):
            print('B only  %-22s %-5s prio %5d pass %d lines %s' % (t['label'], t['reg'], t['prio'], t['npass'], list(keyb(t)[1])[:6]))
    print('aligned %d, same register %d' % (n, same))


def cmd_rot(a):
    """temporaries of the non-exact functions in the compiler's own order (regasg.c trace: pointer, hint, registers
    tried with occupied / conflict / ok, source line), each tied to our listing web (register + definition line)
    and through the aligned rows to the image's register.  The first one in another register is the lead:
      k = (our pointer - image register) mod 3
      k = 1  ours made one more round-robin pick before it: the last pick before it (printed) is a candidate or
             a hinted value in the image -> name it / pass it through an inline parameter
      k = 2  the image made one more: a value that is a candidate on our side just before it is a temporary
             in the image -> write it in place
      k = 0  same pointer: a register is occupied or in conflict on one side (the tries are printed)"""
    import binmodel
    import truthleads
    T = load_trace(a.trace)
    only = {int(x, 16) for x in a.only.split(',') if x}
    rows = []
    for unit, addr, f in corpus_iter(a.corpus, False):
        if only and addr not in only:
            continue
        tr = T.get((unit, f['sym']))
        if tr is None:
            continue
        try:
            Xo = binmodel.extract(f, 'ours')
            Xi = binmodel.extract(f, 'image')
            if Xo is None or Xi is None:
                continue
            m, st = match_side(Xo, tr)
            o2i = truthleads.match_webs(Xo, Xi, f['rows'])
        except Exception as e:
            continue
        off = tr.get('_lineoff')
        if off is None:
            continue
        code = Xo['code']
        byrl = collections.defaultdict(list)
        for w in sorted(Xo['webs'], key=lambda w: w['first']):
            if w['defs'] and not re.match(r'(cdq|call|idiv|imul \w+$|rep)', Xo['texts'][w['first']]):
                byrl[(w['reg'], code.lines.get(w['first']))].append(w)
        used = collections.Counter()
        seq = []
        for t in tr['temps']:
            if t.get('direct') or t['reg'] not in SCR or t.get('line') is None:
                continue
            key = (t['reg'], t['line'] + off)
            lst = byrl.get(key, [])
            w = lst[used[key]] if used[key] < len(lst) else None
            used[key] += 1
            img = Xi['webs'][o2i[w['k']]]['reg'] if w is not None and w['k'] in o2i else None
            seq.append((t, w, img))
        isrr = lambda t: any(x[0] == 'rr' and x[2] == 'ok' for x in t.get('tries', []))
        first = next((i for i, (t, w, img) in enumerate(seq) if img in SCR and img != t['reg']), None)
        if first is None:
            continue
        t, w, img = seq[first]
        k = (SCR.index(t['ptr']) - SCR.index(img)) % 3 if t['ptr'] in SCR else None
        prev = [(x, ww, ii) for x, ww, ii in seq[:first] if isrr(x)][-3:]
        later = seq[first:]
        nd = sum(1 for x, ww, ii in later if ii in SCR and ii != x['reg'])
        nk = sum(1 for x, ww, ii in later if ii in SCR and ii != x['reg'] and (SCR.index(x['reg']) - SCR.index(ii)) % 3 == (SCR.index(t['reg']) - SCR.index(img)) % 3)
        win = []
        if a.v:
            import fe
            src = open(fe.R + '/' + unit, encoding='latin-1').read().split('\n')
            for x, ww, ii in seq[max(0, first - a.v):first + 4]:
                ln = x['line'] + off
                win.append('    %s line %d %-3s image %-4s ptr %-3s %-28s `%s` | %s' % (
                    '>>' if x is t else '  ', ln, x['reg'], ii or '?', x['ptr'], ' '.join('%s:%s:%s' % y for y in x.get('tries', [])),
                    Xo['texts'][ww['first']][:36] if ww is not None else '?', src[ln - 1].strip()[:90] if 0 < ln <= len(src) else ''))
            # candidates referenced on the lines of the window (name, register, lines)
            lo = min(x['line'] for x, ww, ii in seq[max(0, first - a.v):first + 1])
            hi = t['line']
            for sv in tr['served']:
                L = sorted({l for l, d in sv.get('lines', [])})
                if sv['reg'] and L and any(lo <= l <= hi for l in L) and len(L) <= 8:
                    win.append('       candidate %-22s %-4s prio %5d refs %d lines %s own %s' % (sv['label'], sv['reg'], sv['prio'], sv['refs'], [l + off for l in L], sv['own'] or ''))
        rows.append((f['diff'], addr, unit, f['sym'], t, img, k, prev, nd, nk, off, len(seq), sum(1 for x in seq if x[2]), win))
    rows.sort(key=lambda r: r[0])
    if a.json:
        json.dump([dict(addr=r[1], unit=r[2], sym=r[3], diff=r[0], line=r[4]['line'] + r[10], ours=r[4]['reg'], image=r[5], k=r[6],
                        tries=r[4].get('tries', []), prev=[x['line'] + r[10] for x, ww, ii in r[7]]) for r in rows], open(a.json, 'w'), indent=1)
    print('non-exact functions whose first differing temporary is known: %d' % len(rows))
    for diff, addr, unit, sym, t, img, k, prev, nd, nk, off, n, nm, win in rows:
        print('\n%08X %s %s rows %d  temporaries %d (%d tied to the image)' % (addr, unit, sym[:50], diff, n, nm))
        print('  first differing: source line %d, ours %s image %s; pointer %s, tries %s; k = %s; %d later ones differ, %d by the same shift' % (
            t['line'] + off, t['reg'], img, t['ptr'], ' '.join('%s:%s:%s' % x for x in t.get('tries', [])), k, nd, nk))
        print('  round-robin picks before it: ' + '; '.join('line %d %s%s' % (x['line'] + off, x['reg'], '' if ii is None else (' (image %s)' % ii)) for x, ww, ii in prev))
        for l in win:
            print(l)


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest='cmd')
    r = sub.add_parser('rules')
    r.add_argument('trace')
    i = sub.add_parser('inputs')
    i.add_argument('trace')
    i.add_argument('corpus')
    i.add_argument('--split', default='test')
    i.add_argument('--variant', default='v8')
    w = sub.add_parser('walk')
    w.add_argument('trace')
    w.add_argument('slots')
    l = sub.add_parser('leads')
    l.add_argument('trace')
    l.add_argument('corpus')
    l.add_argument('--json', default=None)
    l.add_argument('--only', default='')
    d = sub.add_parser('diff')
    d.add_argument('a')
    d.add_argument('b')
    d.add_argument('sym')
    d.add_argument('--at', type=int, default=1 << 30, help='function-relative line where B has extra lines')
    d.add_argument('--shift', type=int, default=0, help='number of extra lines in B')
    d.add_argument('--all', action='store_true')
    r2 = sub.add_parser('rot')
    r2.add_argument('trace')
    r2.add_argument('corpus')
    r2.add_argument('--only', default='')
    r2.add_argument('--json', default=None)
    r2.add_argument('-v', type=int, default=0, help='print N temporaries before the first differing one, with source')
    a = ap.parse_args()
    if a.cmd == 'rot':
        return cmd_rot(a)
    if a.cmd == 'diff':
        return cmd_diff(a)
    if a.cmd == 'rules':
        cmd_rules(a)
    elif a.cmd == 'inputs':
        cmd_inputs(a)
    elif a.cmd == 'walk':
        cmd_walk(a)
    elif a.cmd == 'leads':
        import truthleads
        truthleads.run(a)


if __name__ == '__main__':
    main()
