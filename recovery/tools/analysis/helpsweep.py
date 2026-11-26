#!/usr/bin/env python3
"""helpsweep.py: free table/tile helper spellings, single site then greedy multi-site, over the non-exact functions.

  helpsweep.py sweep FEALL.json [--addr A,..] [--rules r,..] [--json OUT]   every site alone (fe rows)
  helpsweep.py greedy <unit> <0xADDR> [--rules r,..] [--write]               best site, then re-sweep until flat
  helpsweep.py list FEALL.json [--addr A,..]                                 sites only

Rules: accspell.py's accessor-for-raw rules, spellsweep.py's both-direction rules, plus the map.h / veh.h /
faction.h helpers those two do not cover (alt_at, alt_detail_at, climate_at, lock_at, rocky_at, bit2_at, map_loc
from a raw MapTiles subscript, get_proto_offense/defense_rating, is_proto_missile, friction_level), every one in
both directions (`*_fn` = raw -> helper, `*_raw` = helper -> its written-out body), and the veh-level/proto-level
switch (get_triad(v) <-> get_proto_triad(Vehs[v].proto_id), same for offense/defense/missile).
Lanes: FE_LANES (comma list) or FE_PFX_BASE..+FE_JOBS-1.  Screen only (fe rows, relocations masked)."""
import sys, os, re, json, argparse, collections, threading, queue
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__))
T = os.path.dirname(H)
sys.path.insert(0, T)
sys.path.insert(0, H)
os.chdir(os.path.dirname(os.path.dirname(T)))
import fe  # noqa: E402
import spellsweep, accspell  # noqa: E402
R = fe.R
AR = accspell.AR
BR = accspell.BR
END = r'(?!\s*(?:=[^=]|\+=|-=|\|=|&=|\+\+|--|\[))'
ML = r'(?<![\w.>])map_loc\(' + AR + r', ' + AR + r'\)->'


def P(a):
    a = a.strip()
    return a if re.fullmatch(r'[\w.\[\]]+', a) else '(' + a + ')'


NEW = collections.OrderedDict()
# map.h tile helpers, raw -> helper
NEW['altat_fn'] = (r'\(?' + ML + r'climate >> 5\b\)?', lambda m: 'alt_at(%s, %s)' % (m.group(1), m.group(2)))
NEW['altd_fn'] = (ML + r'contour\b' + END, lambda m: 'alt_detail_at(%s, %s)' % (m.group(1), m.group(2)))
NEW['clim_fn'] = (r'\(' + ML + r'climate >> 3\) & 3\b', lambda m: 'climate_at(%s, %s)' % (m.group(1), m.group(2)))
NEW['lock_fn'] = (r'\(' + ML + r'val3 >> 3\) & 7\b', lambda m: 'lock_at(%s, %s)' % (m.group(1), m.group(2)))
NEW['rocky_fn'] = (ML + r'val3 >> 6\b', lambda m: 'rocky_at(%s, %s)' % (m.group(1), m.group(2)))
NEW['bit2_fn'] = (ML + r'visible\[0\]' + END, lambda m: 'bit2_at(%s, %s)' % (m.group(1), m.group(2)))
NEW['maploc_fn'] = (r'&MapTiles\[\(' + AR + r' >> 1\) \+ ' + AR + r' \* (?:\(int\))?MapLongitude\]',
                    lambda m: 'map_loc(%s, %s)' % (m.group(1), m.group(2)))
# helper -> raw
NEW['temp_raw'] = (r'(?<![\w.>])temp_at\(' + AR + r', ' + AR + r'\)', lambda m: '(map_loc(%s, %s)->climate & 7)' % m.groups())
NEW['alt_raw'] = (r'(?<![\w.>])altitude_at\(' + AR + r', ' + AR + r'\)', lambda m: '(map_loc(%s, %s)->climate & 0xE0)' % m.groups())
NEW['owner_raw'] = (r'(?<![\w.>])owner_at\(' + AR + r', ' + AR + r'\)', lambda m: '(map_loc(%s, %s)->val2 & 0xF)' % m.groups())
NEW['code_raw'] = (r'(?<![\w.>])code_at\(' + AR + r', ' + AR + r'\)', lambda m: '(map_loc(%s, %s)->visible[0] >> 24)' % m.groups())
NEW['ocean_raw'] = (r'(?<![\w.>])is_ocean\(' + AR + r', ' + AR + r'\)',
                    lambda m: '((map_loc(%s, %s)->climate & ~0x1F) < ALT_BIT_SHORE_LINE)' % m.groups())
