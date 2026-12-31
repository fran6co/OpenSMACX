"""Which registers a block reads before it sets them."""
from masm import JUMPS, REGS

SETS_ONLY = ("mov", "movzx", "movsx", "lea", "pop", "setne")
READS_ONLY = ("cmp", "test", "push", "bt")


def parts(name):
    """The bytes of a register: low, high, and the two that have no name."""
    register, size, shift = REGS[name]
    return {register + part for part in ("lhw" if size == 4 else "lh" if size == 2 else "h" if shift else "l")}


def effect(module, op, args):
    """(parts that the instruction reads, parts that it sets). Saving a register does not count as reading it."""
    if op in JUMPS or op in ("jmp", "finish", "loop"):
        return parts("ecx") if op == "loop" else parts(args[0]) if op == "jmp" and args[0] in REGS else set(), set()
    reads, sets = set(), set()
    operands = [module.operand(a) for a in args]
    alone = len(operands) == 1
    for i, operand in enumerate(operands):
        if operand.kind == "mem":
            for register in operand.value.regs:
                reads |= parts(register)
        if operand.kind != "reg":
            continue
        own = parts(operand.name)
        if i == 0 and op not in READS_ONLY and not (alone and op in ("mul", "imul", "idiv")):
            sets |= own
        cleared = op in ("xor", "sub", "sbb") and args[0] == args[-1]
        if op != "push" and not cleared and not (i == 0 and op in SETS_ONLY):
            reads |= own
        if op == "xchg":
            sets |= own
    if op == "shl" and operands[1].kind == "imm" and operands[1].value.number >= 16:
        reads -= {part for part in reads if part.endswith("w")}  # shifted out
    if alone and op in ("mul", "imul", "idiv"):
        small = operands[0].size == 2
        a, d = parts("ax" if small else "eax"), parts("dx" if small else "edx")
        reads |= a | (d if op == "idiv" else set())
        sets |= a | d
    if op.startswith("rep "):
        reads |= parts("ecx") | parts("edi") | parts("esi" if "movs" in op else "eax")
    if op == "lodsb":
        reads |= parts("esi")
        sets |= parts("al")
    return reads, sets


def read_from_outside(module, items, following):
    effects = [effect(module, op, args) for op, args, _ in items]
    live, changed = [set() for _ in items], True
    while changed:
        changed = False
        for at in range(len(items) - 1, -1, -1):
            after = set().union(*(live[n] for n in following[at])) if following[at] else set()
            new = effects[at][0] | (after - effects[at][1])
            if new != live[at]:
                live[at], changed = new, True
    return {part[:3] for part in live[0]} - {"esp"}
