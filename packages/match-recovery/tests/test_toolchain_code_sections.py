"""Whole ordinary COFF code contributions; never function-entry recovery."""

from dataclasses import replace
import hashlib
import json
import struct

import pytest

from match_recovery.components import (
    CodeEntryAnchor, ToolchainBinding, ToolchainCodeSectionBinding, ToolchainManifest)
from match_recovery.model import Component, Delivery, Origin, Ownership, Span, canonical
from match_recovery.pe_coff import Coff
from test_toolchain_components import archive, pe_fixture


UNIT = "runtime.obj"


def coff_code(code, *, relocation=None, symbol_name="_local", symbol_section=1,
              symbol_storage=3, symbol_value=0, section_flags=0x60500020):
    relocations = b"" if relocation is None else struct.pack("<IIH", relocation[0], 0,
                                                              relocation[1])
    symbol = (symbol_name.encode("ascii").ljust(8, b"\0")
              + struct.pack("<IhHBB", symbol_value, symbol_section, 0,
                            symbol_storage, 0))
    symbol_at = 60 + len(code) + len(relocations)
    header = struct.pack("<HHIIIHH", 0x14C, 1, 0, symbol_at, 1, 0, 0)
    section = (b".text\0\0\0" + struct.pack("<IIIIIIHHI", 0, 0, len(code), 60,
               60 + len(code) if relocation else 0, 0, int(relocation is not None), 0,
               section_flags))
    return header + section + code + relocations + symbol + struct.pack("<I", 4)


def case(*, code=b"\xc3", candidate=None, relocation=None, symbol_name="_local",
         symbol_section=1, symbol_storage=3, symbol_value=0, original_site=None,
         section_flags=0x60500020):
    candidate = code if candidate is None else candidate
    image = bytearray(pe_fixture(code, absolute_site=original_site))
    struct.pack_into("<I", image, 0x178 + 36, 0x60000020)
    image = bytes(image)
    obj = coff_code(candidate, relocation=relocation, symbol_name=symbol_name,
                    symbol_section=symbol_section, symbol_storage=symbol_storage,
                    symbol_value=symbol_value, section_flags=section_flags)
    raw = archive([(UNIT + "/", obj)])
    pin = hashlib.sha256(image).hexdigest()
    section = ToolchainCodeSectionBinding(UNIT, 1, ".text", Origin(pin, "pe:va", 0x401000),
                                          Span(0x401000, 0x401000 + len(code)),
                                          "independent whole-section boundary")
    manifest = ToolchainManifest(Component("runtime-code", Ownership.RUNTIME, Delivery.TOOLCHAIN,
                                ("synthetic test component",), "test"),
                 hashlib.sha256(raw).hexdigest(), "synthetic archive", code_sections=(section,))
    return manifest, image, raw


def test_duplicate_or_overlapping_code_placements_are_rejected():
    manifest, _, _ = case()
    section = manifest.code_sections[0]
    with pytest.raises(ValueError, match="duplicate toolchain section placement"):
        replace(manifest, code_sections=(section, section))


def test_code_section_metadata_cannot_alias_a_function_identity():
    manifest, _, _ = case()
    section = manifest.code_sections[0]
    function = ToolchainBinding(section.origin, (section.span,), "_f", UNIT, "test")
    with pytest.raises(ValueError, match="one original identity"):
        replace(manifest, bindings=(function,))


