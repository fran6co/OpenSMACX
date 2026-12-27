"""Undo one workaround, then search small natural rewrites of that function until it is exact.

    uv run python recovery/tools/workarounds/search_rewrites.py <max rows> <seconds per function> [unit ...]

Starts from the workarounds that undo_each.py scores above zero and up to <max rows>. Tries each rewrite alone (swapped operands,
split or inlined locals, statement order, if shapes), then random combinations of the best ones. Exact bodies are
written to build/recovery/rewrites/. They are candidates: a rewrite still has to be what the original could have said.
"""

import os
import random
import re
import sys
import time

from evaluator import (COMMANDS, FAILED, apply_edits, code_only, differences, function_name, function_spans, line_of,
                       open_lanes, parallel_map, prepare_references, read, score, undo_candidates, write)

OUT = 'build/recovery/rewrites'
# Possessive, or long expressions take exponential time.
AT = r'[\w:]++(?:(?:->|\.)\w++|\[[^\[\]\n]*+\]|\([^()\n]*+\))*+'


def block(c,i):
    d=0
    for k in range(i,len(c)):
        d+=(c[k]=='{')-(c[k]=='}')
        if d==0: return k+1


def neg(x):
    m=re.fullmatch(rf'({AT}) (==|!=|<|>|<=|>=) ({AT}|-?\w+)',x)
    return f'{m[1]} '+{'==':'!=','!=':'==','<':'>=','>=':'<','>':'<=','<=':'>'}[m[2]]+f' {m[3]}' if m else x[1:] if re.fullmatch('!'+AT,x) else '!'+x if re.fullmatch(AT,x) else f'!({x})'


