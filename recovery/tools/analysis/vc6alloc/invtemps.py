#!/usr/bin/env python3
"""invtemps.py (through `inverse.py temps ...`): the inverse of regasg's round robin (BACKEND.md 4, MATCHING_GUIDE
2.7b "Reading a rotation of temporaries").

  inverse.py temps replay TRACE_DIR                          the pointer simulator on unchanged inputs
  inverse.py temps solve TRACE_DIR CORPUS [--only 0xA,..] [--json OUT] [-v N]
  inverse.py temps check BEFORE.pkl AFTER.pkl SYM           what a source change did to the temporaries

Inputs per function: OUR traced temporaries in the compiler's order (tracecorpus.py `temps`: pointer before, hint,
the registers tried with occupied / conflict / ok, the register given, source line), each tied to our listing web
(register + definition line, as `truth.py rot`) and through fe's aligned rows to the image's register.

Simulator: the pointer starts at eax; an unhinted temporary (traced path round robin) takes the first register
from the pointer over eax, ecx, edx that is not occupied or in conflict and leaves the pointer after it; a hinted
or first-fit temporary keeps its traced register and does not move the pointer.  Occupied / conflict is what the
trace saw at that temporary; a register the shifted pointer reaches that the trace never tried is taken as free
(flagged: `untried`).

Edits (cost 1 each), the two class changes of 2.7b:
  cand T      temporary T becomes a candidate of the global allocator (named local, inline parameter, a value
              that takes its dying operand's register): no pick, the pointer stays; its register is then the
              allocator's, so it leaves the targets
  temp @T     one more round-robin pick just before temporary T: a value that is a candidate on our side there is
              a temporary in the image (write it in place / pass it straight to an out-of-line call); the window
              candidates are listed
  free T R    register R was occupied or in conflict for T on our side but not in the image (a colouring lead:
              a candidate of ours holds R across T)

Search: from the first temporary whose register differs, single edits at every position up to it (and a few
after), then a beam over pairs and triples; score = temporaries in the image register from the first divergence
on, then fewest edits."""
import sys, os, re, json, pickle, argparse, collections
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)))
sys.path.insert(0, os.path.dirname(H))
sys.path.insert(0, H)
import truth

SCR = ('eax', 'ecx', 'edx')
NXT = {'eax': 'ecx', 'ecx': 'edx', 'edx': 'eax'}


def path_of(t):
    tr = t.get('tries', [])
    if t['reg'] is None:
        return 'none'
    if any(k == 'hint' and r == t['reg'] and st == 'ok' for k, r, st in tr):
        return 'hint'
    if any(k == 'rr' and r == t['reg'] and st == 'ok' for k, r, st in tr):
        return 'rr'
    return 'ff'


OPCLS = {1: {'movm', 'movr', 'movi', 'xor'}, 18: {'lea', 'leaf'}, 196: {'movsx'}, 197: {'movsx'}, 194: {'movzx'},
         282: {'movm'}, 414: {'movm'}}


def icls(t):
    m = t.split(' ')[0]
    if m == 'lea':
        return 'leaf' if '[ebp' in t else 'lea'
    if m == 'mov':
        src = t.split(',', 1)[1] if ',' in t else ''
        return 'movm' if 'ptr' in src else ('movr' if re.search(r'\b(e[abcd]x|e[sd]i|ebp)$', src) else 'movi')
    return m


def held_at(tr, line):
    """scratch registers the global allocator gave to candidates whose references enclose this (trace-relative) line:
    the conflict set regasg sees for a register the trace never tried"""
    if '_held' not in tr:
        H = []
        for s in tr['served']:
            L = [l for l, d in s.get('lines', []) if l < 60000]
            if s['reg'] in SCR and len(L) >= 2:
                H.append((min(L), max(L), s['reg']))
        tr['_held'] = H
    return {r for lo, hi, r in tr['_held'] if lo < line < hi}


