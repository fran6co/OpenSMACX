"""The instructions of a procedure as statements in C++."""
import re

from masm import JUMPS, REGS, AsmError, Operand

GENERAL = "eax ebx ecx edx esi edi ebp esp".split()
CONDITIONS = ("e", "b", "be", "l", "le", "s")
PATCHED = 0x1020304  # stands in an instruction where the program writes an address


def c_name(name):
    return re.sub(r"\W", "_", name)


def hexed(number):
    number &= 0xFFFFFFFF
    return str(number) if number < 10 else f"0x{number:X}u"


class Procedure:
    def __init__(self, translation, name, body, last):
        """`last` is an instruction for a body that goes on behind its end."""
        self.t, self.name = translation, name
        self.items, self.labels = [], {}
        for entry in body:
            if entry[0] == "label":
                self.labels[entry[1]] = len(self.items)
            elif entry[0] == "op":
                self.items.append(entry[1:])
        if self.items[-1][0] not in ("ret", "jmp") or len(self.items) in self.labels.values():
            if last is None:
                raise AsmError(f"{name} runs past its end")
            self.items.append(last)
        self.flow()
        self.walked = {0}
        self.directions()
        self.live_conditions()
        self.stack_of_doubles()

    # ---------------------------------------------------------------- control flow

    def target(self, text):
        if text not in self.labels:
            raise AsmError(f"{self.name} jumps out to {text}")
        return self.labels[text]

    def flow(self):
        self.next = []
        for at, (op, args, source) in enumerate(self.items):
            if op == "jmp":
                if args[0] in self.labels:
                    after = [self.target(args[0])]
                else:
                    after = [self.target(label) for label in self.table(args[0])]
            elif op in JUMPS or op == "loop":
                after = [at + 1, self.target(args[0])]
            elif op in ("ret", "run_on", "finish"):
                after = []
            else:
                after = [at + 1]
            self.next.append(after)
        self.reached, todo = set(), [0]
        while todo:
            at = todo.pop()
            if at in self.reached:
                continue
            self.reached.add(at)
            todo += self.next[at]

    def table(self, text):
        """The labels that a jump to a calculated address can reach: all whose address the program takes."""
        labels = [label for label in self.t.jumps if label in self.labels]
        if not labels:
            raise AsmError(f"jump to {text}")
        return labels

    # ------------------------------------------------------------------ conditions

    FULL = ("add", "sub", "cmp", "test", "and", "or", "xor", "neg", "adc", "sbb")
    ONLY_CARRY = ("bt", "rol", "ror")
    KEEP_CARRY = ("inc", "dec")
    SHIFTS = ("shl", "shr", "sar", "shld", "shrd")
    MULTIPLY = ("imul", "mul")

    def needs(self, op):
        if op in JUMPS:
            return {JUMPS[op].lstrip("!")}
        if op == "setne":
            return {"e"}
        return {"b"} if op in ("adc", "sbb") else set()

    def sets(self, op):
        """The conditions that no longer hold their old value after the instruction."""
        if op in self.FULL or op in self.MULTIPLY or op == "call" or op in self.SHIFTS:
            return set(CONDITIONS)
        if op in self.ONLY_CARRY:
            return {"b", "be"}
        if op in self.KEEP_CARRY:
            return set(CONDITIONS) - {"b"}
        return set()

    def variable_count(self, op, args):
        return op in self.SHIFTS and args[-1].lower() == "cl"

    def live_conditions(self):
        self.live = [set() for _ in self.items]  # after the instruction
        before = [set() for _ in self.items] + [set()]
        changed = True
        while changed:
            changed = False
            for at in range(len(self.items) - 1, -1, -1):
                op, args, _ = self.items[at]
                after = set().union(*(before[n] for n in self.next[at])) if self.next[at] else set()
                kept = after if self.variable_count(op, args) else after - self.sets(op)
                new = kept | self.needs(op)
                if after != self.live[at] or new != before[at]:
                    self.live[at], before[at], changed = after, new, True
        if before[0]:
            raise AsmError(f"{self.name} uses a condition from outside")
        self.used = set().union(*self.live) if self.live else set()

    # ---------------------------------------------------------- floating point stack

    PUSH = {"fild": 1, "fld": 1, "fld1": 1}
    POP = {"fstp": 1, "fistp": 1, "faddp": 1, "fsubp": 1, "fmulp": 1, "fdivp": 1}

    def stack_of_doubles(self):
        self.depth = {0: 0}
        todo = [0]
        while todo:
            at = todo.pop()
            op = self.items[at][0]
            after = self.depth[at] + self.PUSH.get(op, 0) - self.POP.get(op, 0)
            if after < 0 or (op in ("ret", "call", "run_on") and after):
                raise AsmError(f"{self.name}: numbers left on the floating point stack")
            for n in self.next[at]:
                if n not in self.depth:
                    self.depth[n] = after
                    todo.append(n)
                elif self.depth[n] != after:
                    raise AsmError(f"{self.name}: two depths of the floating point stack")
        self.deepest = max(self.depth.values()) + 1

    # ------------------------------------------------------------------- operands

    def address(self, value, patched=None):
        parts = []
        for reg, factor in value.regs.items():
            parts.append(reg if factor == 1 else f"{reg} * {factor}")
        number = value.number
        for name, factor in value.names.items():
            if factor != 1:
                raise AsmError(f"{factor} times the address of {name}")
            text, extra = self.t.address_of(name)
            parts.append(text)
            number += extra
        if patched:
            if number & 0xFFFFFFFF != PATCHED:
                raise AsmError(f"the place to patch has an offset: {patched}")
            parts.append(patched)
        elif number & 0xFFFFFFFF or not parts:
            number &= 0xFFFFFFFF
            if number >= 0x80000000 and parts:
                return " + ".join(parts) + f" - {hexed(-number)}"
            parts.append(hexed(number))
        return " + ".join(parts)

    def read(self, operand, size, signed=False):
        if operand.kind == "imm":
            if operand.value.names:
                return f"({self.address(operand.value)})"
            if operand.patched:
                return operand.patched
            return hexed(operand.value.number & ((1 << 8 * size) - 1))
        if operand.kind == "reg":
            reg, width, shift = REGS[operand.name]
            text = reg if width == 4 else f"(u{8 * width})({reg} >> 8)" if shift else f"(u{8 * width}){reg}"
        else:
            text = f"M{8 * size}({self.address(operand.value, operand.patched)})"
        return f"(s{8 * size}){text}" if signed else text

    def write(self, operand, size, text):
        if operand.kind == "mem":
            return f"M{8 * size}({self.address(operand.value, operand.patched)}) = {text};"
        if operand.kind != "reg":
            raise AsmError("a number as destination")
        reg, width, shift = REGS[operand.name]
        if width == 4:
            return f"{reg} = {text};"
        if width == 2:
            return f"{reg} = ({reg} & 0xFFFF0000u) | (u16)({text});"
        if shift:
            return f"{reg} = ({reg} & 0xFFFF00FFu) | (u32)(u8)({text}) << 8;"
        return f"{reg} = ({reg} & 0xFFFFFF00u) | (u8)({text});"

    # --------------------------------------------------------------- instructions

    def conditions(self, at, table):
        """Statements for those conditions that somebody uses later."""
        out = []
        op = self.items[at][0]
        for name in CONDITIONS:
            if name in self.live[at] and name in self.sets(op):
                if name not in table:
                    raise AsmError(f"{self.name}: condition {name} after {op}: {self.items[at][2]}")
                out.append(f"is_{name} = {table[name]};")
        return out

    @staticmethod
    def of_result(bits):
        return {"e": "now == 0", "s": f"(s{bits})now < 0"}

    def statement(self, at):
        op, args, source = self.items[at]
        method = getattr(self, "do_" + op.replace(" ", "_"), None)
        if op in JUMPS:
            condition = JUMPS[op]
            text = ("!" if condition[0] == "!" else "") + "is_" + condition.lstrip("!")
            return [f"if ({text}) goto {self.label(args[0])};"]
        if method is None:
            raise AsmError(f"{self.name}: no translation for {source}")
        self.at = at
        if op in ("jmp", "call", "run_on", "loop"):
            return method(*args)
        operands = [self.t.module.operand(a) for a in args]
        for operand in operands:
            operand.patched = None
            if operand.kind in ("mem", "imm") and operand.value.number & 0xFFFFFFFF == PATCHED:
                operand.patched = self.t.patch_variable(self, at, op, operands)
        return method(*operands)

    def label(self, name):
        return "at_" + c_name(name)

    @staticmethod
    def common_size(*operands):
        for operand in operands:
            if operand.kind == "reg":
                return operand.size
        for operand in operands:
            if operand.size:
                return operand.size
        raise AsmError("an operand without a size")

    def do_mov(self, to, source):
        size = self.common_size(to, source)
        place = self.t.patched_place(to)
        if place:
            return [f"{place} = {self.read(source, 4)};"]
        return [self.write(to, size, self.read(source, size))]

    def do_movzx(self, to, source):
        return [self.write(to, to.size, self.read(source, source.size))]

    def do_movsx(self, to, source):
        return [self.write(to, to.size, f"(u32)(s32){self.read(source, source.size, True)}")]

    def do_lea(self, to, source):
        return [self.write(to, to.size, self.address(source.value))]

    def do_nop(self):
        return []

    do_cli = do_sti = do_nop

    def do_out(self, port, value):
        return ["__builtin_trap();  // Windows does not allow it either"]

    def do_push(self, source):
        return [f"{{ const u32 pushed = {self.read(source, 4)}; esp -= 4; M32(esp) = pushed; }}"]

    def do_pop(self, to):
        return [self.write(to, 4, "M32(esp)"), "esp += 4;"]

    ALL = "eax ecx edx ebx esp ebp esi edi".split()

    def do_pushad(self):
        out = [f"M32(esp - {4 * i + 4}) = {r};" for i, r in enumerate(self.ALL)]
        return [" ".join(out), "esp -= 32;"]

    def do_popad(self):
        out = [f"{r} = M32(esp + {28 - 4 * i});" for i, r in enumerate(self.ALL) if r != "esp"]
        return [" ".join(out), "esp += 32;"]

    def do_leave(self):
        return ["esp = ebp; ebp = M32(esp); esp += 4;"]

    def do_ret(self):
        return ["esp += 4;"] + [f"registers.{r} = {r};" for r in GENERAL] + ["return;"]

    def do_run_on(self, name):
        self.t.called.add(name)
        return [" ".join(f"registers.{r} = {r};" for r in GENERAL) + f" return {self.t.names[name]}(registers);"]

    def do_call(self, name):
        name = self.t.module.expand(name)
        if name not in self.t.names:
            raise AsmError(f"{self.name} calls {name}")
        self.t.called.add(name)
        return ["esp -= 4; " + " ".join(f"registers.{r} = {r};" for r in GENERAL),
                f"{self.t.names[name]}(registers);",
                " ".join(f"{r} = registers.{r};" for r in GENERAL)]

    def do_jmp(self, name):
        if name in self.labels:
            return [f"goto {self.label(name)};"]
        operand = self.t.module.operand(name)
        operand.patched = None
        cases = " ".join(f"case {self.t.jumps[l]}: goto {self.label(l)};" for l in self.table(name))
        return [f"switch ({self.read(operand, 4)}) {{ {cases} default: __builtin_trap(); }}"]

    def two(self, to, source, sign, keep=False, carry=False):
        size = self.common_size(to, source)
        bits = 8 * size
        a, b = self.read(to, size), self.read(source, size)
        c = " + is_b" if carry else ""
        wide = f"(s64)(s{bits})old {sign} (s64)(s{bits})with" + (f" {sign} (s64)is_b" if carry else "")
        live = self.live[self.at]
        if not live and not keep and not carry:
            return [self.write(to, size, f"{a} {sign} {b}")]
        out = [f"const u{bits} old = {a}, with = {b};"]
        if not keep or "s" in live:
            out.append(f"const u{bits} now = old {sign} with" + (f" {sign} is_b" if carry else "") + ";")
        if sign == "-" and not carry:
            table = {"e": "old == with", "b": "old < with", "be": "old <= with",
                     "l": f"(s{bits})old < (s{bits})with", "le": f"(s{bits})old <= (s{bits})with",
                     "s": f"(s{bits})now < 0"}
        else:
            table = self.of_result(bits) | {"l": f"{wide} < 0", "le": f"{wide} <= 0"}
            table["b"] = f"(u64)old {'+' if sign == '+' else '<'} (u64)with{c}" + (f" >> {bits}" if sign == "+" else "")
        conditions = self.conditions(self.at, table)
        if carry:  # the new carry depends on the old one
            conditions.sort(key=lambda text: text.startswith("is_b "))
        out += conditions
        if not keep:
            out.append(self.write(to, size, "now"))
        return ["{ " + " ".join(out) + " }"]

    def do_add(self, to, source):
        return self.two(to, source, "+")

    def do_sub(self, to, source):
        return self.two(to, source, "-")

    def do_cmp(self, a, b):
        return self.two(a, b, "-", keep=True)

    def do_adc(self, to, source):
        return self.two(to, source, "+", carry=True)

    def do_sbb(self, to, source):
        return self.two(to, source, "-", carry=True)

    def one(self, to, sign):
        size = self.common_size(to)
        bits = 8 * size
        a = self.read(to, size)
        if not self.live[self.at] & self.sets("inc"):
            return [self.write(to, size, f"{a} {sign} 1")]
        table = self.of_result(bits) | {"l": f"(s64)(s{bits})old {sign} 1 < 0",
                                                  "le": f"(s64)(s{bits})old {sign} 1 <= 0"}
        return ["{ " + " ".join([f"const u{bits} old = {a}, now = old {sign} 1;"] + self.conditions(self.at, table) +
                                [self.write(to, size, "now")]) + " }"]

    def do_inc(self, to):
        return self.one(to, "+")

    def do_dec(self, to):
        return self.one(to, "-")

    def do_neg(self, to):
        size = self.common_size(to)
        bits = 8 * size
        table = {"e": "old == 0", "b": "old != 0", "be": "true", "l": f"0 < (s{bits})old", "le": f"0 <= (s{bits})old",
                 "s": f"(s{bits})-old < 0"}
        return ["{ " + " ".join([f"const u{bits} old = {self.read(to, size)};"] + self.conditions(self.at, table) +
                                [self.write(to, size, "-old")]) + " }"]

    def do_not(self, to):
        size = self.common_size(to)
        return [self.write(to, size, f"~{self.read(to, size)}")]

    def bitwise(self, to, source, sign, keep=False):
        size = self.common_size(to, source)
        bits = 8 * size
        a, b = self.read(to, size), self.read(source, size)
        if sign == "^" and a == b and not self.live[self.at]:
            return [self.write(to, size, "0")]
        if not self.live[self.at]:
            return [] if keep else [self.write(to, size, f"{a} {sign} {b}")]
        table = self.of_result(bits)
        table |= {"b": "false", "be": table["e"], "l": table["s"], "le": f"(s{bits})now <= 0"}
        return ["{ " + " ".join([f"const u{bits} now = {a} {sign} {b};"] + self.conditions(self.at, table) +
                                ([] if keep else [self.write(to, size, "now")])) + " }"]

    def do_and(self, to, source):
        return self.bitwise(to, source, "&")

    def do_or(self, to, source):
        return self.bitwise(to, source, "|")

    def do_xor(self, to, source):
        return self.bitwise(to, source, "^")

    def do_test(self, a, b):
        return self.bitwise(a, b, "&", keep=True)

    def shift(self, to, count, result, carry, extra=""):
        size = self.common_size(to)
        bits = 8 * size
        counted = count.kind == "reg"
        n = f"{self.read(count, 1)} & 31" if counted else str(count.value.number & 31)
        live = self.live[self.at] & self.sets("shl")
        table = self.of_result(bits) | {"b": carry}
        out = [f"const u{bits} old = {self.read(to, size)};", f"const u32 count = {n};"] + ([extra] if extra else [])
        out.append(f"const u{bits} now = {result};")
        conditions = " ".join(self.conditions(self.at, table)) if live else ""
        if conditions and counted:
            conditions = f"if (count) {{ {conditions} }}"
        out += [conditions] if conditions else []
        out.append(self.write(to, size, "now"))
        return ["{ " + " ".join(out) + " }"]

    def do_shl(self, to, count):
        bits = 8 * self.common_size(to)
        return self.shift(to, count, "old << count", f"(u64)old << count >> {bits} & 1")

    def do_shr(self, to, count):
        return self.shift(to, count, "old >> count", "old >> (count - 1) & 1")

    def do_sar(self, to, count):
        bits = 8 * self.common_size(to)
        return self.shift(to, count, f"(s{bits})old >> count", f"(s{bits})old >> (count - 1) & 1")

    def double(self, to, source, count, result, carry):
        if self.common_size(to, source) != 4:
            raise AsmError("a double shift of a small register")
        return self.shift(to, count, result, carry, f"const u32 fill = {self.read(source, 4)};")

    def do_shld(self, to, source, count):
        return self.double(to, source, count, "((u64)old << 32 | fill) << count >> 32", "old >> (32 - count) & 1")

    def do_shrd(self, to, source, count):
        return self.double(to, source, count, "((u64)fill << 32 | old) >> count", "old >> (count - 1) & 1")

    def rotate(self, to, count, sign):
        if self.common_size(to) != 4 or self.live[self.at] & {"b", "be"}:
            raise AsmError("a rotation of a small register, or its carry")
        return [self.write(to, 4, f"rotate_left({self.read(to, 4)}, {sign}{self.read(count, 1)})")]

    def do_rol(self, to, count):
        return self.rotate(to, count, "")

    def do_ror(self, to, count):
        return self.rotate(to, count, "-")

    def do_bt(self, source, bit):
        size = self.common_size(source, bit)
        if source.kind == "mem" and bit.kind != "imm":
            raise AsmError("bt of a bit outside the operand")
        place = f"({self.read(bit, size)} & {8 * size - 1})"
        return self.conditions(self.at, {"b": f"{self.read(source, size)} >> {place} & 1"})

    def no_conditions(self):
        if self.live[self.at]:
            raise AsmError(f"{self.name}: condition after {self.items[self.at][2]}")

    def do_imul(self, first, second=None, third=None):
        self.no_conditions()
        if second is None:
            size = self.common_size(first)
            if size == 1:
                raise AsmError("a multiplication of bytes")
            if size == 2:
                ax, dx = (Operand("reg", size=2, name=name) for name in ("ax", "dx"))
                return [f"{{ const s32 product = (s16)eax * {self.read(first, 2, True)}; "
                        f"{self.write(ax, 2, 'product')} {self.write(dx, 2, 'product >> 16')} }}"]
            return [f"{{ const s64 product = (s64)(s32)eax * {self.read(first, 4, True)}; eax = (u32)product; "
                    "edx = (u32)(product >> 32); }"]
        a, b = (second, third) if third else (first, second)
        size = self.common_size(first)
        return [self.write(first, size, f"{self.read(a, size)} * {self.read(b, size)}")]

    def do_mul(self, first):
        self.no_conditions()
        return [f"{{ const u64 product = (u64)eax * {self.read(first, 4)}; eax = (u32)product; "
                "edx = (u32)(product >> 32); }"]

    def do_idiv(self, by):
        self.no_conditions()
        if self.common_size(by) != 4:
            raise AsmError("a small division")
        return [f"{{ const s64 old = (s64)((u64)edx << 32 | eax), with = {self.read(by, 4, True)}; "
                "eax = (u32)(old / with); edx = (u32)(old % with); }"]

    def do_setne(self, to):
        return [self.write(to, 1, "!is_e")]

    def do_xchg(self, a, b):
        size = self.common_size(a, b)
        return [f"{{ const u{8 * size} old = {self.read(a, size)}, with = {self.read(b, size)}; "
                f"{self.write(a, size, 'with')} {self.write(b, size, 'old')} }}"]

    def do_loop(self, label):
        return [f"if (--ecx) goto {self.label(label)};"]

    # String instructions. The direction is known at each of them.

    def directions(self):
        """-1 from STD to the next CLD or POPF, 1 elsewhere: before each instruction."""
        self.direction, todo = {0: 1}, [0]
        while todo:
            at = todo.pop()
            after = {"std": -1, "cld": 1, "popf": 1}.get(self.items[at][0], self.direction[at])
            for n in self.next[at]:
                if self.direction.setdefault(n, after) != after:
                    raise AsmError(f"{self.name}: two directions at {self.items[n][2]}")
                if n not in self.walked:
                    self.walked.add(n)
                    todo.append(n)

    do_cld = do_std = do_nop

    def repeat(self, size, source):
        step = "+=" if self.direction[self.at] == 1 else "-="
        text = f"M{8 * size}(edi) = {source};"
        moves = f"esi {step} {size}, " if "esi" in source else ""
        return [f"for (; ecx; --ecx, {moves}edi {step} {size}) {text}"]

    def do_rep_movsb(self):
        return self.repeat(1, "M8(esi)")

    def do_rep_movsd(self):
        return self.repeat(4, "M32(esi)")

    def do_rep_stosb(self):
        return self.repeat(1, "(u8)eax")

    def do_rep_stosd(self):
        return self.repeat(4, "eax")

    def do_lodsb(self):
        if self.direction[self.at] != 1:
            raise AsmError("lodsb downwards")
        return [self.write(Operand("reg", size=1, name="al"), 1, "M8(esi)") + " esi += 1;"]

    # ------------------------------------------------------------- floating point

    def st(self, index):
        return f"f{self.depth[self.at] - 1 - index}"

    def number(self, operand):
        if operand.kind == "st":
            return self.st(operand.value)
        return f"MF{8 * operand.size}({self.address(operand.value)})"

    def do_fild(self, source):
        return [f"f{self.depth[self.at]} = {self.read(source, source.size, True)};"]

    def do_fld(self, source):
        return [f"f{self.depth[self.at]} = {self.number(source)};"]

    def calculate(self, to, source, sign):
        if source is None:
            to, source = Operand("st", value=0), to
        return [f"{self.number(to)} = {self.number(to)} {sign} {self.number(source)};"]

    def do_fadd(self, to, source=None):
        return self.calculate(to, source, "+")

    def do_fmul(self, to, source=None):
        return self.calculate(to, source, "*")

    def do_faddp(self, to, source):
        return self.calculate(to, source, "+")

    def do_fsubp(self, to, source):
        return self.calculate(to, source, "-")

    def do_fxch(self, other):
        a, b = self.st(0), self.st(other.value)
        return [f"{{ const double kept = {a}; {a} = {b}; {b} = kept; }}"]

    def do_fistp(self, to):
        return [self.write(to, 4, f"to_integer({self.st(0)})")]

    def do_fstp(self, to):
        if to.kind == "st":
            return [] if to.value == 0 else [f"{self.st(to.value)} = {self.st(0)};"]
        return [f"{self.number(to)} = {self.st(0)};"]

    # --------------------------------------------------------------------- output

    def statements(self):
        """The lines of the body. Each instruction is behind its first statement."""
        names = {}
        for label, at in self.labels.items():
            names.setdefault(at, []).append(label)
        jumped = {n for at in self.reached for n in self.next[at] if n != at + 1 or self.items[at][0] == "jmp" or
                  self.items[at][0] in JUMPS or self.items[at][0] == "loop"}
        body = []
        for at, (op, args, source) in enumerate(self.items):
            if at not in self.reached:
                continue
            if at in jumped:
                body += [f"{self.label(label)}:;" for label in names.get(at, [])]
            statements = self.statement(at)
            for i, statement in enumerate(statements or [""] * bool(source)):
                body.append(f"    {statement:<70} // {source}" if i == 0 and source else f"    {statement}")
        return body

    def text(self):
        body, lines = self.statements(), []
        lines.append(f"void {self.t.names[self.name]}(Registers &registers) {{")
        lines.append("    u32 " + ", ".join(f"{r} = registers.{r}" for r in GENERAL) + ";")
        if self.used:
            lines.append("    bool " + ", ".join(f"is_{c} = false" for c in CONDITIONS if c in self.used) + ";")
        if self.deepest > 1:
            lines.append("    double " + ", ".join(f"f{i} = 0" for i in range(self.deepest)) + ";")
        return "\n".join(lines + body + ["}"]) + "\n"
