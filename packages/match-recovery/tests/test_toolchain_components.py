"""Synthetic precompiled dependencies: no proprietary library fixtures."""

from dataclasses import replace
import hashlib
import json

import pytest

from match_recovery.coff_archive import CoffArchive
from match_recovery.components import (DataSymbolAnchor, ToolchainBinding,
                                       ToolchainCommonDataStart, ToolchainDataSectionBinding, ToolchainManifest,
                                       VendorBinding)
from match_recovery.model import Component, Delivery, Origin, Ownership, Span, canonical
from test_binary import coff_fixture, pe_fixture


def member(name, body):
    header = (name.ljust(16) + "0".ljust(12) + "0".ljust(6) + "0".ljust(6)
              + "0".ljust(8) + str(len(body)).ljust(10) + "`\n").encode("ascii")
    assert len(header) == 60
    return header + body + (b"\n" if len(body) % 2 else b"")


def archive(records):
    return b"!<arch>\n" + b"".join(member(name, body) for name, body in records)


def coff_data_fixture(data, *, data_flags=0xC0400040, data_relocation=False,
                      double_storage=3, double_type=0, double_value=0):
    import struct
    code = b"\xa1\0\0\0\0\xc3" + b"\xcc" * 10
    text_reloc = struct.pack("<IIH", 1, 1, 6)
    data_reloc = struct.pack("<IIH", 0, 1, 6) if data_relocation else b""
    data_at, data_reloc_at = 126, 126 + len(data)
    symbols_at = data_reloc_at + len(data_reloc)
    double_name, float_name = b"_DoubleFormat\0", b"_FloatFormat\0"
    strings = struct.pack("<I", 4 + len(double_name) + len(float_name)) + double_name + float_name
    symbols = (b"_f".ljust(8, b"\0") + struct.pack("<IhHBB", 0, 1, 0x20, 2, 0)
               + bytes(4) + struct.pack("<I", 4)
               + struct.pack("<IhHBB", double_value, 2, double_type, double_storage, 0)
               + bytes(4) + struct.pack("<I", 4 + len(double_name))
               + struct.pack("<IhHBB", 24, 2, 0, 3, 0))
    header = struct.pack("<HHIIIHH", 0x14C, 2, 0, symbols_at, 3, 0, 0)
    text_section = b".text\0\0\0" + struct.pack("<IIIIIIHHI", 0, 0, 16, 100, 116, 0, 1, 0, 0x60500020)
    data_section = b".data\0\0\0" + struct.pack("<IIIIIIHHI", 0, 0, 48, data_at,
                   data_reloc_at if data_relocation else 0, 0, int(data_relocation), 0, data_flags)
    return (header + text_section + data_section + code + text_reloc + data + data_reloc
            + symbols + strings)


def pe_data_fixture(data, *, data_relocation=False):
    import struct
    raw = bytearray(pe_fixture())
    raw.extend(bytes(512))
    struct.pack_into("<H", raw, 0x86, 2)
    at = 0x178 + 40
    raw[at:at + 8] = b".data\0\0\0"
    struct.pack_into("<IIII", raw, at + 8, 512, 0x2000, 512, 1024)
    struct.pack_into("<I", raw, at + 36, 0xC0000040)
    raw[512:518] = b"\xa1" + (0x402000).to_bytes(4, "little") + b"\xc3"
    raw[1024:1072] = data
    blocks = [(0x1000, 0x3001)] + ([(0x2000, 0x3000)] if data_relocation else [])
    struct.pack_into("<II", raw, 0x98 + 96 + 5 * 8, 0x1100, 12 * len(blocks))
    for index, (page, entry) in enumerate(blocks):
        struct.pack_into("<IIHH", raw, 768 + index * 12, page, 12, entry, 0)
    return bytes(raw)


