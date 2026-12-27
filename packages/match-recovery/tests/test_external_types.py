"""Foreign type dependencies cannot establish standalone layout evidence."""

import pytest

from match_recovery.codeview_data import data_layout
from match_recovery.pe_coff import Coff
from test_codeview import record
from test_object_data import data_fixture


EXTERNAL_TYPES = (0x0013, 0x0014, 0x0016, 0x100E, 0x1501, 0x1509, 0x1515)


@pytest.mark.parametrize("leaf", EXTERNAL_TYPES, ids=hex)
def test_external_type_dependencies_remain_refused_for_data(leaf):
    with pytest.raises(ValueError, match="standalone.*PCH or type servers"):
        data_layout(Coff(data_fixture(types=record(leaf, b""))), "_g")