def root_coff(code, *, selection=1, parent=0, definition="valid", child=None, **kwargs):
    """Physical section definitions, not mocked verifier metadata."""
    ordinary = coff_code(code, section_flags=kwargs.pop("section_flags", 0x60501020), **kwargs)
    symbol_at, = struct.unpack_from("<I", ordinary, 8)
    reloc_count, = struct.unpack_from("<H", ordinary, 52)
    flags, = struct.unpack_from("<I", ordinary, 56)
    relocations = ordinary[60 + len(code):symbol_at]
    symbols = ordinary[symbol_at:symbol_at + 18]

    def section_definition(name, ordinal, size, relocs, mode, owner):
        record = name.ljust(8, b"\0") + struct.pack("<IhHBB", 0, ordinal, 0, 3, 1)
        aux = bytearray(struct.pack("<IHHIHB", size, relocs, 0, 0, owner, mode) + bytes(3))
        if ordinal == 1 and definition == "corrupt":
            aux[15] = 1
        elif ordinal == 1 and definition == "length":
            struct.pack_into("<I", aux, 0, size + 1)
        elif ordinal == 1 and definition == "relocations":
            struct.pack_into("<H", aux, 4, relocs + 1)
        return record + aux

    if definition != "missing":
        record = section_definition(b".text", 1, len(code), reloc_count, selection, parent)
        symbols += record * (2 if definition == "duplicate" else 1)
    count = 1 + int(child is not None)
    data_at = 20 + 40 * count
    child_data = b"\xc3" if child == "code" else b"\0" if child else b""
    child_name = b".text" if child == "code" else b".rdata"
    if child:
        symbols += section_definition(child_name, 2, len(child_data), 0, 5, 1)
    header = struct.pack("<HHIIIHH", 0x14C, count, 0,
                         data_at + len(code) + len(relocations) + len(child_data),
                         len(symbols) // 18, 0, 0)
    sections = b".text\0\0\0" + struct.pack("<IIIIIIHHI", 0, 0, len(code), data_at,
        data_at + len(code) if reloc_count else 0, 0, reloc_count, 0, flags)
    if child:
        child_flags = 0x60501020 if child == "code" else 0x40501040
        sections += child_name.ljust(8, b"\0") + struct.pack("<IIIIIIHHI", 0, 0,
            len(child_data), data_at + len(code) + len(relocations), 0, 0, 0, 0, child_flags)
    return header + sections + code + relocations + child_data + symbols + struct.pack("<I", 4)


def nodup_case(*, selection=1, parent=0, definition="valid", child=None, **kwargs):
    manifest, image, _ = case(**kwargs)
    candidate = kwargs.get("candidate", kwargs.get("code", b"\xc3"))
    object_options = {key: value for key, value in kwargs.items()
                      if key not in {"code", "candidate", "original_site"}}
    obj = root_coff(candidate, selection=selection, parent=parent,
                    definition=definition, child=child, **object_options)
    raw = archive([(UNIT + "/", obj)])
    return replace(manifest, archive_sha256=hashlib.sha256(raw).hexdigest(), code_sections=(
        replace(manifest.code_sections[0], comdat_selection=1),)), image, raw


@pytest.mark.parametrize("selector", [True, False, 0, 2, 3, 4, 5, 6, "1", 1.0])
def test_nodup_selector_is_exact_integer_one(selector):
    manifest, _, _ = case()
    with pytest.raises(ValueError, match="COMDAT selection"):
        replace(manifest.code_sections[0], comdat_selection=selector)
    value = json.loads(canonical(manifest.to_dict()))
    value["code_sections"][0]["comdat_selection"] = selector
    with pytest.raises(ValueError, match="COMDAT selection"):
        ToolchainManifest.from_dict(value)


def test_nodup_entries_refuse_in_typed_and_serialized_models():
    manifest, _, _ = nodup_case()
    with pytest.raises(ValueError, match="cannot declare entries"):
        replace(manifest.code_sections[0], entries=(CodeEntryAnchor("_local", 0, "test"),))
    value = json.loads(canonical(manifest.to_dict()))
    value["code_sections"][0]["entries"] = [{"name": "_local", "offset": 0, "evidence": "test"}]
    with pytest.raises(ValueError, match="cannot declare entries"):
        ToolchainManifest.from_dict(value)


def test_validated_section_definitions_expose_selection_and_parent():
    obj = Coff(root_coff(b"\xc3", child="data"))
    assert obj.section_definitions == {1: (1, 0), 2: (5, 1)}
    assert obj.associations == {2: 1}
    for damage in ("corrupt", "duplicate"):
        with pytest.raises(ValueError, match="section definition"):
            Coff(root_coff(b"\xc3", definition=damage))