def temp_seq(f, tr):
    """[(temp, our web | None, image register | None, absolute line)] in the compiler's order, as truth.cmd_rot"""
    import binmodel
    import truthleads
    Xo = binmodel.extract(f, 'ours')
    Xi = binmodel.extract(f, 'image')
    if Xo is None or Xi is None:
        return None, None, None
    m, st = truth.match_side(Xo, tr)
    o2i = truthleads.match_webs(Xo, Xi, f['rows'])
    off = tr.get('_lineoff')
    if off is None:
        return None, None, None
    code = Xo['code']
    byrl = collections.defaultdict(list)
    for w in sorted(Xo['webs'], key=lambda w: w['first']):
        # (fixed-register webs, such as a thiscall's `lea ecx, [obj]`, are not regasg temporaries)
        if w['defs'] and w['cls'] != 'F' and not re.match(r'(cdq|call|idiv|imul \w+$|rep)', Xo['texts'][w['first']]):
            byrl[(w['reg'], code.lines.get(w['first']))].append(w)
    # an instruction in an equal fe row has the same registers on both sides
    eq = {c[0] for flag, o, c in f['rows'] if flag == '  ' and c is not None and o is not None}
    taken = set()
    seq = []
    for t in tr['temps']:
        if t.get('direct') or t.get('line') is None:
            continue
        key = (t['reg'], t['line'] + off)
        lst = [x for x in byrl.get(key, []) if x['k'] not in taken]
        # several webs of one register on one line: the first whose instruction fits the defining opcode
        # (1 copy / load, 18 add / address, 196-197 sign extension, 194 zero extension, 282 / 414 byte load)
        want = OPCLS.get(t.get('op'))
        w = next((x for x in lst if want is None or icls(Xo['texts'][x['first']]) in want), lst[0] if lst else None)
        if w is not None:
            taken.add(w['k'])
        img = None
        if w is not None:
            if all(code.ins[j][0] in eq for j in w['refs']):
                img = w['reg']
            elif w['k'] in o2i:
                img = Xi['webs'][o2i[w['k']]]['reg']
        seq.append(dict(t=t, w=w, img=img, line=t['line'] + off, path=path_of(t),
                        text=Xo['texts'][w['first']][:40] if w is not None else '?',
                        blocked={r for k, r, s in t.get('tries', []) if s in ('occ', 'conf')} | set(t.get('busy', ())),
                        held=held_at(tr, t['line']) - {r for k, r, s in t.get('tries', [])}))
    return seq, off, Xo


IDX = {r: i for i, r in enumerate(SCR)}


def shift(r, d):
    return SCR[(IDX[r] + d) % 3] if r in IDX else r


def simulate(seq, edits=()):
    """registers with the edits applied.  The pointer is carried as a shift against the traced pointer, so the
    unchanged inputs replay exactly and every edit is measured relative to the trace"""
    cand = {e[1] for e in edits if e[0] == 'cand'}
    extra = collections.Counter(e[1] for e in edits if e[0] == 'temp')
    free = {(e[1], e[2]) for e in edits if e[0] == 'free'}
    d = 0
    out = []
    unt = 0
    for i, x in enumerate(seq):
        t = x['t']
        tp = t['ptr'] if t['ptr'] in IDX else 'eax'
        blocked = {r for r in x['blocked'] if (i, r) not in free}
        tried = {r for k, r, s in t.get('tries', [])}
        P = shift(tp, d)
        for _ in range(extra.get(i, 0)):
            r = P
            for _k in range(3):
                if r not in blocked:
                    break
                r = NXT[r]
            P = NXT[r]
        d = (IDX[P] - IDX[tp]) % 3
        nxt = seq[i + 1]['t']['ptr'] if i + 1 < len(seq) else None
        moved = x['path'] == 'rr' and t['reg'] in IDX and nxt == NXT[t['reg']]
        if i in cand:
            out.append('cand')
            if moved:   # the traced pick moved the pointer; as a candidate it does not
                d = (d - 1) % 3
            continue
        if x['path'] == 'rr':
            r = P
            for _k in range(3):
                if r not in blocked:
                    break
                r = NXT[r]
            if r not in tried:
                unt += 1
            out.append(r)
            if moved:
                d = (IDX[NXT[r]] - IDX[nxt]) % 3
        else:
            out.append(t['reg'])
    return out, unt


