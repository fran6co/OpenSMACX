"""Synthetic COFF declarations/imports, kept separate from code admission."""

import struct

import pytest

from match_recovery.coff_inventory import short_import
from test_binary import coff_fixture


def imported(symbol="_Paint@4", module="demo.dll", *, naming=3, kind=0, hint=7):
    payload = symbol.encode() + b"\0" + module.encode() + b"\0"
    return struct.pack("<HHHHIIHH", 0, 0xFFFF, 0, 0x14C, 123, len(payload), hint, kind | naming << 2) + payload


@pytest.mark.parametrize("kind,expected", [(0, "code"), (1, "data"), (2, "const")])
@pytest.mark.parametrize("naming,name,ordinal", [(0, None, 7), (1, "_Paint@4", None),
                                               (2, "Paint@4", None), (3, "Paint", None)])
def test_import_header_modes_preserve_identity_without_selection(kind, expected, naming, name, ordinal):
    row = short_import(imported(kind=kind, naming=naming))
    assert row["symbol"] == "_Paint@4" and row["module"] == "demo.dll"
    assert row["type"] == expected and row["name"] == name and row["ordinal"] == ordinal
    assert row["hint"] == (None if naming == 0 else 7)
    assert row["selection"] == "unknown"


@pytest.mark.parametrize("symbol,name", [("@Paint@4", "Paint"), ("?Paint@@X", "Paint"),
                                         ("Paint", "Paint"), ("__Paint@4", "_Paint")])
def test_undecoration_removes_at_most_one_prefix(symbol, name):
    assert short_import(imported(symbol))["name"] == name


def common_object(size=4):
    raw = bytearray(coff_fixture())
    symbols = struct.unpack_from("<I", raw, 8)[0]
    struct.pack_into("<I", raw, symbols + 18 + 8, size)
    return bytes(raw)