def muts(b):
    """(name, start, end, replacement) of each small natural rewrite of body text b"""
    c=code_only(b); o=[]; add=lambda n,a,e,r: o.append((n,a,e,r))
    h=c.index('{')
    for m in re.finditer(rf'(?<![\w.>*/%+-] )(?<![\w.>*&)])({AT}) (\+|\*|&|\||==|!=|<|>|<=|>=) ({AT})(?![\w(\[.]|->)',c[h:]):
        op={'<':'>','>':'<','<=':'>=','>=':'<='}.get(m[2],m[2]); add('swap',h+m.start(),h+m.end(),f'{m[3]} {op} {m[1]}')
    for m in re.finditer(rf'({AT}) (\+|-|\*|/|&|\||<<|>>)= ([^;{{}}\n]+);',c[h:]):
        r=m[3]; r=f'({r})' if re.search(r'[-+&|?]',r) else r; add('expand',h+m.start(),h+m.end(),f'{m[1]} = {m[1]} {m[2]} {r};')
        if m[2] in '+*&|': add('expand2',h+m.start(),h+m.end(),f'{m[1]} = {r} {m[2]} {m[1]};')
    for m in re.finditer(rf'({AT}) = \1 (\+|-|\*|/|&|\||<<|>>) ([^;{{}}\n]+);',c[h:]): add('compound',h+m.start(),h+m.end(),f'{m[1]} {m[2]}= {m[3]};')
    # declarations
    D=list(re.finditer(r'(?m)^([ \t]+)(const )?((?:unsigned |struct )?(?:int|BOOL|char|short|long|unsigned|uint\w*|LPSTR|\w+ ?\*(?: ?const)?)) ?(\*?)(\w+) = ([^;{}]+);',c))
    for m in D:
        if m[3] in ('return','else','goto'): continue
        scope=c[m.end():]; d=0; e=len(scope)
        for k,q in enumerate(scope):
            d+=(q=='{')-(q=='}')
            if d<0: e=k; break
        us=[u for u in re.finditer(rf'(?<![\w.>]){m[5]}\b',scope[:e])]
        if not m[2]: add('split',m.start(),m.end(),f'{m[1]}{m[3]} {m[4]}{m[5]};\n{m[1]}{m[5]} = {b[m.start(6):m.end(6)]};')
        if m[2]: add('noconst',m.start(2),m.end(2),'')
        elif m[3] in('int','BOOL','unsigned','char'): add('const',m.start(3),m.start(3),'const ')
        if m[3]=='int': add('uns',m.start(3),m.end(3),'unsigned'); add('short',m.start(3),m.end(3),'short')
        if m[3] in('unsigned','uint32_t'): add('int',m.start(3),m.end(3),'int')
        if 1<=len(us)<=2 and not re.search(r'\+\+|--|[^=!<>]=[^=]',m[6]):
            x=m[6] if re.fullmatch(AT,m[6]) else f'({m[6]})'; w=scope[:e]
            if not re.search(rf'(?<![\w.>]){m[5]} ?([-+*/&|]|<<|>>)?=[^=]|&{m[5]}\b|\+\+{m[5]}\b|\b{m[5]}(\+\+|--)',w):
                bb=b[m.end():m.end()+e]
                for u in reversed(us): bb=bb[:u.start()]+x+bb[u.end():]
                add('inline',m.start(),m.end()+e,bb)
    # adjacent simple statements
    L=[m for m in re.finditer(r'(?m)^[ \t]++[^\n{};]++(?:\n[ \t]++[^\n{};]++)*+;[ \t]*(?=\n)',c)]
    for p,q in zip(L,L[1:]):
        if c[p.end():q.start()].strip()=='' and not re.match(r'\s*(return|break|continue|goto|case|default|if|else|for|while)\b',p[0]) and not re.match(r'\s*(return|break|continue|goto|case|default|else|if|for|while)\b',q[0]):
            w=re.match(r'\s*(?:(?:const |unsigned )*[\w*]+ \*?)?(\w+)',p[0]); v=re.match(r'\s*(?:(?:const |unsigned )*[\w*]+ \*?)?(\w+)',q[0])
            tp=re.match(r'\s*(?:(?:const |unsigned )*[\w*]+[ *]+)?([\w\]\[.>-]+) [-+*/|&]?= ',p[0]); tq=re.match(r'\s*(?:(?:const |unsigned )*[\w*]+[ *]+)?([\w\]\[.>-]+) [-+*/|&]?= ',q[0])
            if tp and tq and tp[1]!=tq[1] and not re.search(rf'(?<!\w){re.escape(tp[1])}(?!\w)',q[0]) and not re.search(rf'(?<!\w){re.escape(tq[1])}(?!\w)',p[0]) and not ('(' in p[0] and '(' in q[0]):
                add('order',p.start(),q.end(),b[q.start():q.end()]+b[p.end():q.start()]+b[p.start():p.end()])
    # if shapes
    for m in re.finditer(r'\bif \(([^\n{}]*)\) \{',c):
        e=block(c,m.end()-1)
        if not e: continue
        x=m[1]; t=re.match(r'\s*else \{',c[e:])
        if t:
            a2=e+t.end()-1; e2=block(c,a2)
            if e2: add('invert',m.start(),e2,f'if ({neg(b[m.start(1):m.end(1)])}) {b[a2:e2]} else {b[m.end()-1:e]}')
        elif not re.match(r'\s*else',c[e:]) and x.count(' && ')>=1 and '||' not in x:
            for k in re.finditer(' && ',x):
                if x[:k.start()].count('(')==x[:k.start()].count(')'): add('nest',m.start(),e,f'if ({x[:k.start()]}) {{ if ({x[k.end():]}) {b[m.end()-1:e]} }}')
    for m in re.finditer(rf'(?m)^([ \t]*)({AT}) = ([^;?\n]+) \? ([^;:?\n]+) : ([^;?\n]+);',c): add('tern',m.start(),m.end(),f'{m[1]}if ({m[3]}) {m[2]} = {m[4]}; else {m[2]} = {m[5]};')
    for m in re.finditer(rf'if \(([^\n{{}}]+)\) \{{\s*({AT}) = ([^;{{}}]+);\s*\}} else \{{\s*\2 = ([^;{{}}]+);\s*\}}',c): add('toternary',m.start(),m.end(),f'{m[2]} = {m[1]} ? {m[3]} : {m[4]};')
    for m in re.finditer(rf'({AT}) (!=|==) 0\b',c[h:]): add('zero',h+m.start(),h+m.end(),m[1] if m[2]=='!=' else '!'+m[1])
    for n,type_ in (('Bases','Base'),('Vehs','Veh'),('Vehicles','Veh'),('PlayersData','PlayerData'),('Players','Player')):
        for ix in {m[1] for m in re.finditer(rf'\b{n}\[(\w+)\]',c[h:])}:
            S=[m for m in re.finditer(rf'(?<!&)\b{n}\[{ix}\]\.',c)]
            if len(S)>1:
                ls=b.rfind('\n',0,S[0].start())+1; pre=b[ls:S[0].start()]
                if re.match(r'\s*(else|case|&&|\|\|)',pre): continue
                z=b[ls:S[-1].end()].replace(f'{n}[{ix}].','elem_->'); add('ptr',ls,S[-1].end(),f'    {type_} *elem_ = &{n}[{ix}];\n'+z)
    return o