NEW['altat_raw'] = (r'(?<![\w.>])alt_at\(' + AR + r', ' + AR + r'\)', lambda m: '(map_loc(%s, %s)->climate >> 5)' % m.groups())
NEW['altd_raw'] = (r'(?<![\w.>])alt_detail_at\(' + AR + r', ' + AR + r'\)', lambda m: 'map_loc(%s, %s)->contour' % m.groups())
NEW['clim_raw'] = (r'(?<![\w.>])climate_at\(' + AR + r', ' + AR + r'\)', lambda m: '((map_loc(%s, %s)->climate >> 3) & 3)' % m.groups())
NEW['lock_raw'] = (r'(?<![\w.>])lock_at\(' + AR + r', ' + AR + r'\)', lambda m: '((map_loc(%s, %s)->val3 >> 3) & 7)' % m.groups())
NEW['rocky_raw'] = (r'(?<![\w.>])rocky_at\(' + AR + r', ' + AR + r'\)', lambda m: '(map_loc(%s, %s)->val3 >> 6)' % m.groups())
NEW['bit2_raw'] = (r'(?<![\w.>])bit2_at\(' + AR + r', ' + AR + r'\)', lambda m: 'map_loc(%s, %s)->visible[0]' % m.groups())
NEW['maploc_raw'] = (r'(?<![\w.>:])map_loc\(' + AR + r', ' + AR + r'\)',
                     lambda m: '(&MapTiles[(%s >> 1) + %s * MapLongitude])' % (P(m.group(1)), P(m.group(2))))
# veh.h prototype helpers
VP = r'(?<![\w.>])%s\[VehPrototypes\[(?!Vehs\[)' + BR + r'\]\.%s_id\]\.%s\b' + END
NEW['poff_fn'] = (VP % ('Weapon', 'weapon', 'offense_rating'), lambda m: 'get_proto_offense_rating(%s)' % m.group(1))
NEW['pdef_fn'] = (VP % ('Armor', 'armor', 'defense_rating'), lambda m: 'get_proto_defense_rating(%s)' % m.group(1))
NEW['pmis_fn'] = (VP % ('Chassis', 'chassis', 'missile'), lambda m: 'is_proto_missile(%s)' % m.group(1))
for nm, (tab, fld, f) in {'poff': ('Weapon', 'weapon', 'offense_rating'), 'pdef': ('Armor', 'armor', 'defense_rating'),
                          'pmis': ('Chassis', 'chassis', 'missile'), 'ptriad': ('Chassis', 'chassis', 'triad')}.items():
    fn = {'poff': 'get_proto_offense_rating', 'pdef': 'get_proto_defense_rating', 'pmis': 'is_proto_missile',
          'ptriad': 'get_proto_triad'}[nm]
    NEW[nm + '_raw'] = (r'(?<![\w.>:])' + fn + r'\(' + AR + r'\)',
                        (lambda tab, fld, f: lambda m: '%s[VehPrototypes[%s].%s_id].%s' % (tab, m.group(1), fld, f))(tab, fld, f))
for nm, (fn, pfn, tab, fld, f) in {'triad': ('get_triad', 'get_proto_triad', 'Chassis', 'chassis', 'triad'),
                                   'off': ('get_offense_rating', 'get_proto_offense_rating', 'Weapon', 'weapon', 'offense_rating'),
                                   'def': ('get_defense_rating', 'get_proto_defense_rating', 'Armor', 'armor', 'defense_rating'),
                                   'mis': ('is_missile', 'is_proto_missile', 'Chassis', 'chassis', 'missile')}.items():
    NEW[nm + '_raw'] = (r'(?<![\w.>:])' + fn + r'\(' + AR + r'\)',
                        (lambda tab, fld, f: lambda m: '%s[VehPrototypes[Vehs[%s].proto_id].%s_id].%s' % (tab, m.group(1), fld, f))(tab, fld, f))
    NEW[nm + '_lvl'] = (r'(?<![\w.>:])' + fn + r'\(' + AR + r'\)', (lambda pfn: lambda m: '%s(Vehs[%s].proto_id)' % (pfn, m.group(1)))(pfn))
    NEW[nm + '_lvl2'] = (r'(?<![\w.>:])' + pfn + r'\(Vehs\[' + BR + r'\]\.proto_id\)', (lambda fn: lambda m: '%s(%s)' % (fn, m.group(1)))(fn))
    NEW[nm + '_vfn'] = (r'(?<![\w.>])' + tab + r'\[VehPrototypes\[Vehs\[' + BR + r'\]\.proto_id\]\.' + fld + r'_id\]\.' + f + r'\b' + END,
                        (lambda pfn: lambda m: '%s(Vehs[%s].proto_id)' % (pfn, m.group(1)))(pfn))
