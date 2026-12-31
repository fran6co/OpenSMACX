"""Translates an assembly file into C++ for the systems that have no assembler for it.

    translate.py <file.asm> <output.cpp> <dependency file> <folder with declarations> ...

Each instruction becomes one statement, with the registers as variables and a goto for each jump, so that the compiler
can make a program for any processor with 32-bit addresses from it. Nobody edits the output. Only the instructions that
the files use are here; any other one stops the build.

- A condition (is_e, is_b ...) is calculated only when a later instruction uses it.
- The renderers write addresses into their own instructions. Each of those places is a variable here.
- The stack is an array, because some loops use ESP as one more register.
- Procedures hand over registers in their own ways, so they all share `Registers`. A function with the declaration that
  the C++ code knows puts the arguments on the stack and calls the procedure.
- Floating point numbers are doubles: the game sets the processor to that precision.
"""
import re
import sys
from pathlib import Path

from masm import AsmError, Module, Value
from procedure import PATCHED, Procedure, c_name, hexed

def link_name(name):
    """The name in C++ of a decorated name, with its scope."""
    if name.startswith("?"):
        parts = name[1:].split("@@")[0].split("@")
        return "::".join(reversed(parts))
    return name[1:] if name.startswith("_") else name


class Data:
    """The data of a module as arrays: one for each public name, private names are positions in them."""

    def __init__(self, module, code_labels):
        self.arrays, self.places = [], {}  # name -> [items]; label -> (array, offset)
        self.jumps = {}  # code label -> number
        items = size = None
        for entry in module.data:
            if entry[0] == "segment":
                items = None
            elif entry[0] == "label":
                name = entry[1]
                if items is None or name in module.publics:
                    items, size = [], 0
                    self.arrays.append((name, items))
                self.places[name] = (self.arrays[-1][0], size)
            else:
                if items is None:  # data without a name, which nothing can use
                    items, size = [], 0
                    self.arrays.append((None, items))
                _, width, value = entry
                if not isinstance(value, tuple) and value.names:
                    label = next(iter(value.names))
                    if label not in code_labels:
                        raise AsmError(f"data with the address of {label}")
                    value = Value(self.jumps.setdefault(label, len(self.jumps) + 1))
                items.append((width, value))
                size += width

    def text(self):
        out = []
        for name, items in self.arrays:
            if name is None:
                continue
            groups = []
            for width, value in items:
                kind = {1: "u8", 2: "u16", 4: "u32", 8: "u64"}[width]
                if isinstance(value, tuple):
                    kind, value = ("float" if width == 4 else "double"), value[1] + ("f" if width == 4 else "")
                else:
                    value = str(value.number & ((1 << 8 * width) - 1)) + ("u" if width == 4 else "")
                if groups and groups[-1][0] == kind:
                    groups[-1][1].append(value)
                else:
                    groups.append((kind, [value]))
            fields = " ".join(f"{k} part_{i}[{len(v)}];" for i, (k, v) in enumerate(groups))
            values = ",\n    ".join("{" + self.compact(v) + "}" for _, v in groups)
            own = c_name(name)
            out.append(f"extern struct __attribute__((packed, aligned(16))) {own}_layout {{ {fields} }} {own} "
                       f"asm(\"{link_name(name)}\");\n"
                       f"decltype({own}) {own} = {{\n    {values}}};\n")
        return "\n".join(out)

    @staticmethod
    def compact(values):
        if set(values) <= {"0", "0u"}:
            return ""
        return ", ".join(values)


