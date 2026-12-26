#!/usr/bin/env python3
"""search.py: model-guided rewrite search (vc6alloc v4, 2026-11-27).

  search.py --sites <unit> <addr> [--src ALT]                    the pooled candidate rewrites (no compile)
  search.py --fn <unit> <addr> [--src ALT] [--depth D] [--width W] [--evals N] [--write] [--json OUT] [-v]
  search.py --tree FEALL.json OUTDIR [--only a,b] [--skip a,b] [--max-rows N] [--evals N] [--secs S] [--write]
                                                                 every non-exact function, closest first, resumable
                                                                 OUTDIR/log.jsonl, the best text per function in
                                                                 OUTDIR/<addr>.cpp

The single-family sweeps (denamesweep, armswap, latchsweep, copysweep, condsplit, conjswap, cmpflip, rules/fnbeam)
were each run greedily with fe rows as the only oracle and mostly flattened: the exact results of the session came
from two-step combinations (base_hurry: a declaration move plus an in-place read) and from shapes the allocator
model explains (polygon_gouraud, draw_intel: a tail written in both arms, HIDDEN-OURS). This tool

 1. pools every generator's candidates as text patches of the current text (each generator's own safety checks;
    plus the tail family below), position-independent identity = (generator, replaced text, replacement);
 2. compiles each candidate once (object + /FAsc listing in the same compiler run, corpus.compile_both) and scores
    it with the structural key (EH distance, named-call distance, |frame - image frame|, jcc/jmp/call/ret count
    distance, control-flow hunks, rows) PLUS the allocator model's per-decision agreement with the image:
      callee   matched callee-saved units (apply.match_units) whose register differs, and units (3+ references)
               present on one side only (candidate set);
      gap      per serving-order dispute (apply.analyse_fn), the fraction of the score gap still to close
               (min(1, gap / |lead score|)): moves before the swap flips, so a rewrite that adds weight to the
               image's leader scores even while the registers are unchanged;
      scratch  paired scratch cursor values (scratch.py v3 webs, scratchlead.side) in different registers, plus
               cursor values on one side only;
    objective J = rows + WH*hunks + WN*count + WC*callee + WG*gap + WS*scratch, after (EH, named calls, frame);
 3. beam search to depth D: depth 1 evaluates every candidate; deeper levels expand the W best states (distinct
    emitted code first, plus up to SAME neutral same-code states, the base_hurry shape) with their own regenerated
    candidates, trying first the identities that moved the code at depth 1 and the sites a parent created.
    Stops at an fe-exact candidate. A composite is re-validated step by step: every step must still be offered by
    its generator on the text the previous steps produced.

Tail family (new here; behaviour-preserving by construction):
  tin<k>    `if (C) {A} [else if (C2) {B}].. [else {E}] S1..Sk`  ->  each arm `{A S1..Sk}` (an arm whose last
            statement is an unconditional return/break/continue/goto gets no copy; `if (..) return;` is an if
            statement and keeps its copy), a missing final else becomes `else {S1..Sk}`.
            S are simple one-line statements (no declaration, label, case, block); refused when an identifier of S
            is declared inside an arm (the copy would bind to it).
  tout<k>   the converse: every arm of a chain with a final else ends in the same k simple statements -> written
            once after the chain.
  elif      `else { if .. }` (the block holds exactly one if chain) -> `else if ..`, and the converse.
  lbl       label_text(X) <-> label_get(X) (alpha.h: the same StringTable.get(Labels.strings_ptr[X]) read;
            the S1 scratch rotation differs, MATCHING_GUIDE 2.8).

Also pooled (v5.1): `tc` = tailcopy.py's sink/sinkd/hoist/swsink/gsink (SR_TC), `swcase` / `latch1` = shapes.py.
Beam (v5.1): rows slots (SR_ROWSW states with rows <= 3/4 of the base's, whatever their rungs), depth-1 wins tried
first in every deeper state, budget split evenly over the remaining levels (SR_SPLIT), a text marked seen only when
evaluated.

Lanes FE_PFX_BASE..+FE_JOBS-1 (one compiler process per lane). Screens only: read every kept rewrite and confirm
with `recover measure`. Run under `uv run python`."""
import sys, os, re, json, time, hashlib, collections, difflib, pickle, argparse, traceback
H = os.path.dirname(os.path.abspath(__file__))
A_ = os.path.dirname(H)
T_ = os.path.dirname(A_)
for p in (H, A_, T_):
    sys.path.insert(0, p)
_cwd = os.getcwd()
import fe
import rules as RL
import sdeck, fnsweep
import callees as CL
import fnbeam as FB
import denamesweep as DN
import armswap as AS
import latchsweep as LS
import copysweep as CS
import condsplit as CD
import conjswap as CJ
import cmpflip as CF
import regprio
import tailcopy as TCP
import shapes as SH
import xgen as XG
os.chdir(_cwd)
import corpus as CO
import features, model, apply as AP, scratchlead as SL, scratch as SC

mask, match, skipws = RL.mask, RL.match, RL.skipws
ORIG = re.compile(r'// ORIGINAL: [^\n]*')
P_MODEL = model.params(model.DEFAULT)
SC_MODEL = SC.MODELS['v3']
W = dict(hunks=float(os.environ.get('SR_WH', '2')), count=float(os.environ.get('SR_WN', '4')),
         callee=float(os.environ.get('SR_WC', '3')), gap=float(os.environ.get('SR_WG', '3')),
         scratch=float(os.environ.get('SR_WS', '1')),
         ninst=float(os.environ.get('SR_WI', '3')))     # v10: instruction count distance (a folded shape)
