"""Compiler-trace replay controls with synthetic issue windows."""

import gzip
import json
from pathlib import Path
import struct
import subprocess
import sys


EVALUATE = Path(__file__).resolve().parents[1] / "tools/analysis/vc6sched/evaluate.py"


def write_trace(directory, cpu, occupancy, second_cycle, second_unit):
    table = struct.pack("<III", 1, occupancy, 0).hex()
    limits = (struct.pack("<H", 1) + bytes(10)) * 8
    nodes = [
        dict(n=1, pos=0, op=0, prio=0, t=1, cyc=0, unit=0, text=None),
        dict(n=2, pos=1, op=0, prio=0, t=2, cyc=second_cycle, unit=second_unit, text=None),
    ]
    trace = dict(unit=f"probe_g{cpu}.cpp", build="rtm", cpu=cpu,
                 ptab=[table, 4, limits.hex()], funcs={"probe": [dict(nodes=nodes, edges=[])]})
    with gzip.open(directory / f"g{cpu}.json.gz", "wt") as stream:
        json.dump(trace, stream)


def test_standalone_scheduler_audit_replays_each_captured_cpu(tmp_path):
    write_trace(tmp_path, "5", occupancy=1, second_cycle=0, second_unit=1)
    write_trace(tmp_path, "6", occupancy=3, second_cycle=3, second_unit=0)
    report = tmp_path / "report.json"
    command = [sys.executable, str(EVALUATE), str(tmp_path), "--show", "1", "--json", str(report)]

    run = subprocess.run(command, cwd=tmp_path, capture_output=True, text=True)
    assert run.returncode == 0, run.stderr
    result = json.loads(report.read_text())
    assert {key: counts["exact_windows"] for key, counts in result["profiles"].items()} == {
        "rtm/G5": 1, "rtm/G6": 1,
    }

    write_trace(tmp_path, "6", occupancy=3, second_cycle=2, second_unit=0)
    assert subprocess.run(command, cwd=tmp_path, capture_output=True).returncode == 1
    result = json.loads(report.read_text())
    assert result["totals"]["matching_cycles"] == 3
    difference, = result["differences"]
    assert difference["unit"] == "probe_g6.cpp"
    assert difference["observed"][-1] == [1, 2, 0]
    assert difference["predicted"][-1] == [1, 3, 0]