# faction.h
NEW['fric_fn'] = (r'(?<![\w.>])PlayersData\[' + BR + r'\]\.diplo_friction\[' + BR + r'\]' + END,
                  lambda m: 'friction_level(%s, %s)' % (m.group(1), m.group(2)))
NEW['fric_raw'] = (r'(?<![\w.>:])friction_level\(' + AR + r', ' + AR + r'\)', lambda m: 'PlayersData[%s].diplo_friction[%s]' % m.groups())
NEW['treaty_raw'] = (r'(?<![\w.>:])has_treaty\(' + AR + r', ' + AR + r', ' + AR + r'\)',
                     lambda m: '(PlayersData[%s].diplo_treaties[%s] & %s)' % (m.group(1), m.group(2), P(m.group(3))))
NEW['agenda_raw'] = (r'(?<![\w.>:])has_agenda\(' + AR + r', ' + AR + r', ' + AR + r'\)',
                     lambda m: '(PlayersData[%s].diplo_agenda[%s] & %s)' % (m.group(1), m.group(2), P(m.group(3))))

RULES = collections.OrderedDict()
for k, (rx, rep) in accspell.RULES.items():
    RULES['a:' + k] = (rx, rep, True)
for k, (rx, rep) in spellsweep.RULES.items():
    RULES['s:' + k] = (rx, rep, False)
for k, (rx, rep) in NEW.items():
    RULES[k] = (rx, rep, False)


def sites(t, addr, rules=None):
    s, e = spellsweep.span(t, addr)
    code = re.sub(r'//[^\n]*', lambda m: ' ' * len(m.group(0)), t[s:e])
    code = re.sub(r'"(?:[^"\\]|\\.)*"', lambda m: '"' + ' ' * (len(m.group(0)) - 2) + '"', code)
    b = accspell.bits(code)
    out = []
    for r in (rules or RULES):
        rx, rep, two = RULES[r]
        for m in re.finditer(rx, code):
            try:
                new = rep(m, b) if two else rep(m)
            except Exception:
                new = None
            if new is not None and new != t[s + m.start():s + m.end()]:
                out.append((s + m.start(), s + m.end(), new, r))
    return out


def apply(t, sel):
    fams = set()
    for a, b, rep, r in sorted(sel, reverse=True):
        t = t[:a] + rep + t[b:]
        fams.add(r)
    if any('treaty' in r or 'agenda' in r or 'fric' in r for r in fams) and 'faction_inline.h' not in t:
        i = [m.end() for m in re.finditer(r'#include [^\n]*\n', t)][-1]
        t = t[:i] + '#include "faction_inline.h"\n' + t[i:]
    return t


def lanes():
    if os.environ.get('FE_LANES'):
        return [x.strip() for x in os.environ['FE_LANES'].split(',')]
    b = int(os.environ.get('FE_PFX_BASE', '2'))
    return [str(b + i) for i in range(int(os.environ.get('FE_JOBS', '5')))]


LQ = None


def run_deck(unit, addr, deck):
    """deck [(key, text)] -> {key: rows or None}"""
    global LQ
    if LQ is None:
        LQ = queue.Queue()
        for l in lanes():
            LQ.put(l)
    fe.compile_cmd(unit)
    ext = os.path.splitext(unit)[1]

    def one(kt):
        k, text = kt
        lane = LQ.get()
        try:
            path = '%s/build/recovery/fe/hs%s%s' % (R, lane, ext)
            open(path, 'w', encoding='latin-1').write(text)
            c, err = fe.compile_unit(unit, path, lane)
            if c is None:
                return k, None
            r = fe.evaluate(c, text, addr)
            return k, (None if 'error' in r else (0 if r['exact'] else r['diff']))
        finally:
            LQ.put(lane)
    with ThreadPoolExecutor(len(lanes())) as ex:
        return dict(ex.map(one, deck))


