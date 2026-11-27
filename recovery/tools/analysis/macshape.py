#!/usr/bin/env python3
"""macshape.py [--from FEALL.json] [unit ...] [--addr A[,A]] [--json OUT] [--top N] [--all] [--list]

Mac twin control-flow shape screen (2026-11-27, r74a). CodeWarrior does not cross-jump identical tails
the way VC6 does, so the Mac twin keeps one copy of a call or a return per source site, while the
image (and our compile) shows the merged copy. When the Mac twin has MORE copies of a call or more
return paths than our source writes, the original probably wrote the tail out in each arm (MATCHING_GUIDE
4.0zo: DDInit::init's per-call `report_error(hr); return 0x12;`, write_pcx's per-arm RLE stores,
find_line_break_l's per-case switch bodies) and VC6 merged the copies after register allocation, so
the hidden copies still counted for the allocator.

Per fe-inexact function (feall `--out` report) with a Mac twin (`build/recovery/w5/macruns.json`
offset -> address mapping first, else the same name match as maccalldiff.py):

  mac    per callee, the twin's `bl` count; `ret` = entries into the twin's epilogue(s) (branches into
         the restore sequence before each `blr` plus a fall-through)
  text   per callee, the call sites our source spells in the function body (`name(` by last name
         component, comments/strings masked); `ret` = `return` statements plus an implicit fall-through
  ob0    our unit at /Ob0 (calls VC6 keeps before inlining; already after its cross-jumping)
  ours   /Ob2 as built; img the pinned image (callees.py naming)
  shape  our body's goto / label / `||` / `&&` / ternary / `for (;;)` / `while (1)` / switch / case counts

Leads:
  DUP k   mac(k) > max(text(k), ob0(k)) >= 1: the twin calls k at more sites than our source
          writes it (one shared call reached by goto, a fall-through join or an `||` arm)
  DUP+    the same with img(k) > ours(k): the image also keeps more copies than ours
  RET     (value-returning functions only) the twin's epilogue entries that place r3 just before
          (`li/mr/lwz r3`) outnumber the source's return paths: a shared result variable or a shared
          tail where the original returned in each arm. A void twin's entries include if/else joins
          threaded into the epilogue, so they are printed (`ret mac`) but are not leads.
  GOTO    our body uses goto (a shared label the twin may show written out)
  DUPi    a DUP whose callee VC6 expands inline in ours and the image (often CodeWarrior not CSE-ing it)
Score = 2*DUP+ + DUP + DUPi/4 + 1.5*RET (per unit of count difference) + 0.5 if GOTO with any DUP/RET.
`--list` prints every twin's counts (no leads filter). Leads, not facts: the 2003 Mac port adds and
drops code (netmsg, popups); CodeWarrior also does not CSE some calls (map_loc). The image decides.
Lanes FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1."""
import argparse, collections, json, os, re, struct, sys
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
T = os.path.dirname(H)
sys.path.insert(0, T)
sys.path.insert(0, H)
import fe  # noqa: E402
import callees  # noqa: E402
import rules as RL  # noqa: E402
from maccalldiff import MAC, nm, mac_calls_pc, sources  # noqa: E402
from witness.pef import Pef, demangle  # noqa: E402
from witness import w1  # noqa: E402
from witness.w1 import msvc_name, norm  # noqa: E402

R = fe.R
MACRUNS = os.path.join(fe.MAIN, 'build/recovery/w5/macruns.json')
MARK = re.compile(r'// ORIGINAL: (0x[0-9A-F]{8}) \S+ (0x[0-9A-Fa-f]+)-(0x[0-9A-Fa-f]+)')
KW = {'if', 'while', 'for', 'switch', 'return', 'sizeof', 'case', 'static_cast', 'reinterpret_cast',
      'const_cast', 'dynamic_cast', 'catch', 'defined'}


def last(name):
    n = name.split('::')[-1]
    return n.lower().lstrip('_')


def word(p, pc):
    return struct.unpack_from('>I', p.code, pc)[0]


def is_epi(w):
    """an instruction of a CodeWarrior epilogue's restore sequence"""
    op = w >> 26
    rd, ra = (w >> 21) & 31, (w >> 16) & 31
    if op == 32 and ra == 1:                     # lwz rD, d(r1) (r0 = saved LR, r13..r31, r1 = back chain)
        return rd == 0 or rd == 1 or rd >= 13
    if op == 14 and rd == 1 and ra == 1:         # addi r1, r1, K
        return True
    if op == 46 and ra == 1:                     # lmw
        return True
    if op == 50 and ra == 1:                     # lfd fD, d(r1)
        return True
    if w == 0x7C0803A6:                          # mtlr r0
        return True
    if op == 31 and ((w >> 1) & 0x3FF) == 144:   # mtcrf
        return True
    return False