def score(seq, regs, first):
    ok = lambda i: regs[i] == 'cand' or seq[i]['img'] is None or seq[i]['img'] not in SCR or regs[i] == seq[i]['img']
    run = 0
    for i in range(first, len(seq)):
        if not ok(i):
            break
        run += 1
    tot = sum(1 for i in range(first, len(seq)) if seq[i]['img'] in SCR and regs[i] == seq[i]['img'])
    return run, tot


def solve(seq, window=12, after=4, beam=16, maxk=3):
    base, _ = simulate(seq)
    tg = [i for i, x in enumerate(seq) if x['img'] in SCR]
    first = next((i for i in tg if base[i] != seq[i]['img']), None)
    if first is None:
        return None
    rrpos = [i for i in range(first + 1) if seq[i]['path'] == 'rr']
    lo = rrpos[-window] if len(rrpos) >= window else 0
    hi = min(len(seq), first + after + 1)
    E = []
    for i in range(lo, hi):
        if seq[i]['path'] == 'rr':
            E.append(('cand', i))
        E.append(('temp', i))
        for r in seq[i]['blocked']:
            if r in SCR:
                E.append(('free', i, r))
    seen = {}

    def ev(es):
        k = tuple(sorted(es))
        if k not in seen:
            regs, unt = simulate(seq, es)
            run, tot = score(seq, regs, first)
            seen[k] = dict(edits=list(k), run=run, tot=tot, cost=len(k), untried=unt,
                           cands=sum(1 for e in k if e[0] == 'cand'))
        return seen[k]
    key = lambda r: (-r['tot'], r['cost'], r['untried'], -r['run'])
    singles = sorted((ev([e]) for e in E), key=key)
    front = [r['edits'] for r in singles[:beam]]
    pool = [r['edits'][0] for r in singles[:beam * 2]]
    for d in range(2, maxk + 1):
        nxt = []
        for es in front:
            for e in pool:
                if e not in es:
                    nxt.append(ev(es + [e]))
        nxt.sort(key=key)
        front = [r['edits'] for r in nxt[:beam]]
    b0 = score(seq, base, first)
    res = sorted((r for r in seen.values() if r['tot'] > b0[1]), key=key)
    out = []
    for r in res:
        if any(set(o['edits']) <= set(r['edits']) and o['tot'] >= r['tot'] for o in out):
            continue
        out.append(r)
        if len(out) >= 6:
            break
    return dict(first=first, base=b0, n=len(seq) - first, ntg=sum(1 for i in tg if i >= first), sols=out)


def describe(seq, e, tr, off, src):
    x = seq[e[1]]
    sl = lambda ln: (src[ln - 1].strip()[:70] if src and 0 < ln <= len(src) else '')
    if e[0] == 'cand':
        return 'line %d `%s` (%s, ours %s) a candidate: name it / pass it through an inline parameter | %s' % (
            x['line'], x['text'], x['t']['reg'], x['img'] or '?', sl(x['line']))
    if e[0] == 'free':
        return 'line %d `%s`: %s not held on the image side (a candidate of ours colours it across this temporary)' % (
            x['line'], x['text'], e[2])
    prev = seq[e[1] - 1]['line'] if e[1] else 0
    lo, hi = min(prev, x['line']), max(prev, x['line'])
    cs = []
    for s in tr['served']:
        L = sorted({l + off for l, d in s.get('lines', [])})
        if s['reg'] and L and any(lo <= l <= hi for l in L) and len(L) <= 6 and s['kind'] in ('var', 'local', 'tmp', 'param'):
            cs.append('%s(%s, lines %s)' % (s['label'].split('#')[0], s['reg'], ','.join(map(str, L[:4]))))
    return 'one more pick before line %d `%s`: a value of ours that is a candidate there is a temporary in the image (write it in place); candidates in lines %d-%d: %s' % (
        x['line'], x['text'], lo, hi, ' '.join(cs[:6]) or '-')


