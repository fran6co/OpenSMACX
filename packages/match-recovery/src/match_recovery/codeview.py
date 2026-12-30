"""Strict direct-member layout observations from standalone CodeView 5 objects.

No type-base voting, partial field lists, silent numeric defaults or PCH
inheritance is used.
An unsupported class is unmeasurable, not an empty or partially verified class.
This proves compiler placement only; original layout expectations need evidence.
"""

import struct


class Cursor:
    def __init__(self, data: bytes):
        self.data, self.at = data, 0

    def take(self, size):
        if size < 0 or self.at + size > len(self.data):
            raise ValueError("truncated CodeView record")
        value = self.data[self.at:self.at + size]
        self.at += size
        return value

    def number(self, fmt):
        return struct.unpack(fmt, self.take(struct.calcsize(fmt)))[0]

    def numeric(self):
        value = self.number("<H")
        if value < 0x8000:
            return value
        formats = {0x8000: "<b", 0x8001: "<h", 0x8002: "<H", 0x8003: "<i",
                   0x8004: "<I", 0x8009: "<q", 0x800A: "<Q"}
        if value not in formats:
            raise ValueError("unsupported CodeView numeric encoding")
        return self.number(formats[value])

    def name(self):
        return self.take(self.number("<B")).decode("latin-1")

    def padding(self):
        if self.at < len(self.data) and self.data[self.at] >= 0xF0:
            count = self.data[self.at] - 0xF0
            if not count or self.take(count) != bytes(range(0xF0 + count, 0xF0, -1)):
                raise ValueError("invalid CodeView padding")


def _fields(data: bytes) -> tuple[dict, dict, list]:
    cursor, members, member_types, bases = Cursor(data), {}, {}, []
    while cursor.at < len(data):
        leaf = cursor.number("<H")
        if leaf == 0x1405:  # LF_MEMBER
            cursor.take(2)  # attributes
            member_type = cursor.number("<I")
            offset, name = cursor.numeric(), cursor.name()
            if offset < 0 or name in members:
                raise ValueError("invalid or duplicate direct member")
            members[name] = offset
            member_types[name] = member_type
        elif leaf == 0x1400:  # nonvirtual base
            cursor.take(2)
            base_type, offset = cursor.number("<I"), cursor.numeric()
            if offset < 0:
                raise ValueError("negative nonvirtual base offset")
            bases.append({"type_index": base_type, "virtual": False, "offset": offset})
        elif leaf in (0x1401, 0x1402):  # virtual bases: do not claim their offsets
            cursor.take(2)
            base_type, vbptr_type = cursor.number("<I"), cursor.number("<I")
            bases.append({"type_index": base_type, "virtual": True, "offset": None,
                          "indirect": leaf == 0x1402, "vbptr_type_index": vbptr_type,
                          "vbptr_offset": cursor.numeric(), "vbtable_index": cursor.numeric()})
        elif leaf == 0x140B:  # one method, optionally introducing virtual
            attribute = cursor.number("<H")
            cursor.take(4)
            if ((attribute >> 2) & 7) in (4, 6):
                cursor.take(4)
            cursor.name()
        elif leaf in (0x1403, 0x1406, 0x1407, 0x1408):
            cursor.take(6)
            cursor.name()
        elif leaf in (0x1409, 0x140A):
            cursor.take(6)
        else:
            # In particular LF_INDEX continuations are not silently skipped.
            raise ValueError(f"unsupported CodeView field leaf {leaf:#x}")
        cursor.padding()
    return members, member_types, bases
