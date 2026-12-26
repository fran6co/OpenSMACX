#!/usr/bin/env python3
"""w3.py [--json OUT] [--mac PATH] [--min-votes N]

W3, names for unnamed functions from the Mac witness. For every marker whose
C++ symbol is still a `sub_XXXXXX` name, find the named functions that call it
in the pinned image, align each caller's ordered image call list with its Mac
twin's call list (unnamed targets are wildcards), and read the Mac callee at the
aligned position. Votes across callers give a candidate name; the candidate's
own Mac callees are compared with the unnamed function's image callees as a
check. A screen: a name is applied only after review."""
import argparse, collections, difflib, glob, json, os, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import fe  # noqa: E402
from witness.pef import Pef, demangle  # noqa: E402
from witness.w1 import msvc_name, norm  # noqa: E402
import capstone  # noqa: E402

R = fe.R
MAC = os.path.join(fe.MAIN, '.opensmacx/witness/mac/acx/Alien Crossfire')


def markers():
    out = []
    for f in sorted([q for d in ('game', 'libs') for q in glob.glob(os.path.join(R, d, '**/*.cpp'), recursive=True)] +
                    [q for d in ('game', 'libs') for q in glob.glob(os.path.join(R, d, '**/*.h'), recursive=True)]):
        L = open(f, encoding='latin-1').read().split('\n')
        for i, l in enumerate(L):
            m = re.match(r'// ORIGINAL: (0x[0-9A-Fa-f]{8}) (\S+) (\S+)', l)
            if not m:
                continue
            spans = []
            for s in m.group(3).split(';'):
                a, _, b = s.partition('-')
                try:
                    spans.append((int(a, 16), int(b, 16)))
                except ValueError:
                    pass
            sym = None
            for j in range(i + 1, min(i + 14, len(L))):
                s = re.match(r'// symbol\s+(\S+)', L[j])
                if s:
                    sym = s.group(1)
                    break
            out.append(dict(addr=int(m.group(1), 16), ident=m.group(2), symbol=sym or m.group(2),
                            spans=spans, file=os.path.relpath(f, R)))
    return out


def image_calls(lo, hi, md):
    data = fe.imgbytes(lo, hi)
    out = []
    for ins in md.disasm(data, lo):
        if ins.mnemonic == 'call' and re.fullmatch(r'0x[0-9a-f]+', ins.op_str):
            out.append(int(ins.op_str, 16))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json')
    ap.add_argument('--mac', default=MAC)
    ap.add_argument('--min-votes', type=int, default=1)
    a = ap.parse_args()
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    mk = markers()
    by_addr = {m['addr']: m for m in mk}
    name_of = {}
    for m in mk:
        n = msvc_name(m['symbol'])
        name_of[m['addr']] = None if re.match(r'(sub|nullsub)_[0-9a-f]+', n) else n
    unnamed = {m['addr'] for m in mk if name_of[m['addr']] is None}
    mac = Pef(a.mac)
    mac_by = collections.defaultdict(list)
    for f in mac.functions:
        mac_by[norm(demangle(f[2]))].append(f)
    # image call lists of every marker's first span
    calls = {}
    callers = collections.defaultdict(set)
    for m in mk:
        if not m['spans']:
            continue
        lo, hi = m['spans'][0]
        c = image_calls(lo, hi, md)
        calls[m['addr']] = c
        for t in c:
            callers[t].add(m['addr'])
    votes = collections.defaultdict(collections.Counter)
    for caller, seq in calls.items():
        cname = name_of.get(caller)
        if not cname or not any(t in unnamed for t in seq):
            continue
        twins = mac_by.get(norm(cname))
        if not twins:
            continue
        img = [(name_of.get(t) or ('?%X' % t)) for t in seq]
        for tw in twins:
            ms = [x for x in mac.calls(tw) if not x.startswith('@')]
            A = [norm(x) if not x.startswith('?') else x for x in img]
            B = [norm(x) for x in ms]
            sm = difflib.SequenceMatcher(None, A, B, autojunk=False)
            for tag, i1, i2, j1, j2 in sm.get_opcodes():
                if tag == 'replace' and i2 - i1 == j2 - j1:
                    for k in range(i2 - i1):
                        t = seq[i1 + k]
                        if t in unnamed:
                            votes[t][B[j1 + k]] += 1
    report = []
    for t in sorted(unnamed):
        if not votes[t]:
            continue
        (best, n), = votes[t].most_common(1)
        if n < a.min_votes:
            continue
        total = sum(votes[t].values())
        # check: the candidate's Mac callees against the unnamed function's image callees
        own = collections.Counter(norm(name_of[c]) for c in calls.get(t, []) if name_of.get(c))
        cand = collections.Counter()
        for tw in mac_by.get(best, []):
            cand = collections.Counter(norm(x) for x in mac.calls(tw) if not x.startswith('@'))
        overlap = sum((own & cand).values())
        m = by_addr[t]
        report.append(dict(addr='0x%08X' % t, ident=m['ident'], symbol=m['symbol'], file=m['file'],
                           candidate=best, votes=n, total=total, callee_overlap=overlap,
                           own_callees=sum(own.values()), cand_callees=sum(cand.values())))
        print('0x%08X %-14s -> %-34s votes %d/%d callees %d of %d/%d  %s' % (
            t, m['ident'], best, n, total, overlap, sum(own.values()), sum(cand.values()), m['file']))
    if a.json:
        json.dump(report, open(a.json, 'w'), indent=1)
    print('W3: %d unnamed functions, %d with a candidate' % (len(unnamed), len(report)))


if __name__ == '__main__':
    main()
