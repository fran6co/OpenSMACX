"""Memory operand snapshots preserve slot identity and report missing evidence."""

import importlib.util
from pathlib import Path
from types import SimpleNamespace

import pytest


SCRIPT = Path(__file__).resolve().parents[1] / "tools/analysis/vc6alloc/pwlog.py"
spec = importlib.util.spec_from_file_location("pwlog_memory", SCRIPT)
pwlog = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pwlog)


def snapshot(monkeypatch, *, extended=True, tail=0, flags=0x10, displacement=0, trim=0, full=False,
             spill=False, reference=53, type_word=0xabcd1004):
    # A memory source refers to the second source-list node through slot +0x28.
    source = [100, 6, flags, 4, 0, 0, 0, 0, 0, 0, 0]
    source += [200, 1, 0x20, 4, 5, 2, 1, 0, 7, 0, 0]
    source += ([210, 1, 0x20, 4, 5, 2, 1, 0, 7, 0, 0] * 3 if full
               else [0] * (3 * len(pwlog.NODE)))
    destination = [300, 6, 0x13, 4, 0, 0, 0, 0, 0, 0, 0]
    destination += [0] * (4 * len(pwlog.NODE))
    values = [123, 18, 0, 0] + [0] * 8 + source + destination
    if extended:
        values += [tail, 0]
        values += [0x14c, 0, displacement, 200, 0] + [0] * 20
        values += [0x14d, 456, 8, 400, 500] + [0] * 20
        if spill:
            meta = 12 + 2 * len(pwlog.NODE) * pwlog.NN
            extras = values[meta + 2:]
            values = values[:meta + 2]
            for i in range(2 * pwlog.NN):
                values += extras[5 * i:5 * (i + 1)] + [reference, type_word]
    if trim:
        values = values[:-trim]
    block = [0] * 29
    block[1], block[8] = 900, 3
    events = [
        ("pick", [1, 0, 1, 1, 1, 0, 0, 1, 7, 2, "probe", 9, 0]),
        ("sb", block),
        ("stx" if spill else "stm" if extended else "st", values),
    ]
    monkeypatch.setattr(pwlog.T, "parse", lambda path: iter(events))
    result = pwlog.parse("unused.log")
    statement, = result["serves"][0]["stm"][3, 900]
    return result, statement


def test_extended_snapshot_preserves_source_and_destination_operand_slots(monkeypatch):
    result, statement = snapshot(monkeypatch)
    assert result["memory_capture"] == "operand-slots-v1"
    assert statement["memory_complete"] is True
    source, candidate = statement["src"]
    assert source["memory"] == dict(
        opcode=0x14c, base=0, displacement=0, operand_28=200, operand_2c=0, flags=0x10,
    )
    assert source["memory"]["operand_28"] == candidate["node"]
    destination, = statement["dst"]
    assert destination["node"] == 300
    assert destination["memory"] == dict(
        opcode=0x14d, base=456, displacement=8, operand_28=400, operand_2c=500, flags=0x13,
    )


def test_legacy_snapshot_does_not_invent_memory_layout(monkeypatch):
    result, statement = snapshot(monkeypatch, extended=False)
    assert "memory_capture" not in result
    assert "memory_complete" not in statement
    assert all("memory" not in operand for operand in statement["src"] + statement["dst"])


def test_spill_snapshot_keeps_full_operand_class_and_binding_fields(monkeypatch):
    result, statement = snapshot(monkeypatch, spill=True)
    assert result['memory_capture'] == 'operand-slots-v2'
    for operand in statement['src'] + statement['dst']:
        assert operand['reference'] == 53
        assert operand['type_word'] == 0x1004
    assert statement['memory_complete'] is True
    assert statement['spill_complete'] is True
    _, legacy = snapshot(monkeypatch)
    assert all('reference' not in operand and 'type_word' not in operand
               for operand in legacy['src'] + legacy['dst'])


