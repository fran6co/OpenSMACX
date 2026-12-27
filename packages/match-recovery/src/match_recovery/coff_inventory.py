"""COFF/import-library declarations, never selected storage or code proof.

Microsoft PE/COFF Import Library Format:
https://learn.microsoft.com/en-us/windows/win32/debug/pe-format#import-library-format
The record reader is intentionally separate from Coff's COMDAT verifier. No
linker search, archive-index selection, dependency closure or target admission
is inferred from a successfully parsed inventory.
"""

import struct

from .model import Result


def short_import(data: bytes) -> dict:
    """Decode the documented version-zero i386 short import record."""
    if len(data) < 20:
        raise ValueError("truncated short import header")
    sig1, sig2, version, machine, timestamp, size, hint, flags = struct.unpack_from("<HHHHIIHH", data)
    if (sig1, sig2, version, machine) != (0, 0xFFFF, 0, 0x14C):
        raise ValueError("unsupported short import signature, version or machine")
    kind, naming = flags & 3, flags >> 2 & 7
    if flags >> 5 or kind > 2 or naming > 3:
        raise ValueError("unsupported short import type/name mode or reserved bits")
    if size != len(data) - 20:
        raise ValueError("short import size does not exactly cover its strings")
    parts = data[20:].split(b"\0")
    if len(parts) != 3 or parts[-1] or not all(parts[:2]):
        raise ValueError("short import requires exactly two nonempty terminated strings")
    try:
        symbol, module = (part.decode("ascii") for part in parts[:2])
    except UnicodeDecodeError as error:
        raise ValueError("unsupported non-ASCII short import identity") from error
    if any(not 32 <= ord(char) < 127 for char in symbol + module):
        raise ValueError("invalid short import identity character")
    exported = symbol
    if naming in (2, 3) and exported.startswith(("?", "@", "_")):
        exported = exported[1:]
    if naming == 3:
        exported = exported.split("@", 1)[0]
    if naming and not exported:
        raise ValueError("short import name transformation is empty")
    return {"symbol": symbol, "module": module, "type": ("code", "data", "const")[kind],
            "name_type": ("ordinal", "name", "noprefix", "undecorate")[naming],
            "name": exported if naming else None, "ordinal": hint if not naming else None,
            "hint": hint if naming else None, "timestamp": timestamp,
            "selection": Result.UNKNOWN}
