"""Translates the blocks of inline assembly that C++ files include.

    blocks.py <folder with the blocks> <output folder>

The output has a file with the same name for each block, which works on the variables of the function around it like the
original. The statements are those of translate.py. Three things are different here:

- Some blocks calculate where to jump. They get a number in place of the address of a label.
- Blocks leave floating point numbers for the next one, so these are on a stack that all blocks share (x86.h).
- A few blocks read a register that they never set. A comment in them says which variable VC6 has in it at that place:
  "// On entry: edx = end_row".
"""
import re
import sys
from pathlib import Path

from masm import AsmError, Module
from procedure import CONDITIONS, GENERAL, Procedure
from registers import read_from_outside

# What the statements use beside the registers. No variable of the game may have such a name.
OWN = {"esp", "stack", "fpu", "old", "with", "now", "count", "fill", "pushed", "product"}
OWN |= {f"is_{c}" for c in CONDITIONS}


class Source(Module):
    """One file: its instructions, with those of the files that it includes."""

    def __init__(self, path):
        super().__init__()
        self.body, self.on_entry = [], {}
        self.procs.append((path.stem, self.body))
        self.add(path)

    def add(self, path):
        text = path.read_text()
        for line in re.sub(r"//.*", "", text).splitlines():
            included = re.match(r'#include "(.*)"', line)
            if included:
                self.add(path.parent / included[1])
                continue
            line = re.sub(r"^\s*__asm\b|[{}]", "", line).strip()
            label = re.fullmatch(r"(\w+):", line)
            if label:
                self.body.append(("label", label[1]))
            elif line:
                self.instruction(line)
        self.on_entry |= dict(re.findall(r"// On entry: (\w+) = (\w+)", text))


class Block(Procedure):
    def __init__(self, source, name):
        self.source, self.exact_sizes = source, set()
        self.stores = self.uses_fpu = False
        labels = [entry[1] for entry in source.body if entry[0] == "label"]
        taken = [entry[2][1] for entry in source.body if entry[0] == "op" and entry[1] == "lea"]
        self.jumps = {label: i + 1 for i, label in enumerate(label for label in labels if label in taken)}
        self.module, self.names = source, {}
        super().__init__(self, name, source.body, ("finish", [], ""))
        outside = read_from_outside(source, self.items, self.next)
        if outside != set(source.on_entry):
            raise AsmError(f"registers from outside: {sorted(outside)}. "
                           f"The comment about them names {sorted(source.on_entry)}")

    # What a translation of a whole file gives to its procedures

    def address_of(self, name):
        if name in self.jumps:
            return str(self.jumps[name]), 0
        if name in self.labels or re.split(r"\W", name)[0] in OWN:
            raise AsmError(f"{self.name}: a variable with the name {name}")
        return f"ADDRESS({name})", 0

    @staticmethod
    def patched_place(operand):
        return None

    # ------------------------------------------------------------------- operands

    def common_size(self, *operands):
        try:
            return super().common_size(*operands)
        except AsmError:
            self.exact_sizes |= {self.variable(o) for o in operands if o.kind == "mem"}
            return 4

    def variable(self, operand):
        """The C++ name of an operand that is a whole variable."""
        if operand.kind != "mem" or len(operand.value.names) != 1 or operand.value.regs or operand.value.number:
            raise AsmError(f"{self.name}: an operand without a size")
        name = next(iter(operand.value.names))
        self.address_of(name)
        return name

    def write(self, operand, size, text):
        self.stores |= operand.kind == "mem"
        return super().write(operand, size, text)

    def repeat(self, size, source):
        self.stores = True
        return super().repeat(size, source)

    # Only the string instructions use a flag that PUSHF saves, and `directions` knows it.

    def do_pushf(self):
        return ["esp -= 2;"]

    def do_popf(self):
        return ["esp += 2;"]

    def do_finish(self):
        """A block that changes no variable has its result in EAX, which is what the function around it returns."""
        return [] if self.stores or self.uses_fpu else ["return eax;"]

    # ------------------------------------------------------------- floating point

    def stack_of_doubles(self):
        self.deepest = 0

    def number(self, operand):
        if operand.kind == "st":
            return f"fpu.st({operand.value})"
        if operand.size:
            return f"MF{8 * operand.size}({self.address(operand.value)})"
        return self.variable(operand)

    def fpu(self, *statements):
        self.uses_fpu = True
        return [" ".join(statements)]

    def do_finit(self):
        return self.fpu("fpu.reset();")

    def do_fstcw(self, to):
        return self.fpu(self.write(to, 2, "fpu.control"))

    def do_fldcw(self, source):
        return self.fpu(f"fpu.control = {self.read(source, 2)};")

    def do_fld1(self):
        return self.fpu("fpu.push(1);")

    def do_fild(self, source):
        return self.fpu(f"fpu.push({self.read(source, source.size, True) if source.size else self.variable(source)});")

    def calculate(self, to, source, sign, reverse=False, pop=False):
        if source is None:
            to, source = self.t.module.operand("st"), to
        a, b = self.number(to), self.number(source)
        if reverse:
            a, b = b, a
        return self.fpu(f"{self.number(to)} = fpu.round((long double){a} {sign} {b});", *["fpu.pop();"] * pop)

    def do_fmul(self, to, source=None):
        return self.calculate(to, source, "*")

    def do_fmulp(self, to, source):
        return self.calculate(to, source, "*", pop=True)

    def do_fdivp(self, to, source):
        return self.calculate(to, source, "/", pop=True)

    def do_fdivr(self, to, source):
        return self.calculate(to, source, "/", reverse=True)

    def do_fistp(self, to):
        self.stores = True
        return self.fpu(f"store_integer(fpu, {self.variable(to)}, fpu.pop());")

    # --------------------------------------------------------------------- output

    def text(self):
        body = "\n".join(self.statements())
        used = [r for r in GENERAL if r != "esp" and re.search(rf"\b{r}\b", re.sub("//.*", "", body))]
        entry = {r: f"M32(ADDRESS({name}))" for r, name in self.source.on_entry.items()}
        out = ["{", "    using namespace x86;"]
        out += [f'    static_assert(sizeof({n}) == 4, "The assembly takes it as a DWORD");'
                for n in sorted(self.exact_sizes)]
        if used:
            out.append("    u32 " + ", ".join(f"{r} = {entry.get(r, 0)}" for r in used) + ";")
        if "esp" in body:
            pushes = sum(4 for op, _, _ in self.items if op.startswith("push"))
            out += [f"    u32 stack[{pushes // 4}];", f"    u32 esp = (u32)(stack + {pushes // 4});"]
        if self.used:
            out.append("    bool " + ", ".join(f"is_{c} = false" for c in CONDITIONS if c in self.used) + ";")
        if self.uses_fpu:
            out.append("    Fpu &fpu = the_fpu();")
        out += [body, "}"]
        return "\n".join(out) + "\n"


def main():
    source, output = map(Path, sys.argv[1:])
    output.mkdir(parents=True, exist_ok=True)
    for path in sorted(source.glob("*.inc")):
        try:
            text = f"// Made from {path.name} by blocks.py: one statement for each instruction.\n"
            text += Block(Source(path), path.stem).text()
        except AsmError as error:
            sys.exit(f"{path}: {error}")
        (output / path.name).write_text(text)


if __name__ == "__main__":
    main()