def combine(body, rewrites):
    """The body with these rewrites, or None if they overlap."""
    ordered = sorted(rewrites, key=lambda r: r[1])
    if any(b[1] < a[2] for a, b in zip(ordered, ordered[1:])):
        return None
    return apply_edits(body, [r[1:] for r in ordered])


def search(job, seconds):
    unit, kind, edits = job
    text, started, rng = read(unit), time.time(), random.Random(5)
    spans = [(a, e) for a, e in function_spans(text) if a <= edits[0][0] < e]
    if not spans:
        return
    start, end = spans[-1]
    undone = apply_edits(text, edits)
    before, after = text[:start], text[end:]
    if not undone.startswith(before) or not undone.endswith(after):
        return
    body = undone[start:len(undone) - len(after)]

    def rate(candidate):
        return FAILED if candidate is None else score(differences(unit, before + candidate + after))

    first = rate(body)
    best = (first, [])
    rewrites, singles = muts(body), []
    for r in rewrites:
        if best[0] == 0 or time.time() - started > seconds:
            break
        singles.append((rate(combine(body, [r])), [r]))
        best = min(best, singles[-1], key=lambda s: s[0])
    singles = sorted((s for s in singles if s[0] < FAILED), key=lambda s: s[0])
    good = [s[1][0] for s in singles[:60]]
    pool, seen, repeats = singles[:14] + [(first, [])], set(), 0
    while good and best[0] > 0 and repeats < 5000 and time.time() - started < seconds:
        chosen = rng.choice(pool[:10])[1] + rng.sample(good, min(len(good), rng.choice((1, 1, 2, 3))))
        chosen = list({r[1:3]: r for r in chosen}.values())
        key = frozenset((r[1], r[3]) for r in chosen)
        if key in seen:
            repeats += 1
            continue
        seen.add(key)
        result = rate(combine(body, chosen))
        if result < FAILED:
            pool = sorted([*pool, (result, chosen)], key=lambda s: s[0])[:14]
            best = min(best, (result, chosen), key=lambda s: s[0])
    line = line_of(text, edits[0][0])
    print(f'{best[0]:7.1f} from {first:.1f} {unit}:{line} {function_name(text[start:end])} | {kind} |',
          [(r[0], r[3].strip()[:60]) for r in best[1]], flush=True)
    if best[0] == 0:
        write(f'{OUT}/{os.path.basename(unit)[:-4]}_{line}.txt', combine(body, best[1]))


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    limit, seconds, units = float(sys.argv[1]), float(sys.argv[2]), sys.argv[3:] or sorted(COMMANDS)
    # The inline-budget workarounds do not depend on how the function itself is spelled.
    jobs = [(u, kind, edits) for u in units if 'WORKAROUND' in read(u) for kind, edits in undo_candidates(read(u))
            if not kind.startswith(('fake call', 'noinline', 'if (0)'))]
    os.makedirs(OUT, exist_ok=True)
    open_lanes()
    prepare_references(j[0] for j in jobs)
    scores = parallel_map(lambda j: score(differences(j[0], apply_edits(read(j[0]), j[2]))), jobs)
    starts = [jobs[i] for s, i in sorted((s, i) for i, s in enumerate(scores)) if 0 < s <= limit]
    print(len(starts), 'starts', flush=True)
    parallel_map(lambda j: search(j, seconds), starts)


if __name__ == '__main__':
    main()