NEAR = int(os.environ.get('SR_NEAR', '12'))
FOCUS = [x for x in os.environ.get('SR_FOCUS', '').split(',') if x]
GENS = ['rules', 'fnbeam', 'dename', 'armswap', 'latch', 'copy', 'condsplit', 'conjswap', 'cmpflip', 'tail', 'tc', 'swcase',
        'latch1']
# tailcopy.py's committed families (a64339adda); SR_TC widens it (e.g. +swhoist,ghoist,jin,jout)
TC_FAMS = set(os.environ.get('SR_TC', 'sink,sinkd,hoist,swsink,gsink').split(','))
# rules.py rules that change names/calls the image decides (labelraw/expand/contract are helper-level spellings;
# kept, the structural key refuses a wrong call multiset)
RULE_NAMES = sorted(r for r in RL.RULES if not r.startswith('dename'))   # dename runs as its own family
FB_RULES = dict(assigntest=FB.rule_assigntest, localreuse=FB.rule_localreuse, localsplit=FB.rule_localsplit,
                inlineidx=FB.rule_inlineidx, neqzero=FB.rule_neqzero, perarm=FB.rule_perarm)


# ------------------------------------------------------------------------------------------------ tail family
SIMPLE = re.compile(r'[ \t]+[^;{}\n]*;[ \t]*$')
DECL = re.compile(r'\s*(?:const |unsigned |signed |static |struct |volatile )*[A-Za-z_][\w:]*(?:<[^>]*>)?(?:[ \*&]+)\w+\s*(?:=[^=][^;]*|\[[^\]]*\])?;\s*$')
JUMP = re.compile(r'\s*(return|break|continue|goto)\b')
KWS = {'return', 'if', 'else', 'while', 'for', 'do', 'switch', 'case', 'default', 'goto', 'break', 'continue', 'sizeof',
       'delete', 'new'}


def _chain(mt, s):
    """an if chain starting at s (`if`): ([(cond0, cond1, blk0, blk1)], final_else (blk0, blk1) | None, end) with
    every arm braced, else None"""
    arms = []
    p = s
    while True:
        p0 = skipws(mt, p + 2)
        if p0 >= len(mt) or mt[p0] != '(':
            return None
        p1 = match(mt, p0, '(', ')')
        if p1 < 0:
            return None
        b0 = skipws(mt, p1 + 1)
        if b0 >= len(mt) or mt[b0] != '{':
            return None
        b1 = match(mt, b0, '{', '}')
        if b1 < 0:
            return None
        arms.append((p0, p1, b0, b1))
        e = skipws(mt, b1 + 1)
        if mt[e:e + 4] == 'else' and not (mt[e + 4:e + 5].isalnum() or mt[e + 4:e + 5] == '_'):
            q = skipws(mt, e + 4)
            if mt[q:q + 2] == 'if' and not (mt[q + 2:q + 3].isalnum() or mt[q + 2:q + 3] == '_'):
                p = q
                continue
            if q < len(mt) and mt[q] == '{':
                q1 = match(mt, q, '{', '}')
                if q1 < 0:
                    return None
                return arms, (q, q1), q1 + 1
            return None
        return arms, None, b1 + 1


def _ids(s):
    return {x for x in re.findall(r'[A-Za-z_]\w*', s) if x not in KWS}


def _declares(mt_arm, ids):
    for v in ids:
        if re.search(r'(?<![\w.>])(?:[A-Za-z_][\w:]*(?:<[^>]*>)?)[\s\*&]+%s\s*(?:=[^=]|;|\[|,|\))' % re.escape(v), mt_arm):
            m = re.search(r'([A-Za-z_]\w*)[\s\*&]+%s\s*(?:=[^=]|;|\[|,|\))' % re.escape(v), mt_arm)
            if m and m.group(1) not in KWS:
                return True
    return False


def _last_stmt_jump(mt, b0, b1):
    """the arm's last statement is an unconditional jump. The statement starts after the previous `;`, `{` or
    `}` (mt is masked), so `if (Lock(..) != DD_OK)\\n return;` is an if statement, not a jump: that arm can
    fall through and needs its copy (r51-e sub_5cc940; a missing copy changed behaviour)"""
    body = mt[b0 + 1:b1].rstrip()
    if not body.endswith(';'):
        return False
    k = max(body.rfind(';', 0, len(body) - 1), body.rfind('{'), body.rfind('}'))
    return bool(JUMP.match(body[k + 1:]))


def _following(t, mt, end, k):
    """up to k simple statements on the lines after end (the chain's closing brace ends its line)"""
    nl = mt.find('\n', end)
    if nl < 0 or mt[end:nl].strip():
        return None
    out = []
    p = nl + 1
    while len(out) < k:
        q = mt.find('\n', p)
        if q < 0:
            return None
        line = mt[p:q]
        if not line.strip() or line.strip().startswith('#'):
            return None
        if not SIMPLE.match(line) or DECL.match(line) or re.match(r'\s*(case\b|default\b|\w+\s*:(?!:))', line) \
                or re.match(r'\s*(if|else|for|while|do|switch)\b', line):
            return None
        if '//' in t[p:q] or '/*' in t[p:q]:
            return None
        out.append((p, q))
        p = q + 1
    return out


def _ind(t, p):
    ls = t.rfind('\n', 0, p) + 1
    return re.match(r'[ \t]*', t[ls:]).group(0)


