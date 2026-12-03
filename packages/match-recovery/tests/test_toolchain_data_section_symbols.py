"""Undefined externals resolved through another member's qualified initialized data section."""

from dataclasses import replace
import hashlib
import struct

import pytest

from match_recovery.component_binary import verify_toolchain
from match_recovery.components import (CodeEntryAnchor, DataSymbolAnchor, ToolchainCodeSectionBinding,
                                       ToolchainDataSectionBinding, ToolchainManifest)
from match_recovery.model import Component, Delivery, Origin, Ownership, Span
from test_toolchain_components import archive, pe_data_fixture
from test_toolchain_data_starts import obj

CONTENT = bytes(range(48))


def case(*, addend=8, provider=None, extra=(), reference_type=0, anchor_storage=2,
         image_content=CONTENT, operand=None):
    image = bytearray(pe_data_fixture(image_content))
    struct.pack_into("<I", image, 0x178 + 36, 0x60000020)  # executable .text
    image[512:518] = b"\xa1" + (operand or 0x402000 + addend).to_bytes(4, "little") + b"\xc3"
    image = bytes(image)
    pin = hashlib.sha256(image).hexdigest()
    code = obj([(".text", b"\xa1" + bytes(4) + b"\xc3", 6, 0x60500020)],
               [("_entry", 0, 1, 0x20, 2, b""), ("_state", 0, 0, reference_type, 2, b"")],
               [(1, 1, 1, 6)])
    if provider is None:
        provider = obj([(".data", CONTENT, len(CONTENT), 0xC0300040)],
                       [("_state", addend, 1, 0, 2, b"")])
    raw = archive([("code.obj/", code), ("data.obj/", provider), *extra])
    section = ToolchainCodeSectionBinding(
        "code.obj", 1, ".text", Origin(pin, "pe:va", 0x401000), Span(0x401000, 0x401006),
        "independent complete contribution boundary", (CodeEntryAnchor("_entry", 0, "independent entry"),))
    data = ToolchainDataSectionBinding(
        "data.obj", 1, ".data", Origin(pin, "pe:va", 0x402000), Span(0x402000, 0x402030),
        (DataSymbolAnchor("_state", addend, anchor_storage),), "independent complete data contribution")
    manifest = ToolchainManifest(Component("runtime-data", Ownership.RUNTIME, Delivery.TOOLCHAIN,
        ("synthetic dependency",), "test"), hashlib.sha256(raw).hexdigest(),
        "synthetic provenance", code_sections=(section,), data_sections=(data,))
    return manifest, image, raw


def test_external_in_passing_data_section_resolves_cross_member_reference():
    manifest, image, raw = case()
    report = verify_toolchain(manifest, image, raw)
    assert report["data_sections"][0]["result"] == "pass"
    row, = report["data_section_symbols"]
    assert row == {"symbol": "_state", "result": "pass", "address": "0x00402008", "unit": "data.obj"}
    section, = report["code_sections"]
    assert section["relocations"][0]["result"] == "pass"
    assert section["references"] == section["result"] == "pass"
    assert section["entries"][0]["result"] == "pass"


def test_wrong_original_operand_fails_instead_of_borrowing_it():
    manifest, image, raw = case(operand=0x402004)
    report = verify_toolchain(manifest, image, raw)
    assert report["code_sections"][0]["result"] == "fail"


def unresolved(report):
    section, = report["code_sections"]
    return section["relocations"][0]["result"] == "unknown" and section["result"] == "unknown"


@pytest.mark.parametrize("damage", ["strong", "weak", "fallback", "import", "alias"])
def test_ambiguous_or_rerouted_symbol_refuses(damage):
    if damage == "strong":
        other = obj([(".data", b"xxxx", 4, 0xC0300040)], [("_state", 0, 1, 0, 2, b"")])
    elif damage in ("weak", "fallback"):
        name, fallback = ("_state", "_other") if damage == "weak" else ("_other", "_state")
        aux = struct.pack("<II", 2, 3) + bytes(10)
        other = obj(symbols=[(name, 0, 0, 0, 105, aux), (fallback, 0, 0, 0, 2, b"")])
    elif damage == "import":
        names = b"_state\0RUNTIME.dll\0"
        other = struct.pack("<HHHHIIHH", 0, 0xFFFF, 0, 0x14C, 0, len(names), 0, 5) + names
    else:
        text = b" /alternatename:_other=_state"
        other = obj([(".drectve", text, len(text), 0x00100A00)])
    manifest, image, raw = case(extra=[("unused.obj/", other)])
    report = verify_toolchain(manifest, image, raw)
    assert report["data_section_symbols"][0]["result"] == "unknown"
    assert unresolved(report)


@pytest.mark.parametrize("damage", ["function_definition", "function_reference", "static_anchor"])
def test_nonordinary_symbol_refuses(damage):
    if damage == "function_definition":
        provider = obj([(".data", CONTENT, len(CONTENT), 0xC0300040)], [("_state", 8, 1, 0x20, 2, b"")])
        manifest, image, raw = case(provider=provider)
    elif damage == "function_reference":
        manifest, image, raw = case(reference_type=0x20)
    else:
        provider = obj([(".data", CONTENT, len(CONTENT), 0xC0300040)], [("_state", 8, 1, 0, 3, b"")])
        manifest, image, raw = case(provider=provider, anchor_storage=3)
    report = verify_toolchain(manifest, image, raw)
    assert unresolved(report)
    if damage == "function_definition":
        assert report["data_section_symbols"][0]["result"] == "unknown"


def test_symbol_in_a_section_that_does_not_pass_refuses():
    manifest, image, raw = case(image_content=bytes(48))
    report = verify_toolchain(manifest, image, raw)
    assert report["data_sections"][0]["result"] == "fail"
    assert report["data_section_symbols"][0]["result"] == "unknown"
    assert unresolved(report)


def test_symbol_anchored_twice_refuses():
    # Ambiguity between two bindings is refused when the manifest is built.
    manifest, image, raw = case()
    data, = manifest.data_sections
    twin = ToolchainDataSectionBinding("other.obj", 1, ".data", replace(data.origin, address=0x402030),
                                       Span(0x402030, 0x402040), data.symbols, "conflicting second anchor")
    with pytest.raises(ValueError, match="external data symbols conflict"):
        replace(manifest, data_sections=(data, twin))


def test_symbol_claimed_by_another_namespace_refuses():
    from match_recovery.components import ToolchainBssDataStart
    manifest, image, raw = case()
    start = ToolchainBssDataStart("data.obj", "_state", replace(manifest.data_sections[0].origin, address=0x402100),
                                  1, ".data", 8, 48, "competing declaration")
    with pytest.raises(ValueError, match="conflict with another binding"):
        replace(manifest, data_starts=(start,))
