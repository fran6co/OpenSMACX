"""Legacy relocation-masked i386 listing comparison over source mappings.

Compiler commands, option semantics and process management are supplied by the
caller through a required compiler callable (the framework Compiler client also
implements it). This module never starts a compiler or locates a project.

This historical comparer discounts relocation bytes. Its BYTE_EXACT tier does
not establish reference identity, C++ structure, lifetime or full acceptance;
use the strict reference-aware checks for those independent requirements.
"""

from __future__ import annotations

import functools
from dataclasses import dataclass

from capstone import CS_ARCH_X86, CS_MODE_32, Cs, x86


@dataclass(frozen=True)
class Listing:
    """One disassembled body: its bytes, where they sit, and what the linker
    has still to fill in.

    THE LINES ARE DERIVED, and that is the point of the shape. A listing is a
    rendering of bytes; storing both invites them to disagree, and the only
    thing that can be compared honestly is the bytes. `lines` renders on
    demand and caches, so a reader still gets text without the text ever
    being the record of what this is.

    THE MASK IS WHY THIS TYPE EXISTS AT ALL. An object file's `push <global>`
    is `68 00 00 00 00` with a relocation on the immediate; the image has the
    linked address in those four bytes. Comparing the rendering calls that a
    divergence, which is how bodies that reproduce the shipped bytes exactly
    were reported as MISMATCH. A byte a relocation determines is not a wrong
    answer - but a comparison can only discount it if it is told which bytes
    those are, and rendered text cannot say.

    NOT ALL OF IT IS CODE. Under `/Gy` a `switch`'s jump table is laid in
    the same COMDAT as the function it serves, so the object hands back
    code followed by data with no marker between them - and decoding that
    table as instructions desynchronises the whole comparison, because the
    object holds zeros where the linker has still to write addresses and
    the image holds the addresses, so the two sides do not even agree on
    where one instruction ends. `code_bytes` says where the instructions
    stop; everything past it is `data`, compared as bytes.
    """

    code: bytes
    base: int                        # the address the code is disassembled at
    mask: frozenset[int] = frozenset()   # offsets into `code`, not addresses
    flags: str = ""                  # the invocation that produced it, "" for
                                     # the image, which was not invoked
    code_bytes: int | None = None    # how much of `code` decodes as
                                     # instructions; None means all of it
    references: tuple = ()           # compiled side only: one
                                     # `CodeReference` per DIR32/REL32 field,
                                     # so a masked field can still be asked
                                     # where it points - see `reference_mismatches`
    table_start: int | None = None   # compiled side only: the first byte
                                     # of in-section data (a `switch` table)
                                     # by the object's own relocations - see
                                     # `_object_table_start`; None when none
    bounded: bool = False            # compiled side only: longer than its
                                     # original span, which must not be read
                                     # past - a local function's neighbor is
                                     # another body, never its switch table

    @property
    def instruction_bytes(self) -> int:
        """How many of `code`'s bytes decode as instructions."""
        return len(self.code) if self.code_bytes is None else self.code_bytes

    @property
    def data(self) -> bytes:
        """The bytes past the code - a jump table, or nothing."""
        return self.code[self.instruction_bytes:]

    @functools.cached_property
    def instructions(self) -> list:
        """The decoded instructions, operands and all."""
        return _decode(self.code[:self.instruction_bytes], self.base)

    @functools.cached_property
    def lines(self) -> list[str]:
        """`0xADDR  bytes  mnemonic operands`, one per instruction."""
        return [_render(instruction) for instruction in self.instructions]

    @functools.cached_property
    def mnemonics(self) -> tuple[str, ...]:
        """The instruction sequence, for similarity and for MNEMONIC_ONLY.

        `ret` keeps its operand: `ret` and `ret 4` are different
        instructions, and the pop count is exactly what a
        calling-convention slip changes.
        """
        return tuple(_mnemonic_key(i) for i in self.instructions)

    @functools.cached_property
    def shapes(self) -> tuple:
        """Instruction selection AND register allocation, constants dropped.

        What SHAPE_EXACT compares. Immediates and displacements go wholesale
        - keeping them would make the tier nearly redundant with BYTE_EXACT,
        because if the mnemonics, the registers and every constant agree
        then the bytes agree too. Dropping them makes the tier say something
        a reader can act on: the instructions are RIGHT and a value is
        WRONG, which is the wrong-field-offset, wrong-vtable-slot,
        wrong-loop-bound class.
        """
        return tuple((_mnemonic_key(i), _operand_kinds(i))
                     for i in self.instructions)


# ------------------------------------------------------------------ capstone

_ENGINE = Cs(CS_ARCH_X86, CS_MODE_32)
_ENGINE.detail = True                    # `shapes` needs the operands

# `ret 8` and `ret` are one mnemonic to capstone, so the callee-pop count -
# the only ground truth for arity - would never reach a verdict without this.
_RET = ("ret", "retf", "iret", "iretd")


def _decode(code: bytes, base: int) -> list:
    return list(_ENGINE.disasm(code, base))


def _render(instruction) -> str:
    return (f"0x{instruction.address:08X}  "
            f"{' '.join(f'{b:02X}' for b in instruction.bytes):<24}  "
            f"{instruction.mnemonic} {instruction.op_str}").rstrip()


def _mnemonic_key(instruction) -> str:
    if instruction.mnemonic in _RET and instruction.op_str:
        return f"{instruction.mnemonic} {instruction.op_str}"
    return instruction.mnemonic


def _operand_kinds(instruction) -> tuple:
    """Registers and addressing form; every constant discarded."""
    kinds = []
    for operand in instruction.operands:
        if operand.type == x86.X86_OP_REG:
            kinds.append(("reg", operand.reg))
        elif operand.type == x86.X86_OP_IMM:
            kinds.append(("imm",))
        elif operand.type == x86.X86_OP_MEM:
            memory = operand.mem
            kinds.append(("mem", memory.base, memory.index, memory.scale))
    return tuple(kinds)


# -------------------------------------------------------------- the original


# --------------------------------------------------------------- the compile


# ------------------------------------------------------------------ disasm


# -------------------------------------------------------------- comparison


# ------------------------------------------------- declared image patches
