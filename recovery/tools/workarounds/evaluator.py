"""Compile changed files in private copies of the tree and list the functions that change.

Used as a module by the other tools here. Run from the root of a built checkout:

    uv run python recovery/tools/workarounds/evaluator.py

checks the evaluator itself: it compiles every unit three times and names the units that did not repeat.
Only libs/jackal/caviar_scene.cpp may be named.

The reference is our own unmodified file, not the original, so a clean result means something only while the build is
identical to the original.
"""

import atexit
import difflib
import json
import multiprocessing
import os
import queue
import re
import shlex
import shutil
import struct
import subprocess
from collections import Counter

import capstone

ROOT = os.getcwd()
SCRATCH = f'{ROOT}/build/recovery/tmp/evaluator{os.getpid():07d}'
# Lane names have equal length on purpose: VC6's output order depends on path lengths.
LANES = range(10, 10 + min(14, max(1, (os.cpu_count() or 2) - 2)))
INCLUDE_DIRS = ('game/', 'libs/jackal/', 'libs/', 'libs/caviar/', 'libs/uv/')
FAILED = 9999

_free = queue.Queue()
_disassembler = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def _commands():
    with open('build/compile_commands.json') as f:
        return {c['file'][len(ROOT) + 1:]: shlex.split(c['command'])
                for c in json.load(f) if c['file'].endswith('.cpp')}


COMMANDS = _commands()


def read(path):
    with open(path, encoding='latin1', newline='') as f:
        return f.read()


def write(path, text):
    with open(path, 'w', encoding='latin1', newline='') as f:
        f.write(text)


def game_units():
    return [u for u in COMMANDS if '/zlib/' not in u]


# Compiling

def open_lanes():
    """Copy the source trees once per lane; they are removed at exit."""
    owner = os.getpid()
    atexit.register(lambda: os.getpid() == owner and shutil.rmtree(SCRATCH, True))
    for lane in LANES:
        for tree in ('game', 'libs', 'cmake/vc6-include'):
            shutil.copytree(f'{ROOT}/{tree}', f'{SCRATCH}/{lane}/{tree}')
        _free.put(lane)


def compile_unit(unit, text, others=None):
    """Object bytes of `unit` with this text and {path: text} for other files, or None if it does not compile."""
    lane = _free.get()
    root = f'{SCRATCH}/{lane}'
    obj = f'{root}/u.obj'
    edits = {**(others or {}), unit: text}

    def argument(x):
        if x.startswith('/Fo'):
            return '/Fo' + obj
        if x.startswith('/Fd'):
            return f'/Fd{root}/'
        if x.startswith((f'-I{ROOT}/build', '--compiler', '--frontend')):
            return x
        return x.replace(ROOT + '/', root + '/')

    try:
        for path, new in edits.items():
            write(f'{root}/{path}', new)
        first, *rest = COMMANDS[unit]
        subprocess.run([first] + [argument(x) for x in rest if not x.startswith('--repro-root')],
                       cwd=root, capture_output=True)
        if not os.path.exists(obj):
            return None
        with open(obj, 'rb') as f:
            return f.read()
    finally:
        if os.path.exists(obj):
            os.remove(obj)
        for path in edits:
            write(f'{root}/{path}', read(path))
        _free.put(lane)


# Reading objects

def symbols(obj):
    """(index, name, value, section, type, class, aux count) of each symbol."""
    start, count = struct.unpack_from('<II', obj, 8)
    strings = start + 18 * count
    out, i = [], 0
    while i < count:
        entry = obj[start + 18 * i:start + 18 * i + 18]
        if entry[:4] == b'\0' * 4:
            at = strings + struct.unpack_from('<I', entry, 4)[0]
            name = obj[at:obj.index(b'\0', at)]
        else:
            name = entry[:8].rstrip(b'\0')
        out.append((i, name.decode('latin1'), *struct.unpack_from('<IhHBB', entry, 8)))
        i += 1 + entry[17]
    return out


def _without_numbers(name):
    return re.sub(r'(\$S?[A-Z]+|\$)\d+', r'\1#', name)


def functions(obj):
    """{name: (code, {offset: relocation target}, offset in section)}; literals are named by their content."""
    syms = symbols(obj)
    by_index = {s[0]: s for s in syms}
    sections = []
    for s in range(struct.unpack_from('<H', obj, 2)[0]):
        h = 20 + 40 * s
        sections.append((obj[h:h + 8].rstrip(b'\0').decode(), *struct.unpack_from('<III', obj, h + 16),
                         struct.unpack_from('<H', obj, h + 32)[0]))

    def target(index):
        _, name, value, section, *_ = by_index[index]
        if '$SG' in name and section > 0 and sections[section - 1][2]:
            at = sections[section - 1][2] + value
            return 'L' + repr(obj[at:obj.index(b'\0', at)])
        return _without_numbers(name)

    starts = {}
    for _, name, value, section, kind, _, _ in syms:
        if section > 0 and kind == 0x20 and sections[section - 1][0].startswith('.text'):
            starts.setdefault(section, []).append((value, _without_numbers(name)))
    out = {}
    for section, entries in starts.items():
        _, size, raw, table, count = sections[section - 1]
        code = obj[raw:raw + size]
        relocations = []
        for k in range(count):
            at, index, _ = struct.unpack_from('<IIH', obj, table + 10 * k)
            relocations.append((at, target(index)))
        entries.sort()
        for (begin, name), end in zip(entries, [v for v, _ in entries[1:]] + [size]):
            out[name] = (code[begin:end].rstrip(b'\x90\xcc'),
                         {at - begin: t for at, t in relocations if begin <= at < end}, begin)
    return out


