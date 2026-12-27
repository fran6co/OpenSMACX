"""UNBOUND notes are identities, never source body candidates."""

import json
from pathlib import Path

import pytest



@pytest.fixture
def project(tmp_path):
    for name in ("engine/current", "engine/seeds", "build", "recovery", "original"):
        (tmp_path / name).mkdir(parents=True)
    (tmp_path / "original/PIN").write_text("sha256 " + "a" * 64 + "\n")
    marker = "// ORIGINAL: 0x00401000 f 0x00401000-0x00401008 BYTE_EXACT\nint f() { return 1; }\n"
    (tmp_path / "engine/current/widget.cc").write_text(marker)
    (tmp_path / "engine/seeds/widget.cc").write_text(
        marker.replace("0x00401000", "0x00402000").replace("0x00401008", "0x00402008"))
    (tmp_path / "engine/deferred.cc").write_text("int deferred() { return 0; }\n")
    (tmp_path / "build/compilation.json").write_text(json.dumps([
        {"file": name, "directory": "engine", "arguments": ["compiler-not-run", "-c", name]}
        for name in ("current/widget.cc", "deferred.cc")]))
    (tmp_path / "recovery/project.json").write_text(json.dumps({
        "schema_version": 1,
        "source": {"image_pin": "original/PIN", "address_space": "custom:offset",
                   "roots": ["engine"], "extensions": [".cc", ".hpp"],
                   "seed_roots": ["engine/seeds"], "include_paths": ["engine"]},
        "mappings": {"compile_commands": "build/compilation.json", "forwarder_macros": []},
    }))
    return tmp_path


def test_unbound_marker_without_original_identity_is_rejected_by_reader():
    from match_recovery.source.reader import read_text

    with pytest.raises(ValueError, match="UNBOUND"):
        read_text("// ORIGINAL: 0x00403000 UNBOUND\n", Path("engine/current/pending.hpp"))
