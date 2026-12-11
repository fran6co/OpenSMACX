"""A reload introduced at a join supplies a lone-use piece's definition."""

import sys
from pathlib import Path
from types import SimpleNamespace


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
    assert replay._dropped == []
