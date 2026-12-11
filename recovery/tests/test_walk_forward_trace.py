"""Controls for the range-walk collection decision diagnostics."""

import importlib.util
from pathlib import Path

import pytest


TRACE = Path(__file__).resolve().parents[1] / "tools/analysis/vc6trace/vc6trace.py"
spec = importlib.util.spec_from_file_location("walk_forward_trace", TRACE)
trace = importlib.util.module_from_spec(spec)
spec.loader.exec_module(trace)


@pytest.mark.parametrize(
    "flags,register,definition,current,reason",
    [
        (0x400, 0, 10, 10, "candidate flag 0x400"),
        (0, 2, 10, 10, "destination already assigned"),
        (0, 0, 9, 10, "another defining tuple"),
        (0, 0, 10, 10, "check source operand list"),
        (0, None, 10, 10, "unreadable"),
    ],
)
def test_collection_checks_follow_compiler_gate_order(flags, register, definition, current, reason):
    assert trace.walk_forward_gate(flags, register, definition, current) == reason


def test_collection_and_applied_forwarding_are_reported_separately():
    events = [
        ("wfcheck", [42, 100, 0, 0, 100]),
        ("wfself", [100, 0]),
        ("wfcollect", [100, 42]),
        ("wfforward", [100, 42]),
    ]
    report = trace.report(events, False)
    assert "check source operand list" in report
    assert "source check passed" in report
    assert "collected tuple 64 destination 0x2a" in report
    assert "applied tuple 64 destination 0x2a" in report


@pytest.mark.parametrize(
    "definition_cost,uses,extra_cost,folded_cost,expected",
    [
        (3, 4, 0, 12, (12, True)),
        (3, 4, 0, 13, (12, False)),
        (3, 4, 2, 13, (14, True)),
        (0x40000000, 2, 0, 0, (-0x80000000, False)),
        (0, 0, 0xffffffff, 0xffffffff, (-1, True)),
    ],
)
def test_forward_cost_uses_the_compiler_signed_comparison(
    definition_cost, uses, extra_cost, folded_cost, expected
):
    assert trace.walk_forward_score(definition_cost, uses, extra_cost, folded_cost) == expected


def test_cost_report_keeps_arithmetic_and_function_return_visible():
    report = trace.report([
        ("wfcost", [100, 42]),
        ("wfscore", [3, 4, 2, 13, 42, 100]),
        ("wfcost.ret", [1]),
    ], False)
    assert "3 * 4 + 2 = 14 versus 13, accepted" in report
    assert "cost result: accepted" in report