def data_component(*, section_bytes=None, data_flags=0xC0400040,
                   data_relocation=False, double_offset=0, image_bytes=None,
                   double_storage=3, double_type=0, coff_double_offset=0):
    original, section = bytes(range(48)), section_bytes or bytes(range(48))
    image = pe_data_fixture(original) if image_bytes is None else image_bytes
    unit = "release/runtime.obj"
    raw = archive([("//", (unit + "\0").encode()), ("/0", coff_data_fixture(
        section, data_flags=data_flags, data_relocation=data_relocation,
        double_storage=double_storage, double_type=double_type,
        double_value=coff_double_offset))])
    pin = hashlib.sha256(image).hexdigest()
    function = VendorBinding(Origin(pin, "pe:va", 0x401000), (Span(0x401000, 0x401006),),
                             "_f", unit, "synthetic original function boundary")
    data = ToolchainDataSectionBinding(unit, 2, ".data", Origin(pin, "pe:va", 0x402000),
             Span(0x402000, 0x402030), (DataSymbolAnchor("_DoubleFormat", double_offset, double_storage),
             DataSymbolAnchor("_FloatFormat", 24, 3)), "synthetic full data-section placement")
    manifest = ToolchainManifest(Component("runtime", Ownership.RUNTIME, Delivery.TOOLCHAIN,
             ("Synthetic compiler distribution",), "test"), hashlib.sha256(raw).hexdigest(),
             "Synthetic test fixture", (function,), data_sections=(data,))
    return manifest, image, raw


@pytest.mark.parametrize("unit", ["", "../bad\nmember.obj", "obj/\x7fbad.obj", "café.obj"])
def test_opaque_archive_member_rejects_empty_control_and_nonascii(unit):
    with pytest.raises(ValueError):
        ToolchainBinding(Origin("a" * 64, "pe:va", 0x401000),
                         (Span(0x401000, 0x401001),), "_f", unit, "test")


def test_archive_member_identity_rejects_reader_noncanonical_names():
    with pytest.raises(ValueError, match="forward slashes"):
        ToolchainBinding(Origin("a" * 64, "pe:va", 0x401000),
                         (Span(0x401000, 0x401001),), "_f", "a\\b.obj", "test")


def test_duplicate_data_symbol_anchor_is_rejected_at_manifest_boundary():
    manifest, _, _ = data_component()
    data = manifest.data_sections[0]
    with pytest.raises(ValueError, match="unique symbol anchors"):
        replace(data, symbols=data.symbols + (data.symbols[0],))


def test_external_data_name_cannot_alias_a_function_binding():
    manifest, _, _ = data_component(double_storage=2)
    function = replace(manifest.bindings[0], symbol="_DoubleFormat")
    with pytest.raises(ValueError, match="external data symbols conflict"):
        replace(manifest, bindings=(function,))


def test_static_data_anchor_still_conflicts_with_a_data_start_name():
    manifest, _, _ = data_component()
    static_anchor = ToolchainCommonDataStart(manifest.data_sections[0].unit, "_FloatFormat",
        Origin(manifest.data_sections[0].origin.image_sha256, "pe:va", 0x403000),
        4, "independent COMMON origin")
    with pytest.raises(ValueError, match="data-start symbols conflict"):
        replace(manifest, data_starts=(static_anchor,))


@pytest.fixture
def dependency():
    image = pe_fixture(b"\xe8\xfb\xff\xff\xff\xc3")
    obj = coff_fixture(b"\xe8\0\0\0\0\xc3", relocation=(1, 0, 20))
    raw = archive([("//", b"release\\runtime.obj\0"), ("/0", obj)])
    pin = hashlib.sha256(image).hexdigest()
    binding = VendorBinding(Origin(pin, "pe:va", 0x401000), (Span(0x401000, 0x401006),),
                            "_f", "release/runtime.obj", "synthetic original function boundary")
    manifest = ToolchainManifest(Component("runtime", Ownership.RUNTIME, Delivery.TOOLCHAIN,
                                           ("Synthetic compiler distribution",), "test"),
                                 hashlib.sha256(raw).hexdigest(), "Synthetic test fixture", (binding,))
    return manifest, image, raw


