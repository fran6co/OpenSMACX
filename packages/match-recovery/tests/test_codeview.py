"""CodeView parser and annotation contracts, using synthetic object bytes only."""
import struct

def record(leaf, body):
    data = struct.pack("<H", leaf) + body
    return struct.pack("<H", len(data)) + data



def debug_types(offset=4, *, tail=b"", duplicate=False):
    fields = struct.pack("<HHIH", 0x1405, 0, 0x74, offset) + b"\x05slot_" + tail
    definition = struct.pack("<HHIIIH", 1, 0, 0x1000, 0, 0, 16) + b"\x06Widget"
    cls = record(0x1005, definition)
    return struct.pack("<I", 2) + record(0x1203, fields) + cls + (cls if duplicate else b"")



def coff(blob=None, *, section=b".debug$T"):
    if blob is None:
        blob = debug_types()
    header = struct.pack("<HHIIIHH", 0x14C, 1, 0, 60 + len(blob), 0, 0, 0)
    table = struct.pack("<8sIIIIIIHHI", section, 0, 0, len(blob), 60, 0, 0, 0, 0, 0x40000040)
    return header + table + blob + struct.pack("<I", 4)



def hierarchy_types(*, virtual=False, base_index=0x1002, base_offset=0):
    if virtual:
        base = struct.pack("<HHIIHH", 0x1401, 0, base_index, 0x1003, 4, 2)
    else:
        base = struct.pack("<HHIH", 0x1400, 0, base_index, base_offset)
    value = struct.pack("<HHIH", 0x1405, 0, 0x1002, 4) + b"\x05owned"
    pointer = struct.pack("<HHIH", 0x1405, 0, 0x1003, 8) + b"\x03ptr"
    fields = record(0x1203, base + value + pointer)
    definition = record(0x1005, struct.pack("<HHIIIH", 3, 0, 0x1000, 0, 0, 16) + b"\x06Widget")
    forward = record(0x1005, struct.pack("<HHIIIH", 0, 0x80, 0, 0, 0, 0) + b"\x04Base")
    ptr_type = record(0x1002, struct.pack("<II", 0x1002, 0xA))
    return struct.pack("<I", 2) + fields + definition + forward + ptr_type