class Translation:
    def __init__(self, path, folders):
        self.path, self.module = Path(path), Module(path)
        self.folders = folders
        labels = {entry[1] for _, body in self.module.procs for entry in body if entry[0] == "label"}
        self.data = Data(self.module, labels)
        self.jumps = self.data.jumps
        self.names = {name: "run_" + c_name(link_name(name)) for name, _ in self.module.procs}
        self.called, self.externs, self.patches, self.headers = set(), {}, {}, set()
        self.find_patches(labels)

    def address_of(self, name):
        if name in self.data.places:
            array, offset = self.data.places[name]
            return f"ADDRESS({c_name(array)})", offset
        if name in self.module.externs:
            self.externs[name] = link_name(name)
            return f"ADDRESS({c_name(name)})", 0
        raise AsmError(f"unknown name {name}")

    # ------------------------------------------------- instructions that get changed

    def find_patches(self, labels):
        """mov dword ptr [label + offset], register: the label and the offset in the instruction there."""
        for _, body in self.module.procs:
            for entry in body:
                if entry[0] == "op" and entry[1] == "mov":
                    to = self.module.operand(entry[2][0])
                    if to.kind == "mem" and len(to.value.names) == 1 and next(iter(to.value.names)) in labels:
                        self.patches[next(iter(to.value.names))] = [to.value.number, False]

    def patched_place(self, operand):
        if operand.kind == "mem" and len(operand.value.names) == 1 and next(iter(operand.value.names)) in self.patches:
            return "patch_" + c_name(next(iter(operand.value.names)))
        return None

    def patch_variable(self, procedure, at, op, operands):
        for label, place in procedure.labels.items():
            if place == at and label in self.patches:
                offset, _ = self.patches[label]
                if offset != self.patch_offset(op, operands):
                    raise AsmError(f"{label} is changed at a wrong place")
                self.patches[label][1] = True
                return "patch_" + c_name(label)
        return None  # nothing ever changes it

    @staticmethod
    def patch_offset(op, operands):
        """Where the 32-bit address is in the machine code of the instruction."""
        memory = next((o for o in operands if o.kind == "mem"), None)
        if memory is None and op == "add" and operands[0].name != "eax" and operands[0].size == 4:
            return 2
        size = Procedure.common_size(*operands)
        if op not in ("mov", "cmp", "add"):
            raise AsmError(f"a changed {op}")
        scaled = len(memory.value.regs) > 1 or any(f != 1 for f in memory.value.regs.values())
        return (size == 2) + 1 + 1 + scaled

    # -------------------------------------------------------------- the C++ functions

    def declaration(self, name):
        """The declaration of a routine: (file, result, parameters), or None when no C++ code knows it."""
        scope, _, short = link_name(name).rpartition("::")
        pattern = re.compile(r"(?:^|\n)[ \t]*((?:extern \"C\"\s+)?)([\w ]+?[\s*&]+)(?:__cdecl\s+)?" + short +
                             r"\s*\(([^(){};]*)\)\s*;")
        for folder in self.folders:
            for path in sorted(Path(folder).glob("*.h")) + sorted(Path(folder).glob("*.cpp")):
                found = pattern.search(path.read_text(encoding="utf-8", errors="replace"))
                if found:
                    self.headers.add(path)
                    return path, found[2].strip(), " ".join(found[3].split()), scope
        return None

    def function(self, name, declared):
        path, result, parameters, scope = declared
        listed = [] if parameters in ("", "void") else [p.strip() for p in parameters.split(",")]
        c_linkage = not name.startswith("?")
        texts, values = [], []
        for i, parameter in enumerate(listed):
            named = re.match(r"(.+[\s*&])(\w+)$", parameter)
            kind = named[1].strip() if named and named[2] not in ("int", "char", "short", "long") else parameter
            texts.append(f"{kind} p{i}")
            values.append(f"(u32)&p{i}" if kind.endswith("&") else f"(u32)p{i}")
        lines = [("extern \"C\" " if c_linkage else "") +
                 f"{result} {link_name(name)}({', '.join(texts)}) {{",
                 "    alignas(16) [[clang::uninitialized]] u32 stack[STACK];",
                 "    Registers registers = {};",
                 f"    registers.esp = (u32)(stack + STACK - {len(listed) + 1});"]
        lines += [f"    stack[STACK - {len(listed) - i}] = {value};" for i, value in enumerate(values)]
        lines.append(f"    {self.names[name]}(registers);")
        if result != "void":
            lines += [f"    {result} result;",
                      "    static_assert(sizeof result == 4 || sizeof result == 8, \"in eax, or in edx and eax\");",
                      "    const u32 both[2] = {registers.eax, registers.edx};",
                      "    __builtin_memcpy(&result, both, sizeof result);", "    return result;"]
        return "\n".join(lines + ["}"]) + "\n"

    def text(self):
        procedures = []
        for i, (name, body) in enumerate(self.module.procs):
            following = [name for name, _ in self.module.procs[i + 1:i + 2]]
            last = ("run_on", following, "(goes on in the next procedure)") if following else None
            procedures.append(Procedure(self, name, body, last))
        code = [p.text() for p in procedures]  # also finds the calls
        for label, (_, used) in self.patches.items():
            if not used:
                raise AsmError(f"{label} is changed, but it has no {PATCHED:X}h")
        functions, headers = [], []
        for name in self.names:
            declared = self.declaration(name)
            if name in self.called or "@@YA?AU" in name:
                continue  # it takes or returns registers
            if declared:
                functions.append(self.function(name, declared))
                header = declared[0]
                if header.parent == self.path.parent and header.suffix == ".h" and header.name not in headers:
                    headers.append(header.name)
            else:
                functions.append(f"// Nothing calls {link_name(name)}.\n")
        out = [f"// Made from {self.path.name} by {Path(__file__).name}: one statement for each instruction."]
        out += [f'#include "{h}"' for h in headers]
        out += ['#include "x86.h"', "using namespace x86;", ""]
        out += [f'extern u8 {c_name(n)}[] asm("{l}");' for n, l in sorted(self.externs.items())]
        out += ["", self.data.text(), "// In words, more than the procedures can push",
                f"enum {{ STACK = {self.stack_words(procedures)} }};", ""]
        if self.patches:
            out += ["// The addresses that a draw has inside its instructions"]
            out += [f"static u32 patch_{c_name(label)} = {hexed(PATCHED)};" for label in self.patches] + [""]
        out += ["namespace {"] + [f"void {self.names[n]}(Registers &registers);" for n in self.names] + [""]
        return "\n".join(out + code + ["}  // namespace", ""] + functions)

    def stack_words(self, procedures):
        """The most that a chain of calls can push, counting every push as if none was taken back."""
        own, calls = {}, {}
        for p in procedures:
            own[p.name], calls[p.name] = 4, set()
            for op, args, _ in p.items:
                low = [a.lower() for a in args]
                own[p.name] += {"push": 4, "pushad": 32}.get(op, 0)
                if op == "sub" and low[0] == "esp":
                    own[p.name] += self.module.constant(args[1])
                if op in ("call", "run_on"):
                    calls[p.name].add(self.module.expand(args[0]))

        def most(name):
            return own[name] + max([most(c) for c in calls[name]], default=0)
        return max(most(p.name) for p in procedures) // 4 + 32


def main():
    path, output, dependencies, *folders = sys.argv[1:]
    try:
        translation = Translation(path, folders)
        text = translation.text()
    except AsmError as error:
        sys.exit(f"{path}: {error}")
    Path(output).write_text(text)
    files = " ".join(str(f).replace(" ", "\\ ") for f in translation.module.files + sorted(translation.headers))
    Path(dependencies).write_text(f"{output}: {files}\n".replace(output, output.replace(" ", "\\ "), 1))


if __name__ == "__main__":
    main()
