"""Saved allocator traces must retain requested replay coverage."""

import importlib.util
import json
from pathlib import Path
import pickle
import shutil
import subprocess
import sys
from types import SimpleNamespace

import pytest


SCRIPT = Path(__file__).resolve().parents[1] / "tools/analysis/vc6alloc/fidelity.py"
spec = importlib.util.spec_from_file_location("allocator_fidelity", SCRIPT)
fidelity = importlib.util.module_from_spec(spec)
spec.loader.exec_module(fidelity)


def served(label='web#1', *, phase=1, split=False):
    return dict(label=label, name=label.split('#')[0], reg='eax', npass=phase, split=split, prio=0)


def test_canonical_comparison_includes_matching_pass_boundaries():
    rows = [served(split=True), served('tail#2', phase=2)]
    assert fidelity.compare_serves(dict(served=rows, blocks=[]), rows, {}) == (2, None)


@pytest.mark.parametrize('model_split,kind', [(False, 'passend/missed'), (True, 'passend/extra')])
def test_terminal_pass_boundary_mismatch_cannot_be_reported_exact(model_split, kind):
    traced = [served(split=not model_split)]
    prefix, first = fidelity.compare_serves(dict(served=traced, blocks=[]), [served(split=model_split)], {})
    assert prefix == 1
    assert first['kind'] == kind
    assert first['terminal'] is True
    assert first['at'] == 'web#1 (pass 1)'


def test_equal_registers_in_different_passes_are_not_exact():
    prefix, first = fidelity.compare_serves(dict(served=[served(phase=2)], blocks=[]), [served()], {})
    assert prefix == 0
    assert first['kind'] == 'pass/index'


def test_empty_weighting_epoch_is_preserved_and_explains_a_pass_gap():
    import tracecorpus
    candidate = [1, 8, 2, 2, 0, 0, 0, 123, 1, 13, '', 1, 0]
    traced = tracecorpus.structured([
        ('class', [0, 0x206ed]), ('pick', candidate), ('resplit', [100]),
        ('class', [0, 0x2081f]), ('resplit', [200]),
        ('class', [0, 0x2081f]), ('pick', candidate),
    ])
    assert traced['weight_passes'] == [
        dict(npass=1, register_class=0, caller_rva=0x206ed, first_serve=0, serves=1, resplits=1),
        dict(npass=2, register_class=0, caller_rva=0x2081f, first_serve=1, serves=0, resplits=1),
        dict(npass=3, register_class=0, caller_rva=0x2081f, first_serve=1, serves=1, resplits=0),
    ]
    model = [dict(row) for row in traced['served']]
    model[1]['npass'] = 2
    prefix, first = fidelity.compare_serves(traced, model, {})
    assert prefix == 1
    assert first['kind'] == 'pass/index'
    assert first['empty_weight_passes'] == [traced['weight_passes'][1]]


def test_legacy_weighting_epoch_has_no_fabricated_caller():
    import tracecorpus
    traced = tracecorpus.structured([('class', [0]), ('class', [1])])
    assert [q['caller_rva'] for q in traced['weight_passes']] == [None, None]
    assert [q['serves'] for q in traced['weight_passes']] == [0, 0]


def test_missed_boundary_is_reported_before_later_piece_disagreement():
    traced = [served(split=True), served('tail#2', phase=2)]
    model = [served(), served('other#3')]
    prefix, first = fidelity.compare_serves(dict(served=traced, blocks=[]), model, {})
    assert prefix == 1
    assert first['kind'] == 'passend/missed'
    assert first['at'] == 'web#1 (pass 1)'


def test_shorter_sequence_without_boundary_evidence_is_a_length_difference():
    prefix, first = fidelity.compare_serves(dict(served=[served(), served('tail#2')], blocks=[]), [served()], {})
    assert prefix == 1
    assert first['kind'] == 'length'