def sets_r3(w):
    """the instruction writes r3 and is not a call: a return value is being placed"""
    op = w >> 26
    if op == 18:
        return False
    if op == 31 and ((w >> 1) & 0x3FF) == 444:   # or rA, rS, rB (mr): rA is the destination
        return (w >> 16) & 31 == 3
    return (w >> 21) & 31 == 3 and op in (7, 8, 12, 13, 14, 15, 32, 34, 40, 42, 21, 24, 25, 28, 29, 31)


def mac_shape(p, fn):
    """-> (return entries, entries that place a value in r3 first, blr count, conditional branches)"""
    start, size, _ = fn
    end = start + size
    srcs = collections.defaultdict(list)
    bc = 0
    for pc in range(start, end, 4):
        w = word(p, pc)
        op = w >> 26
        if op == 18 and not w & 1:               # b (not bl)
            li = w & 0x03FFFFFC
            if li & 0x02000000:
                li -= 0x04000000
            srcs[pc + li].append(pc)
        elif op == 16 and not w & 1:             # bc
            bd = w & 0xFFFC
            if bd & 0x8000:
                bd -= 0x10000
            srcs[pc + bd].append(pc)
            bc += 1
    entries = valued = blrs = 0
    for pc in range(start, end, 4):
        if word(p, pc) != 0x4E800020:
            continue
        blrs += 1
        e = pc
        while e - 4 >= start and is_epi(word(p, e - 4)):
            e -= 4
        froms = [b for t, v in srcs.items() if e <= t <= pc for b in v]
        if e - 4 >= start:
            pw = word(p, e - 4)
            if not (pw >> 26 == 18 and not pw & 1) and pw != 0x4E800020:
                froms.append(e)
        else:
            froms.append(e)
        entries += len(froms)
        valued += sum(1 for b in froms if b - 4 >= start and sets_r3(word(p, b - 4)))
    return entries, valued, blrs, bc


def braced(mt, i):
    d = 0
    for j in range(i, len(mt)):
        if mt[j] == '{':
            d += 1
        elif mt[j] == '}':
            d -= 1
            if d == 0:
                return mt[i:j + 1]
    return None


def body(text, addr, sym):
    """masked text of the function body after the marker: the first definition whose header names the
    marker's function (invented helpers between the marker and the definition are skipped)"""
    m = next((m for m in MARK.finditer(text) if int(m.group(1), 16) == addr), None)
    if not m:
        return None
    mt = _mask(text)
    nx = MARK.search(text, m.end())
    hi = nx.start() if nx else len(text)
    name = msvc_name(sym).split('::')[-1]
    if name in ('<ctor>', '<dtor>'):
        cls = msvc_name(sym).split('::')[-2] if '::' in msvc_name(sym) else ''
        pat = re.compile(r'%s\s*::\s*~?%s\s*\(' % (re.escape(cls), re.escape(cls)))
    else:
        pat = re.compile(r'\b%s\s*\(' % re.escape(name))
    for h in pat.finditer(mt, m.end(), hi):
        # the header runs to its `{` without a `;`
        j = h.end()
        d = 1
        while j < hi and d:
            d += {'(': 1, ')': -1}.get(mt[j], 0)
            j += 1
        k = j
        while k < hi and mt[k] not in '{;':
            k += 1
        if k < hi and mt[k] == '{':
            return braced(mt, k)
    return None


_MASKS = {}


def _mask(text):
    key = id(text)
    if key not in _MASKS:
        _MASKS[key] = RL.mask(text)
    return _MASKS[key]


def helper_body(text, name):
    """masked body of a file-local definition `name(...) {` (an invented or static helper), or None"""
    mt = _mask(text)
    for h in re.finditer(r'\b%s\s*\(' % re.escape(name), mt):
        j = h.end(); d = 1
        while j < len(mt) and d:
            d += {'(': 1, ')': -1}.get(mt[j], 0)
            j += 1
        k = j
        while k < len(mt) and mt[k] in ' \t\nconst':
            k += 1
        if k < len(mt) and mt[k] == '{':
            # not a call inside a statement: the line starts a declaration
            ls = mt.rfind('\n', 0, h.start()) + 1
            if re.match(r'\s*(static\s+|inline\s+|__inline\s+|__forceinline\s+)*[A-Za-z_][\w:<>\s\*&]*$', mt[ls:h.start()]):
                return braced(mt, k)
    return None