def tail_sites(t, addr):
    lo, hi, _, _ = fnsweep.span(t, addr)
    mt = mask(t)
    b = mt.find('{', mt.find('\n', lo))
    out = []
    for m in re.finditer(r'\bif\b', mt[b:hi]):
        s = b + m.start()
        ls = mt.rfind('\n', 0, s)
        pre = mt[ls + 1:s]
        if pre.strip():
            continue                      # an `else if` link or a mid-line if
        ch = _chain(mt, s)
        if not ch:
            continue
        arms, fin, end = ch
        if end > hi:
            continue
        blocks = [(b0, b1) for _, _, b0, b1 in arms] + ([fin] if fin else [])
        ind = pre
        L = t.count('\n', 0, s) + 1
        # tin<k>
        for k in (1, 2, 3):
            st = _following(t, mt, end, k)
            if not st:
                break
            S = [t[p:q].strip() for p, q in st]
            ids = set().union(*[_ids(mt[p:q]) for p, q in st])
            if any(_declares(mt[b0:b1], ids) for b0, b1 in blocks):
                break
            if any(re.match(r'(return|break|continue|goto)\b', x) for x in S[:-1]):
                break
            edits = []
            for b0, b1 in blocks:
                if _last_stmt_jump(mt, b0, b1):
                    continue
                ai = _ind(t, b1) + '    '
                # insert before the closing brace's line
                cl = t.rfind('\n', 0, b1)
                ins = ''.join('\n' + ai + x for x in S)
                edits.append((cl, cl, ins))
            if not fin:
                edits.append((end, end, ' else {' + ''.join('\n' + ind + '    ' + x for x in S) + '\n' + ind + '}'))
            edits.append((st[0][0] - 1, st[-1][1], ''))
            out.append(('tail', 'tin%d@L%d' % (k, L), edits))
        # tout<k>
        if fin and len(blocks) >= 2:
            tails = []
            for b0, b1 in blocks:
                lines = []
                cl = t.rfind('\n', 0, b1)
                if mt[cl + 1:b1].strip():
                    tails = None
                    break
                q = cl
                while len(lines) < 3:
                    p = mt.rfind('\n', 0, q)
                    if p < b0:
                        break
                    line = mt[p + 1:q]
                    if not SIMPLE.match(line) or DECL.match(line) or re.match(r'\s*(case\b|default\b|\w+\s*:(?!:))', line) \
                            or '//' in t[p + 1:q] or '/*' in t[p + 1:q]:
                        break
                    lines.insert(0, (p + 1, q))
                    q = p
                tails.append(lines)
            if tails:
                for k in (1, 2, 3):
                    if any(len(x) < k for x in tails):
                        break
                    txt = [[' '.join(t[p:q].split()) for p, q in x[-k:]] for x in tails]
                    if any(x != txt[0] for x in txt):
                        break
                    ids = set().union(*[_ids(mt[p:q]) for p, q in tails[0][-k:]])
                    rest = [(b0, x[-k][0]) for (b0, b1), x in zip(blocks, tails)]
                    if any(_declares(mt[a:c], ids) for a, c in rest):
                        break
                    if any(re.match(r'(return|break|continue|goto)\b', x) for x in txt[0][:-1]):
                        break
                    edits = [(x[-k][0] - 1, x[-1][1], '') for x in tails]
                    edits.append((end, end, ''.join('\n' + ind + x for x in txt[0])))
                    out.append(('tail', 'tout%d@L%d' % (k, L), edits))
        # elif: `else { if-chain }` -> `else if-chain`
        if fin:
            q0, q1 = fin
            inner = mt[q0 + 1:q1].strip()
            if inner.startswith('if'):
                s2 = mt.find('if', q0 + 1)
                ch2 = _chain(mt, s2)
                if ch2 and not mt[ch2[2]:q1].strip() and not mt[q0 + 1:s2].strip():
                    # de-indent the inner chain by one level
                    body = t[s2:ch2[2]]
                    ii = _ind(t, s2)
                    body = body.replace('\n' + ii, '\n' + ii[:-4] if len(ii) >= 4 else '\n')
                    out.append(('tail', 'elif@L%d' % (t.count('\n', 0, s2) + 1), [(q0, q1 + 1, body)]))
    # `else if-chain` -> `else { if-chain }`
    for m in re.finditer(r'\belse\s+if\b', mt[b:hi]):
        q = b + m.start() + m.group(0).rfind('if')
        ch2 = _chain(mt, q)
        if not ch2 or ch2[2] > hi:
            continue
        ind = _ind(t, b + m.start())
        body = t[q:ch2[2]].replace('\n', '\n    ')
        out.append(('tail', 'unelif@L%d' % (t.count('\n', 0, q) + 1), [(q, ch2[2], '{\n' + ind + '    ' + body + '\n' + ind + '}')]))
    # label readers
    for m in re.finditer(r'\b(label_text|label_get)\(', mt[b:hi]):
        s = b + m.start(1)
        rep = 'label_get' if m.group(1) == 'label_text' else 'label_text'
        out.append(('tail', 'lbl:%s@L%d' % (rep, t.count('\n', 0, s) + 1), [(s, s + len(m.group(1)), rep)]))
    return out


# --------------------------------------------------------------------------------------------- the pooled set
def _apply(t, edits):
    for s, e, rep in sorted(edits, key=lambda c: (-c[0], -c[1])):
        t = t[:s] + rep + t[e:]
    return t


def _patch(t, v):
    """full-text variant -> one (s, e, rep) patch"""
    n = min(len(t), len(v))
    a = 0
    while a < n and t[a] == v[a]:
        a += 1
    b = 0
    while b < n - a and t[-1 - b] == v[-1 - b]:
        b += 1
    return [(a, len(t) - b, v[a:len(v) - b])]