def test_complete_count_requires_the_serving_sequence_as_well_as_final_assignments(monkeypatch, tmp_path):
    import concurrent.futures
    _, first = fidelity.compare_serves(dict(served=[served(split=True)], blocks=[]), [served()], {})
    row = dict(name='tour', serves=1, prefix=1, final_ok=1, final_n=1, first=first)

    class Pool:
        def __enter__(self): return self
        def __exit__(self, *args): pass
        def map(self, function, *args): return iter([row])

    monkeypatch.setenv('PYTHONHASHSEED', '0')
    monkeypatch.setattr(concurrent.futures, 'ProcessPoolExecutor', lambda jobs: Pool())
    output = tmp_path / 'result.json'
    args = SimpleNamespace(env=[], dir=str(tmp_path), only='tour', quick=False,
                           regress=False, with_big=False, jobs=2, show=False, json=str(output))
    assert fidelity.cmd_run(args) == 0
    report = json.loads(output.read_text())
    assert report['final_ok'] == report['final_n'] == 1
    assert report['complete'] == 0


def test_compressed_trace_loads_and_plain_trace_has_precedence(tmp_path):
    executable = shutil.which("zstd")
    if executable is None:
        pytest.skip("zstd is required for retained compressed traces")
    path = tmp_path / "trace.pkl"
    compressed = subprocess.run(
        [executable, "-c"], input=pickle.dumps({"saved": 1}),
        check=True, capture_output=True,
    )
    Path(str(path) + ".zst").write_bytes(compressed.stdout)
    assert fidelity.load_trace(str(path)) == {"saved": 1}
    path.write_bytes(pickle.dumps({"saved": 2}))
    assert fidelity.load_trace(str(path)) == {"saved": 2}


def test_requested_missing_trace_stays_in_report_and_fails(tmp_path):
    report = tmp_path / "report.json"
    run = subprocess.run(
        [sys.executable, str(SCRIPT), "run", str(tmp_path),
         "--only", "tour", "--jobs", "2", "--json", str(report)],
        capture_output=True, text=True,
    )
    assert run.returncode == 1, run.stderr
    result = json.loads(report.read_text())
    assert (result["requested"], result["replayed"], result["errors"]) == (1, 0, 1)
    row, = result["functions"]
    assert row["name"] == "tour"
    assert "trace loading:" in row["error"]


def test_domain_audit_preserves_distinct_edge_blocks():
    import step2
    reference = dict(src=[dict(ck=2, cid=7)], dst=[])
    unrelated = dict(src=[dict(ck=2, cid=8)], dst=[])
    result = step2.outside_reference_blocks(
        7, {10}, {10: [reference], 20: [reference], 30: [unrelated, reference]},
        [10, 20, 30], {10: 1, 20: 65535, 30: 65535},
    )
    assert result == [
        dict(block=65535, pointer=20, references=1),
        dict(block=65535, pointer=30, references=1),
    ]


def test_domain_audit_keeps_later_symptoms_out_of_earlier_pass_counts():
    events = [
        (3, "outside-domain", "early", []),
        (4, "outside-domain", "same", []),
        (5, "outside-domain", "late", []),
        (2, "pieces", "unrelated", []),
    ]
    report = fidelity.summarize_domain_audit(events, {"npass_trace": 4})
    assert report["cuts_with_outside_references"] == 3
    assert report["by_divergence_pass"] == {
        "earlier_pass": 1, "same_pass": 1, "later_pass": 1,
    }
    matched = fidelity.summarize_domain_audit(events, None)
    assert matched["by_divergence_pass"] == {"no_divergence": 3}
    unknown = fidelity.summarize_domain_audit(events, {"kind": "piece/extra"})
    assert unknown["by_divergence_pass"] == {"unknown_pass": 3}


