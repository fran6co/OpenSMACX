#!/usr/bin/env python3
"""cpprobe.py: which source shapes create or remove a copy preference (ov r105, BACKEND "(next) ov").

A copy preference is the allocator's `own` score term: when a piece is picked, every copy edge between it and a web
that already has a register subtracts 1 from that register's score (passmodel S[i]['own'], the serving table's "own
preferences" column; vc6trace prints the edges as "copy preferences recorded: web ~ reg" per weight pass). step2.py
solve asks to remove one with `unown PIECE` and dslevers realises that delta with the constructs measured here.

    FE_PFX_BASE=12 VC6TRACE_LANE=12 uv run python cpprobe.py SPEC [--scratch S] [--only a,b] [--grep REGEX] [--dump DIR]

SPEC is sprobe's format (`== name ## expectation` probes after a shared prelude; each probe defines `probe`). Every
probe is traced with vc6trace --file (/Og /Ot /Gs /Gy /Ob2 /Oy- /Z7) and printed as its served pieces: pass, label,
priority, register, own preferences (with the source line of the piece's first reference when the dump has one), and
the copy-preference records. --grep keeps the pieces whose label matches. Probes are traced one at a time on the
lane's scratch (S default .opensmacx/work/vc6trace/l<lane>); a trace takes 1-3 s.
"""
import sys, os, re, argparse, subprocess

H = os.path.dirname(os.path.abspath(__file__))
R = os.path.abspath(os.path.join(H, '../../../..'))
while not os.path.isdir(os.path.join(R, '.opensmacx/work/vc6trace')) and os.path.dirname(R) != R:
    R = os.path.dirname(R)   # a worktree under .claude/worktrees: the lane scratch is the main checkout's
VT = os.path.join(os.path.dirname(H), 'vc6trace', 'vc6trace.py')

ROW = re.compile(r'^\s+(\d+)\s+(.+?)\s+(-?\d+)\s+(-?\d+)\s+(\d+)\s+([0-9a-f]+)\s+(not served.*?|\S+)\s+(.*?)\|(.*?)\|(.*?)\|(.*)$')


def parse_spec(text):
    pre, probes, cur = [], [], None
    for l in text.split('\n'):
        if l.startswith('== '):
            if cur:
                probes.append(cur)
            name, _, exp = l[3:].partition('##')
            cur = [name.strip(), exp.strip(), []]
        elif cur is None:
            pre.append(l)
        else:
            cur[2].append(l)
    if cur:
        probes.append(cur)
    return '\n'.join(pre), [(n, e, '\n'.join(b)) for n, e, b in probes]


def parse_dump(txt):
    """-> (served [{pass, label, prio, reg, avail, own{reg: n}, score}], records [(pass, [(web, reg)])])"""
    served, recs, wpass = [], [], 0
    in_tab = False
    for l in txt.split('\n'):
        m = re.match(r'== register class 0: weight pass (\d+) ==', l)
        if m:
            wpass = int(m.group(1))
        m = re.match(r'\s+copy preferences recorded: (.*)$', l)
        if m:
            pairs = []
            for it in m.group(1).split('; '):
                w, _, r = it.rpartition(' ~ ')
                pairs.append((w.strip(), r.strip()))
            recs.append((wpass, pairs))
        if l.startswith('== serving order'):
            in_tab = True
            continue
        if in_tab and l.startswith('=='):
            in_tab = False
        if in_tab:
            m = ROW.match(l)
            if m:
                own = {}
                for it in m.group(9).split():
                    r, _, v = it.partition(':')
                    if v:
                        own[r] = int(v)
                served.append({'pass': int(m.group(1)), 'label': m.group(2).strip(), 'prio': int(m.group(3)),
                               'benefit': int(m.group(4)), 'reg': m.group(7), 'avail': m.group(8).split(),
                               'own': own, 'score': m.group(10).strip()})
    return served, recs


def trace(scratch, path, sym='probe'):
    env = dict(os.environ)
    env.setdefault('VC6TRACE_LANE', env.get('FE_PFX_BASE', '12'))
    p = subprocess.run(['uv', 'run', 'python', VT, scratch, '--file', path, sym], cwd=os.path.dirname(VT),
                       env=env, capture_output=True, text=True)
    return p.stdout + p.stderr


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('spec'); ap.add_argument('--scratch'); ap.add_argument('--only'); ap.add_argument('--grep')
    ap.add_argument('--dump')
    a = ap.parse_args(argv)
    lane = os.environ.get('VC6TRACE_LANE', os.environ.get('FE_PFX_BASE', '12'))
    scratch = a.scratch or os.path.join(R, '.opensmacx/work/vc6trace/l%s' % lane)
    pre, probes = parse_spec(open(a.spec).read())
    only = set(a.only.split(',')) if a.only else None
    wd = a.dump or os.path.join(scratch, 'cpprobe')
    os.makedirs(wd, exist_ok=True)
    for name, exp, body in probes:
        if only and name not in only:
            continue
        path = os.path.join(wd, name + '.cpp')
        open(path, 'w').write(pre + '\n' + body + '\n')
        txt = trace(scratch, path)
        open(os.path.join(wd, name + '.txt'), 'w').write(txt)
        served, recs = parse_dump(txt)
        print('== %s%s' % (name, ('   ## ' + exp) if exp else ''))
        if not served:
            print('   NO TRACE (see %s)' % os.path.join(wd, name + '.txt'))
            continue
        for s in served:
            if a.grep and not re.search(a.grep, s['label']):
                continue
            own = ' '.join('%s:%d' % kv for kv in s['own'].items())
            print('   p%-2d %-22s prio %4d  %-8s own [%s] %s' % (s['pass'], s['label'], s['prio'], s['reg'][:8], own, s['score']))
        seen = set()
        for p, pairs in recs:
            ps = [x for x in pairs if (not a.grep or re.search(a.grep, x[0])) and (p, x) not in seen]
            seen.update((p, x) for x in ps)
            if ps:
                print('   records after pass %d: %s' % (p, '; '.join('%s~%s' % x for x in ps)))


if __name__ == '__main__':
    main()