def test_unreadable_spill_binding_is_preserved_without_weakening_memory_evidence(monkeypatch):
    _, statement = snapshot(monkeypatch, spill=True, reference=None)
    assert statement['dst'][0]['reference'] is None
    assert statement['spill_complete'] is False
    assert statement['memory_complete'] is True


def test_truncated_spill_snapshot_cannot_fall_back_to_the_v1_layout(monkeypatch):
    with pytest.raises(ValueError, match='incomplete memory statement snapshot'):
        snapshot(monkeypatch, spill=True, trim=2 * len(pwlog.SPILL_FIELDS) * pwlog.NN)


def split_snapshot_events(*, initial_pick=True):
    candidate = [1, 0, 1, 1, 1, 0, 0, 1, 7, 2, 'probe', 9, 0]
    block = [0] * (13 + pwlog.NSUCC)
    block[1], block[8] = 900, 3
    def statement(op):
        return [123, op, 0x100, 0] + [0] * (8 + 2 * len(pwlog.NODE) * pwlog.NN)
    events = [('class', [0])]
    if initial_pick:
        events.append(('pick', candidate))
    events += [
        ('resplit', [100]), ('sb', block), ('st', statement(1)), ('mb', [500, 1]),
        ('class', [0]),
        ('resplit', [200]), ('sb', block), ('st', statement(2)), ('mb', [600, 1]),
        ('class', [0]), ('pick', candidate),
    ]
    return events


def test_splits_without_an_intervening_pick_keep_separate_statement_epochs(monkeypatch):
    monkeypatch.setattr(pwlog.T, 'parse', lambda path: iter(split_snapshot_events()))
    result = pwlog.parse('unused.log')
    first, second = result['split_snapshots']
    assert (first['npass'], first['serve']) == (1, 0)
    assert (second['npass'], second['serve']) == (2, 0)
    assert first['markers'] == {500}
    assert second['markers'] == {600}
    assert [st['op'] for st in first['stm'][3, 900]] == [1]
    assert [st['op'] for st in second['stm'][3, 900]] == [2]
    assert len(first['blocks']) == len(second['blocks']) == 1
    # Keep the legacy view for older consumers; new replay reads epoch snapshots.
    assert [st['op'] for st in result['serves'][0]['stm'][3, 900]] == [2, 1]

    import step2
    monkeypatch.setenv('STEP2_EDGESPLICE', '0')
    replay = object.__new__(step2.Step2)
    replay.s2 = result
    replay._edge_birth = {}
    replay.flat = []
    before = replay.stm_at(1)
    assert [st['op'] for st in before[0][900]] == [1]
    after = replay.stm_at(2)
    assert [st['op'] for st in after[0][900]] == [2]
    assert replay._stm_sources[900] == dict(npass=2, serve=0)
    assert replay.stm_at(1) is before


def test_resplit_before_the_first_pick_still_has_a_statement_snapshot(monkeypatch):
    monkeypatch.setattr(pwlog.T, 'parse', lambda path: iter(split_snapshot_events(initial_pick=False)))
    result = pwlog.parse('unused.log')
    assert len(result['serves']) == 1
    first, second = result['split_snapshots']
    assert first['serve'] == second['serve'] == -1
    assert [st['op'] for st in first['stm'][3, 900]] == [1]
    assert [st['op'] for st in second['stm'][3, 900]] == [2]


@pytest.mark.parametrize("missing", [dict(tail=600, full=True), dict(tail=None, full=True),
                                    dict(flags=None), dict(displacement=None)])
def test_truncated_lists_and_unreadable_fields_keep_memory_snapshot_incomplete(monkeypatch, missing):
    _, statement = snapshot(monkeypatch, **missing)
    assert statement["memory_complete"] is False


def test_short_null_terminated_list_is_complete_when_deeper_pointer_reads_are_unreadable(monkeypatch):
    _, statement = snapshot(monkeypatch, tail=None)
    assert statement["memory_complete"] is True


def test_truncated_extended_payload_cannot_be_read_as_a_legacy_snapshot(monkeypatch):
    with pytest.raises(ValueError, match="incomplete memory statement snapshot"):
        snapshot(monkeypatch, trim=1)


