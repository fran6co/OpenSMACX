"""Native source operations need configuration, not a project Python adapter."""

import json

import pytest

from match_recovery.cli import main
from match_recovery.source_config import SourceConfiguration
from match_recovery.source_inventory import source_snapshot


@pytest.fixture
def configured(tmp_path):
    for name in ("recovery", "code", "hints", "original"):
        (tmp_path / name).mkdir()
    (tmp_path / "original/identity").write_text("sha256 " + "a" * 64 + "\n")
    (tmp_path / "code/owner.cc").write_text(
        '#include "owner.hpp"\n// ORIGINAL: 0x00000010 _owner 0x00000010-0x00000018 BYTE_EXACT\n'
        'void owner() {}\n')
    (tmp_path / "code/owner.hpp").write_text("void owner();\n")
    (tmp_path / "hints/attempt.cc").write_text(
        '// ORIGINAL: 0x00000010 _owner 0x00000010-0x00000018\nvoid owner() {}\n')
    configuration = {"image_pin": "original/identity", "address_space": "custom:offset",
                     "roots": ["code", "hints"], "seed_roots": ["hints"], "include_paths": ["code"]}
    (tmp_path / "recovery/project.json").write_text(json.dumps({"schema_version": 1, "source": configuration}))
    return tmp_path


def test_source_selection_is_configured_not_inferred_from_directory_names(configured):
    directory = configured / "code/unrecovered"
    directory.mkdir()
    (directory / "new.cc").write_text('// ORIGINAL: 0x00000020 _new 0x00000020-0x00000028\nvoid f() {}\n')
    snapshot = source_snapshot(configured)
    found = next(row for row in snapshot["records"] if row["path"].endswith("new.cc"))
    assert found["candidate_kind"] == "source"


def test_inventory_body_presence_is_separate_from_historical_matching_and_acceptance(configured, capsys):
    (configured / "code/pending.cc").write_text(
        '// ORIGINAL: 0x00000020 _pending 0x00000020-0x00000028\n'
        'void pending() {\n// BODY GOES HERE.\n}\n')
    assert main(["inventory", "--root", str(configured)]) == 0
    report = json.loads(capsys.readouterr().out)
    assert report["source_body_states"] == {"source": {"implemented": 1, "placeholder": 1},
                                             "legacy_seed": {"implemented": 1}}
    assert report["historical_byte_obligations"] == 1
    assert report["body_state_basis"] == "source_text_only_not_recovery_acceptance"
    assert report["verification"] == "not_measured"


@pytest.mark.parametrize("change", [
    {"image_pin": "../outside"}, {"roots": ["code", "code/nested"]}, {"roots": []},
    {"roots": "code"}, {"seed_roots": ["elsewhere"]}, {"extensions": ["*.cc"]},
    {"symbol_format": "invented"}, {"address_space": ""}, {"surprise": True},
])
def test_invalid_source_configuration_is_refused(change):
    with pytest.raises(ValueError):
        SourceConfiguration.from_dict({"image_pin": "original/pin", "address_space": "custom:offset", **change})


def test_missing_source_root_is_not_silently_dropped(configured):
    (configured / "hints/attempt.cc").unlink()
    (configured / "hints").rmdir()
    with pytest.raises(ValueError, match="source root is missing"):
        source_snapshot(configured)


def test_external_source_or_pin_symlinks_are_refused(configured, tmp_path_factory):
    outside = tmp_path_factory.mktemp("outside-input") / "secret"
    outside.write_text("not a source input")
    source = configured / "code/escaped.cc"
    source.symlink_to(outside)
    with pytest.raises(ValueError, match="outside the worktree"):
        source_snapshot(configured)
    source.unlink()
    pin = configured / "original/identity"
    pin.unlink()
    pin.symlink_to(outside)
    with pytest.raises(ValueError, match="outside the worktree"):
        source_snapshot(configured)


def test_configuration_change_during_read_cannot_return_mixed_evidence(configured, monkeypatch):
    from match_recovery import source_inventory
    parse = source_inventory._parse_file
    def changing(*args):
        result = parse(*args)
        path = configured / "recovery/project.json"
        configuration = json.loads(path.read_text())
        configuration["source"]["address_space"] = "changed:offset"
        path.write_text(json.dumps(configuration))
        return result
    monkeypatch.setattr(source_inventory, "_parse_file", changing)
    with pytest.raises(ValueError, match="inventory changed"):
        source_snapshot(configured)
