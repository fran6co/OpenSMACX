from dataclasses import replace
import hashlib
import io
import json
import tarfile

import pytest

from match_recovery.components import SourceFile, VendorBinding, VendorManifest, relative_path
from match_recovery.model import Component, Delivery, Origin, Ownership, Span, canonical


@pytest.fixture
def vendor(tmp_path):
    source = tmp_path / "vendor"
    source.mkdir()
    contents = {"codec.c": b"int codec(int x) { return x + 1; }\n",
                "codec.h": b"/* Synthetic test fixture license notice */\nint codec(int);\n"}
    archive = tmp_path / "upstream.tar.gz"
    with tarfile.open(archive, "w:gz") as bundle:
        for name, raw in contents.items():
            (source / name).write_bytes(raw)
            info = tarfile.TarInfo("release/" + name)
            info.size = len(raw)
            bundle.addfile(info, io.BytesIO(raw))
    pins = tuple(SourceFile(name, "release/" + name) for name in contents)
    component = Component("codec", Ownership.THIRD_PARTY, Delivery.UPSTREAM_SOURCE,
                          ("synthetic-release",), "1.0")
    binding = VendorBinding(Origin("a" * 64, "overlay:1", 4096), (Span(4096, 4104),),
                            "codec", "codec.c", "historical-test-observation")
    manifest = VendorManifest(component, "vendor", "https://invalid.test/fixture",
                              hashlib.sha256(archive.read_bytes()).hexdigest(), "codec.h", pins,
                              "c", ("codec.c",), ("-O2",), (binding,))
    return tmp_path, manifest, archive


@pytest.mark.parametrize("name", ["../escape", "/absolute", "a/../b", "a\\b", "C:/other", ".", "a//b"])
def test_vendor_paths_cannot_escape_or_alias(name):
    with pytest.raises(ValueError):
        relative_path(name)


def test_duplicate_binding_cannot_double_count_coverage(vendor):
    _, manifest, _ = vendor
    with pytest.raises(ValueError, match="duplicate original"):
        replace(manifest, bindings=manifest.bindings * 2)


def test_application_wrappers_cannot_be_hidden_as_vendor_source(vendor):
    _, manifest, _ = vendor
    with pytest.raises(ValueError, match="application code"):
        replace(manifest, component=replace(manifest.component, ownership=Ownership.APPLICATION))


def test_manifest_rejects_unknown_fields_and_boolean_schema(vendor):
    _, manifest, _ = vendor
    data = json.loads(canonical(manifest.to_dict()))
    with pytest.raises(ValueError, match="fields"):
        VendorManifest.from_dict({**data, "exclude_all_callers": True})
    with pytest.raises(ValueError, match="schema"):
        VendorManifest.from_dict({**data, "schema_version": True})
