"""A reload introduced at a join supplies a lone-use piece's definition."""

import sys
from pathlib import Path
from types import SimpleNamespace

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/analysis/vc6alloc'))
import step2


def test_lone_use_survives_when_dataflow_requires_an_edge_reload(monkeypatch):
    monkeypatch.setenv('STEP2_REMAT', '0')
    monkeypatch.setenv('STEP2_RMWDEF', '0')
    monkeypatch.setenv('STEP2_CONSTKEEP', '0')
    monkeypatch.setenv('STEP2_TWINKEEP', '0')
    operand = dict(kind=1, ck=2, cid=7, label='const 3#7', fl=0x10)
    definition = dict(t=100, op=1, b8=0xc, b9=1, src=[], dst=[operand])
    use = dict(t=300, op=1, b8=0xc, b9=1, src=[operand], dst=[])
    statements = {10: [definition], 20: [], 30: [use]}
    successors = {10: [30], 20: [30], 30: []}
    order, numbers = [10, 20, 30], {10: 0, 20: 1, 30: 2}
    flow = step2.run_start(7, order, statements, successors, lambda statement: False)
    assert flow['starts'] == [(20, 'edge', 30)]

    replay = object.__new__(step2.Step2)
    replay._stm = (statements, successors, order, {}, numbers)
    replay.stm_at = lambda phase: replay._stm
    replay.L = SimpleNamespace(web=lambda label, phase: (0, dict(refs=[(2, 300, 'u')])), passes=[{}, {}])
    replay.trefs = lambda label, phase: {2: [(2, False, 1, None)]}
    replay._dropped, replay._ptrefs, replay._made = [], {}, {}
    replay._edge, replay._tw, replay._twalt = set(), {}, {}

    piece, = replay._pieces('const 3#7', 7, flow, statements, order, numbers, 1, lambda statement: False)
    assert piece['refs'] == [(2, 300, 'u')]
    assert piece['R'] == {2}
    assert piece['RL'] == {1}
    assert piece['reload_definition'] is True
    assert replay._dropped == []

    replay.events = []
    replay._ben_new = {piece['label']: -1}
    assert replay._spill_new_pieces([piece], 2) == {piece['label']}
    assert piece['label'] in replay._made


@pytest.mark.parametrize('barrier', [False, True])
def test_existing_reload_must_belong_to_the_uses_dataflow_component(monkeypatch, barrier):
    monkeypatch.setenv('STEP2_RELOADPIECE', '1')
    monkeypatch.setenv('STEP2_REMAT', '0')
    monkeypatch.setenv('STEP2_RMWDEF', '0')
    monkeypatch.setenv('STEP2_CONSTKEEP', '0')
    monkeypatch.setenv('STEP2_TWINKEEP', '0')
    operand = dict(kind=1, ck=2, cid=7, label='value#7', fl=0x10)
    reload = dict(t=100, op=0x163, b8=0xc, b9=1, src=[], dst=[operand])
    marker = dict(t=150, op=434, b8=0x1b, b9=0, src=[], dst=[])
    use = dict(t=200, op=1, b8=0xc, b9=1, src=[operand], dst=[])
    if barrier:
        # A nearby reload before a split marker does not define the new run.
        statements, successors, numbers = {10: [reload, marker, use]}, {10: []}, {10: 0}
    else:
        # A predecessor reload does define the run even with no same-block use.
        statements, successors, numbers = {10: [reload], 20: [use]}, {10: [20], 20: []}, {10: 0, 20: 1}
    order = list(statements)
    carries = lambda statement: statement is marker
    flow = step2.run_start(7, order, statements, successors, carries)
    replay = object.__new__(step2.Step2)
    replay._stm = statements, successors, order, {}, numbers
    replay.stm_at = lambda phase: replay._stm
    refs = [(0 if barrier else 1, 200, 'u')]
    replay.L = SimpleNamespace(web=lambda label, phase: (0, dict(refs=refs)), passes=[{}, {}])
    replay.trefs = lambda label, phase: {refs[0][0]: [(2, False, 1, None)]}
    replay._dropped, replay._ptrefs, replay._made = [], {}, {}
    replay._edge, replay._tw, replay._twalt = set(), {}, {}
    pieces = replay._pieces('value#7', 7, flow, statements, order, numbers, 1, carries)
    assert len(pieces) == (0 if barrier else 1)
    if not barrier:
        assert pieces[0]['refs'] == refs
        assert pieces[0]['reload_definition'] is False  # Existing definition, not a new edge reload.


@pytest.mark.parametrize('benefit,spilled', [(-1, True), (0, True), (3, False), (None, False)])
def test_postweight_spill_distinguishes_unprofitable_and_positive_reload_pieces(benefit, spilled):
    replay = object.__new__(step2.Step2)
    piece = dict(label='const#7', refs=[(2, 300, 'u')], reload_definition=True)
    replay._ben_new = {piece['label']: benefit}
    replay.events = []
    dropped = replay._spill_new_pieces([piece], 2)
    assert (piece['label'] in dropped) is spilled
    assert bool(replay.events) is spilled


def test_postweight_spill_keeps_other_piece_shapes_for_their_existing_paths():
    replay = object.__new__(step2.Step2)
    pieces = [
        dict(label='two#1', refs=[(1, 100, 'u'), (2, 300, 'u')], reload_definition=True),
        dict(label='ordinary#2', refs=[(2, 300, 'u')]),
        dict(label='definition#3', refs=[(2, 300, 'd')], reload_definition=True),
    ]
    replay._ben_new = {piece['label']: -1 for piece in pieces}
    replay.events = []
    assert replay._spill_new_pieces(pieces, 2) == set()