def test_snapshot_cache_excludes_an_edge_before_its_recorded_creation(monkeypatch):
    import step2
    monkeypatch.setenv("STEP2_EDGESPLICE", "0")
    replay = object.__new__(step2.Step2)
    replay._edge_birth = {20: 3}
    replay.flat = [{"mk": []}, {"mk": []}]
    replay.s2 = {"serves": [
        {"blocks": [(1, 10, set(), [])], "stm": {(1, 10): [{"t": 101}]}},
        {"blocks": [(65535, 20, set(), [])], "stm": {(65535, 20): [{"t": 202}]}},
    ]}
    replay._ss = [dict(s, npass=p, serve=si, markers=set())
                  for si, (p, s) in enumerate(zip((1, 4), replay.s2['serves']))]

    before = replay.stm_at(1)
    assert set(before[0]) == {10}
    assert replay._stm_sources == {10: {"npass": 1, "serve": 0}}
    after = replay.stm_at(4)
    assert set(after[0]) == {10, 20}
    assert replay._stm_sources[20] == {"npass": 4, "serve": 1}
    assert replay.stm_at(1) is before
    assert replay._stm_sources == {10: {"npass": 1, "serve": 0}}


@pytest.mark.parametrize("observations,entry,expected", [
    ([], {}, ["copy#2"]),
    ([(1, 0x400)], {}, []),
    ([(2, 0x400)], {}, []),
    ([(3, 0x400)], {}, ["copy#2"]),
    ([(1, 0x400), (2, 0)], {}, ["copy#2"]),
    ([], {2: {"copy#2": 0x400}}, []),
    ([], {3: {"copy#2": 0x400}}, ["copy#2"]),
    ([(1, 0x400)], {2: {"copy#2": 0}}, ["copy#2"]),
    ([(1, 0x400)], {2: {"copy#2": None}}, ["copy#2"]),
    ([], {1: {"copy#2": 0x400}}, []),
    ([(1, 0)], {1: {"copy#2": 0x400}}, ["copy#2"]),
    ([(1, 0x400)], {1: {"copy#2": 0}}, []),
    ([(2, 0x400)], {1: {"copy#2": 0}}, ["copy#2"]),
])
def test_forwarding_flag_gate_uses_only_observations_available_at_the_pass(observations, entry, expected):
    import step2
    statement = dict(
        t=123, op=18,
        src=[dict(fl=0x20, ck=2, label="held#1")],
        dst=[dict(label="copy#2")],
    )
    replay = object.__new__(step2.Step2)
    replay.__dict__.update(
        alive={"held#1", "copy#2"}, decided=set(),
        s2=dict(entry_flags=entry),
        pf={"copy#2": observations},
        tuples=lambda web, current_pass: {123},
        _defer_def=lambda web, current_pass: statement,
        _drecs={123: statement},
    )
    assert step2.Step2._walk_fwd(replay, "held#1", 2) == expected


@pytest.mark.parametrize("entry,picks,expected_class", [
    ({12: {'_x#b1': 0x12d02}}, [], {'eax', 'ebx', 'ecx', 'edx', 'esi', 'edi'}),
    ({20: {'_x#b1': 0x12d02}}, [], {'eax', 'ebx', 'ecx', 'edx'}),
    ({12: {'_x#b1': 0x12d02}}, [(18, 0x8000)], {'eax', 'ebx', 'ecx', 'edx'}),
    ({12: {'_x#b1': 0x12d02}}, [(19, 0x8000)], {'eax', 'ebx', 'ecx', 'edx', 'esi', 'edi'}),
    ({12: {'_x#b1': None}}, [], {'eax', 'ebx', 'ecx', 'edx'}),
    ({}, [], {'eax', 'ebx', 'ecx', 'edx'}),
])
def test_cut_class_uses_prepass_flags_instead_of_a_future_byte_restriction(entry, picks, expected_class):
    import step2
    replay = object.__new__(step2.Step2)
    replay.s2 = dict(entry_flags=entry)
    replay.pf = {'_x#b1': picks}
    replay.wflags = {'_x#b1': (0xad, 4)}
    replay.full = set(step2.REG6)
    replay._refresh_cut_classes(['_x#b1'], 19)
    assert replay._class('_x#b1') == expected_class
    assert replay.wflags['_x#b1'][1] == 4
    assert replay.wflags['_x#b1'][0] & ~0x80 == 0x2d
