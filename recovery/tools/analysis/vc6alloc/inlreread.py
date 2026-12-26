#!/usr/bin/env python3
"""inlreread.py: the inline re-read lever (BACKEND "(next) rs"), as a source sweep.

    uv run python inlreread.py UNIT ADDR [--out DIR] [--list] [--lanes 10,11,..]

Model (copyshape.py census, decode_frame 0x637910): when a value the caller already holds (a field it loaded, or a
field it just stored) is read again *inside an inline expansion* (win.h's rect_width/rect_height, set_rect,
expand_rect, a header accessor), VC6 gives the inline's read its own temporary, a copy of the caller's value
(`mov rB,rA; sub x,rB` with rA still live). The same re-read written in the caller's own expression merges with
the caller's value (no copy), and a value read into a local and reused never copies. So a missing image copy is
an extent written out where the original called the inline helper, or a local where the original re-read the
field; an extra copy of ours is the reverse.

The sweep rewrites, one site at a time and then all sites together, inside the function's body:
  * `E.right - E.left`   <-> `rect_width(&E)`      (`E->right - E->left` <-> `rect_width(E)`)
  * `E.bottom - E.top`   <-> `rect_height(&E)`
and measures each variant with fe (FE_SLIM=0, one lane per variant). The helpers are win.h's; a unit that does not
see them fails to compile (reported as ERR)."""
import sys, os, re, argparse, subprocess, queue, concurrent.futures as cf

H = os.path.dirname(os.path.abspath(__file__))
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(H))))
OPERAND = r'[A-Za-z_][\w]*(?:\[[^\[\]]*\])?(?:(?:\.|->)[A-Za-z_]\w*(?:\[[^\[\]]*\])?)*'


def body_span(text, addr):
    m = re.search(r'// ORIGINAL: 0x%08X' % addr, text, re.I)
    if not m:
        raise SystemExit('no marker 0x%08X' % addr)
    i = m.end()
    # first function body after the marker: the first '{' at depth 0 after a ')' line
    j = text.find('\n{', i)
    k = text.find(') {\n', i)
    cands = [x for x in (j, k) if x >= 0]
    b = min(cands) + (1 if min(cands) == j else 2)
    depth = 0
    for p in range(b, len(text)):
        c = text[p]
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                return b, p + 1
    raise SystemExit('unbalanced body')


def sites(body):
    out = []
    for fld, lo, hlp in (('right', 'left', 'rect_width'), ('bottom', 'top', 'rect_height')):
        pat = re.compile(r'(?<![\w.>])(%s)(\.|->)%s\s*-\s*\1\2%s\b' % (OPERAND, fld, lo))
        for m in pat.finditer(body):
            e, acc = m.group(1), m.group(2)
            rep = '%s(&%s)' % (hlp, e) if acc == '.' else '%s(%s)' % (hlp, e)
            out.append((m.start(), m.end(), rep, 'to_helper'))
        pat2 = re.compile(r'\b%s\(\s*(&?)\s*(%s)\s*\)' % (hlp, OPERAND))
        for m in pat2.finditer(body):
            amp, e = m.group(1), m.group(2)
            acc = '.' if amp else '->'
            rep = '(%s%s%s - %s%s%s)' % (e, acc, fld, e, acc, lo)
            out.append((m.start(), m.end(), rep, 'to_written'))
    return sorted(out)


def apply(body, chosen):
    for s, e, rep, _ in sorted(chosen, reverse=True):
        body = body[:s] + rep + body[e:]
    return body


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit')
    ap.add_argument('addr')
    ap.add_argument('--out', default=os.path.join(R, '.opensmacx/work/inlreread'))
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--lanes', default=os.environ.get('RS_LANES', os.environ.get('FE_PFX_BASE', '10')))
    a = ap.parse_args()
    unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    addr = int(a.addr, 16)
    text = open(os.path.join(R, unit), encoding='latin-1').read()
    b, e = body_span(text, addr)
    body = text[b:e]
    ss = sites(body)
    line0 = text[:b].count('\n') + 1
    for n, (s, en, rep, kind) in enumerate(ss):
        print('site %d L%d %-10s %s -> %s' % (n, line0 + body[:s].count('\n'), kind, body[s:en], rep))
    if a.list or not ss:
        return
    deck = [('base', body)] + [('s%d' % n, apply(body, [x])) for n, x in enumerate(ss)]
    for kind in ('to_helper', 'to_written'):
        sel = [x for x in ss if x[3] == kind]
        if len(sel) > 1:
            deck.append(('all_' + kind, apply(body, sel)))
    os.makedirs(a.out, exist_ok=True)
    lanes = queue.Queue()
    for l in a.lanes.split(','):
        lanes.put(int(l))

    def run(item):
        name, bd = item
        p = os.path.join(a.out, '%08X_%s_%s' % (addr, name, os.path.basename(unit)))
        open(p, 'w', encoding='latin-1').write(text[:b] + bd + text[e:])
        lane = lanes.get()
        try:
            env = dict(os.environ, FE_SLIM='0', FE_PFX_BASE=str(lane))
            r = subprocess.run(['uv', 'run', 'python', 'recovery/tools/fe.py', unit, '0x%08X' % addr, '--src', p,
                                '--pfx', str(lane)], cwd=R, env=env, capture_output=True, text=True)
        finally:
            lanes.put(lane)
        m = re.findall(r'diff=(\d+)', r.stdout)
        return name, (m[-1] if m else 'ERR')

    with cf.ThreadPoolExecutor(lanes.qsize()) as ex:
        for name, res in ex.map(run, deck):
            print('%-16s %s' % (name, res), flush=True)


if __name__ == '__main__':
    main()
