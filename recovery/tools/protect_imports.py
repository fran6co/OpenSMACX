"""protect_imports.py <linked.exe> <out.exe>

The game's import table was rewritten after the link. This repeats that step on our own linked file; everything is
generated from the file's own import table and the short list of facts below. Measured on the pinned image, 2026-12-24.

- A second import directory is appended as 0x2000 bytes: descriptors, name tables, then for each DLL its name and its
  hint/name entries with zero hints, each on a 4-byte boundary. Unused bytes hold "SUNT". Header and import slots point to it.
- The first directory stays, bound: each descriptor has the time stamp and base (as forwarder chain) of a DLL on the
  machine that did it.
- For KERNEL32 and USER32 the first directory loses its name tables, and its hint/name entries are enciphered.
- Two leftovers nothing uses: a strlen after the code and the text "GetSysteminfo" after the constants.
"""
import struct, sys

BOUND = {  # DLL: (time stamp, base), read from the image's descriptors
    'ADVAPI32.dll': (0x35474F62, 0xBFEA0000), 'SHELL32.dll': (0x35FD74D0, 0x70970000), 'DDRAW.dll': (0x37D6EC71, 0xBAAA0000),
    'KERNEL32.dll': (0x35F74745, 0xBFF70000), 'USER32.dll': (0x35F817FB, 0xBFF50000), 'GDI32.dll': (0x35F74866, 0xBFF20000),
    'WINMM.dll': (0x35474F63, 0xBFE10000), 'MSVFW32.dll': (0x35F8182C, 0x7B120000), 'DSOUND.dll': (0x37D6ED3B, 0xBEAF0000),
    'comdlg32.dll': (0x35FD6A41, 0x52080000), 'DPLAYX.dll': (0x37D6EDAF, 0x5E080000)}
ENCIPHERED = ('KERNEL32.dll', 'USER32.dll')
SIZE = 0x2000
STRLEN = bytes.fromhex('8b4c2404'   # mov ecx, [esp+4]
                       '8a11'       # mov dl, [ecx]
                       '8d4101'     # lea eax, [ecx+1]
                       '84d2'       # test dl, dl
                       '7407'       # je done
                       '8a10'       # next: mov dl, [eax]
                       '40'         # inc eax
                       '84d2'       # test dl, dl
                       '75f9'       # jne next
                       '2bc1'       # done: sub eax, ecx
                       '48'         # dec eax
                       'c3')        # ret
LEFTOVER = b'GetSysteminfo'
LINENUMBER_STAMP = 0x2F1D1910       # in .reloc's unused line-number pointer
MARKS = ((0x350, b'SUN/CLS'),       # in the unused end of the header; the second is SafeDisc's mark, version 1.40.4
         (0xFD4, b'BoG_ *90.0&!!  Yy>'.ljust(32, b'\0') + struct.pack('<3I', 1, 40, 4)))


def encipher(name: bytes) -> bytes:
    """length + 1, then the name under a running xor that starts at 0xCE; the first byte is also given under 0x3D"""
    out = bytearray([len(name) + 1, name[0] ^ 0x3D]); key = 0xCE
    for c in name + b'\0':
        key ^= c; out.append(key)
    return bytes(out)


def rewrite(data: bytes) -> bytes:
    b = bytearray(data)
    u = lambda a: struct.unpack_from('<I', b, a)[0]
    def put(a, v): struct.pack_into('<I', b, a, v)
    pe = u(0x3C); count = struct.unpack_from('<H', b, pe + 6)[0]; table = pe + 24 + struct.unpack_from('<H', b, pe + 20)[0]
    sections = [table + 40 * k for k in range(count)]
    name_of = lambda s: bytes(b[s:s + 8]).rstrip(b'\0')
    def off(rva):
        for s in sections:
            va, raw, ptr = u(s + 12), u(s + 16), u(s + 20)
            if va <= rva < va + raw: return rva - va + ptr
        raise ValueError(f'address {rva:#x} is in no section')
    text = lambda a: bytes(b[a:b.index(0, a)])

    dlls = []; d = off(u(pe + 24 + 104))
    while u(d + 12):
        names, slots = off(u(d)), off(u(d + 16)); entries = []
        while (v := u(names + 4 * len(entries))): entries.append(v)
        dlls.append((d, text(off(u(d + 12))).decode('ascii'), names, slots, entries)); d += 20

    last = sections[-1]; start = u(last + 12) + u(last + 16); base = start
    if len(b) != u(last + 20) + u(last + 16): raise ValueError('the last section does not end the file')
    new = bytearray((b'SUNT' * (SIZE // 4))[:SIZE]); head = 20 * (len(dlls) + 1)
    new[:head] = bytes(head); at = head; tables = []
    for *_, entries in dlls: tables.append(at); at += 4 * (len(entries) + 1)
    for k, (d, dll, names, slots, entries) in enumerate(dlls):
        s = dll.encode() + b'\0'; new[at:at + len(s)] = s
        struct.pack_into('<5I', new, 20 * k, base + tables[k], 0, 0, base + at, u(d + 16)); at = (at + len(s) + 3) & ~3
        values = []
        for v in entries:
            if v & 0x80000000: values.append(v); continue
            a = off(v); s = b'\0\0' + text(a + 2) + b'\0'; new[at:at + len(s)] = s; values.append(base + at); at = (at + len(s) + 3) & ~3
        struct.pack_into(f'<{len(values) + 1}I', new, tables[k], *values, 0)
        if dll in ENCIPHERED:
            for v in entries:
                if not v & 0x80000000: a = off(v); s = encipher(text(a + 2)); b[a:a + len(s)] = s
            b[names:names + 4 * len(entries)] = bytes(4 * len(entries)); put(d, 0)
        for i, v in enumerate(values): put(slots + 4 * i, v)
        put(d + 4, BOUND[dll][0]); put(d + 8, BOUND[dll][1])

    for s in sections:
        extra = {b'.text': STRLEN, b'.rdata': LEFTOVER}.get(name_of(s))
        if extra:
            a = u(s + 20) + u(s + 8)
            if any(b[a:a + len(extra)]): raise ValueError('no room after ' + name_of(s).decode())
            b[a:a + len(extra)] = extra; put(s + 8, u(s + 8) + len(extra))
    put(pe + 24 + 104, start); put(pe + 24 + 108, SIZE); put(last + 16, u(last + 16) + SIZE); put(last + 8, u(last + 16)); put(last + 28, LINENUMBER_STAMP)
    put(pe + 24 + 56, u(pe + 24 + 56) + SIZE)
    for a, s in MARKS:
        if any(b[a:a + len(s)]): raise ValueError('no room for a header mark')
        b[a:a + len(s)] = s
    return bytes(b + new)


if __name__ == '__main__':
    out = rewrite(open(sys.argv[1], 'rb').read()); open(sys.argv[2], 'wb').write(out)
