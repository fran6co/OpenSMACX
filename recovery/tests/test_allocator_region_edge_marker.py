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
