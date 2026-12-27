"""Let these tests use the synthetic binaries of the package's tests."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "packages/match-recovery/tests"))