@pytest.mark.parametrize("damage", ["owner", "delivery", "license", "duplicate", "symbols", "overlap", "fields", "version"])
def test_toolchain_manifest_refuses_ambiguous_or_unjustified_bindings(dependency, damage):
    manifest, _, _ = dependency
    with pytest.raises(ValueError):
        if damage == "owner":
            replace(manifest, component=replace(manifest.component, ownership=Ownership.APPLICATION))
        elif damage == "delivery":
            replace(manifest, component=replace(manifest.component, delivery=Delivery.RECOVERED_SOURCE))
        elif damage == "license":
            replace(manifest, license_evidence="")
        elif damage == "duplicate":
            replace(manifest, bindings=manifest.bindings * 2)
        elif damage == "symbols":
            second = replace(manifest.bindings[0], origin=replace(manifest.bindings[0].origin, address=0x401001),
                             spans=(Span(0x401001, 0x401004),))
            replace(manifest, bindings=manifest.bindings + (second,))
        elif damage == "overlap":
            replace(manifest, bindings=(replace(manifest.bindings[0], spans=(Span(0x401000, 0x401006),
                                                                           Span(0x401004, 0x401008))),))
        else:
            data = json.loads(canonical(manifest.to_dict()))
            data.update({"trust_all_symbols": True} if damage == "fields" else {"schema_version": True})
            ToolchainManifest.from_dict(data)


def test_archive_exact_selection_supports_short_long_and_windows_names():
    raw = archive([("/", b"ignored index"), ("/", b"second index"),
                   ("//", b"long/member.obj\0windows\\member.obj\0"),
                   ("short.obj/", b"a"), ("/0", b"bb"), ("/16", b"ccc")])
    parsed = CoffArchive(raw)
    assert parsed.member("short.obj") == b"a"
    assert parsed.member("long/member.obj") == b"bb"
    assert parsed.member("windows/member.obj") == b"ccc"
    with pytest.raises(ValueError, match="found 0"):
        parsed.member("member.obj")


def test_archive_path_aliases_are_ambiguous_not_extracted(tmp_path):
    raw = archive([("//", b"a\\b.obj\0a/b.obj\0../escape.obj\0"),
                   ("/0", b"a"), ("/8", b"b"), ("/16", b"c")])
    parsed = CoffArchive(raw)
    with pytest.raises(ValueError, match="found 2"):
        parsed.member("a/b.obj")
    assert parsed.member("../escape.obj") == b"c"
    assert not list(tmp_path.iterdir())  # Names are not filesystem operations.


@pytest.mark.parametrize("raw", [
    b"!<thin>\n", b"!<arch>\nx", archive([("f/", b"a")])[:-1],
    archive([("f/", b"ab")])[:-1], archive([("/0", b"ab")]),
    archive([("//", b"name\0"), ("/1", b"ab")]),
    archive([("//", b"name/\n"), ("/0", b"ab")]),
    archive([("//", b"name\0"), ("//", b"other\0")]),
    archive([("#1/5", b"name\0data")]), archive([("/64", b"ab")]),
    archive([("/", b"index")]) + b"trailing", archive([("bad", b"ab")]),
])
def test_archive_malformed_and_unsupported_layouts_refuse(raw):
    with pytest.raises(ValueError):
        CoffArchive(raw)


def command(root):
    return ["components", "check-binary", "runtime", "--root", str(root),
            "--image", "original.exe", "--archive", "runtime.lib"]


@pytest.mark.parametrize("invalid", [None, False, 0, "", {}])
def test_explicit_data_sections_must_be_an_array(invalid):
    manifest, _, _ = data_component()
    value = json.loads(json.dumps(manifest.to_dict()))
    value["data_sections"] = invalid
    with pytest.raises(ValueError, match="data_sections must be an array"):
        ToolchainManifest.from_dict(value)
