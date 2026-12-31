"""Reads the subset of MASM that the assembly files use: directives, macros, data and instructions."""
import re
from pathlib import Path

NAME = re.compile(r"[A-Za-z_@$?][A-Za-z0-9_@$?]*")
REGS = {r: (r, 4, 0) for r in "eax ebx ecx edx esi edi ebp esp".split()}
REGS |= {r: ("e" + r, 2, 0) for r in "ax bx cx dx si di bp sp".split()}
REGS |= {r + "l": (f"e{r}x", 1, 0) for r in "abcd"} | {r + "h": (f"e{r}x", 1, 8) for r in "abcd"}
SIZES = {"byte": 1, "word": 2, "dword": 4, "qword": 8, "real4": 4, "real8": 8}


class AsmError(Exception):
    pass


class Value:
    """A sum: a number, names with an address and registers with a factor."""

    def __init__(self, number=0, names=(), regs=()):
        self.number, self.names, self.regs = number, dict(names), dict(regs)

    def add(self, other, sign=1):
        out = Value(self.number + sign * other.number, self.names, self.regs)
        for mine, more in ((out.names, other.names), (out.regs, other.regs)):
            for key, count in more.items():
                mine[key] = mine.get(key, 0) + sign * count
                if not mine[key]:
                    del mine[key]
        return out

    @property
    def plain(self):
        return not self.names and not self.regs


class Operand:
    """kind: reg, imm, mem or st."""

    def __init__(self, kind, value=None, size=None, name=None):
        self.kind, self.value, self.size, self.name = kind, value, size, name


def tokens(text):
    # C++ names can have a dot: a member of a variable
    out = re.findall(r"\s*([0-9][0-9A-Za-z]*(?:\.[0-9]*)?|[A-Za-z_@$?][A-Za-z0-9_@$?]*(?:\.[A-Za-z_]\w*)*|\S)", text)
    return out


def number(token):
    low = token.lower()
    if low.startswith("0x"):
        return int(low, 16)
    if low.endswith("h"):
        return int(low[:-1], 16)
    return int(low)


class Expression:
    LEVELS = [("or", "xor"), ("and",), ("+", "-"), ("*", "/", "mod", "shl", "shr")]

    def __init__(self, text, module):
        self.tokens, self.at, self.module = tokens(text), 0, module
        self.text = text

    def peek(self):
        return self.tokens[self.at].lower() if self.at < len(self.tokens) else None

    def take(self):
        self.at += 1
        return self.tokens[self.at - 1]

    def parse(self, level=0):
        if level == 1 and self.peek() == "not":
            self.take()
            return Value(~self.parse(1).number)
        if level == len(self.LEVELS):
            return self.unary()
        left = self.parse(level + 1)
        while self.peek() in self.LEVELS[level]:
            op = self.take().lower()
            right = self.parse(level + 1)
            if op in "+-":
                left = left.add(right, 1 if op == "+" else -1)
            elif op == "*" and (left.regs or right.regs):
                reg, by = (left, right) if left.regs else (right, left)
                left = Value(reg.number * by.number, {}, {r: c * by.number for r, c in reg.regs.items()})
            else:
                if not left.plain or not right.plain:
                    raise AsmError(f"not a number: {self.text}")
                a, b = left.number, right.number
                left = Value({"*": lambda: a * b, "/": lambda: a // b, "mod": lambda: a % b,
                              "shl": lambda: a << b & 0xFFFFFFFF, "shr": lambda: (a & 0xFFFFFFFF) >> b,
                              "and": lambda: a & b, "or": lambda: a | b, "xor": lambda: a ^ b}[op]())
        return left

    def unary(self):
        token = self.peek()
        if token is None:
            raise AsmError(f"incomplete: {self.text}")
        if token in "+-" and len(token) == 1:
            self.take()
            value = self.unary()
            return Value().add(value, -1) if token == "-" else value
        value = self.atom()
        while self.peek() == "[":  # name[register]
            value = value.add(self.atom())
        return value

    def atom(self):
        token = self.take()
        if token in "([":
            value = self.parse()
            if self.take() != {"(": ")", "[": "]"}[token]:
                raise AsmError(f"bracket: {self.text}")
            return value
        if token[0].isdigit():
            return Value(number(token))
        if token.lower() in REGS:
            if REGS[token.lower()][1] != 4:
                raise AsmError(f"address with a small register: {self.text}")
            return Value(0, {}, {token.lower(): 1})
        if NAME.match(token):
            if token in self.module.numbers:
                return Value(self.module.numbers[token])
            return Value(0, {token: 1})
        raise AsmError(f"unexpected {token}: {self.text}")


