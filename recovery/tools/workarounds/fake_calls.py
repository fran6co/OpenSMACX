"""Show what each fake inline-budget call hides.

    uv run python recovery/tools/workarounds/fake_calls.py

Removes the fake calls from each function that has them and lists the calls that the original makes and ours then
expands, and the reverse. The totals at the end name the helpers whose bodies are most likely too cheap.
"""

import re
from collections import Counter

from evaluator import (FAKE_CALL, compile_unit, fake_call_functions, functions, instructions, open_lanes, parallel_map,
                       prepare_references, read, reference)


def calls(function):
    return [r.split(' ', 2)[-1] for r in instructions(function) if r.startswith('call')]


def short(name):
    m = re.search(r'(\?\??_?\w|\?)?([\w$]+)@+([\w$]*)', name.replace('dword ptr [0] ', ''))
    return f'{m[1] or ""}{m[2]}@{m[3]}'[:44] if m else name[-60:]


def without_fakes(job):
    unit, _, start, end = job
    text = read(unit)
    obj = compile_unit(unit, text[:start] + FAKE_CALL.sub('', text[start:end]) + text[end:])
    if obj is None:
        return None
    old, new, out = reference(unit), functions(obj), []
    for name in old.keys() & new.keys():
        if old[name][:2] != new[name][:2]:
            a, b = Counter(calls(old[name])), Counter(calls(new[name]))
            out.append((name, [short(c) for c in (a - b).elements()], [short(c) for c in (b - a).elements()]))
    return out


def main():
    open_lanes()
    jobs = fake_call_functions()
    prepare_references(j[0] for j in jobs)
    expanded, kept = Counter(), Counter()
    for (unit, name, *_), result in zip(jobs, parallel_map(without_fakes, jobs)):
        if result is None:
            print(unit, name, 'does not compile without its fake calls')
        for function, a, b in result or []:
            print(unit, function[:60], '| we expand:', a, '| we call:', b)
            expanded.update(a)
            kept.update(b)
    print('\nexpanded by us, called in the original:', expanded.most_common(20))
    print('called by us, expanded in the original:', kept.most_common(20))


if __name__ == '__main__':
    main()
