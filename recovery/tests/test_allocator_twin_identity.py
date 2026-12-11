"""A complete reference identity outranks a block/name coincidence."""

import sys
from pathlib import Path
from types import SimpleNamespace

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/analysis/vc6alloc'))
import step2


def replay_with_aliases(aliases):
    replay = object.__new__(step2.Step2)
    key = ('original', frozenset({55}), 5)
    replay._tw, replay._twalt = {key: 'original#2'}, {}
    replay._made = {}
    replay.F = SimpleNamespace(lab2i={label: i for i, label in enumerate(aliases)})
    table = {'original#2': dict(refs=[(55, 400, 'u'), (55, 500, 'u')])}
    table.update({label: dict(refs=refs) for label, refs in aliases.items()})
    replay.L = SimpleNamespace(passes=[{}, {}, {}, {}, table])
    piece = dict(parent='original#1', R={55}, refs=[(55, 100, 'd'), (55, 200, 'u'), (55, 200, 'd')])
    return replay, key, piece


def test_renamed_run_with_exact_references_outranks_the_wrong_same_block_twin(monkeypatch):
    refs = [(55, 200, 'd'), (55, 100, 'd'), (55, 200, 'u')]
    replay, key, piece = replay_with_aliases({'renamed#3': refs})
    monkeypatch.setenv('STEP2_TWINTUPLES', '1')
    assert replay._tw_get(key, piece, 4) == 'renamed#3'
    monkeypatch.setenv('STEP2_TWINTUPLES', '0')
    assert replay._tw_get(key, piece, 4) == 'original#2'


@pytest.mark.parametrize('refs', [
    [(55, 100, 'u'), (55, 200, 'u'), (55, 200, 'd')],
    [(55, 100, 'd'), (55, 200, 'u'), (55, 200, 'd'), (55, 200, 'u')],
    [(54, 100, 'd'), (55, 200, 'u'), (55, 200, 'd')],
])
def test_tuple_address_equality_does_not_waive_reference_kind_count_or_block(refs, monkeypatch):
    monkeypatch.setenv('STEP2_TWINTUPLES', '1')
    replay, key, piece = replay_with_aliases({'renamed#3': refs})
    assert replay._tw_get(key, piece, 4) == 'original#2'


def test_two_exact_renamed_candidates_do_not_establish_a_unique_identity(monkeypatch):
    monkeypatch.setenv('STEP2_TWINTUPLES', '1')
    refs = [(55, 100, 'd'), (55, 200, 'u'), (55, 200, 'd')]
    replay, key, piece = replay_with_aliases({'renamed#3': refs, 'another#4': refs})
    assert replay._tw_get(key, piece, 4) == 'original#2'


def test_an_existing_or_already_claimed_candidate_is_not_a_new_renamed_run(monkeypatch):
    monkeypatch.setenv('STEP2_TWINTUPLES', '1')
    refs = [(55, 100, 'd'), (55, 200, 'u'), (55, 200, 'd')]
    replay, key, piece = replay_with_aliases({'renamed#3': refs})
    replay.L.passes[3]['renamed#3'] = dict(refs=refs)
    assert replay._tw_get(key, piece, 4) == 'original#2'
    del replay.L.passes[3]['renamed#3']
    replay._made['renamed#3'] = dict(parent='other#5')
    assert replay._tw_get(key, piece, 4) == 'original#2'
