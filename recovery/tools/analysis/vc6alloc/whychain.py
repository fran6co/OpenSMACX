#!/usr/bin/env python3
"""whychain.py: walk a re-split cut back to the decision that made it (BACKEND 100.8, 100.9).

    uv run python whychain.py COLLECT.pkl TRACE.pkl SYM WEB BLOCK PASS [--log LOG] [--src SRC] [--depth N]

COLLECT.pkl is resplit.collect(log, order=True) of a reginverse `--resplit ""` log traced with the r101 hooks;
TRACE.pkl the tracecorpus pickle of the same compile (SYM: a substring of the function's symbol); WEB a label
substring (`_rid`), BLOCK the block whose marker cuts it, PASS the weight pass that ends in the re-split.

The chain, each step with source lines (trace lines + the line offset found from SRC):
  1. the marker(s) carrying the web in BLOCK at that split, and their builder (region / walk / single);
  2. a region-boundary marker: the edge to a block of another region (0x10725570 / 0x107255d1 / 0x1072560b:
     the end of a foreign predecessor; 0x10725518 / 0x10725456: a block start);
  3. that block's region decision in the traced partition (passmodel.partitions): joined through its first
     predecessor that has a region, or opened (no predecessor with a region yet; every tried region already
     holds its free registers);
  4. a pseudo record (an edge block, 65535) that decided it: the split after which it was made (the first edge
     reload, 0x10711d85 from 0x10711d57, that names it in LOG) and the pieces reloaded in it; then why its edge
     crossed a region boundary at the first partition that visits it (step 3 on both ends);
  5. a region opened because the tried regions hold its free registers: the served pieces that hold them
     (pieces served before the trigger whose blocks include the region's blocks) -- a serve-order leaf.
It stops at a serve-order leaf, at pass 1, or after --depth steps. A screen: it reads the traced partitions; it
does not model the pieces."""
import sys, os, re, pickle, argparse, collections
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import passmodel as PM  # noqa: E402

END_FOREIGN = {0x10725570, 0x107255d1, 0x1072560b, 0x1073fdde, 0x1073fe3f, 0x1073fe79}
BLOCK_START = {0x10725518, 0x10725456, 0x1073fd86, 0x1073fcc4}