def line_of(t, p):
    return t.count('\n', 0, p) + 1


def cmd_sweep(a):
    rs = json.load(open(a.feall))
    sel = [r for r in rs if not r.get('exact') and (r.get('diff') or 0) > 0]
    if a.addr:
        want = {x.upper().replace('0X', '').zfill(8) for x in a.addr.split(',')}
        sel = [r for r in sel if r['addr'] in want]
    if a.max_rows:
        sel = [r for r in sel if r['diff'] <= a.max_rows]
    if a.skip:
        done = set(l.split()[2] for l in open(a.skip) if l.startswith('#'))
        sel = [r for r in sel if r['addr'] not in done]
    sel.sort(key=lambda r: r['diff'])
    rules = a.rules.split(',') if a.rules else None
    out = []
    srcs = {}
    for r in sel:
        u = r['unit']
        if u not in srcs:
            srcs[u] = open(u, encoding='latin-1').read()
        t = srcs[u]
        addr = int(r['addr'], 16)
        try:
            S = sites(t, addr, rules)
        except Exception:
            continue
        if not S:
            continue
        if a.list:
            for x in S:
                print(u, r['addr'], r['sym'][:40], r['diff'], 'L%d' % line_of(t, x[0]), x[3], repr(t[x[0]:x[1]])[:60], '->', x[2][:60])
            continue
        deck = [('BASE', t)] + [('%d' % i, apply(t, [x])) for i, x in enumerate(S)]
        res = run_deck(u, addr, deck)
        b = res.get('BASE')
        for i, x in enumerate(S):
            v = res.get('%d' % i)
            tag = 'ERR' if v is None else ('EXACT' if v == 0 else ('WIN' if b is not None and v < b else ('same' if v == b else 'worse')))
            row = dict(unit=u, addr=r['addr'], sym=r['sym'], base=b, rows=v, line=line_of(t, x[0]), rule=x[3], old=t[x[0]:x[1]], new=x[2], tag=tag)
            out.append(row)
            if tag in ('WIN', 'EXACT') or a.verbose:
                print(tag, u, r['addr'], r['sym'][:40], 'L%d' % row['line'], x[3], b, '->', v, '|', row['old'][:50], '->', x[2][:50], flush=True)
        print('#', u, r['addr'], r['sym'][:40], 'base', b, 'sites', len(S), file=sys.stderr, flush=True)
        if a.json:
            json.dump(out, open(a.json, 'w'), indent=0)
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=0)


def cmd_greedy(a):
    unit, addr = a.unit, int(a.addr, 16)
    rules = a.rules.split(',') if a.rules else None
    t = open(unit, encoding='latin-1').read()
    base = run_deck(unit, addr, [('BASE', t)])['BASE']
    print('base', base)
    for step in range(a.steps):
        S = sites(t, addr, rules)
        deck = [('%d' % i, apply(t, [x])) for i, x in enumerate(S)]
        res = run_deck(unit, addr, deck)
        best = min((v, i) for i, v in ((int(k), v) for k, v in res.items()) if v is not None) if res else None
        if not best or best[0] >= base:
            print('flat at', base)
            break
        x = S[best[1]]
        print('step %d: L%d %s %r -> %r  %d -> %d' % (step + 1, line_of(t, x[0]), x[3], t[x[0]:x[1]][:60], x[2][:60], base, best[0]))
        t = apply(t, [x])
        base = best[0]
        if base == 0:
            break
    if a.write:
        open(unit, 'w', encoding='latin-1').write(t)
        print('wrote', unit)


def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd')
    p = sp.add_parser('sweep')
    p.add_argument('feall')
    p.add_argument('--addr')
    p.add_argument('--rules')
    p.add_argument('--json')
    p.add_argument('--list', action='store_true')
    p.add_argument('--verbose', action='store_true')
    p.add_argument('--max-rows', type=int)
    p.add_argument('--skip', help='a previous sweep stderr: skip its finished functions')
    p = sp.add_parser('greedy')
    p.add_argument('unit')
    p.add_argument('addr')
    p.add_argument('--rules')
    p.add_argument('--steps', type=int, default=8)
    p.add_argument('--write', action='store_true')
    a = ap.parse_args()
    {'sweep': cmd_sweep, 'greedy': cmd_greedy}[a.cmd](a)


if __name__ == '__main__':
    main()
