from pathlib import Path
import subprocess
import sys


from match_recovery.cli import parser


def test_public_cli_exposes_its_commands():
    help_text = parser().format_help()
    assert "inventory" in help_text and "placement" in help_text


def test_base_api_and_cli_run_without_site_packages(tmp_path):
    """Isolation tests dependencies, not the spelling of comments or modules."""
    import match_recovery
    package_root = Path(match_recovery.__file__).resolve().parent.parent
    script = '''import sys
sys.path.insert(0, sys.argv[1])
from pathlib import Path
from match_recovery.source import read_text
from match_recovery.cli import main
text = "// ORIGINAL: 0x00401000 ?f@@YAXXZ 0x00401000-0x00401001\\nvoid f() {}\\n"
records = read_text(text, Path("unit.cc"))
assert len(records) == 1 and records[0].address == 0x401000
raise SystemExit(main(["inventory", "--root", sys.argv[2]]))
'''
    result = subprocess.run([sys.executable, "-I", "-S", "-c", script, str(package_root), str(tmp_path)],
                            cwd=tmp_path, capture_output=True, text=True, timeout=30)
    # An unconfigured root is refused by the command itself, not by an import.
    assert result.returncode == 3 and "project.json" in result.stderr, result.stderr