def test_requesting_memory_capture_refuses_a_legacy_log(monkeypatch):
    result, _ = snapshot(monkeypatch, extended=False)
    with pytest.raises(ValueError, match="no memory operand snapshots"):
        pwlog.validate_memory_capture(result)


def test_reused_capture_must_pass_runtime_calibration(monkeypatch):
    result, _ = snapshot(monkeypatch)
    result['forwarding_events'] = [
        ('wffoldable', [0x13, 100, 100, 0, 1, 0x14c]),
        ('wffoldable.ret', [1]),
    ]
    with pytest.raises(ValueError, match="forwarding runtime calibration failed"):
        pwlog.validate_memory_capture(result)


@pytest.mark.parametrize("event,prefix", [
    ("refd", [1, 123, 18]), ("refs", [1, 123, 18]),
    ("upd", [1, 1]), ("updl", [1, 1]), ("thru", [1]), ("ins", [0]),
])
def test_entry_flags_cover_unserved_candidates_without_reading_later_serves(monkeypatch, event, prefix):
    candidate = [10, 4, 5, 6, 7, 0x400, 0, 100, 8, 3, "copy", 9, 0]
    cleared = list(candidate)
    cleared[5] = 0
    held = [20, 4, 5, 6, 7, 0, 0, 200, 8, 3, "held", 10, 0]
    events = [
        ("class", [0]), ("blk", [900, 3, 1, 1]),
        (event, prefix + candidate),
        ("pick", held), ("ins", [0] + cleared),
        ("class", [0]), ("ins", [0] + cleared),
        ("pick", held), ("ins", [0] + candidate),
    ]
    monkeypatch.setattr(pwlog.T, "parse", lambda path: iter(events))
    result = pwlog.parse("unused.log")
    assert result['entry_flags'] == {1: {'copy#9': 0x400}, 2: {'copy#9': 0}}
    assert all(serve['name'] != 'copy#9' for serve in result['serves'])


@pytest.mark.parametrize("statement_event", ["st", "stm", "stx"])
def test_enriched_statements_preserve_the_marker_position_in_collected_order(monkeypatch, statement_event):
    import resplit
    held = [20, 4, 5, 6, 7, 0, 0, 200, 8, 3, "held", 10, 0]
    events = [
        ("class", [0]), ("blk", [900, 3, 1, 1]), ("pick", held),
        ("sb", [0, 900]),
        (statement_event, [111, 1]), ("mb", [333, 0, 0]),
        (statement_event, [222, 18]),
    ]
    monkeypatch.setattr(resplit.T, "parse", lambda path: iter(events))
    _, served, _ = resplit.collect("unused.log", order=True)
    assert served[0][0]['seq'] == {3: [[(222, 18), (333, 'M'), (111, 1)]]}


@pytest.mark.parametrize("extension", [".log", ".log.gz"])
def test_step2_trace_writes_the_same_pickle_name_for_plain_and_compressed_logs(monkeypatch, tmp_path, extension):
    import pwlog as trace_log
    import resplit
    import step2
    log = tmp_path / ("probe" + extension)
    monkeypatch.setattr(trace_log, "HOOKS", list(trace_log.HOOKS))
    monkeypatch.setattr(trace_log, "SP3D", dict(trace_log.SP3D))
    monkeypatch.setattr(trace_log, "run", lambda *args, **kwargs: str(log))
    monkeypatch.setattr(trace_log, "parse", lambda path: dict(serves=[], live=[]))
    monkeypatch.setattr(trace_log.T, "parse", lambda path: [])
    monkeypatch.setattr(resplit, "collect", lambda *args, **kwargs: ([], []))
    args = SimpleNamespace(lane="7", unit="probe.cpp", addr="0", tag="probe", src=None,
                           reuse=True, memory_operands=False)
    step2.cmd_trace(args)
    assert (tmp_path / "probe.s2.pkl").is_file()
    assert not (tmp_path / "probe.lo.s2.pkl").exists()
