"""An edge cut must not let old reloads revive the value below its marker."""

import copy
import sys
from pathlib import Path
from types import SimpleNamespace

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/analysis/vc6alloc'))
import step2


@pytest.mark.parametrize('marker_kind', ['edge', 'pstart', 'pend'])
def test_region_edge_marker_preserves_the_side_of_existing_reloads(monkeypatch, marker_kind):
    monkeypatch.setenv('STEP2_REGION_RUNS', '1')
    monkeypatch.setenv('STEP2_COW', '1')
    monkeypatch.setenv('STEP2_EDGEMK', '1')
    monkeypatch.setenv('STEP2_RSOWN', '0')
    names = ['value#1', 'value#2', 'value#3']
    operands = [dict(kind=1, ck=2, cid=i + 1, label=name, fl=0x10)
                for i, name in enumerate(names)]
    def statement(t, op, src=(), dst=(), *, active=True, b8=0xc):
        return dict(t=t, op=op, src=list(src), dst=list(dst), b8=b8, b9=int(active), b12=0, mk=None)
    reloads = [statement(100 + i, 0x163, dst=[operand]) for i, operand in enumerate(operands)]
    jump = statement(150, 0x10, b8=0x11)
    info = statement(160, 431, active=False)
    statements = {10: [], 20: reloads + [jump, info],
                  30: [statement(200 + i, 1, src=[operand]) for i, operand in enumerate(operands)], 40: []}
    successors = {10: [20, 40], 20: [30], 30: [], 40: []}
    order, numbers = [10, 20, 30, 40], {10: 1, 20: 65535, 30: 2, 40: 3}
    replay = object.__new__(step2.Step2)
    replay.nblocks = 100
    replay.full = {'eax', 'ecx', 'edx', 'ebx', 'esi', 'edi'}
    replay._class = lambda name: replay.full
    replay._refresh_cut_classes = lambda names, phase: None
    replay.stm_at = lambda phase: (statements, successors, order, {}, numbers)
    replay._force = {}
    replay._made = {name: {} for name in names}
    replay.F = SimpleNamespace(lab2i={})
    replay.events = []
    replay.tuples = lambda name, phase: {100 + names.index(name), 200 + names.index(name)}

    def regions(names, registers):
        replay._markers = {('edge', 1, 2)} if marker_kind == 'edge' else {(marker_kind, 20)}
        return {}
    replay.regions = regions

    def rewrite(stm, name, wid, phase):
        result = copy.deepcopy(stm)
        replay._rwchg = {20, 30}
        for rows in result.values():
            for st in rows:
                for operand in st['src'] + st['dst']:
                    if operand.get('label') == name:
                        operand['cid'] = wid
        return result
    replay._rewrite = rewrite
    checked = []

    def pieces(name, wid, flow, stm, order, numbers, phase, carries, hot=None):
        edge = stm[20]
        marker = next(i for i, st in enumerate(edge) if st.get('_c'))
        if marker_kind == 'pstart':
            assert marker == 0
            assert [st['t'] for st in edge[1:4]] == [100, 101, 102]
            assert 30 in flow['availin']
            assert (30, 'mem', 200 + names.index(name)) not in flow['starts']
        else:
            assert [st['t'] for st in edge[:marker]] == [100, 101, 102]
            assert edge[marker + 1]['t'] == jump['t']
            assert 30 not in flow['availin']
            assert (30, 'mem', 200 + names.index(name)) in flow['starts']
        checked.append(name)
        return []
    replay._pieces = pieces
    assert replay.cut2(names, [], 1, replay.full) == []
    assert checked == names


@pytest.mark.parametrize('cycle', [False, True])
@pytest.mark.parametrize('parent_visited', [False, True])
def test_visited_pseudo_ancestors_participate_in_the_region_join(monkeypatch, cycle, parent_visited):
    monkeypatch.setenv('STEP2_PSEUDOMK', '1')
    monkeypatch.setenv('STEP2_PARTSEL', '1')
    monkeypatch.setenv('STEP2_RGSUCC', '1')
    monkeypatch.setenv('STEP2_RSUCC', '1')
    # 1 -> edge A -> edge B -> 2. A is not a direct predecessor of a
    # numbered block, but B must see A's already assigned region.
    predecessors = {10: [], 30: [10, 40] if cycle else [10], 40: [30], 20: [40]}
    successors = {r: [] for r in predecessors}
    for r, parents in predecessors.items():
        for parent in parents:
            successors[parent].append(r)
    visit = [10, 30, 40, 20]
    held = {10: {'eax'}, 30: set(), 40: set(), 20: set()}
    graph = dict(
        rec={1: 10, 2: 20}, num={10: 1, 20: 2, 30: 65535, 40: 65535},
        po=predecessors, held=held, pseudo_at={0: {30, 40} if parent_visited else {40}},
        at={0: {r: dict(pos=i, held=held[r], preds=predecessors[r]) for i, r in enumerate(visit)}},
    )
    replay = object.__new__(step2.Predict)
    replay._k = replay._part = 0
    replay._preds = lambda: {1: [], 2: [1]}
    replay._records = lambda: graph
    replay.L = SimpleNamespace(blocks=lambda name, epoch: {1, 2, 65535})
    replay.held = lambda block: held[{1: 10, 2: 20}[block]]
    replay.stm_at = lambda phase: ({r: [] for r in visit}, successors, visit, {}, graph['num'])
    assert replay.regions(['web#1'], {'eax', 'ecx'}) == {1: 1, 2: 1 if parent_visited else 2}
    assert (replay._markers == set()) is parent_visited


@pytest.mark.parametrize('snapshot_present', [False, True])
def test_native_revisit_keeps_the_physical_pseudo_marker_record(monkeypatch, snapshot_present):
    monkeypatch.setenv('STEP2_RVMARK', '1')
    monkeypatch.setenv('STEP2_RVFIRST', '1')
    replay = object.__new__(step2.Step2)
    stm = {10: [], 30: []}
    if snapshot_present: stm[20] = []
    replay.stm_at = lambda phase: (stm, {}, list(stm), {}, {10: 1, 20: 65535, 30: 65535})
    replay.web_live = lambda name, phase: ({}, set(), set())
    replay.pf = {'value#7': [(4, 0x10000)]}
    replay._made = {}
    replay.s2 = dict(edge=[], rv=[
        dict(npass=4, wid=7, label='value#7', pred=10, pnum=1),
        dict(npass=4, wid=7, label='value#7', pred=20, pnum=65535),
        dict(npass=4, wid=8, label='other#8', pred=30, pnum=65535),
        dict(npass=3, wid=7, label='value#7', pred=30, pnum=65535),
        dict(npass=5, wid=7, label='value#7', pred=30, pnum=65535),
    ])
    expected = {('start', 1)} | ({('pstart', 20)} if snapshot_present else set())
    assert replay._revisit_marks('value#7', 4) == expected
