"""Upstream-source components place compiled data sections only from checked original bytes."""

from dataclasses import replace
import hashlib
import json
import struct

import pytest

from match_recovery.component_binary import verify_component
from match_recovery.component_source import parse_component, render_component
from match_recovery.components import (DataSymbolAnchor, SourceFile, ToolchainDataSectionBinding,
                                       VendorBinding, VendorLiteral, VendorManifest)
from match_recovery.model import Component, Delivery, Origin, Span, Ownership, canonical
from test_toolchain_components import pe_data_fixture
from test_toolchain_data_starts import obj

TABLE = bytes(range(16))
LITERAL = "??_C@_02rb"


def literal_section_symbols(name, number, size):
    aux = struct.pack("<IHHIHB3s", size, 0, 0, 0, 0, 2, bytes(3))
    return [(".rdata", 0, number, 0, 3, aux), (name, 0, number, 0, 2, b"")]


def case(*, cross_unit=False, storage=3, table=TABLE, image_table=TABLE, relocated=False,
         bind_literal=True, operand=None, fixup=True):
    pointer = 0x402020
    if relocated:
        table = bytes(4) + table[4:]  # the compiled field holds only the zero addend
    data = bytearray(image_table + bytes(32))
    if relocated:
        data[0:4] = pointer.to_bytes(4, "little")
    data[0x20:0x23] = b"rb\0"
    image = bytearray(pe_data_fixture(bytes(data), data_relocation=relocated and fixup))
    struct.pack_into("<I", image, 0x178 + 36, 0x60000020)
    image[512:518] = b"\xa1" + (operand or 0x402008).to_bytes(4, "little") + b"\xc3"
    image = bytes(image)
    pin = hashlib.sha256(image).hexdigest()
    code_symbols = [("_f", 0, 1, 0x20, 2, b"")]
    data_symbols = [("_tab", 8, 0, 0, 2 if cross_unit else storage, b"")]
    data_section = (".data", table, len(table), 0xC0300040)
    data_relocations = [(2, 0, 4, 6)] if relocated else []  # symbol 4: the literal key
    if relocated:
        data_symbols = [("_tab", 8, 2, 0, 2, b"")] + literal_section_symbols(LITERAL, 3, 3)
    if cross_unit:
        code = obj([(".text", b"\xa1" + bytes(4) + b"\xc3", 6, 0x60501020)],
                   code_symbols + [("_tab", 0, 0, 0, 2, b"")], [(1, 1, 1, 6)])
        sections = [(".text", b"\xc3", 1, 0x60501020), data_section]
        if relocated:
            sections.append((".rdata", b"rb\0", 3, 0x40301040))
        defining = obj(sections, [("_g", 0, 1, 0x20, 2, b"")] + [
            (name, value, 2 if name == "_tab" else section, type_, storage_, aux)
            for name, value, section, type_, storage_, aux in data_symbols],
            data_relocations)
        objects = {"f.c": code, "g.c": defining}
        owner = "g.c"
    else:
        code = obj([(".text", b"\xa1" + bytes(4) + b"\xc3", 6, 0x60501020), data_section],
                   code_symbols + [("_tab", 8, 2, 0, storage, b"")],
                   [(1, 1, 1, 6)])
        objects = {"f.c": code}
        owner = "f.c"
    origin = Origin(pin, "pe:va", 0x401000)
    literals = ()
    if relocated and bind_literal:
        literals = (VendorLiteral(owner, LITERAL, Origin(pin, "pe:va", pointer),
                                  Span(pointer, pointer + 3), "table field read in the original"),)
    section = ToolchainDataSectionBinding(owner, 2, ".data", Origin(pin, "pe:va", 0x402000),
                                          Span(0x402000, 0x402000 + len(table)),
                                          (DataSymbolAnchor("_tab", 8, 2 if cross_unit or relocated else storage),),
                                          "operand read at the use site; whole section compared")
    manifest = VendorManifest(
        Component("fixture", Ownership.THIRD_PARTY, Delivery.UPSTREAM_SOURCE, ("synthetic",), "1"),
        "vendor", "https://invalid.test/fixture", "a" * 64, "f.c",
        (SourceFile("f.c", "f.c"), SourceFile("g.c", "g.c")), "c", ("f.c", "g.c"), ("/Gy",),
        (VendorBinding(origin, (Span(0x401000, 0x401006),), "_f", "f.c", "synthetic"),),
        literals, (section,))
    return manifest, image, objects


