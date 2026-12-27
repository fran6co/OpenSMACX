"""Compare the committed tree with the working tree, unit by unit.

    uv run python recovery/tools/workarounds/compare_tree.py

For each unit that a change reaches, prints the functions whose code differs and the first place where the output order
differs. A header edit can leave all code alone and still move the link: only this comparison shows which case it is.
"""

import subprocess

from evaluator import (compile_unit, functions, game_units, included_files, open_lanes, output_order, parallel_map,
                       read)


def git(*args):
    return subprocess.run(['git', *args], capture_output=True, check=True).stdout.decode('latin1')


def main():
    changed = [p for p in git('diff', '--name-only', '--diff-filter=M', 'HEAD').split()
               if p.startswith(('game/', 'libs/'))]
    old = {p: git('show', 'HEAD:' + p) for p in changed}
    new = {p: read(p) for p in changed}
    units = [u for u in game_units() if 'caviar_scene' not in u and (u in old or included_files(u) & old.keys())]
    print(len(changed), 'files changed,', len(units), 'units affected')
    if not units:
        return
    open_lanes()

    def both(unit):
        seen = included_files(unit)
        return [compile_unit(unit, files.get(unit, read(unit)), {p: t for p, t in files.items() if p in seen})
                for files in (old, new)]

    for unit, (a, b) in zip(units, parallel_map(both, units)):
        if a is None or b is None:
            print(unit, 'does not compile:', 'committed' if a is None else 'working tree')
            continue
        before, after = functions(a), functions(b)
        code = sorted(n for n in before.keys() | after.keys()
                      if n not in before or n not in after or before[n][:2] != after[n][:2])
        x, y = output_order(a), output_order(b)
        if code:
            print(unit, 'code differs:', len(code), code[:6])
        if x != y:
            at = next((i for i, (p, q) in enumerate(zip(x, y)) if p != q), min(len(x), len(y)))
            print(unit, f'order differs from {at}:', x[at:at + 2], '->', y[at:at + 2])


if __name__ == '__main__':
    main()
