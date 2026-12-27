from dataclasses import replace
import hashlib
import struct
from types import SimpleNamespace

import pytest

from match_recovery.generated_source import GeneratedBinding, read_generated
from match_recovery.model import Origin, Span
from match_recovery.pe_coff import PeImage, Section, Symbol
from test_binary import pe_fixture


TABLE = "??_7Widget@@6B@"


def fixture(*, bounded=True, target=0x402000, raw=False):
    image_data = pe_fixture(target.to_bytes(4, "little"), absolute_site=0)
    pin = hashlib.sha256(image_data).hexdigest()
    image = PeImage(image_data, pin)
    binding = GeneratedBinding(Origin(pin, "pe:va", 0x401000), Span(0x401000, 0x401004) if bounded else None,
                               TABLE, Origin(pin, "pe:va", 0x401020), "src/widget.h", 1)
    symbols = {0: Symbol(0, TABLE, 0, 1, 0, 2), 1: Symbol(1, "_method", 0, 0, 0x20, 2)}
    section = Section(target.to_bytes(4, "little") if raw else bytes(4),
                      () if raw else ((0, 1, 6),), 0x40001040, ".rdata")
    return binding, {"src/widget.cpp": SimpleNamespace(symbols=symbols, sections=(section,))}, image


def vbtable_fixture(*, bounded=True, candidate=None, absolute_site=None, symbol="??_8Widget@@7B@",
                    relocations=()):
    import struct

    words = struct.pack("<ii", -4, 12)
    pin = hashlib.sha256(pe_fixture(words, absolute_site=absolute_site)).hexdigest()
    image = PeImage(pe_fixture(words, absolute_site=absolute_site), pin)
    binding = GeneratedBinding(Origin(pin, "pe:va", 0x401000),
                               Span(0x401000, 0x401008) if bounded else None,
                               symbol, Origin(pin, "pe:va", 0x401020), "src/widget.h", 1, "vbtable")
    symbols = {0: Symbol(0, symbol, 0, 1, 0, 2)}
    section = Section(words if candidate is None else candidate, relocations, 0x40301040, ".rdata")
    return binding, {"src/widget.cpp": SimpleNamespace(symbols=symbols, sections=(section,))}, image


@pytest.mark.parametrize("symbol", ["??_8Bad Name@@", "??_8Bad\\Name@@", "??_8Bad/Name@@",
                                     "??_8Bad??=Name@@", "??_8RECOVERY_GENERATED:Name@@",
                                     "??_8Bad\x7fName@@"])
def test_generated_symbols_must_be_single_annotation_safe_tokens(symbol):
    binding, _, _ = vbtable_fixture()
    with pytest.raises(ValueError, match="annotation-safe token"):
        replace(binding, symbol=symbol)


def test_legacy_vtable_interpretation_identity_remains_unchanged():
    from dataclasses import asdict
    from match_recovery.model import digest

    binding, _, _ = fixture()
    legacy_value = {"kind": "compiler_generated_vtable", "origin": asdict(binding.origin),
                    "span": asdict(binding.span), "symbol": binding.symbol,
                    "original_evidence": asdict(binding.evidence)}
    assert binding.source_kind == "vtable"
    assert binding.interpretation == legacy_value
    assert binding.interpretation_id == digest({"entity_id": binding.evidence.entity_id, "value": legacy_value})


def test_source_binding_keeps_unknown_extent_and_refuses_duplicates(tmp_path):
    import json
    (tmp_path / "recovery").mkdir()
    (tmp_path / "recovery/project.json").write_text(json.dumps({"schema_version": 1, "source": {
        "image_pin": "src/IMAGE_PIN", "address_space": "pe:va"}}))
    (tmp_path / "src").mkdir()
    path = tmp_path / "src/widget.h"
    text = "// RECOVERY_GENERATED: v1 vtable 0x00401000 ? " + TABLE + " 0x00401020\n"
    path.write_text(text)
    binding, = read_generated(tmp_path, "a" * 64)
    assert binding.span is None and binding.origin.address == 0x401000
    path.write_text(text + text)
    with pytest.raises(ValueError, match="duplicate"):
        read_generated(tmp_path, "a" * 64)
    path.write_text("// RECOVERY_GENERATED: invalid\n")
    with pytest.raises(ValueError, match="invalid"):
        read_generated(tmp_path, "a" * 64)