def expand_text(text, b, keep, depth=3, seen=()):
    """call-site counts of a body by last name; a callee the Mac twin does not call that the same file
    defines (an invented helper) is replaced by its own call sites, per use; `out['<ret>']` adds each
    expanded helper's extra return statements (a helper with k returns used in a `return` is k paths)"""
    out = collections.Counter()
    for mm in re.finditer(r'\b([A-Za-z_]\w*)\s*\(', b):
        x = mm.group(1)
        if x in KW:
            continue
        lx = last(x)
        if lx not in keep and depth and x not in seen:
            hb = helper_body(text, x)
            if hb is not None:
                out.update(expand_text(text, hb, keep, depth - 1, tuple(seen) + (x,)))
                if re.search(r'\breturn\s*$', b[:mm.start()]):
                    out['<ret>'] += max(0, len(re.findall(r'\breturn\b', hb)) - 1)
                continue
        out[lx] += 1
    return out


def text_shape(b):
    rets = len(re.findall(r'\breturn\b', b))
    tail = b[:-1].rstrip()
    # implicit fall-through at the closing brace unless the last statement returns
    k = tail.rfind(';')
    lastst = tail[max(tail.rfind(';', 0, k), tail.rfind('{', 0, k), tail.rfind('}', 0, k)) + 1:k + 1] if k >= 0 else ''
    if not re.match(r'\s*return\b', lastst):
        rets += 1
    sh = dict(
        goto=len(re.findall(r'\bgoto\b', b)),
        label=len(re.findall(r'(?m)^\s*(?!default\b)[A-Za-z_]\w*\s*:(?!:)', b)),
        oror=b.count('||'), andand=b.count('&&'),
        tern=len(re.findall(r'\?(?!\?)', b)),
        forever=len(re.findall(r'\bfor\s*\(\s*;\s*;\s*\)', b)),
        while1=len(re.findall(r'\bwhile\s*\(\s*(?:1|true)\s*\)', b)),
        switch=len(re.findall(r'\bswitch\b', b)), case=len(re.findall(r'\bcase\b', b)))
    return rets, sh