def verify(tmp_path, manifest, image, objects):
    def compile_source(path, flags):
        if path.name not in objects:
            raise ValueError("unit not needed by this fixture")
        return objects[path.name]
    return verify_component(tmp_path, manifest, image, compile_source)


@pytest.mark.parametrize("cross_unit", [False, True])
def test_bound_section_places_static_and_external_data(tmp_path, cross_unit):
    report = verify(tmp_path, *case(cross_unit=cross_unit))
    assert report["data_sections"][0]["result"] == "pass"
    function, = report["functions"]
    assert function["result"] == function["references"] == "pass"


def test_wrong_original_operand_fails(tmp_path):
    report = verify(tmp_path, *case(cross_unit=True, operand=0x402004))
    assert report["functions"][0]["result"] == "fail"


@pytest.mark.parametrize("cross_unit", [False, True])
def test_section_content_mismatch_never_places_its_symbols(tmp_path, cross_unit):
    report = verify(tmp_path, *case(cross_unit=cross_unit, image_table=bytes(16)))
    assert report["data_sections"][0]["result"] == "fail"
    assert report["functions"][0]["result"] == "unknown"


def test_anchor_inventory_must_match_the_compiled_section(tmp_path):
    manifest, image, objects = case(cross_unit=True)
    section, = manifest.data_sections
    wrong = replace(section, symbols=(DataSymbolAnchor("_tab", 4, 2),))
    report = verify(tmp_path, replace(manifest, data_sections=(wrong,)), image, objects)
    assert report["data_sections"][0]["result"] == "unknown"
    assert report["functions"][0]["result"] == "unknown"


def test_relocated_section_needs_its_bound_literal_and_original_fixup(tmp_path):
    report = verify(tmp_path, *case(cross_unit=True, relocated=True))
    assert report["data_sections"][0]["result"] == "pass"
    assert report["functions"][0]["result"] == "pass"
    unbound = verify(tmp_path, *case(cross_unit=True, relocated=True, bind_literal=False))
    assert unbound["data_sections"][0]["result"] == "unknown"
    assert unbound["functions"][0]["result"] == "unknown"
    unfixed = verify(tmp_path, *case(cross_unit=True, relocated=True, fixup=False))
    assert unfixed["data_sections"][0]["result"] == "fail"
    assert unfixed["functions"][0]["result"] == "unknown"


def test_manifest_roundtrips_and_refuses_ambiguous_sections():
    manifest, _, _ = case(cross_unit=True)
    assert VendorManifest.from_dict(json.loads(canonical(manifest.to_dict()))) == manifest
    assert parse_component(render_component(manifest)) == manifest
    bare = replace(manifest, data_sections=())
    assert "data_sections" not in bare.to_dict()
    with pytest.raises(ValueError, match="empty vendor data-section list"):
        VendorManifest.from_dict({**json.loads(canonical(bare.to_dict())), "data_sections": []})
    section, = manifest.data_sections
    with pytest.raises(ValueError, match="unbuilt"):
        replace(manifest, data_sections=(replace(section, unit="h.c"),))
    with pytest.raises(ValueError, match="duplicate vendor data-section"):
        replace(manifest, data_sections=(section, replace(section, origin=replace(section.origin, address=0x402100),
                                                          span=Span(0x402100, 0x402110))))
    with pytest.raises(ValueError, match="overlaps"):
        replace(manifest, data_sections=(section, replace(section, section=3, origin=replace(section.origin, address=0x402008),
                                                          span=Span(0x402008, 0x402018))))
    other = replace(section, unit="f.c", origin=replace(section.origin, address=0x402100), span=Span(0x402100, 0x402110))
    with pytest.raises(ValueError, match="external data symbols conflict"):
        replace(manifest, data_sections=(section, other))
    with pytest.raises(ValueError, match="external data symbols conflict"):
        replace(manifest, data_sections=(replace(section, symbols=(DataSymbolAnchor("_f", 8, 2),)),))