class Module:
    """After reading: segments of data, procedures with (label | instruction) lists."""

    def __init__(self, path=None):
        self.numbers, self.texts, self.macros = {}, {}, {}
        self.publics, self.externs, self.sizes = set(), set(), {}
        self.data = []  # (kind, ...) in order: ("label", name) or ("item", size, value) or ("segment", name)
        self.procs = []  # (name, [("label", name) | ("op", mnemonic, [operand text], source text)])
        self.variables = set()  # names set with =, whose value can change from line to line
        self.locals = 0
        self.segment_is_code = False
        self.files = []
        if path:
            self.folder = Path(path).parent
            self.run(self.read(path))

    def read(self, path):
        self.files.append(Path(path))
        out, joined = [], ""
        for line in Path(path).read_text(encoding="latin-1").splitlines():
            line = joined + self.uncomment(line).rstrip()
            joined = ""
            if line.endswith("\\"):
                joined = line[:-1] + " "
                continue
            if line.strip():
                out.append(line.strip())
        return out

    @staticmethod
    def uncomment(line):
        return line.split(";", 1)[0]

    def value(self, text):
        expression = Expression(self.expand(text), self)
        value = expression.parse()
        if expression.at != len(expression.tokens):
            raise AsmError(f"rest after expression: {text}")
        return value

    def constant(self, text):
        value = self.value(text)
        if not value.plain:
            raise AsmError(f"not a number: {text}")
        return value.number

    def expand(self, text):
        for _ in range(20):
            new = NAME.sub(lambda m: self.texts.get(m[0], m[0]), text)
            if new == text:
                return text
            text = new
        raise AsmError(f"endless name: {text}")

    @staticmethod
    def arguments(text):
        """Splits at the commas outside brackets; <...> loses its brackets."""
        out, depth, current = [], 0, ""
        for c in text:
            depth += (c in "<([") - (c in ">)]")
            if c == "," and depth == 0:
                out.append(current)
                current = ""
            else:
                current += c
        if current.strip() or out:
            out.append(current)
        out = [a.strip() for a in out]
        return [a[1:-1] if a.startswith("<") and a.endswith(">") else a for a in out]

    @staticmethod
    def substitute(body, names):
        def line(text):
            text = re.sub(r"&?(" + NAME.pattern + r")&?",
                          lambda m: names[m[1]] if m[1] in names else m[0], text)
            return text
        return [line(t) for t in body] if names else body

    OPENS = re.compile(r"^(?:\S+\s+MACRO|REPT|FOR|IRP|WHILE)\b", re.I)

    def block(self, lines, at):
        """The lines up to the matching ENDM, and where it goes on."""
        depth, body = 1, []
        while True:
            line = lines[at]
            at += 1
            if self.OPENS.match(line):
                depth += 1
            elif line.upper() == "ENDM":
                depth -= 1
                if depth == 0:
                    return body, at
            body.append(line)

    def run(self, lines):
        at = 0
        while at < len(lines):
            line = lines[at]
            at += 1
            words = line.split(None, 2)
            first, second = words[0], words[1] if len(words) > 1 else ""
            low, low2 = first.lower(), second.lower()
            rest = line[len(first):].strip()
            if low2 == "macro":
                body, at = self.block(lines, at)
                names = [n.strip() for n in (words[2] if len(words) > 2 else "").split(",") if n.strip()]
                self.macros[first] = (names, body)
            elif low == "rept":
                body, at = self.block(lines, at)
                self.repeat(body, [{}] * self.constant(rest))
            elif low in ("for", "irp"):
                body, at = self.block(lines, at)
                name, items = rest.split(",", 1)
                items = self.arguments(items.strip()[1:-1])
                self.repeat(body, [{name.strip(): i} for i in items])
            elif low == "if":
                at = self.condition(lines, at, rest)
            elif low2 in ("equ", "textequ"):
                text = words[2].strip()
                if text.startswith("<"):
                    self.texts[first] = text[1:text.rindex(">")]
                else:
                    value = self.value(text)
                    if value.plain:
                        self.numbers[first] = value.number
                    else:
                        self.texts[first] = text
            elif second == "=":
                self.numbers[first] = self.constant(words[2])
                self.variables.add(first)
            elif low == "include":
                self.run(self.read(self.folder / rest))
            elif low == "end":
                return
            elif low in (".386", ".387", ".model", "option", "align"):
                pass
            elif low == "public":
                self.publics |= {self.expand(n.strip()) for n in rest.split(",")}
            elif low in ("externdef", "extern", "extrn"):
                name, kind = rest.rsplit(":", 1)
                self.externs.add(name.strip())
                self.sizes[name.strip()] = SIZES[kind.strip().lower()]
            elif low2 == "segment":
                self.segment_is_code = "'CODE'" in line.upper()
                if not self.segment_is_code:
                    self.data.append(("segment", first))
            elif low2 == "ends":
                pass
            elif low2 == "proc":
                name = self.expand(first)
                self.procs.append((name, [("label", name)]))
                if "PUBLIC" in line.upper():
                    self.publics.add(name)
            elif low2 == "endp":
                self.procs[-1][1].append(("end",))
            elif first in self.macros:
                self.call(first, rest)
            elif self.expand(first) != first and NAME.fullmatch(first) and self.expand(first).lower() in JUMPS:
                self.instruction(self.expand(first) + " " + rest)
            else:
                label = re.match(r"(" + NAME.pattern + r")\s*(::?)\s*(.*)$", line)
                if label:
                    self.procs[-1][1].append(("label", label[1]))
                    if label[3]:
                        self.run([label[3]])
                elif low2 == "label":
                    self.define(first, SIZES[words[2].lower()])
                elif low in DATA:
                    self.items(low, rest)
                elif low2 in DATA:
                    self.define(self.expand(first), DATA[low2])
                    self.items(low2, words[2])
                else:
                    self.instruction(line)

    def repeat(self, body, rounds):
        for names in rounds:
            self.run(self.substitute(body, names))

    def condition(self, lines, at, text):
        chosen, depth, parts = [], 0, [[], []]
        part = 0
        while True:
            line = lines[at]
            at += 1
            low = line.split()[0].lower()
            if low == "if":
                depth += 1
            elif low == "endif":
                if depth == 0:
                    break
                depth -= 1
            elif low == "else" and depth == 0:
                part = 1
                continue
            parts[part].append(line)
        chosen = parts[0] if self.constant(text) else parts[1]
        self.run(chosen)
        return at

    def call(self, name, text):
        names, body = self.macros[name]
        given = self.arguments(text)
        values = {}
        for i, parameter in enumerate(names):
            parameter, _, kind = parameter.partition(":")
            if kind.strip().lower() == "vararg":
                values[parameter.strip()] = ", ".join(given[i:])
            else:
                values[parameter.strip()] = given[i] if i < len(given) else ""
        while body and body[0].split()[0].upper() == "LOCAL":
            for local in body[0].split(None, 1)[1].split(","):
                self.locals += 1
                values[local.strip()] = f"{local.strip()}_{self.locals}"
            body = body[1:]
        self.run(self.substitute(body, values))

    def define(self, name, size):
        self.data.append(("label", name))
        self.sizes[name] = size

    def items(self, kind, text):
        size = DATA[kind]
        for item in self.arguments(text):
            many = re.match(r"(.*?)\s*\bDUP\s*\((.*)\)$", item, re.I)
            count = self.constant(many[1]) if many else 1
            item = many[2] if many else item
            if kind in ("real4", "real8"):
                value = ("real", item)
            else:
                value = self.value(item)
            self.data.extend([("item", size, value)] * count)

    def instruction(self, line):
        source = line
        prefix = ""
        words = line.split(None, 1)
        if words[0].lower() == "rep":
            prefix, line = "rep ", words[1]
            words = line.split(None, 1)
        operands = [self.settle(self.expand(o)) for o in self.arguments(words[1])] if len(words) > 1 else []
        self.procs[-1][1].append(("op", prefix + words[0].lower(), operands, source))

    def settle(self, text):
        return NAME.sub(lambda m: str(self.numbers[m[0]]) if m[0] in self.variables else m[0], text)

    def operand(self, text):
        low = text.lower().strip()
        if low in REGS:
            return Operand("reg", size=REGS[low][1], name=low)
        st = re.fullmatch(r"st(?:\s*\(\s*(\d)\s*\))?", low)
        if st:
            return Operand("st", value=int(st[1] or 0))
        size = None
        sized = re.match(r"(byte|word|dword|qword)\s+ptr\b\s*(.*)$", text.strip(), re.I)
        if sized:
            size, text = SIZES[sized[1].lower()], sized[2]
        address = re.match(r"offset\s+(.*)$", text.strip(), re.I)
        if address:
            return Operand("imm", self.value(address[1]))
        value = self.value(text)
        if "[" in text or size or value.names:
            if size is None and len(value.names) == 1:
                size = self.sizes.get(next(iter(value.names)))
            return Operand("mem", value, size)
        return Operand("imm", value)


DATA = {"db": 1, "dw": 2, "dd": 4, "dq": 8, "real4": 4, "real8": 8}
JUMPS = {"je": "e", "jz": "e", "jne": "!e", "jnz": "!e", "jb": "b", "jc": "b", "jnae": "b", "jae": "!b", "jnb": "!b",
         "jnc": "!b", "jbe": "be", "jna": "be", "ja": "!be", "jl": "l", "jnge": "l", "jge": "!l", "jnl": "!l",
         "jle": "le", "jng": "le", "jg": "!le", "js": "s", "jns": "!s"}