def cmd_replay(a):
    T = truth.load_trace(a.trace)
    c = collections.Counter()
    for (u, sym), f in T.items():
        seq = [dict(t=t, path=path_of(t), blocked={r for k, r, s in t.get('tries', []) if s in ('occ', 'conf')} | set(t.get('busy', ())))
               for t in f['temps'] if not t.get('direct')]
        if not seq:
            continue
        regs, unt = simulate(seq)
        ok = True
        for x, r in zip(seq, regs):
            if x['path'] == 'rr':
                c['rr'] += 1
                c['ok'] += r == x['t']['reg']
                ok &= r == x['t']['reg']
            c['path:' + x['path']] += 1
        c['fn'] += 1
        c['fn_ok'] += ok
    print('round-robin temporaries reproduced: %s; functions with every one right: %s; paths %s' % (
        truth.pct(c['ok'], c['rr']), truth.pct(c['fn_ok'], c['fn']),
        ', '.join('%s %d' % (k[5:], v) for k, v in sorted(c.items()) if k.startswith('path:'))))


def one(job):
    unit, addr, f, tr, v, alt = job
    try:
        seq, off, Xo = temp_seq(f, tr)
    except Exception as e:
        return dict(addr=addr, unit=unit, sym=f['sym'], diff=f['diff'], cls='error', text=repr(e))
    if not seq:
        return dict(addr=addr, unit=unit, sym=f['sym'], diff=f['diff'], cls='notemps', text='')
    res = solve(seq)
    if res is None:
        return dict(addr=addr, unit=unit, sym=f['sym'], diff=f['diff'], cls='agree', text='')
    import fe
    try:
        src = open(alt.get(unit) or fe.R + '/' + unit, encoding='latin-1').read().split('\n')
    except OSError:
        src = None
    x = seq[res['first']]
    base, _ = simulate(seq)
    lines = ['%08X %s %s rows %s' % (addr, unit, f['sym'][:60], f['diff']),
             '  first differing temporary: line %d `%s` ours %s image %s, pointer %s, tries %s; %d temporaries from there (%d tied), %d in the image register from it on now' % (
                 x['line'], x['text'], x['t']['reg'], x['img'], x['t']['ptr'],
                 ' '.join('%s:%s:%s' % y for y in x['t'].get('tries', [])), res['n'], res['ntg'], res['base'][1])]
    for k in range(max(0, res['first'] - v), min(len(seq), res['first'] + 3)):
        y = seq[k]
        lines.append('    %s %3d line %4d %-4s image %-4s ptr %-4s %-5s `%s`' % ('>>' if k == res['first'] else '  ', k, y['line'], y['t']['reg'],
                     y['img'] or '?', y['t']['ptr'], y['path'], y['text']))
    sols = []
    for r in res['sols']:
        d = [describe(seq, e, tr, off, src) for e in r['edits']]
        sols.append(dict(run=r['run'], tot=r['tot'], cost=r['cost'], untried=r['untried'], edits=d, raw=[list(map(str, e)) for e in r['edits']]))
        lines.append('  EDIT run %d tot %d/%d cost %d%s: %s' % (r['run'], r['tot'], res['ntg'], r['cost'],
                     ' (untried %d)' % r['untried'] if r['untried'] else '', ' ; '.join(d)))
    full = [s for s in sols if s['tot'] == res['ntg']]
    cls = 'full' if full else ('partial' if sols else 'nosolution')
    best = (full or sols or [None])[0]
    return dict(addr=addr, unit=unit, sym=f['sym'], diff=f['diff'], cls=cls, text='\n'.join(lines),
                first_line=x['line'], ntg=res['ntg'], base=res['base'], best=best, solutions=sols)