def candidates(t, addr, gens=GENS, errors=None):
    """[(gen, label, edits)] on text t; edits are non-overlapping (s, e, rep) patches of t"""
    lo, hi, _, _ = fnsweep.span(t, addr)
    mt = None
    out = []

    def err(g, e):
        if errors is not None:
            errors[g] = '%s: %s' % (type(e).__name__, str(e)[:120])
    for g in gens:
        try:
            if g == 'rules':
                mt = mt or mask(t)
                for r in RULE_NAMES:
                    for c in RL.RULES[r](t, mt, lo):
                        s, e, rep, label = c[:4]
                        if lo <= s and e <= hi:
                            out.append((g, '%s@L%d' % (label, t.count('\n', 0, s) + 1), [(s, e, rep)]))
            elif g == 'fnbeam':
                mt = mt or mask(t)
                for r, fn in FB_RULES.items():
                    for c in fn(t, mt, lo):
                        s, e, rep, label = c[:4]
                        if lo <= s and e <= hi:
                            out.append((g, '%s@L%d' % (label, t.count('\n', 0, s) + 1), [(s, e, rep)]))
            elif g == 'dename':
                for c in DN.sites(t, addr, ['use', 'before', 'reuse', 'name', 'move']):
                    out.append((g, '%s@L%d' % (c[3], t.count('\n', 0, c[4]) + 1), [(c[0], c[1], c[2])]))
            elif g == 'armswap':
                for s, e, rep, lab in AS.variants(t, addr):
                    out.append((g, lab, [(s, e, rep)]))
            elif g == 'latch':
                for s, e, rep, lab in LS.variants(t, addr)[0]:
                    out.append((g, lab, [(s, e, rep)]))
            elif g == 'copy':
                for lab, v, at in CS.candidates(t, addr, 'FNBCXJS')[0]:
                    out.append((g, lab, _patch(t, v)))
            elif g == 'condsplit':
                for ed, lab in CD.sites(t, addr):
                    out.append((g, lab, list(ed)))
            elif g == 'conjswap':
                for lab, v in CJ.variants(t, addr)[0]:
                    out.append((g, lab, _patch(t, v)))
            elif g == 'cmpflip':
                for s, e, rep, lab in CF.sites(t, addr):
                    out.append((g, lab, [(s, e, rep)]))
            elif g == 'tail':
                out += tail_sites(t, addr)
            elif g == 'tc':
                for k, v, _lines, _code, _prio in TCP.variants(t, addr):
                    if k.split(':')[0] in TC_FAMS:
                        out.append((g, k, _patch(t, v)))
            elif g in ('swcase', 'latch1'):
                for _g, lab, v in SH.variants(t, addr, (g,)):
                    out.append((g, lab, _patch(t, v)))
            elif g in XG.XGENS:
                out += XG.sites(t, addr, (g,))
        except Exception as e:
            err(g, e)
    res = []
    seen = set()
    for g, lab, ed in out:
        if any(not (lo <= s and e <= hi) for s, e, _ in ed):
            continue
        if any(ORIG.findall(t[s:e]) != ORIG.findall(r) or ('BYTE_EXACT' in t[s:e]) != ('BYTE_EXACT' in r) for s, e, r in ed):
            continue
        idn = ident(t, g, ed)
        if idn in seen:
            continue
        seen.add(idn)
        res.append((g, lab, ed))
    return res


def ident(t, g, ed):
    """position-independent identity: generator, replaced texts and replacements (whitespace collapsed)"""
    return (g,) + tuple((' '.join(t[s:e].split()), ' '.join(r.split())) for s, e, r in sorted(ed))


# ------------------------------------------------------------------------------------------------ evaluation
_LANE = None


def _init(q):
    global _LANE
    _LANE = q.get()


def _cursor_values(I, O, rows):
    """paired scratch cursor values in different registers + one-side cursor values"""
    ri, ro = {}, {}
    ni = no = 0
    for n, (k, o, c) in enumerate(rows):
        if o is not None:
            ri[ni] = n
            ni += 1
        if c is not None:
            ro[no] = n
            no += 1
    vi = {ri[w['defs'][0]]: w for w, p, nf in I[2] if w['defs'][0] in ri}
    vo = {ro[w['defs'][0]]: w for w, p, nf in O[2] if w['defs'][0] in ro}
    dis = same = 0
    for n in set(vi) & set(vo):
        if vi[n].get('cls') != 'cur' and vo[n].get('cls') != 'cur':
            continue
        if vi[n]['reg'] == vo[n]['reg']:
            same += 1
        else:
            dis += 1
    one = sum(1 for n in set(vi) ^ set(vo) if (vi.get(n) or vo.get(n)).get('cls') == 'cur')
    return dis, one, same


def alloc_metrics(f):
    """the allocator model's agreement of our compile with the image (smaller is closer)"""
    out = dict(callee=0, cand=0, gap=0.0, disputes=0, scratch=0, scratch_one=0, scratch_same=0, model_ok=None)
    try:
        r = AP.analyse_fn(f, P_MODEL)
    except Exception:
        r = None
    if r:
        fi = features.analyse(f, 'image')
        fo = features.analyse(f, 'ours')
        m = AP.match_units(fi, fo, f['rows'])
        out['callee'] = sum(1 for p, q in m.items() if not fi['units'][p]['fixed'] and fi['units'][p]['reg'] != fo['units'][q]['reg'])
        out['cand'] = len(r['only_i']) + len(r['only_o'])
        out['disputes'] = len(r['disputes'])
        out['gap'] = sum(min(1.0, max(0.0, d['gap']) / max(1.0, abs(d['lead']['score']))) if d['gap'] > 0 else 1.0
                         for d in r['disputes'])
        out['model_ok'] = (r['image_ok'], r['ours_ok'])
        out['dispute_names'] = sorted('%s<%s' % (d['lead']['name'] or d['lead']['role'][:16], d['lag']['name'] or d['lag']['role'][:16])
                                      for d in r['disputes'])
    try:
        I = SL.side(f, SC_MODEL, 'image')
        O = SL.side(f, SC_MODEL, 'ours')
        if I and O:
            out['scratch'], out['scratch_one'], out['scratch_same'] = _cursor_values(I, O, f['rows'])
    except Exception:
        pass
    return out


