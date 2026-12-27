"""Size-free public entry anchors on fully verified ordinary contributions."""

from dataclasses import replace
import hashlib
import struct

import pytest

from match_recovery.components import (CodeEntryAnchor, ToolchainCodeSectionBinding,
                                       ToolchainBinding, ToolchainManifest)
from match_recovery.model import Component, Delivery, Origin, Ownership, Span
from test_toolchain_components import archive
from test_binary import pe_fixture


UNIT = "../strcat.obj"
CODE = b"\xc3\xc3"


def member_object(symbols=(('_strcpy', 0, 0x20, 2), ('_strcat', 1, 0x20, 2)),
                  code=CODE):
    symbols_at = 60 + len(code)
    records = b"".join(name.encode().ljust(8, b"\0")
                       + struct.pack("<IhHBB", offset, 1, kind, storage, 0)
                       for name, offset, kind, storage in symbols)
    header = struct.pack("<HHIIIHH", 0x14C, 1, 0, symbols_at, len(symbols), 0, 0)
    section = (b".text\0\0\0" + struct.pack("<IIIIIIHHI", 0, 0, len(code), 60,
               0, 0, 0, 0, 0x60500020))
    return header + section + code + records + struct.pack("<I", 4)


def case(*, symbols=(('_strcpy', 0, 0x20, 2), ('_strcat', 1, 0x20, 2)),
         anchors=None, code=CODE):
    image = bytearray(pe_fixture(code))
    struct.pack_into("<I", image, 0x178 + 36, 0x60000020)
    image = bytes(image)
    raw = archive([(UNIT + "/", member_object(symbols, code))])
    pin = hashlib.sha256(image).hexdigest()
    if anchors is None:
        anchors = (CodeEntryAnchor("_strcpy", 0, "COFF function symbol inventory"),
                   CodeEntryAnchor("_strcat", 1, "COFF function symbol inventory"))
    section = ToolchainCodeSectionBinding(UNIT, 1, ".text", Origin(pin, "pe:va", 0x401000),
                                          Span(0x401000, 0x401000 + len(code)),
                                          "whole ordinary contribution", tuple(anchors))
    manifest = ToolchainManifest(Component("runtime", Ownership.RUNTIME, Delivery.TOOLCHAIN,
                                ("synthetic test runtime",), "test"),
                 hashlib.sha256(raw).hexdigest(), "synthetic archive provenance",
                 code_sections=(section,))
    return manifest, image, raw


@pytest.mark.parametrize("anchor", [
    {"name": "_x", "offset": True, "evidence": "test"},
])
def test_anchor_rejects_boolean_and_out_of_range_offsets(anchor):
    with pytest.raises(ValueError):
        CodeEntryAnchor(**anchor)


def test_anchor_rejects_out_of_range_offset_at_section_boundary():
    with pytest.raises(ValueError, match="outside the contribution span"):
        case(anchors=(CodeEntryAnchor("_x", 2, "test"),))


def test_anchor_names_are_unique_within_section():
    with pytest.raises(ValueError, match="names must be unique"):
        case(anchors=(CodeEntryAnchor("_x", 0, "a"), CodeEntryAnchor("_x", 1, "b")))


def test_alias_address_cannot_be_owned_by_another_contribution():
    manifest, _, _ = case()
    second = replace(manifest.code_sections[0], unit="../other.obj",
        origin=Origin(manifest.code_sections[0].origin.image_sha256, "pe:va", 0x401001),
        span=Span(0x401001, 0x401003), entries=(CodeEntryAnchor("_other", 0, "overlapping entry"),))
    with pytest.raises(ValueError, match="spans overlap"):
        replace(manifest, code_sections=manifest.code_sections + (second,))


def test_entry_symbol_cannot_overlap_a_different_function_binding():
    manifest, _, _ = case()
    binding_origin = Origin(manifest.code_sections[0].origin.image_sha256, "pe:va", 0x401001)
    from match_recovery.components import ToolchainBinding
    function = ToolchainBinding(binding_origin, (Span(0x401001, 0x401002),),
                                "_strcat_alias", UNIT, "unanchored overlapping extent")
    with pytest.raises(ValueError, match="overlap"):
        replace(manifest, bindings=(function,))
