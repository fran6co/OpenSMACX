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
    assert trace.report.forwarding["compared_scores"] == 1
    assert not trace.forwarding_audit_failed(trace.report.forwarding)


def test_cost_audit_rejects_a_runtime_result_that_disagrees_with_the_score():
    trace.report([
        ("wfcost", [100, 42]),
        ("wfscore", [3, 4, 2, 13, 42, 100]),
        ("wfcost.ret", [0]),
    ], False)
    assert trace.report.forwarding["mismatched_scores"] == 1
    assert trace.forwarding_audit_failed(trace.report.forwarding)


@pytest.mark.parametrize("event,reason", list(trace.WALK_FORWARD_REJECTIONS.items()))
def test_early_cost_rejections_are_classified_and_checked_against_the_return(event, reason):
    report = trace.report([
        ("wfcost", [100, 42]),
        (event, [42, 200, 300]),
        ("wfcost.ret", [0]),
    ], False)
    assert reason in report
    assert trace.report.forwarding["early_cost_rejections"] == 1
    assert trace.report.forwarding[reason] == 1
    assert trace.report.forwarding.get("arithmetic_checks", 0) == 0
    assert not trace.forwarding_audit_failed(trace.report.forwarding)


@pytest.mark.parametrize("events,counter", [
    ([("wfcost", [100, 42])], "unreturned_cost_checks"),
    ([("wfcost.ret", [0])], "unpaired_cost_returns"),
    ([("wfscore", [3, 4, 2, 13, 42, 100])], "unpaired_score_checks"),
])
def test_cost_audit_refuses_incomplete_call_and_score_pairing(events, counter):
    trace.report(events, False)
    assert trace.report.forwarding[counter] == 1
    assert trace.forwarding_audit_failed(trace.report.forwarding)


@pytest.mark.parametrize("flags,slot_28,source,slot_2c,count,opcode,expected", [
    (0, 100, 100, 200, 1, 0x14e, True),
    (0, 100, 100, 0, 2, 0x14e, True),
    (0, 100, 100, 200, 2, 0x14e, False),
    (0, 100, 200, 0, 2, 0x14c, False),
    (0, 0, 200, 0, 2, 0x14c, True),
    (0, 0, 200, 0, 2, 0x14e, False),
    (1, 0, 200, 0, 1, 0x14c, False),
    (8, 0, 200, 0, 1, 0x14c, False),
    (0x100, 0, 200, 0, 1, 0x14c, True),
    (0, 100, 200, 300, 0xffffffff, 0x14e, True),
])
def test_use_fold_predicate_slot_constraints_and_signed_source_count(
    flags, slot_28, source, slot_2c, count, opcode, expected
):
    assert trace.walk_forward_foldable(flags, slot_28, source, slot_2c, count, opcode) is expected


def test_use_fold_audit_checks_runtime_returns_and_missing_returns():
    report = trace.report([
        ("wffoldable", [0, 100, 100, 0, 2, 0x14c]),
        ("wffoldable.ret", [0]),
        ("wffoldable", [0, 100, 100, 0, 2, 0x14c]),
    ], False)
    assert "use fold: observed 0, predicted 1" in report
    assert trace.report.forwarding["compared_folds"] == 1
    assert trace.report.forwarding["mismatched_folds"] == 1
    assert trace.report.forwarding["unreturned_folds"] == 1
    assert trace.forwarding_audit_failed(trace.report.forwarding)


def test_use_fold_capture_can_include_operand_and_tuple_identity():
    trace.report([
        ("wffoldable", [0x10, 100, 100, 0, 1, 0x14c, 200, 300]),
        ("wffoldable.ret", [1]),
    ], False)
    assert trace.report.forwarding["compared_folds"] == 1
    assert not trace.forwarding_audit_failed(trace.report.forwarding)


@pytest.mark.parametrize("events,counter", [
    ([("wfcost", [100, 42]), ("wfcost.ret", [0])], "unmeasured_score_returns"),
    ([("wffoldable", [None, 0, 100, 0, 1, 0x14c]),
      ("wffoldable.ret", [1])], "unmeasured_folds"),
    ([("wfdefinition", [None, 0x12, 0, 0, 0]),
      ("wfdefinition.ret", [1])], "unmeasured_costs"),
])
def test_unreadable_inputs_cannot_pass_runtime_calibration(events, counter):
    trace.report(events, False)
    assert trace.report.forwarding[counter] == 1
    assert trace.forwarding_audit_failed(trace.report.forwarding)


@pytest.mark.parametrize(
    "speed_mode,opcode,base,displacement,index,expected",
    [
        (1, 0x12, 1, 0x1000, 1, 1),
        (0, 0x14e, 1, 0x1000, 1, 3),
        (0, 0x12, 0, 0, 0, 2),
        (0, 0x12, 0, 0, 1, 3),
        (0, 0x12, 0, 127, 0, 3),
        (0, 0x12, 0, 128, 0, 6),
        (0, 0x12, 0, 0xffffff80, 0, 3),
        (0, 0x12, 0, 0xffffff7f, 1, 7),
        (0, 0x12, 1, 0, 0, 6),
    ],
)
def test_definition_cost_address_boundaries(speed_mode, opcode, base, displacement, index, expected):
    assert trace.walk_forward_definition_cost(speed_mode, opcode, base, displacement, index) == expected


def test_definition_cost_report_compares_the_runtime_return():
    report = trace.report([
        ("wfdefinition", [0, 0x12, 0, 128, 1]),
        ("wfdefinition.ret", [7]),
    ], False)
    assert "observed 7, predicted 7" in report
    assert trace.report.forwarding["compared_costs"] == 1
    assert trace.report.forwarding["mismatched_costs"] == 0


def test_cost_audit_counts_disagreements_and_missing_returns():
    trace.report([
        ("wfdefinition", [0, 0x12, 0, 128, 1]),
        ("wfdefinition.ret", [6]),
        ("wfdefinition", [0, 0x12, 0, 0, 0]),
    ], False)
    assert trace.report.forwarding["compared_costs"] == 1
    assert trace.report.forwarding["mismatched_costs"] == 1
    assert trace.report.forwarding["unreturned_costs"] == 1


def test_rejection_only_trace_reports_zero_cost_coverage():
    trace.report([("wfcheck", [42, 100, 0x400, 0, 100])], False)
    assert trace.report.forwarding["collection_checks"] == 1
    assert trace.report.forwarding["candidate flag 0x400"] == 1
    assert trace.report.forwarding.get("compared_costs", 0) == 0
