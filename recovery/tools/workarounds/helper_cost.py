"""Find shared helpers whose body is too cheap for VC6's inline budget.

    uv run python recovery/tools/workarounds/helper_cost.py [helper name ...]

Removes all fake budget calls, then makes one shared inline helper dearer at a time (in scratch copies only) and lists
which functions become exact again. A helper that fixes one function and breaks none is a body to reconsider. About 11
minutes for all helpers.
"""

import glob
import re
import sys
import time

from evaluator import (FAKE_CALL, code_only, differences, fake_call_functions, included_files, line_of, open_lanes,
                       parallel_map, prepare_references, read)

# Costs budget and generates no code.
DEARER = ' if (sizeof(int) == 3) (*(int *)0)++; if (sizeof(int) == 3) (*(int *)0)++; '
BODY = re.compile(r'(?m)^[ \t]*(?:(?:static|inline|virtual|const|unsigned|__forceinline)\s+)*'
                  r'(?:[\w:<>]+[\s*&]+(?:__cdecl\s+)?)?([~\w]+(?:::[~\w]+)?)\(([^;{}()]*)\)\s*(?:const\s*)?'
                  r'(?::[^{};]*)?\{')


def helpers(names):
    for path in sorted(glob.glob('libs/jackal/*.h') + glob.glob('game/*.h')):
        text = read(path)
        for m in BODY.finditer(code_only(text)):
            name = m[1].split('::')[-1]
            if name in ('if', 'for', 'while', 'switch', 'return', 'sizeof', 'defined') or '~' in name:
                continue
            if not names or name in names:
                yield path, m[1], m.end(), line_of(text, m.start())


def main():
    started = time.time()
    texts = {}
    for unit, _, start, end in sorted(fake_call_functions(), key=lambda j: -j[2]):
        text = texts.get(unit) or read(unit)
        texts[unit] = text[:start] + FAKE_CALL.sub('', text[start:end]) + text[end:]
    found = list(helpers(set(sys.argv[1:])))
    seen = {u: included_files(u) for u in texts}
    open_lanes()
    prepare_references(texts)
    before = dict(zip(texts, parallel_map(lambda u: differences(u, texts[u]), texts)))
    jobs = [(h, u) for h in found for u in texts if h[0] in seen[u] and before[u] is not None]
    print(len(found), 'helpers,', len(texts), 'units,', len(jobs), 'compiles', flush=True)

    def dearer(job):
        (path, _, at, _), unit = job
        text = read(path)
        return differences(unit, texts[unit], {path: text[:at] + DEARER + text[at:]})

    results = {}
    for (helper, unit), after in zip(jobs, parallel_map(dearer, jobs)):
        fixed, broken = results.setdefault(helper, ([], []))
        if after is None:
            broken.append(unit + ' does not compile')
        else:
            fixed += [f for f in before[unit] if f not in after]
            broken += [f for f in after if f not in before[unit]]
    print('fixed broken helper')
    for (path, name, _, line), (fixed, broken) in sorted(results.items(), key=lambda r: (-len(r[1][0]), len(r[1][1]))):
        if fixed:
            print(f'{len(fixed):5} {len(broken):6} {name} ({path}:{line})', [f[:40] for f in fixed[:6]])
    print(f'{time.time() - started:.0f} s')


if __name__ == '__main__':
    main()
