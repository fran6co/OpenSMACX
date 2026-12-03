"""Function rows receive targets that other verified component rows qualify."""

import hashlib
import struct

import pytest

from match_recovery.component_binary import verify_component, verify_toolchain
from match_recovery.components import (AbsoluteSymbolBinding, CodeEntryAnchor, SourceFile, ToolchainBinding,
                                       ToolchainCodeSectionBinding, ToolchainManifest, VendorBinding,
                                       VendorManifest)
from match_recovery.model import Component, Delivery, Origin, Ownership, Span
from test_binary import coff_fixture
from test_toolchain_code_sections import coff_code
from test_toolchain_components import archive, pe_fixture

CALL = b"\xe8\x0b\0\0\0\xc3" + b"\xcc" * 10  # call 0x401010


def _image(code):
    image = bytearray(pe_fixture(code))
    struct.pack_into("<I", image, 0x178 + 36, 0x60000020)
    return bytes(image)


def _function_entry_code():
    raw = bytearray(coff_code(b"\xc3", symbol_name="_g", symbol_storage=2))
    symbol_at = struct.unpack_from("<I", raw, 8)[0]
    struct.pack_into("<H", raw, symbol_at + 14, 0x20)  # function type, as compiled code entries are
    return bytes(raw)


def test_toolchain_function_calls_a_verified_code_section_entry():
    image = _image(CALL + b"\xc3")
    raw = archive([("function.obj/", coff_fixture(b"\xe8\0\0\0\0\xc3", relocation=(1, 1, 20))),
                   ("code.obj/", _function_entry_code())])
    pin = hashlib.sha256(image).hexdigest()
    manifest = ToolchainManifest(
        Component("runtime-code", Ownership.RUNTIME, Delivery.TOOLCHAIN, ("synthetic",), "test"),
        hashlib.sha256(raw).hexdigest(), "synthetic archive",
        (ToolchainBinding(Origin(pin, "pe:va", 0x401000), (Span(0x401000, 0x401010),), "_f",
                          "function.obj", "independent function boundary"),),
        code_sections=(ToolchainCodeSectionBinding(
            "code.obj", 1, ".text", Origin(pin, "pe:va", 0x401010), Span(0x401010, 0x401011),
            "independent whole-section boundary", entries=(CodeEntryAnchor("_g", 0, "entry"),)),))
    report = verify_toolchain(manifest, image, raw)
    assert report["code_sections"][0]["result"] == "pass"
    assert report["functions"][0]["result"] == report["functions"][0]["references"] == "pass"


@pytest.mark.parametrize("value,expected", [(0, "pass"), (4, "fail")])
def test_toolchain_function_uses_a_member_verified_absolute_constant(value, expected):
    image = _image(b"\xa1" + value.to_bytes(4, "little") + b"\xc3" + b"\xcc" * 10)
    raw = archive([("function.obj/", coff_fixture(b"\xa1\0\0\0\0\xc3", relocation=(1, 1, 6))),
                   ("abs.obj/", coff_code(b"\xc3", symbol_name="_g", symbol_section=-1, symbol_storage=2))])
    pin = hashlib.sha256(image).hexdigest()
    manifest = ToolchainManifest(
        Component("runtime-code", Ownership.RUNTIME, Delivery.TOOLCHAIN, ("synthetic",), "test"),
        hashlib.sha256(raw).hexdigest(), "synthetic archive",
        (ToolchainBinding(Origin(pin, "pe:va", 0x401000), (Span(0x401000, 0x401010),), "_f",
                          "function.obj", "independent function boundary"),),
        absolute_symbols=(AbsoluteSymbolBinding("_g", 0, "abs.obj", "linker constant"),))
    report = verify_toolchain(manifest, image, raw)
    assert report["absolute_symbols"][0]["result"] == "pass"
    assert report["functions"][0]["result"] == expected


@pytest.mark.parametrize("targets,expected", [(None, "unknown"), ({"_g": 0x401010}, "pass"),
                                              ({"_g": 0x401014}, "fail"), ({"_f": 0x401010}, "unknown")])
def test_vendor_function_resolves_only_dependency_entries(tmp_path, targets, expected):
    image = _image(CALL + b"\xc3")
    pin = hashlib.sha256(image).hexdigest()
    manifest = VendorManifest(
        Component("fixture", Ownership.THIRD_PARTY, Delivery.UPSTREAM_SOURCE, ("synthetic",), "1"),
        "vendor", "https://invalid.test/fixture", "a" * 64, "f.c", (SourceFile("f.c", "f.c"),), "c",
        ("f.c",), ("/Gy",), (VendorBinding(Origin(pin, "pe:va", 0x401000), (Span(0x401000, 0x401010),),
                                           "_f", "f.c", "synthetic"),))
    coff = coff_fixture(b"\xe8\0\0\0\0\xc3", relocation=(1, 1, 20))
    report = verify_component(tmp_path, manifest, image, lambda *_: coff, dependency_targets=targets)
    assert report["functions"][0]["result"] == expected


@pytest.mark.parametrize("targets,expected", [(None, "unknown"), ({"_g": 0x401010}, "pass"),
                                              ({"_g": 0x401014}, "fail")])
def test_toolchain_code_section_resolves_a_verified_import_thunk(targets, expected):
    # A whole code contribution calls _g, which another component (an import
    # thunk) qualifies; only that dependency target can resolve it.
    image = _image(CALL + b"\xc3")
    raw = archive([("code.obj/", coff_code(b"\xe8\0\0\0\0\xc3" + b"\xcc" * 10, relocation=(1, 20),
                                           symbol_name="_g", symbol_section=0, symbol_storage=2))])
    pin = hashlib.sha256(image).hexdigest()
    manifest = ToolchainManifest(
        Component("runtime-code", Ownership.RUNTIME, Delivery.TOOLCHAIN, ("synthetic",), "test"),
        hashlib.sha256(raw).hexdigest(), "synthetic archive",
        code_sections=(ToolchainCodeSectionBinding(
            "code.obj", 1, ".text", Origin(pin, "pe:va", 0x401000), Span(0x401000, 0x401010),
            "independent whole-section boundary"),))
    report = verify_toolchain(manifest, image, raw, dependency_targets=targets)
    assert report["code_sections"][0]["references"] == expected