@pytest.mark.parametrize('kind,register,fields,expected', [
    (3, None, {}, ['source#8']), (3, 1, {}, []), (4, None, {}, []), (0, None, {}, []),
    (4, None, dict(reference=53, type_word=0x1004), ['source#8']),
    (4, None, dict(reference=0, type_word=0x1004), []),
    (3, None, dict(reference=None, type_word=0x1004), []),
    (3, None, dict(reference=53, type_word=0x4004), []),
])
def test_spilled_definition_retains_its_unallocated_source_dependency(monkeypatch, kind, register, fields, expected):
    monkeypatch.setenv('STEP2_REMAT', '0')
    monkeypatch.setenv('STEP2_SPILL_REBUILD', '1')
    temporary = dict(kind=1, ck=2, cid=7, label='temporary#7', fl=0x10)
    temporary.update(fields)
    source = dict(kind=1, ck=2, cid=6, label='source#6', fl=0x30, reg=register, type_word=0x1004)
    definition = dict(t=100, op=0x12, b8=0xc, b9=1, src=[source], dst=[temporary])
    statements, successors, order, numbers = {10: [definition]}, {10: []}, [10], {10: 0}
    flow = step2.run_start(7, order, statements, successors, lambda statement: False)
    replay = object.__new__(step2.Step2)
    replay._stm = statements, successors, order, {}, numbers
    replay.stm_at = lambda phase: replay._stm
    replay.L = SimpleNamespace(web=lambda label, phase: (0, dict(refs=[(0, 100, 'd')])), passes=[{}, {}])
    replay.trefs = lambda label, phase: {0: [(2, True, 0x12, None)]}
    replay._dead_definitions, replay._dropped = [], []
    replay.wflags = {'temporary#7': (0, kind)}
    replay.reg, replay.events = {}, []

    assert replay._pieces('temporary#7', 7, flow, statements, order, numbers, 1,
                          lambda statement: False) == []
    assert replay._dead_definitions[0]['statement'] is definition
    pieces = [dict(label='source#8', parent='source#6', refs=[(0, 100, 'u'), (0, 200, 'u')]),
              dict(label='source#9', parent='source#6', refs=[(0, 300, 'u')])]
    assert replay._spill_rebuild_candidates(pieces, 2) == expected
    monkeypatch.setenv('STEP2_SPILL_REBUILD', '0')
    assert replay._spill_rebuild_candidates(pieces, 2) == []


@pytest.mark.parametrize('reference,destination_type,source_type,expected', [
    (53, 0x1004, 0x1004, True), (53, 0x1004, 0x5007, True),
    (53, 0x1004, 0x4004, False), (0, None, None, False),
    (None, 0x1004, 0x1004, None), (53, None, 0x1004, None),
    (53, 0x1004, 0xf004, None), (53, 0x6004, 0x6004, None),
])
def test_spill_source_gate_uses_native_operand_binding_and_allocation_class(
        reference, destination_type, source_type, expected):
    assert step2.Step2._spill_source_gate(
        dict(reference=reference, type_word=destination_type), dict(type_word=source_type)) is expected


@pytest.mark.parametrize('old_tuple_state', ['other_web', 'same_web', 'definition', 'inactive'])
def test_reference_remap_requires_the_old_tuple_to_still_reference_this_web(monkeypatch, old_tuple_state):
    monkeypatch.setenv('STEP2_REFREMAP', '1')
    monkeypatch.setenv('STEP2_REMAT', '0')
    monkeypatch.setenv('STEP2_RMWDEF', '0')
    monkeypatch.setenv('STEP2_CONSTKEEP', '0')
    monkeypatch.setenv('STEP2_TWINKEEP', '0')
    operand = dict(kind=1, ck=2, cid=7, label='value#7', fl=0x10)
    other = dict(operand, cid=8, label='other#8')
    def statement(t, src=(), dst=(), active=True):
        return dict(t=t, op=1, b8=0xc, b9=int(active), src=list(src), dst=list(dst))
    old = statement(200, src=[operand] if old_tuple_state in ('same_web', 'inactive') else [other],
                    active=old_tuple_state != 'inactive')
    if old_tuple_state == 'definition':
        old = statement(200, dst=[operand])
    statements = {10: [statement(100, dst=[operand]), old,
                       statement(300, src=[operand]), statement(400, src=[operand])]}
    successors, order, numbers = {10: []}, [10], {10: 0}
    flow = step2.run_start(7, order, statements, successors, lambda statement: False)
    replay = object.__new__(step2.Step2)
    replay._stm = statements, successors, order, {}, numbers
    replay.stm_at = lambda phase: replay._stm
    refs = [(0, 100, 'd'), (0, 200, 'u'), (0, 400, 'u')]
    replay.L = SimpleNamespace(web=lambda label, phase: (0, dict(refs=refs)), passes=[{}, {}])
    replay.trefs = lambda label, phase: {0: [(2, True, 1, None), (2, False, 1, None), (2, False, 1, None)]}
    replay._dead_definitions, replay._dropped, replay._ptrefs, replay._made = [], [], {}, {}
    replay._edge, replay._tw, replay._twalt = set(), {}, {}
    piece, = replay._pieces('value#7', 7, flow, statements, order, numbers, 1, lambda statement: False)
    expected_use = 200 if old_tuple_state == 'same_web' else 300
    expected = [(0, expected_use, 'u'), (0, 400, 'u')]
    if old_tuple_state != 'definition': expected.insert(0, (0, 100, 'd'))
    assert piece['refs'] == expected
