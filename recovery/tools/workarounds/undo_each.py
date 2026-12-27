"""Undo each workaround on its own and rank them by how much changes.

    uv run python recovery/tools/workarounds/undo_each.py [--max-rows N] [unit ...]

Zero rows means the workaround does nothing any more and can go (check the output order with compare_tree.py too).
Low numbers are the best starts for search_rewrites.py.
"""

import argparse

from evaluator import (COMMANDS, apply_edits, differences, line_of, open_lanes, parallel_map, prepare_references, read,
                       score, undo_candidates)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--max-rows', type=float, default=10)
    parser.add_argument('units', nargs='*')
    args = parser.parse_args()
    jobs = [(u, kind, edits) for u in args.units or sorted(COMMANDS) if 'WORKAROUND' in read(u)
            for kind, edits in undo_candidates(read(u))]
    if not jobs:
        print('no workarounds found')
        return
    open_lanes()
    prepare_references(j[0] for j in jobs)
    results = parallel_map(lambda j: differences(j[0], apply_edits(read(j[0]), j[2])), jobs)
    for (unit, kind, edits), result in sorted(zip(jobs, results), key=lambda r: score(r[1])):
        if score(result) <= args.max_rows:
            text = read(unit)
            line = ' '.join(text[edits[0][0]:edits[0][1]].split())[:60]
            print(f'{score(result):7.1f} {unit}:{line_of(text, edits[0][0])} {kind} | {line} |', list(result)[:2])
    print(len(jobs), 'tried,', sum(r is None for r in results), 'did not compile')


if __name__ == '__main__':
    main()