def evaluate(job):
    """job = (unit, addr, text, tag) -> result dict or None (does not compile / no symbol)"""
    unit, addr, text, tag = job
    pfx = _LANE if _LANE is not None else int(fe.PFX)
    path = '%s/sr_%s.cpp' % (fe.SCR, pfx)
    open(path, 'w', encoding='latin-1').write(text)
    try:
        c, cod, err = CO.compile_both(unit, path, pfx, addr)   # reduced unit (slim.py) unless FE_SLIM=0
    except Exception as e:
        return dict(tag=tag, error='compile %r' % e)
    if c is None:
        return dict(tag=tag, error=(err or '')[-300:])
    r = fe.evaluate(c, text, addr)
    if 'error' in r:
        return dict(tag=tag, error=r['error'])
    sym, lo, hi = fe.ident(text, addr)
    try:
        s = c.function(sym)
    except Exception:
        return dict(tag=tag, error='nosymbol')
    sec = c.sections[s.section - 1]
    h = hashlib.md5(bytes(sec.data))
    for off, si, ty in sorted(sec.relocations):
        sy = c.symbols.get(si)
        h.update(('%d:%s:%d;' % (off, sy.name if sy else si, ty)).encode())
    img = fe.imgbytes(lo, hi)
    b = [i.mnemonic for i in fe.md.disasm(sec.data, 0) if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    a = [i.mnemonic for i in fe.md.disasm(img, lo) if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    ca = collections.Counter(sdeck.toks(a))
    cb = collections.Counter(sdeck.toks(b))
    cnt = sum(abs(ca[k] - cb[k]) for k in set(ca) | set(cb))
    hunks = sum(1 for op in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if op[0] != 'equal')
    try:
        named = CL.named_diff(c, text, addr)
    except Exception:
        named = None
    try:
        eh = sdeck.ehdist(lo, c, sym)
    except Exception:
        eh = 0
    frame = abs(CF.frame(bytes(sec.data)) - CF.frame(img))
    am = dict(callee=0, cand=0, gap=0.0, scratch=0, scratch_one=0)
    dlines = []
    if not r['exact']:
        items = CO.cod_items(cod, r['sym']) if cod else None
        F = regprio.Func(items) if items else None
        if F and tag == 'base':
            lm = {off: ln for off, ln, tx in F.ins}
            last = None
            ds = set()
            for k_, o_, c_ in r['rows']:
                if c_ is not None and c_[0] in lm:
                    last = lm[c_[0]]
                if k_ != '  ' and last is not None:
                    ds.add(last)
            dlines = sorted(ds)
        f = dict(sym=r['sym'], exact=r['exact'], diff=r['diff'], lo=r['lo'], rows=r['rows'],
                 cod=(F.ins, dict(F.labels), {k: list(v) for k, v in F.tables.items()}) if F else None)
        if f['cod']:
            am = alloc_metrics(f)
    return dict(tag=tag, exact=r['exact'], rows=r['diff'], ninst=abs(r['img'] - r['ours']), eh=eh, named=999 if named is None else named, frame=frame,
                count=cnt, hunks=hunks, hash=h.hexdigest(), dlines=dlines, **am)


def J(r):
    return (r['rows'] + W['hunks'] * r['hunks'] + W['count'] * r['count'] + W['callee'] * (r['callee'] + r['cand'])
            + W['gap'] * r['gap'] + W['scratch'] * (r['scratch'] + 0.5 * r['scratch_one'])
            + W['ninst'] * r.get('ninst', 0))


def key(r):
    """smaller is better; None/error last"""
    if r is None or 'error' in r:
        return (1e9,)
    if r['exact']:
        return (-1,)
    return (r['eh'], r['named'], r['frame'], J(r), r['rows'])


def struct(r):
    return (r['eh'], r['named'], r['frame'], r['count'], r['hunks'])


def verified_better(r, b):
    """an fe-level improvement (what a caller may keep): a higher rung fixed, or the same rungs and fewer rows"""
    if r is None or 'error' in r:
        return False
    if r['exact']:
        return True
    sr, sb = struct(r), struct(b)
    if sr[:3] != sb[:3]:
        return sr[:3] < sb[:3]
    if sr[3] != sb[3]:
        return sr[3] < sb[3] and r['rows'] <= b['rows'] + 10
    return r['rows'] < b['rows']


class Runner:
    def __init__(self, jobs, base):
        import multiprocessing as mp
        ctx = mp.get_context('fork')
        q = ctx.Queue()
        for k in range(jobs):
            q.put(base + k)
        self.pool = ctx.Pool(jobs, initializer=_init, initargs=(q,))
        self.n = 0

    def run(self, jobs):
        self.n += len(jobs)
        return self.pool.map(evaluate, jobs, chunksize=1)

    def close(self):
        self.pool.terminate()


def fmt(r):
    if r is None or 'error' in r:
        return 'ERR %s' % ((r or {}).get('error', '?')[:60].replace('\n', ' '))
    if r['exact']:
        return 'EXACT'
    return 'eh %d calls %d frame %d cnt %d hunks %d rows %d ni %d | callee %d cand %d gap %.2f scratch %d/%d | J %.1f' % (
        r['eh'], r['named'], r['frame'], r['count'], r['hunks'], r['rows'], r.get('ninst', 0), r['callee'], r['cand'], r['gap'],
        r['scratch'], r['scratch_one'], J(r))


def near(t, ed, D):
    if not D:
        return 999
    import bisect
    L = t.count('\n', 0, min(e[0] for e in ed)) + 1
    i = bisect.bisect_left(D, L)
    return min([abs(L - D[j]) for j in (i - 1, i) if 0 <= j < len(D)] or [999])


def fam(step):
    g, lab = step[0], step[1]
    if g in ('tail', 'tc', 'swcase') or (g == 'dename' and re.match(r'dename-(before|all)', lab)):
        return 0
    if g == 'dename' and re.match(r'dename-(name|use)', lab):
        return 0.5
    if g in ('dename', 'copy', 'condsplit'):
        return 1
    return 2


def search(R, unit, addr, t0, depth=3, width=6, evals=300, same=6, nearw=6, per_state=120, secs=None, gens=GENS, verbose=True,
           rowsw=int(os.environ.get('SR_ROWSW', '3'))):
    t_start = time.time()
    unit = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
    base = R.run([(unit, addr, t0, 'base')])[0]
    log = dict(unit=unit, addr='0x%08X' % addr, base=base, evals=1, levels=[])
    if base is None or 'error' in base:
        log['error'] = 'base: %s' % (base or {}).get('error')
        return log, None
    if verbose:
        print('BASE 0x%08X %s' % (addr, fmt(base)), flush=True)
    if base['exact']:
        log['exact'] = True
        return log, None
    D = base.get('dlines') or []
    seen_text = {hashlib.md5(t0.encode('latin-1', 'replace')).hexdigest()}
    code_best = {base['hash']: key(base)}
    d1 = {}                       # ident -> result at depth 1
    d1lab = {}                    # (generator, label) -> result at depth 1 (an identity that names a whole loop
                                  # or chain changes when an edit lands inside it; its label does not)
    moved = set()                 # idents that changed the emitted code at depth 1
    beam = [(t0, [], base)]
    best = (t0, [], base)
    nev = 1
    errs = {}
    for d in range(1, depth + 1):
        if evals - nev <= 0 or (secs and d > 1 and time.time() - t_start >= secs):
            break                 # before regenerating every beam state's candidates
        per = []
        for st_text, path, pr in beam:
            jobs = []
            meta = []
            per.append((jobs, meta))
            cs = candidates(st_text, addr, gens, errs)
            pri = []
            for g, lab, ed in cs:
                idn = ident(st_text, g, ed)
                if any(idn == p[2] for p in path):
                    continue
                v = _apply(st_text, ed)
                hv = hashlib.md5(v.encode('latin-1', 'replace')).hexdigest()
                if hv in seen_text:
                    continue
                if idn not in d1 and (g, lab) in d1lab and verified_better(d1lab[(g, lab)], base):
                    d1[idn] = d1lab[(g, lab)]     # same step, re-spelled by the parent's edit
                if d == 1:
                    rank = 0
                elif idn not in d1 or verified_better(d1[idn], base):
                    rank = 0             # a site the parent created (or changed): why a neutral parent is expanded;
                                         # or a depth-1 win to combine (ranked first by its depth-1 key)
                elif idn in moved:
                    rank = 1
                else:
                    rank = 2             # flat alone at depth 1
                dist = near(st_text, ed, D)
                pri.append((rank, g, lab, ed, idn, v, hv, dist))
            if d == 1 and (FOCUS or os.environ.get('SR_NEARFIRST', '0') == '1'):
                # steering (v10): sites naming a focus identifier (SR_FOCUS, e.g. from inverse.py's NEED lines),
                # then sites near a differing row, then generator order
                def _fk(x):
                    txt = ' '.join(st_text[s_:e_] + ' ' + r_ for s_, e_, r_ in x[3])
                    return (not any(re.search(r'\b%s\b' % re.escape(f), txt) for f in FOCUS), x[7] > NEAR)
                pri.sort(key=_fk)
            if d > 1:
                # depth-1 wins first (each beam state gets only budget / beam of its children), then near sites
                def _pk(x):
                    win = x[4] in d1 and verified_better(d1[x[4]], base)
                    return (not win, key(d1[x[4]]) if win else (), x[7] > NEAR, x[0], key(d1.get(x[4])))
                pri.sort(key=_pk)
                pri = pri[:per_state]
            for rank, g, lab, ed, idn, v, hv, dist in pri:
                jobs.append((unit, addr, v, hv))
                meta.append((path + [(g, lab, idn, dist)], v, idn, st_text, g, ed))
        # interleave the states; a text queued by two states is evaluated once, for the first state that reaches it
        # within the budget (marking it seen when queued let a truncated job hide a reachable one)
        jobs = []
        meta = []
        for i in range(max([len(j) for j, m in per] or [0])):
            for j, m in per:
                if i < len(j) and j[i][3] not in seen_text:
                    seen_text.add(j[i][3])
                    jobs.append(j[i][:3] + (len(jobs),))
                    meta.append(m[i])
        budget = evals - nev
        if d > 1 and os.environ.get('SR_SPLIT', '1') == '1':
            budget = budget // (depth - d + 1)     # leave the deeper levels their share
        if secs and d > 1:
            el = time.time() - t_start
            budget = min(budget, int((secs - el) / max(rate, 0.01)))
        if budget <= 0:
            break
        if len(jobs) > budget:
            # keep the order (ranked per state), interleave states; the cut texts stay unseen
            for j_ in jobs[budget:]:
                seen_text.discard(hashlib.md5(j_[2].encode('latin-1', 'replace')).hexdigest())
            jobs = jobs[:budget]
            meta = meta[:budget]
        if not jobs:
            break
        t_run = time.time()
        res = R.run(jobs)
        rate = (time.time() - t_run) / max(1, len(jobs))      # wall seconds per candidate on all lanes
        nev += len(jobs)
        kids = []
        for (path, v, idn, pt, g, ed), r in zip(meta, res):
            if r is None or 'error' in r:
                continue
            if d == 1:
                d1[idn] = r
                d1lab[(g, path[-1][1])] = r
                if r['hash'] != base['hash']:
                    moved.add(idn)
            kids.append((key(r), v, path, r))
            if key(r) < key(best[2]):
                best = (v, path, r)
        kids.sort(key=lambda x: x[0])
        lv = dict(depth=d, evaluated=len(jobs), ok=len(kids), best=[(fmt(r), [p[1] for p in path]) for k, v, path, r in kids[:5]])
        log['levels'].append(lv)
        if verbose:
            print('DEPTH %d evaluated %d (ok %d) total %d  %.0fs' % (d, len(jobs), len(kids), nev, time.time() - t_start), flush=True)
            for k, v, path, r in kids[:4]:
                print('   %s  <- %s' % (fmt(r), ' + '.join('%s:%s' % (p[0], p[1]) for p in path)), flush=True)
        if best[2]['exact']:
            break
        # next beam: distinct emitted code first, then neutral same-code states; among equal keys the parent
        # families of the two-step results first (dename before/all/name/use, tail) and one generator at a time
        nb = []
        sc = []
        hs = set()
        npick = collections.Counter()
        pool = list(kids)
        while pool and (len(nb) < width or len(sc) < same):
            j = min(range(len(pool)), key=lambda i: (pool[i][0], npick[pool[i][2][-1][0]], fam(pool[i][2][-1])))
            k, v, path, r = pool.pop(j)
            if r['hash'] == base['hash'] or r['hash'] in hs:
                if len(sc) < same and fam(path[-1]) < 1:
                    sc.append((v, path, r))
                    npick[path[-1][0]] += 1
                continue
            if r['hash'] in code_best and code_best[r['hash']] < k:
                continue
            if len(nb) < width:
                hs.add(r['hash'])
                code_best[r['hash']] = k
                nb.append((v, path, r))
                npick[path[-1][0]] += 1
        # locality slots: states whose edit sits within NEAR source lines of a differing row of the base, even
        # when worse alone (draw_intel: the tail copy and the label reader are each worse, together exact)
        nl = []
        inb = {id(x[0]) for x in nb + sc}
        for k, v, path, r in kids:
            if len(nl) >= nearw:
                break
            if path[-1][3] <= NEAR and r['hash'] not in hs and r['hash'] != base['hash'] and id(v) not in inb:
                hs.add(r['hash'])
                nl.append((v, path, r))
        # rows slots: the lowest-J states regardless of the (EH, calls, frame) rungs when they cut the base's rows by
        # a quarter or more (find_line_break_l: the per-case switch halves the rows but splits a cross-jumped call
        # until the while (1) latch joins it again)
        nr = []
        inb = {id(x[0]) for x in nb + sc + nl}
        for k, v, path, r in sorted(kids, key=lambda x: (J(x[3]) if not x[3]['exact'] else -1)):
            if len(nr) >= rowsw:
                break
            if r['rows'] <= 0.75 * base['rows'] and r['hash'] not in hs and r['hash'] != base['hash'] and id(v) not in inb:
                hs.add(r['hash'])
                nr.append((v, path, r))
        beam = nb + sc + nl + nr
        if not beam:
            break
        if verbose:
            print('   beam: %s' % ' | '.join('+'.join(p[1] for p in path) for v, path, r in beam), flush=True)
    log['evals'] = nev
    log['secs'] = round(time.time() - t_start, 1)
    log['gen_errors'] = errs
    b_text, b_path, b_res = best
    log['best'] = dict(res=b_res, path=[(p[0], p[1]) for p in b_path], verified=verified_better(b_res, base))
    log['exact'] = bool(b_res.get('exact'))
    # step-by-step revalidation of a composite
    if b_path:
        tt = t0
        ok = True
        for g, lab, idn, _d in b_path:
            cs = candidates(tt, addr, [g])
            hit = next((ed for g2, l2, ed in cs if ident(tt, g2, ed) == idn), None)
            if hit is None:
                ok = False
                break
            tt = _apply(tt, hit)
        log['best']['revalidated'] = ok and tt == b_text
    if verbose:
        print('BEST 0x%08X %s  <- %s  verified=%s revalidated=%s  evals %d  %.0fs' % (
            addr, fmt(b_res), ' + '.join('%s:%s' % p[:2] for p in b_path) or '(base)', log['best']['verified'],
            log['best'].get('revalidated'), nev, log['secs']), flush=True)
    return log, (b_text if b_path else None)


def probe_check(R, unit, addr, log, nt, gens):
    """v10: the probe declarations move the unit's front-end symbol counter (MATCHING_GUIDE 2.5), so a result found
    on a probed base is re-measured without them when no step uses a probe; a difference means the result is
    (partly) a counter tie: re-sweep the unit's pads (analysis/unitpad.py) with the edit before keeping it."""
    if not ({'cw', 'acc'} & set(gens)) or not nt:
        return nt
    steps = log.get('best', {}).get('path') or []
    if any(st[0] in ('cw', 'acc') for st in steps):
        log['probe_lead'] = True
        return nt
    clean = XG.deprobe(nt)
    r = R.run([(unit, addr, clean, 'clean')])[0]
    log['clean_rows'] = None if (r is None or 'error' in r) else r['rows']
    print('CLEAN 0x%08X rows without the probes: %s (probed %s)' % (addr, log['clean_rows'], (log['best'].get('res') or {}).get('rows')),
          flush=True)
    return clean


def unit_exact(unit, text):
    path = '%s/sr_main.cpp' % fe.SCR
    open(path, 'w', encoding='latin-1').write(text)
    c, err = fe.compile_unit(unit, path, str(int(os.environ.get('FE_PFX_BASE', '10'))))
    if c is None:
        return None
    out = set()
    for m in re.finditer(r'// ORIGINAL: 0x([0-9A-F]{8})', text):
        try:
            if fe.evaluate(c, text, int(m.group(1), 16)).get('exact'):
                out.add(int(m.group(1), 16))
        except Exception:
            pass
    return out


def unit_lost(unit, t, nt, addr):
    """fe-exact functions of the unit (other than addr) that the rewrite loses"""
    a, b = unit_exact(unit, t), unit_exact(unit, nt)
    if a is None or b is None:
        return ['compile']
    return ['0x%08X' % x for x in sorted(a - b) if x != addr]


def unit_text(unit, src=None):
    unit = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
    return unit, open(src or (fe.R + '/' + unit), encoding='latin-1').read()


def show_diff(a, b, n=2):
    return ''.join(difflib.unified_diff(a.splitlines(True), b.splitlines(True), n=n))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--sites', nargs=2)
    ap.add_argument('--fn', nargs=2)
    ap.add_argument('--tree', nargs=2)
    ap.add_argument('--src')
    ap.add_argument('--depth', type=int, default=3)
    ap.add_argument('--width', type=int, default=6)
    ap.add_argument('--evals', type=int, default=300)
    ap.add_argument('--secs', type=float)
    ap.add_argument('--same', type=int, default=6)
    ap.add_argument('--per-state', type=int, default=120)
    ap.add_argument('--gens', default=','.join(GENS))
    ap.add_argument('--only', default='')
    ap.add_argument('--skip', default='')
    ap.add_argument('--max-rows', type=int, default=100000)
    ap.add_argument('--write', action='store_true')
    ap.add_argument('--json')
    a = ap.parse_args()
    gens = a.gens.split(',')
    if a.sites:
        unit, t = unit_text(a.sites[0], a.src)
        errs = {}
        cs = candidates(t, int(a.sites[1], 16), gens, errs)
        cnt = collections.Counter(g for g, _, _ in cs)
        for g, lab, ed in cs:
            print('%-10s %s' % (g, lab))
        print('sites', len(cs), dict(cnt), 'errors', errs)
        return
    jobs = int(os.environ.get('FE_JOBS', '10'))
    base = int(os.environ.get('FE_PFX_BASE', '10'))
    R = Runner(jobs, base)
    try:
        if a.fn:
            unit, t = unit_text(a.fn[0], a.src)
            if {'cw', 'acc'} & set(gens):
                t = XG.probe(t)
            addr = int(a.fn[1], 16)
            log, nt = search(R, unit, addr, t, depth=a.depth, width=a.width, evals=a.evals, same=a.same, per_state=a.per_state, secs=a.secs, gens=gens)
            nt = probe_check(R, unit, addr, log, nt, gens)
            if 'clean_rows' in log:
                t = XG.deprobe(t)
            if nt:
                print(show_diff(t, nt))
            if a.json:
                json.dump(log, open(a.json, 'w'), indent=1, default=str)
            if a.write and nt and log['best']['verified'] and log['best'].get('revalidated') \
                    and not log.get('probe_lead') and log.get('clean_rows', 0) is not None \
                    and log.get('clean_rows', 0) <= log['best']['res']['rows']:
                open(fe.R + '/' + unit, 'w', encoding='latin-1').write(nt)
                print('WROTE', unit)
            return
        if a.tree:
            src, outdir = a.tree
            os.makedirs(outdir, exist_ok=True)
            logp = os.path.join(outdir, 'log.jsonl')
            done = set()
            if os.path.exists(logp):
                for l in open(logp):
                    try:
                        done.add(json.loads(l)['addr'])
                    except Exception:
                        pass
            d = json.load(open(src))
            fns = [x for x in d if not x['exact'] and not x.get('claimed') and x['diff'] <= a.max_rows]
            only = [x.upper().replace('0X', '').zfill(8) for x in a.only.split(',') if x]
            skip = {x.upper().replace('0X', '').zfill(8) for x in a.skip.split(',') if x}
            if only:
                fns = [x for o in only for x in fns if x['addr'].upper() == o]
            else:
                fns.sort(key=lambda x: x['diff'])
            for x in fns:
                ad = '0x' + x['addr'].upper()
                if ad in done or x['addr'].upper() in skip:
                    continue
                unit, t = unit_text(x['unit'])
                if {'cw', 'acc'} & set(gens):
                    t = XG.probe(t)
                if re.search(r'// ORIGINAL: %s [^\n]*\n(?://[^\n]*\n)*?// compile_context' % ad, t):
                    continue
                print('==== %s %s %s diff %d' % (ad, x['unit'], x['sym'][:50], x['diff']), flush=True)
                try:
                    log, nt = search(R, unit, int(ad, 16), t, depth=a.depth, width=a.width, evals=a.evals, same=a.same, per_state=a.per_state, secs=a.secs, gens=gens)
                except Exception as e:
                    traceback.print_exc()
                    log, nt = dict(addr=ad, unit=x['unit'], error=repr(e)), None
                log['sym'] = x['sym']
                if nt and 'best' in log:
                    nt = probe_check(R, unit, int(ad, 16), log, nt, gens)
                    if 'clean_rows' in log:
                        t = XG.deprobe(t)
                if nt:
                    open(os.path.join(outdir, '%s.cpp' % ad), 'w', encoding='latin-1').write(nt)
                    open(os.path.join(outdir, '%s.diff' % ad), 'w', encoding='latin-1').write(show_diff(t, nt))
                    if a.write and log['best']['verified'] and log['best'].get('revalidated') \
                            and log.get('clean_rows', 0) is not None \
                            and log.get('clean_rows', 0) <= log['best']['res']['rows'] and not log.get('probe_lead'):
                        cur = open(fe.R + '/' + unit, encoding='latin-1').read()
                        lost = unit_lost(unit, t, nt, int(ad, 16))
                        log['lost'] = lost
                        if cur == t and not lost:
                            open(fe.R + '/' + unit, 'w', encoding='latin-1').write(nt)
                            log['written'] = True
                open(logp, 'a').write(json.dumps(log, default=str) + '\n')
    finally:
        R.close()


if __name__ == '__main__':
    main()