def output_order(obj):
    """Names of the external symbols in section order."""
    first = {}
    for _, name, _, section, _, storage, _ in symbols(obj):
        if section > 0 and storage == 2:
            first.setdefault(section, name)
    return [first[s] for s in sorted(first)]


def instructions(function):
    """Instruction text without jump destinations, with relocation targets appended."""
    code, relocations, _ = function
    out = []
    for i in _disassembler.disasm(code, 0):
        text = re.sub(r'^(j\w+) 0x\w+', r'\1', f'{i.mnemonic} {i.op_str}')
        names = [relocations[a] for a in range(i.address, i.address + i.size) if a in relocations]
        out.append(' '.join([text, *names]).strip())
    return out


def _rows_apart(old, new):
    a, b = instructions(old), instructions(new)
    total = len(a)
    while a and b and a[0] == b[0]:
        # Trim the common start in one step.
        n = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
        a, b = a[n:], b[n:]
    n = next((i for i, (x, y) in enumerate(zip(reversed(a), reversed(b))) if x != y), min(len(a), len(b)))
    if n:
        a, b = a[:-n], b[:-n]
    rows = max(sum((Counter(a) - Counter(b)).values()), sum((Counter(b) - Counter(a)).values()))
    if rows <= 60 and len(a) * len(b) <= 400000:
        blocks = difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes()
        rows = sum(max(i2 - i1, j2 - j1) for tag, i1, i2, j1, j2 in blocks if tag != 'equal')
    return rows or max(total, 1) / 1000


# Comparing

_references = {}


def reference(unit):
    if unit not in _references:
        obj = compile_unit(unit, read(unit))
        _references[unit] = functions(obj) if obj else None
    return _references[unit]


def differences(unit, text, others=None):
    """{function: rows that differ from the unmodified file}, or None if it does not compile."""
    old = reference(unit)
    obj = compile_unit(unit, text, others)
    if obj is None or old is None:
        return None
    new = functions(obj)
    out = {}
    for name in old.keys() | new.keys():
        if name not in old or name not in new:
            out[name] = 1 if name.startswith('?') else 50
        elif old[name][:2] != new[name][:2]:
            out[name] = _rows_apart(old[name], new[name])
    return out


def score(result):
    return FAILED if result is None else sum(result.values())


# Running in parallel: one process per lane

_job = None


def _start(lanes):
    global _free
    _free = queue.Queue()
    _free.put(lanes.get())


def _run(index):
    return _job[0](_job[1][index])


def parallel_map(function, items):
    global _job
    _job = (function, list(items))
    context = multiprocessing.get_context('fork')
    lanes = context.Queue()
    for lane in LANES:
        lanes.put(lane)
    with context.Pool(len(LANES), _start, (lanes,)) as pool:
        return pool.map(_run, range(len(_job[1])), chunksize=1 if len(_job[1]) < 200 else 8)


def prepare_references(units):
    missing = [u for u in dict.fromkeys(units) if u not in _references]
    _references.update(zip(missing, parallel_map(reference, missing)))


# Reading source

def code_only(text):
    """The text with comments blanked, so that offsets stay the same."""
    return re.sub(r'//[^\n]*|/\*.*?\*/', lambda m: re.sub(r'[^\n]', ' ', m[0]), text, flags=re.S)


def line_of(text, offset):
    return text.count('\n', 0, offset) + 1


def function_spans(text):
    """(start, end) of each top-level body; `end` is before its closing brace."""
    code, out = code_only(text), []
    for m in re.finditer(r'^\{|^(?=[^\s#/{}])[^;\n]*(?:\([^;{}]*\)[^;{}]*)\{', code, re.M):
        end = code.find('\n}', m.end())
        if end > 0:
            out.append((m.start(), end))
    return out


def function_name(text):
    m = re.search(r'([~\w]+)\s*\(', code_only(text))
    return m[1] if m else '?'


def included_files(unit):
    seen, todo = set(), [unit]
    while todo:
        for name in re.findall(r'#include "([^"]+)"', read(todo.pop())):
            path = next((d + name for d in INCLUDE_DIRS if os.path.exists(d + name)), None)
            if path and path not in seen:
                seen.add(path)
                todo.append(path)
    return seen


def apply_edits(text, edits):
    """Apply (start, end, replacement) edits that do not overlap."""
    for start, end, new in sorted(edits, reverse=True):
        text = text[:start] + new + text[end:]
    return text