def _zero_fill_case(*, size=32, span_size=None, backed=False, operand=0x402008):
    image = bytearray(pe_data_fixture(bytes(48)))
    struct.pack_into("<I", image, 0x178 + 36, 0x60000020)
    if not backed:
        struct.pack_into("<II", image, 0x178 + 40 + 16, 0, 0)  # .data virtual zero tail
    image[512:518] = b"\xa1" + operand.to_bytes(4, "little") + b"\xc3"
    image = bytes(image)
    pin = hashlib.sha256(image).hexdigest()
    code = obj([(".text", b"\xa1" + bytes(4) + b"\xc3", 6, 0x60501020), (".bss", b"", size, 0xC0300080)],
               [("_f", 0, 1, 0x20, 2, b""), ("_state", 8, 2, 0, 3, b"")], [(1, 1, 1, 6)])
    section = ToolchainDataSectionBinding("f.c", 2, ".bss", Origin(pin, "pe:va", 0x402000),
                                          Span(0x402000, 0x402000 + (span_size or size)),
                                          (DataSymbolAnchor("_state", 8, 3),),
                                          "operand read at the use site; zero-fill placement")
    manifest = VendorManifest(
        Component("fixture", Ownership.THIRD_PARTY, Delivery.UPSTREAM_SOURCE, ("synthetic",), "1"),
        "vendor", "https://invalid.test/fixture", "a" * 64, "f.c", (SourceFile("f.c", "f.c"),), "c",
        ("f.c",), ("/Gy",), (VendorBinding(Origin(pin, "pe:va", 0x401000), (Span(0x401000, 0x401006),),
                                           "_f", "f.c", "synthetic"),), (), (section,))
    return manifest, image, {"f.c": code}


def test_uninitialized_section_places_statics_only_in_original_zero_fill(tmp_path):
    report = verify(tmp_path, *_zero_fill_case())
    row, = report["data_sections"]
    assert row["result"] == "pass" and row["zero_fill"] is True
    assert report["functions"][0]["result"] == "pass"
    wrong = verify(tmp_path, *_zero_fill_case(operand=0x40200C))
    assert wrong["functions"][0]["result"] == "fail"


@pytest.mark.parametrize("damage", [{"span_size": 16}, {"backed": True}])
def test_uninitialized_section_refuses_other_sizes_and_file_backed_storage(tmp_path, damage):
    report = verify(tmp_path, *_zero_fill_case(**damage))
    assert report["data_sections"][0]["result"] == "unknown"
    assert report["functions"][0]["result"] == "unknown"


def _function_table_case(*, cell=0x401000):
    table = bytearray(range(16))
    image_table = bytearray(table)
    image_table[0:4] = cell.to_bytes(4, "little")
    table[0:4] = bytes(4)
    image = bytearray(pe_data_fixture(bytes(image_table) + bytes(32), data_relocation=True))
    struct.pack_into("<I", image, 0x178 + 36, 0x60000020)
    image[512:518] = b"\xa1" + (0x402008).to_bytes(4, "little") + b"\xc3"
    image = bytes(image)
    pin = hashlib.sha256(image).hexdigest()
    code = obj([(".text", b"\xa1" + bytes(4) + b"\xc3", 6, 0x60501020), (".data", bytes(table), 16, 0xC0300040)],
               [("_f", 0, 1, 0x20, 2, b""), ("_tab", 8, 2, 0, 3, b"")], [(1, 1, 1, 6), (2, 0, 0, 6)])
    section = ToolchainDataSectionBinding("f.c", 2, ".data", Origin(pin, "pe:va", 0x402000),
                                          Span(0x402000, 0x402010), (DataSymbolAnchor("_tab", 8, 3),),
                                          "function-pointer table read at the use site")
    manifest = VendorManifest(
        Component("fixture", Ownership.THIRD_PARTY, Delivery.UPSTREAM_SOURCE, ("synthetic",), "1"),
        "vendor", "https://invalid.test/fixture", "a" * 64, "f.c", (SourceFile("f.c", "f.c"),), "c",
        ("f.c",), ("/Gy",), (VendorBinding(Origin(pin, "pe:va", 0x401000), (Span(0x401000, 0x401006),),
                                           "_f", "f.c", "synthetic"),), (), (section,))
    return manifest, image, {"f.c": code}


def test_data_cells_resolve_bound_function_entries_of_their_unit(tmp_path):
    report = verify(tmp_path, *_function_table_case())
    assert report["data_sections"][0]["result"] == "pass"
    assert report["functions"][0]["result"] == "pass"
    wrong = verify(tmp_path, *_function_table_case(cell=0x401004))
    assert wrong["data_sections"][0]["result"] == "fail"
    assert wrong["functions"][0]["result"] == "unknown"