def load_macruns():
    out = {}
    try:
        for g in json.load(open(MACRUNS)):
            for r in g.get('rows', ()):
                for a in r.get('addrs', ()):
                    out.setdefault(int(a, 16), r['off'])
    except Exception:
        pass
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('units', nargs='*')
    ap.add_argument('--from', dest='frm', default=os.path.join(T, 'feall.json'))
    ap.add_argument('--addr')
    ap.add_argument('--json')
    ap.add_argument('--mac', default=MAC)
    ap.add_argument('--top', type=int, default=60)
    ap.add_argument('--all', action='store_true', help='exact functions too')
    ap.add_argument('--list', action='store_true', help='print every twin, not only leads')
    a = ap.parse_args()

    mac = Pef(a.mac)
    mac_by = collections.defaultdict(list)
    for f in mac.functions:
        mac_by[norm(demangle(f[2]))].append(f)
    runs = load_macruns()
    texts, where = sources()

    rows = json.load(open(a.frm))
    want = {int(x, 16) for x in (a.addr or '').split(',') if x}
    work = collections.defaultdict(list)
    for r in rows:
        ad = int(r['addr'], 16)
        if want and ad not in want:
            continue
        if not want and not a.all and r.get('exact'):
            continue
        if a.units and r['unit'] not in a.units:
            continue
        work[r['unit']].append(r)
    units = sorted(work)
    jobs = int(os.environ.get('FE_JOBS', '5'))
    base = int(fe.PFX)

    def do_unit(unit, pfx):
        c, _ = fe.compile_unit(unit, R + '/' + unit, pfx)
        c0, _ = w1.compile_ob0(unit, pfx)
        out = []
        for r in work[unit]:
            ad = int(r['addr'], 16)
            f = where.get(ad)
            idn = f and fe.ident(texts[f], ad)
            if not idn:
                continue
            sym, lo, hi = idn
            b = body(texts[f], ad, sym)
            if b is None:
                continue
            tret, sh = text_shape(b)
            direct = (w1._raw_calls(c0, sym) or []) if c0 is not None else []
            D = collections.Counter(nm(x) for x in direct)
            tw = None
            if ad in runs:
                tw = mac._by_start.get(runs[ad])
            if tw is None:
                cands = mac_by.get(norm(msvc_name(sym)))
                if not cands:
                    continue
                best = None
                for t_ in cands:
                    mc_ = collections.Counter(norm(x) for _, x in mac_calls_pc(mac, t_))
                    sc = sum((mc_ & D).values())
                    if best is None or sc > best[0]:
                        best = (sc, t_)
                tw = best[1]
            M = collections.Counter(norm(x) for _, x in mac_calls_pc(mac, tw))
            tc = expand_text(texts[f], b, {last(k) for k in M})
            tret += tc.pop('<ret>', 0)
            mret, mval, blrs, mbc = mac_shape(mac, tw)
            valued = bool(re.search(r'\\breturn\\s*[^;\\s]', b))
            img = collections.Counter()
            for k, v in callees.image_calls(lo, hi).items():
                img[nm(k)] += v
            ours = collections.Counter()
            if c is not None:
                try:
                    for k, v in callees.our_calls(c, sym).items():
                        ours[nm(k)] += v
                except Exception:
                    pass
            leads = []
            score = 0.0
            own = nm(sym)
            for k in sorted(M):
                if k == own:
                    continue
                lk = last(k)
                # an implicit destructor runs at every scope exit: count the source's return paths
                t_ = (tret if lk == '<dtor>' else 0) if lk.startswith('<') else tc.get(lk, 0)
                s_ = max(t_, D[k])
                if M[k] > s_ >= 1 and ours[k] <= s_:
                    tag = 'DUP+' if img[k] > ours[k] else ('DUPi' if not ours[k] and not img[k] else 'DUP')
                    score += {'DUP+': 2, 'DUP': 1, 'DUPi': 0.25}[tag] * (M[k] - s_)
                    leads.append(dict(tag=tag, callee=k, mac=M[k], text=t_, ob0=D[k], ours=ours[k], img=img[k]))
            # void functions: an if/else join at the end also branches into the epilogue (CodeWarrior
            # threads the jump), so only value-returning functions count, by the entries that set r3
            if valued and mval > tret:
                score += 1.5 * (mval - tret)
                leads.append(dict(tag='RET', mac=mval, text=tret))
            if leads and sh['goto']:
                score += 0.5
                leads.append(dict(tag='GOTO', n=sh['goto']))
            out.append(dict(unit=unit, addr='0x%08X' % ad, sym=sym, mac=demangle(tw[2]), mac_off='0x%X' % tw[0],
                            rows=r.get('diff'), exact=bool(r.get('exact')), score=score, mac_ret=mret, mac_ret_valued=mval,
                            mac_blr=blrs, mac_bc=mbc, text_ret=tret, shape=sh, leads=leads))
        return out

    def lane(i):
        res = []
        for k in range(i, len(units), jobs):
            res += do_unit(units[k], base + i)
        return res

    report = []
    with ThreadPoolExecutor(jobs) as ex:
        for o in ex.map(lane, range(min(jobs, max(1, len(units))))):
            report += o
    report.sort(key=lambda r: (-r['score'], r['rows'] or 0))
    if a.json:
        json.dump(report, open(a.json, 'w'), indent=1)
    shown = 0
    for r in report:
        if not r['leads'] and not a.list:
            continue
        shown += 1
        if shown > a.top:
            break
        sh = r['shape']
        print('%5.1f %s %-40s rows %-5s ret mac %d/%d src %d  goto %d lbl %d || %d && %d ?: %d for;; %d while1 %d  %s' % (
            r['score'], r['addr'], msvc_name(r['sym'])[:40], r['rows'], r['mac_ret'], r['mac_ret_valued'], r['text_ret'],
            sh['goto'], sh['label'], sh['oror'], sh['andand'], sh['tern'], sh['forever'], sh['while1'], r['unit']))
        for l in r['leads']:
            if l['tag'].startswith('DUP'):
                print('        %-5s %-34s mac %2d text %2d ob0 %2d ours %2d img %2d' % (
                    l['tag'], l['callee'][:34], l['mac'], l['text'], l['ob0'], l['ours'], l['img']))
    n = sum(1 for r in report if r['leads'])
    print('MACSHAPE: %d functions with a Mac twin, %d with leads' % (len(report), n))


if __name__ == '__main__':
    main()
