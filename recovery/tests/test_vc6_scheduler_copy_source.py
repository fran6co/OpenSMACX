"""Conservative copy-source diagnostics; no game source or original bytes."""

import importlib.util
from pathlib import Path
import struct
import sys

import pytest


@pytest.fixture
def scheduler(monkeypatch):
    root = Path(__file__).resolve().parents[1] / 'tools/analysis/vc6sched'
    monkeypatch.syspath_prepend(str(root))
    for name in ('data', 'model'):
        monkeypatch.delitem(sys.modules, name, raising=False)
    spec = importlib.util.spec_from_file_location('scheduler_apply', root / 'apply.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    yield module
    for name in ('data', 'model'): sys.modules.pop(name, None)


def window(scheduler, *, existing_order=False):
    texts = ['mov eax, DWORD PTR _arg$[ebp]', 'mov ebx, eax',
             'mov DWORD PTR _home$[ebp], ebx', 'push eax', 'call _consume']
    edges = [[1, 2, 1, 1, 0], [2, 3, 1, 1, 0], [1, 4, 1, 1, 0],
             [2, 5, 0, 2, 0], [4, 5, 1, 1, 0]]
    if existing_order: edges.append([3, 5, 0, 0x80000, 0])
    raw = dict(nodes=[dict(n=i + 1, pos=i, op=0, t=i + 1, cyc=i, text=text,
                           load=int(i == 0), h=1, prio=0)
                      for i, text in enumerate(texts)], edges=edges)
    w = scheduler.data.prep(raw)
    w['nodes'] = scheduler.with_heights(w['nodes'], edges)
    return w


def test_alias_moves_true_dependency_and_protects_new_source(scheduler):
    w = window(scheduler)
    h, nodes = next(scheduler.copy_sources(w, {2: 'mov dword ptr [ebp - 0x14], eax'}))
    assert h == ('copy-source', 2, 1, 0, 'ebx', 'eax')
    assert nodes[2]['text'] == 'mov DWORD PTR _home$[ebp], eax'
    assert nodes[2]['preds'] == [(0, 1, 1, 0)]
    assert (2, 1, 1, 0) not in nodes[1]['succs']
    assert (2, 1, 1, 0) in nodes[0]['succs']
    assert (4, 0, 2, 0) in nodes[2]['succs']
    assert (2, 0, 2, 0) in nodes[4]['preds']
    assert nodes[1]['h'] < w['nodes'][1]['h']
    assert w['nodes'][2]['text'].endswith('ebx')  # diagnostic leaves its input intact

    table = struct.pack('<III', 1, 1, 0).hex()
    limits = (struct.pack('<H', 1) + bytes(10)) * 8
    machine = scheduler.model.G5([table, 4, limits.hex()])
    observed = scheduler.run(w['nodes'], machine)
    changed = scheduler.run(nodes, machine)
    assert observed.index(1) < observed.index(3)
    assert changed.index(3) < changed.index(1)
    assert changed.index(2) < changed.index(4)  # EAX is consumed before the call clobbers it
    assert h in scheduler.hypotheses(w, machine, changed, image_text={2: 'mov dword ptr [ebp - 0x14], eax'})


def test_existing_store_order_edge_is_preserved_without_duplicate(scheduler):
    w = window(scheduler, existing_order=True)
    _, nodes = next(scheduler.copy_sources(w, {2: 'mov dword ptr [ebp - 0x14], eax'}))
    assert [s for s in nodes[2]['succs'] if s[0] == 4] == [(4, 0, 0x80000, 0)]


@pytest.mark.parametrize('bad', ['partial', 'address', 'index', 'other_alias', 'mixed', 'soft', 'old_anti', 'height', 'gap'])
def test_unsupported_aliases_are_not_proposed(scheduler, bad):
    w = window(scheduler)
    image = {2: 'mov dword ptr [ebp - 0x14], eax'}
    if bad == 'partial': w['nodes'][1]['text'] = 'mov bx, ax'
    if bad == 'address': w['nodes'][2]['text'] = 'mov DWORD PTR [ebx], ebx'
    if bad == 'index': w['nodes'][2]['text'] = 'mov DWORD PTR [ebp+eax], ebx'
    if bad == 'other_alias': image[2] = 'mov dword ptr [ebp - 0x14], ecx'
    if bad == 'mixed': w['nodes'][2]['preds'] = [(1, 1, 5, 0)]
    if bad == 'soft': w['nodes'][2]['preds'] = [(1, 1, 1, 1)]
    if bad == 'old_anti': w['nodes'][2]['succs'].append((4, 0, 2, 0))
    if bad == 'height': w['edges'][0][2] = 2
    if bad == 'gap':
        intervening = dict(n=6, pos=1.5, op=0, t=6, cyc=2, text='nop', load=0, h=1, prio=0)
        w = scheduler.data.prep(dict(nodes=w['nodes'] + [intervening], edges=w['edges']))
        image = {3: image[2]}
    assert list(scheduler.copy_sources(w, image)) == []


def test_alignment_includes_callee_saved_store_source(scheduler):
    rows = [('==', (0, 'mov ebx, eax'), (0, 'mov ebx, eax')),
            ('!!', (2, 'mov dword ptr [ebp - 0x14], eax'),
             (2, 'mov dword ptr [ebp - 0x14], ebx'))]
    nodes = [dict(i=0, off=0), dict(i=1, off=2)]
    assert scheduler.match_window(nodes, rows, {0: 0, 2: 1}) == ({0: 0, 1: 2}, True)
    assert scheduler.norm_store(rows[1][1][1]) != scheduler.norm_store('mov dword ptr [ebp - 0x18], ebx')