class Chain:
    def __init__(self, col, tr, log=None, off=0):
        self.col = col; self.tr = tr; self.log = log; self.off = off
        self.parts = {k + 1: steps for k, _, steps in PM.partitions(col)}   # pass -> traced partition steps
        self.S = tr['served']
        self.num = {}
        for steps in self.parts.values():
            for st in steps: self.num.setdefault(st['b'], st['num'])
        self.lines = collections.defaultdict(set)
        for b in tr['blocks']:
            if int(b['npass']) != 1: continue
            for xs in b['refs'].values():
                for x in xs:
                    if len(x) > 3 and x[3] is not None: self.lines[int(b['num'])].add(x[3] + off)
        self._pseudo = None
        self.out = []

    # -- helpers
    def L(self, b):
        ls = sorted(self.lines.get(b, ()))
        return ('L%d' % ls[0] if len(ls) == 1 else 'L%d-%d' % (ls[0], ls[-1])) if ls else 'L?'

    def nm(self, r):
        n = self.num.get(r)
        if n is None: return '?%x' % r
        return 'pseudo(%x)' % r if n == 65535 else 'b%d %s' % (n, self.L(n))

    def say(self, d, s): self.out.append('  ' * d + s); print('  ' * d + s)

    def split(self, p):
        for t in self.col[1][p - 1]:
            if t.get('split'): return t
        return None

    def trig_index(self, p):
        return next((i for i, s in enumerate(self.S) if s['npass'] == p and s['split']), None)

    def step(self, p, rec=None, num=None):
        for st in self.parts.get(p, ()):
            if (rec is not None and st['b'] == rec) or (num is not None and st['num'] == num): return st
        return None

    def region(self, p, rec):
        st = self.step(p, rec=rec)
        return st.get('dec', (None, None))[1] if st else None

    def succs(self, p, rec):
        return [st for st in self.parts.get(p, ()) if rec in (st['preds'] or ())]

    def pseudo_origin(self):
        """pseudo record -> (split count before its first edge reload, [reloaded piece labels]) from LOG"""
        if self._pseudo is not None or not self.log: return self._pseudo or {}
        self._pseudo = {}; n = 0
        rx = re.compile(r'ebx=([0-9a-f]+) .*\[esp\]-M=11d57 ecx=[0-9a-f]+ \[\[ecx\]\+18\]=\S*?"([^"]*)" \[ecx\+4\]=[0-9a-f]+ edx=[0-9a-f]+ \[edx\+1c\]=([0-9a-f]+)(?: \[edx\+40\]=[0-9a-f]+)?(?: .*\[ecx\+1c\]=([0-9a-f]+))?')
        with open(self.log, errors='replace') as f:
            for line in f:
                if line.startswith('B resplit '): n += 1; continue
                if not line.startswith('B reload 11d85'): continue
                m = rx.search(line)
                if not m: continue
                r = int(m.group(1), 16)
                if self.num.get(r) != 65535: continue
                name = m.group(2) or ('tmp%s' % m.group(4) if m.group(4) else '?')
                e = self._pseudo.setdefault(r, [n, []])
                lb = '%s#%s' % (name if name != 'tmp0' else 'const', m.group(3))
                if lb not in e[1]: e[1].append(lb)
        return self._pseudo

    def holders(self, p, blocks, regs):
        """served pieces before pass p's trigger holding one of regs in one of blocks"""
        ti = self.trig_index(p)
        out = []
        for j, s in enumerate(self.S[:ti + 1] if ti is not None else self.S):
            if s['reg'] in regs and set(s['mblocks']) & set(blocks):
                out.append((j, s))
        return out

    # -- the chain
    def why_cut(self, web, block, p, depth=8):
        t = self.split(p)
        if t is None: self.say(0, 'pass %d: no re-split' % p); return
        self.say(0, 'pass %d re-split, trigger %s -> %s; %s cut in b%d %s' % (p, t['name'], t['out'], web, block, self.L(block)))
        mks = [m for m in t.get('mk', ()) if m[1] == block and web in m[0]]
        if not mks:
            self.say(1, 'no marker carrying %s in b%d at this split: why the block shares its region' % (web, block))
            self.why_joined(p, block, 2)
            return
        for lb, b, origin, mtup, caller, stmt, live in mks:
            kind = 'end of a foreign predecessor' if caller in END_FOREIGN else 'block start' if caller in BLOCK_START else ''
            self.say(1, 'marker %x carries %s: %s (builder caller %x%s)' % (mtup, lb, origin, caller, ', ' + kind if kind else ''))
        m = mks[0]
        if m[2] != 'region': self.say(1, 'leaf: a %s marker (BACKEND 61.6/75.5); not walked further' % m[2]); return
        st = self.step(p, num=block)
        if st is None: self.say(1, 'b%d not in the traced partition' % block); return
        rb = self.region(p, st['b'])
        if m[4] in BLOCK_START:
            self.explain(p, st['b'], 1, depth, set())
            return
        for s2 in self.succs(p, st['b']):
            r2 = self.region(p, s2['b'])
            if r2 != rb:
                self.say(1, 'edge b%d (region %s) -> %s (region %s): a region boundary' % (block, rb, self.nm(s2['b']), r2))
                self.explain(p, s2['b'], 2, depth, set())

    def why_joined(self, p, block, d):
        """a missing cut: the block's region, its predecessors' regions, and what would make it open a region of its
        own (its free registers all held by the region it joins)"""
        st = self.step(p, num=block)
        if st is None: self.say(d, 'b%d is not visited by this partition (the starved webs are not live there)' % block); return
        dec = st.get('dec')
        self.say(d, 'b%d %s: region %s, held %s, free %s' % (block, self.L(block), dec and dec[1], sorted(st['held']), sorted(st['free'])))
        for x in st['preds'] or []:
            self.say(d + 1, 'predecessor %s: region %s' % (self.nm(x), self.region(p, x)))
        if dec and dec[0] == 'gj' and st['xs']:
            r = dec[1]; h = st['xs'][-1][1]
            need = sorted(set(st['free']) - set(h))
            blocks = [s['num'] for s in self.parts[p] if s.get('dec') and s['dec'][1] == r and s['num'] != 65535]
            self.say(d + 1, 'it joins region %d (held %s when tried): a boundary here needs %s also held in region %d (%s) '
                            'before this block is visited, or held in b%d itself' % (r, sorted(h), need, r, _rng(blocks), block))
            ti = self.trig_index(p)
            for reg in need:
                c = [(j, sv) for j, sv in enumerate(self.S) if sv['reg'] == reg and block in sv['mblocks']]
                self.say(d + 2, '%s in b%d: %s' % (reg, block, '; '.join('%s (pass %d, prio %s%s)' % (
                    sv['label'], sv['npass'], sv['prio'], ', after the trigger' if ti is not None and j > ti else '') for j, sv in c[:4]) or 'no served piece'))
        for s2 in self.succs(p, st['b']):
            self.say(d + 1, 'successor %s: region %s' % (self.nm(s2['b']), self.region(p, s2['b'])))

    def explain(self, p, rec, d, depth, seen):
        if d > depth or (p, rec) in seen: self.say(d, '...'); return
        seen.add((p, rec))
        st = self.step(p, rec=rec)
        if st is None: self.say(d, '%s: not visited by pass %d\'s partition' % (self.nm(rec), p)); return
        dec = st.get('dec')
        held = sorted(st['held'])
        if dec is None: self.say(d, '%s: no free register, no region (held %s)' % (self.nm(rec), held)); return
        if dec[0] == 'gj':
            via = st['xs'][-1][0] if st['xs'] else None
            skipped = [x for x in (st['preds'] or []) if x != via][:0]
            self.say(d, '%s joins region %d through its first predecessor with a region, %s (held %s; predecessor list %s)' % (
                self.nm(rec), dec[1], self.nm(via) if via else '?', held, ', '.join(self.nm(x) for x in (st['preds'] or []))))
            if via is not None and self.num.get(via) == 65535: self.pseudo(p, via, d + 1, depth, seen)
            elif via is not None:
                # straight joins collapse: follow first-predecessor joins through ordinary blocks to the region's
                # opener, or to the first pseudo record on the way
                path = [via]; cur = self.step(p, rec=via)
                while cur and cur.get('dec') and cur['dec'][0] == 'gj' and cur['xs'] and len(path) < 400:
                    nxt = cur['xs'][-1][0]
                    if self.num.get(nxt) == 65535 or nxt in path: break
                    path.append(nxt); cur = self.step(p, rec=nxt)
                last = path[-1]
                if len(path) > 1:
                    self.say(d + 1, '... through %d first-predecessor joins (%s .. %s) to %s' % (
                        len(path) - 1, self.nm(path[0]), self.nm(path[-2]), self.nm(last)))
                self.explain(p, last, d + 1, depth, seen)
            return
        if not st['xs']:
            self.say(d, '%s opens region %d: no predecessor has a region yet (predecessors %s; held %s)' % (
                self.nm(rec), dec[1], ', '.join(self.nm(x) for x in (st['preds'] or [])) or '-', held))
            if self.num.get(rec) == 65535: self.pseudo(p, rec, d + 1, depth, seen)
            return
        self.say(d, '%s opens region %d: every tried region already holds its free registers %s' % (
            self.nm(rec), dec[1], sorted(st['free'])))
        for x, h in st['xs']:
            r = self.region(p, x)
            blocks = [s['num'] for s in self.parts[p] if s.get('dec') and s['dec'][1] == r and s['num'] != 65535]
            self.say(d + 1, 'predecessor %s: region %s holds %s over %s' % (self.nm(x), r, sorted(h), _rng(blocks)))
            hs = self.holders(p, blocks, set(st['free']) & set(h))
            by = collections.defaultdict(list)
            for j, s in hs: by[s['reg']].append((j, s))
            for reg in sorted(by):
                xs = by[reg]
                self.say(d + 2, '%s: %s' % (reg, '; '.join('%s (pass %d, prio %s, %s)' % (
                    s['label'], s['npass'], s['prio'], 'L%s' % ','.join(str(l + self.off) for l in sorted(set(x[0] for x in s['lines'] if x[0] is not None))[:4])) for j, s in xs[-3:])))
        hs = self.holders(p, [st['num']], set(held))
        self.say(d + 1, '%s itself holds: %s' % (self.nm(rec), '; '.join('%s %s (pass %d, prio %s)' % (
            s['reg'], s['label'], s['npass'], s['prio']) for j, s in hs) or '-'))
        self.say(d + 1, 'leaf: serve order (the pieces above hold the registers at this partition)')

    def pseudo(self, p, rec, d, depth, seen):
        po = self.pseudo_origin().get(rec)
        st = self.step(p, rec=rec)
        src = st['preds'] if st else []
        dst = [s['num'] for s in self.succs(p, rec)]
        first = min((q for q, steps in self.parts.items() if any(s['b'] == rec for s in steps)), default=None)
        if po:
            self.say(d, 'pseudo(%x) is an edge block %s -> b%s made after the re-split of pass %d: edge reloads of %s' % (
                rec, ', '.join(self.nm(x) for x in src), '/'.join(map(str, dst)), po[0], ', '.join(po[1][:6])))
        else:
            self.say(d, 'pseudo(%x): edge %s -> b%s, first visited at pass %s (no LOG reload names it)' % (
                rec, ', '.join(self.nm(x) for x in src), '/'.join(map(str, dst)), first))
        # why the edge needed a block: at the partition of the split that made it, its two ends were in different
        # regions (or a reload of a piece live across it was placed on it)
        q = po[0] if po else (first if first is not None and first < p else None)
        if q is not None and q in self.parts:
            self.say(d, 'at pass %d\'s partition (the split that made it), the edge\'s ends:' % q)
            for x in src: self.explain(q, x, d + 1, depth, seen)
            for n in dst:
                st2 = self.step(q, num=n)
                if st2: self.explain(q, st2['b'], d + 1, depth, seen)
        # and its own decision at this partition
        if st is not None and st.get('dec') and st['dec'][0] == 'gj' and st['xs']:
            self.say(d, 'pseudo(%x) at pass %d joins region %d through %s' % (rec, p, st['dec'][1], self.nm(st['xs'][-1][0])))
            self.explain(p, st['xs'][-1][0], d + 1, depth, seen)
        elif st is not None and st.get('dec') and src:
            self.say(d, 'pseudo(%x) at pass %d opens region %d: it is visited before its source %s' % (
                rec, p, st['dec'][1], ', '.join(self.nm(x) for x in src)))
            for x in src: self.explain(p, x, d + 1, depth, seen)


def _rng(xs):
    import resplit
    return resplit.rng(sorted(set(xs)))




def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('collect'); ap.add_argument('trace'); ap.add_argument('sym')
    ap.add_argument('web'); ap.add_argument('block', type=int); ap.add_argument('npass', type=int)
    ap.add_argument('--log'); ap.add_argument('--src'); ap.add_argument('--depth', type=int, default=8)
    a = ap.parse_args()
    col = pickle.load(open(a.collect, 'rb'))
    T = pickle.load(open(a.trace, 'rb'))
    ks = [k for k in T if a.sym in k]
    if len(ks) != 1: raise SystemExit('whychain: %d symbols match %s' % (len(ks), a.sym))
    tr = T[ks[0]]
    off = PM.line_offset(tr, a.src) if a.src else 0
    Chain(col, tr, a.log, off).why_cut(a.web, a.block, a.npass, a.depth)


if __name__ == '__main__':
    main()