def cmd_solve(a):
    from multiprocessing import Pool
    T = truth.load_trace(a.trace)
    only = {int(x, 16) for x in a.only.split(',') if x}
    jobs = []
    for unit, addr, f in truth.corpus_iter(a.corpus, False):
        if only and addr not in only:
            continue
        tr = T.get((unit, f['sym']))
        if tr is None or not tr['temps']:
            continue
        jobs.append((unit, addr, f, tr, a.v, dict(x.split('=', 1) for x in a.src)))
    with Pool(a.jobs) as p:
        R = list(p.imap_unordered(one, jobs))
    rank = lambda r: (dict(full=0, partial=1).get(r['cls'], 2), (r.get('best') or {}).get('cost', 9), r['diff'] if isinstance(r['diff'], int) else 1 << 20)
    R.sort(key=rank)
    cnt = collections.Counter(r['cls'] for r in R)
    head = 'non-exact functions with traced temporaries: %d; %s' % (len(R), ', '.join('%s %d' % kv for kv in sorted(cnt.items())))
    txt = head + '\n' + '\n'.join('\n[%s] %s' % (r['cls'].upper(), r['text']) for r in R if r['text'])
    if a.out:
        open(a.out, 'w').write(txt + '\n')
    else:
        print(txt)
    if a.json:
        json.dump(R, open(a.json, 'w'), indent=1, default=str)
    print(head, file=sys.stderr)


def cmd_check(a):
    """the temporaries of two traces of one function, aligned by (line, op); where the pointer and registers part"""
    A = pickle.load(open(a.before, 'rb'))
    B = pickle.load(open(a.after, 'rb'))
    sym = next(k for k in A if a.sym in k)
    ta = [t for t in A[sym]['temps'] if not t.get('direct')]
    tb = [t for t in B[sym]['temps'] if not t.get('direct')]
    import difflib
    ka = [(t.get('line'), t.get('op')) for t in ta]
    kb = [(t.get('line'), t.get('op')) for t in tb]
    sm = difflib.SequenceMatcher(None, ka, kb, autojunk=False)
    nd = 0
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        if op == 'equal':
            for i, j in zip(range(i1, i2), range(j1, j2)):
                if ta[i]['reg'] != tb[j]['reg']:
                    nd += 1
                    if nd <= a.n:
                        print('  REG  line %s op %s: A %s (ptr %s %s) B %s (ptr %s %s)' % (ta[i].get('line'), ta[i].get('op'), ta[i]['reg'], ta[i]['ptr'], path_of(ta[i]),
                                                                                       tb[j]['reg'], tb[j]['ptr'], path_of(tb[j])))
        else:
            print('  %-7s A %s | B %s' % (op.upper(), ['%s:%s:%s' % (t.get('line'), t['reg'], path_of(t)) for t in ta[i1:i2]][:6],
                                       ['%s:%s:%s' % (t.get('line'), t['reg'], path_of(t)) for t in tb[j1:j2]][:6]))
    print('%s: %d / %d temporaries, %d aligned ones in another register' % (sym, len(ta), len(tb), nd))


def main(argv=None):
    ap = argparse.ArgumentParser(prog='inverse.py temps')
    sub = ap.add_subparsers(dest='cmd')
    r = sub.add_parser('replay')
    r.add_argument('trace')
    s = sub.add_parser('solve')
    s.add_argument('trace')
    s.add_argument('corpus')
    s.add_argument('--only', default='')
    s.add_argument('--json')
    s.add_argument('--out')
    s.add_argument('-v', type=int, default=4)
    s.add_argument('--src', action='append', default=[], help='UNIT=ALT.cpp: the source the trace was made from')
    s.add_argument('--jobs', type=int, default=8)
    c = sub.add_parser('check')
    c.add_argument('before')
    c.add_argument('after')
    c.add_argument('sym')
    c.add_argument('-n', type=int, default=20)
    a = ap.parse_args(argv)
    dict(replay=cmd_replay, solve=cmd_solve, check=cmd_check)[a.cmd](a)


if __name__ == '__main__':
    main()
