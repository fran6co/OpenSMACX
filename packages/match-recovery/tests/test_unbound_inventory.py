"""UNBOUND records remain visible identity/claim obligations, not bodies."""

import json

from match_recovery.source_inventory import inventory, source_snapshot


PIN = "a" * 64
MARKER = '''// ORIGINAL: 0x00401000 ?f@Widget@@QAEXXZ 0x00401000-0x00401008 UNBOUND BYTE_EXACT
// LEVER: owner-evidence pinned callback owner is unresolved
// TRIED: source body was an opaque adapter
// DEFERRED: resolve the original class member and callers
'''


def project(tmp_path, *, compiled_decoy=False):
    for name in ("src", "recovery", "build"):
        (tmp_path / name).mkdir()
    (tmp_path / "src/PIN").write_text("sha256 " + PIN + "\n")
    (tmp_path / "src/unbound.h").write_text(MARKER)
    source = {"image_pin": "src/PIN", "address_space": "pe:va", "roots": ["src"],
              "seed_roots": [], "include_paths": ["src"], "symbol_format": "msvc"}
    configuration = {"schema_version": 1, "source": source,
                     "mappings": {"compile_commands": "build/compile_commands.json",
                                  "forwarder_macros": []},
                     "measurement": {"backend": "pe-coff-i386", "compiler_profile": "test",
                                     "flag_sets": [["trial"]], "layout_flags": [],
                                     "unit_extensions": [".cc"], "inputs": [], "input_roots": []}}
    (tmp_path / "recovery/project.json").write_text(json.dumps(configuration))
    if compiled_decoy:
        (tmp_path / "src/decoy.cc").write_text("void f() {}\n")
        (tmp_path / "build/compile_commands.json").write_text(json.dumps([
            {"file": "src/decoy.cc", "directory": str(tmp_path),
             "arguments": ["test-compiler", "src/decoy.cc"]}]))
    else:
        (tmp_path / "build/compile_commands.json").write_text("[]")
    return tmp_path


def test_inventory_preserves_identity_and_claim_but_exposes_no_body_or_symbol(tmp_path):
    root = project(tmp_path)
    snapshot = source_snapshot(root)
    row, = [item for item in snapshot["records"] if item["path"] == "src/unbound.h"]
    assert row["catalogued_symbol"] == "?f@Widget@@QAEXXZ"
    assert row["emitted_symbol_hint"] == ""
    assert row["mapping_disposition"] == "unbound_pending"
    assert row["legacy_mode"] == row["legacy_state"] == "unbound"
    assert row["source_body_region_present"] is False
    assert row["body_path"] == row["context_path"] == ""
    assert row["function_fragment"] is None
    assert row["legacy_byte_exact"] is True
    assert row["levers"] == [["owner-evidence", "pinned callback owner is unresolved"]]
    assert row["tried"] == ["source body was an opaque adapter"]
    assert row["deferred"] == ["resolve the original class member and callers"]
    summary = inventory(snapshot)
    assert summary["unbound_pending"] == 1
    assert summary["mapping_dispositions"] == {"unbound_pending": 1}
    assert summary["historical_byte_obligations"] == 1
