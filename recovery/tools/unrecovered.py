"""Write libs/caviar/unrecovered/caviar_*_dropped.inc: invented filler, never recovered source.

LINK 6 picks one of several identical functions by an unstable sort over every
droppable function, including those it drops. The original Caviar library had
unused functions we cannot know. Each filler function has `calls` calls to itself
and stores `numbers` constants, which fixes its size and its number of
relocations. Only those two numbers matter.

    uv run python recovery/tools/unrecovered.py <shapes.json> <directory>

shapes.json maps geometry, loader and scene to lists of [calls, numbers].
"""

import json
import pathlib
import sys

UNITS = ("geometry", "loader", "scene")
HEADER = """/*
 * NOT RECOVERED SOURCE. INVENTED FILLER, written by recovery/tools/unrecovered.py.
 *
 * Included at the end of libs/caviar/caviar_%(unit)s.cpp. The original Caviar
 * library held functions that the game never used. LINK dropped them, so the
 * image holds no byte of them, but their number and sizes decided which copy of
 * other identical functions it kept. These functions make LINK choose the copies
 * the image has. Many other sets would do the same; their count, sizes and bodies
 * say nothing about the original. Nothing calls them and the executable does not
 * contain them. See recovery/COMPILER_EVIDENCE.md, "What the linker's unexplained
 * choices need".
 */
"""


def function(unit, index, calls, numbers):
    name = f"unrecovered_caviar_{unit}_{index:03}"
    lines = [f"\nvoid __cdecl {name}(unsigned long *values) {{"]
    lines += [f"    {name}(values);" for _ in range(calls)]
    lines += [f"    values[{i}] = 0x{0x01000000 + index * 4096 + i:08X};" for i in range(numbers)]
    return "\n".join([*lines, "}\n"])


def text(unit, shapes):
    return HEADER % {"unit": unit} + "".join(function(unit, i, a, n) for i, (a, n) in enumerate(shapes))


if __name__ == "__main__":
    shapes = json.loads(pathlib.Path(sys.argv[1]).read_text())
    for unit in UNITS:
        pathlib.Path(sys.argv[2], f"caviar_{unit}_dropped.inc").write_text(text(unit, shapes[unit]))