# add_site and del_site are the game's own.
_FAKE = r'(?!(?:add|del)_site\b)\w*(?:budget|probe|stand_in|_spend|spend_|_pad|_site|picker_free)\w*'
FAKE_CALL = re.compile(
    r'\n[ \t]*(?:' + _FAKE + r'\([^;\n]*\);[ \t]*)+(?://[^\n]*)?(?=\n)'
    r'|\n[ \t]*(?:if \(0\) \{[^{}\n]*\}[ \t]*)+(?://[^\n]*)?(?=\n)')


def fake_call_functions():
    """(unit, function, start, end) of each function with a call that only spends the inline budget."""
    out = []
    for unit in sorted(COMMANDS):
        text = read(unit)
        if 'WORKAROUND' not in text:
            continue
        seen = set()
        for start, end in function_spans(text):
            if end not in seen and FAKE_CALL.search(text[start:end]):
                seen.add(end)
                out.append((unit, function_name(text[start:end]), start, end))
    return out


def undo_candidates(text):
    """(kind, edits) for each marked or recognisable workaround, each undone on its own."""
    code, out = code_only(text), []

    def add(kind, *edits):
        out.append((kind, edits))

    casts = (r'\b(?:static_cast|reinterpret_cast|const_cast)<\s*(?:const\s+)?[\w:]+(?:\s*\*)?\s*(?:const\s+)?volatile\s*&>\('
             r'|\b(?:static_cast|const_cast)<\s*(?:const\s+)?volatile\s+[\w:\s]+&>\(')
    for m in re.finditer(casts, code):
        depth, end = 1, m.end()
        while depth:
            depth += {'(': 1, ')': -1}.get(code[end], 0)
            end += 1
        add('volatile', (m.start(), end, text[m.end():end - 1]))
    for m in re.finditer(r'\*\((?:const )?(?:[\w ]+ volatile|volatile [\w ]+) ?\*\)\s*&\s*', code):
        add('volatile', (m.start(), m.end(), ''))
    for m in re.finditer(r'\bvolatile\s+', code):
        add('volatile keyword', (m.start(), m.end(), ''))

    ons = list(re.finditer(r'^[ \t]*#pragma auto_inline\(on\)[^\n]*\n', code, re.M))
    for m in re.finditer(r'^[ \t]*#pragma auto_inline\(off\)[^\n]*\n', code, re.M):
        on = next((x for x in ons if x.start() > m.start()), None)
        if on:
            add('noinline', (m.start(), m.end(), ''), (on.start(), on.end(), ''))

    calls = {}
    for m in re.finditer(r'^[ \t]*(' + _FAKE + r')\([^;\n]*\);[^\n]*\n', code, re.M):
        calls.setdefault(m[1], []).append((m.start(), m.end(), ''))
    for edits in calls.values():
        for edit in edits:
            add('fake call', edit)
        if len(edits) > 1:
            add('fake call, all sites', *edits)
    for m in re.finditer(r'^[ \t]*if \(0\)[^\n{]*;[^\n]*\n', code, re.M):
        add('if (0)', (m.start(), m.end(), ''))
    for m in re.finditer(r'__forceinline', code):
        add('forceinline', (m.start(), m.end(), 'inline'))

    declaration = (r'^([ \t]+)(?:static\s+)?((?:const\s+)?(?:unsigned\s+)?[\w:]+(?:\s*[*&]\s*(?:const\s+)?|\s+))(\w+)'
                   r'(?:\s*=\s*([^;]+))?;[^\n]*\n')
    for mark in re.finditer(r'\bWORKAROUND\((?:decl|type|noinline|inline)\)', text):
        begin = end = text.rfind('\n', 0, mark.start()) + 1
        for _ in range(14):
            end = text.find('\n', end) + 1 or len(text)
        body_end = code.find('\n}', end)
        body_end = body_end if body_end > 0 else len(code)
        for v in re.finditer(declaration, code[begin:end], re.M):
            if v[2].strip() in ('return', 'goto', 'break', 'else', 'case', 'delete'):
                continue
            name, at, after = v[3], begin + v.start(), begin + v.end()
            rest = code[after:body_end]
            uses = list(re.finditer(rf'\b{name}\b', rest))
            if not uses:
                add(f'unused local {name}', (at, after, ''))
            elif v[4] and len(uses) <= 6 and not re.search(
                    rf'\b{name}\b\s*(?:[-+*/|&^]?=(?!=)|\+\+|--)|(?:\+\+|--|&)\s*{name}\b', rest):
                value = text[begin + v.start(4):begin + v.end(4)]
                if not re.fullmatch(r'[\w.\->\[\]]+(\([^()]*\))?', value):
                    value = f'({value})'
                add(f'named local {name}', (at, after, ''),
                    *[(after + u.start(), after + u.end(), value) for u in uses])
    return list(dict.fromkeys(out))


def main():
    open_lanes()
    units = game_units()

    def order(unit):
        obj = compile_unit(unit, read(unit))
        return obj and (output_order(obj), functions(obj))

    first, *others = [parallel_map(order, units) for _ in range(3)]
    print('failed to compile:', [u for u, a in zip(units, first) if a is None])
    for n, other in enumerate(others, 2):
        print(f'run {n} differs from run 1:', [u for u, a, b in zip(units, first, other) if a != b])


if __name__ == '__main__':
    main()
