"""Synthetic bytes only: no proprietary executable/object fixtures."""

import hashlib
import struct

import pytest

from match_recovery.binary import Relocation, RelocationKind
from match_recovery.components import SourceFile, VendorBinding, VendorManifest
from match_recovery.model import Component, Delivery, Origin, Ownership, Span
from match_recovery.pe_coff import Coff, PeImage


REL = RelocationKind.RELATIVE32


def coff_fixture(code=b"\xc3", *, relocation=None, storage=2):
    """One COMDAT and one external; ordinary little-endian COFF, no image bytes."""
    raw = code + b"\xcc" * (-len(code) % 16)
    reloc = struct.pack("<IIH", *relocation) if relocation is not None else b""
    symbols = (b"_f".ljust(8, b"\0") + struct.pack("<IhHBB", 0, 1, 0x20, storage, 0)
               + b"_g".ljust(8, b"\0") + struct.pack("<IhHBB", 0, 0, 0, 2, 0))
    header = struct.pack("<HHIIIHH", 0x14C, 1, 0, 60 + len(raw) + len(reloc), 2, 0, 0)
    section = b".text\0\0\0" + struct.pack("<IIIIIIHHI", 0, 0, len(raw), 60,
                                               60 + len(raw) if reloc else 0, 0,
                                               int(bool(reloc)), 0, 0x60501020)
    return header + section + raw + reloc + symbols + struct.pack("<I", 4)


def pe_fixture(code=b"\xc3", *, absolute_site=None):
    """One raw-backed PE32 section with an optional synthetic relocation block."""
    data = bytearray(1024)
    data[:2] = b"MZ"
    struct.pack_into("<I", data, 0x3C, 0x80)
    data[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", data, 0x84, 0x14C, 1, 0, 0, 0, 224, 0)
    struct.pack_into("<H", data, 0x98, 0x10B)
    struct.pack_into("<I", data, 0x98 + 28, 0x400000)
    struct.pack_into("<I", data, 0x98 + 92, 16)
    data[0x178:0x180] = b".text\0\0\0"
    struct.pack_into("<IIII", data, 0x180, 512, 0x1000, 512, 512)
    data[512:512 + len(code)] = code
    if absolute_site is not None:
        struct.pack_into("<II", data, 0x98 + 96 + 5 * 8, 0x1100, 12)
        struct.pack_into("<IIHH", data, 768, 0x1000, 12, 0x3000 + absolute_site, 0)
    return bytes(data)


@pytest.mark.parametrize("storage", [2, 3])
def test_coff_reads_external_and_static_comdats_with_exact_symbol_selection(storage):
    obj = Coff(coff_fixture(storage=storage))
    symbol = obj.function("_f")
    assert symbol.storage == storage
    code, relocs, alignment = obj.subject(symbol)
    assert code == b"\xc3" + b"\xcc" * 15
    assert alignment == 16
    assert not relocs
    with pytest.raises(ValueError, match="expected one"):
        obj.function("f")


def test_coff_keeps_relocation_identity_and_refuses_unsupported_kinds():
    obj = Coff(coff_fixture(b"\xe8\0\0\0\0\xc3", relocation=(1, 1, 20)))
    assert obj.subject(obj.function("_f"))[1] == (Relocation(1, REL, "1"),)
    assert obj.symbols[1].name == "_g"
    obj = Coff(coff_fixture(b"\xc3", relocation=(0, 1, 7)))
    with pytest.raises(ValueError, match="unsupported"):
        obj.subject(obj.function("_f"))
    with pytest.raises(ValueError, match="absent or auxiliary"):
        Coff(coff_fixture(relocation=(0, 2, 6)))


@pytest.mark.parametrize("length", [0, 10, 35, 60, 80])
def test_truncated_coff_inputs_do_not_produce_empty_success(length):
    with pytest.raises(ValueError):
        Coff(coff_fixture()[:length])


def test_pe_requires_pin_and_does_not_read_beyond_declared_backing():
    raw = pe_fixture(b"\xa1\0\x20\x40\0\xc3", absolute_site=1)
    image = PeImage(raw, hashlib.sha256(raw).hexdigest())
    span = Span(0x401000, 0x401006)
    assert image.read(span) == b"\xa1\0\x20\x40\0\xc3"
    assert image.absolute_sites(span) == frozenset({1})
    with pytest.raises(ValueError, match="digest"):
        PeImage(raw, "a" * 64)
    with pytest.raises(ValueError, match="backed"):
        image.read(Span(0x401000, 0x401300))
    with pytest.raises(ValueError, match="cuts through"):
        image.absolute_sites(Span(0x401002, 0x401006))


@pytest.mark.parametrize("absolute_site", [None, 0, 1, 4, 15])
def test_pe_relocation_index_preserves_every_overlap_boundary(absolute_site):
    raw = pe_fixture(absolute_site=absolute_site)
    image = PeImage(raw, hashlib.sha256(raw).hexdigest())
    for start in range(0x400FFC, 0x401018):
        for length in range(1, 10):
            span = Span(start, start + length)
            sites = {site for site in image.relocations if site < span.end and site + 4 > span.start}
            if any(not span.start <= site <= span.end - 4 for site in sites):
                with pytest.raises(ValueError, match="cuts through"):
                    image.absolute_sites(span)
            else:
                assert image.absolute_sites(span) == frozenset(site - span.start for site in sites)


def component_fixture(raw):
    origin = Origin(hashlib.sha256(raw).hexdigest(), "pe:va", 0x401000)
    return VendorManifest(Component("fixture", Ownership.THIRD_PARTY, Delivery.UPSTREAM_SOURCE,
                                    ("synthetic",), "1"), "vendor", "https://invalid.test/fixture",
                          "a" * 64, "f.c", (SourceFile("f.c", "f.c"),), "c", ("f.c",), ("/Gy",),
                          (VendorBinding(origin, (Span(origin.address, origin.address + 6),),
                                         "_f", "f.c", "synthetic"),))
