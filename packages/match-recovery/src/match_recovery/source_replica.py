"""Disposable, byte-snapshotted source trees; no compiler or target semantics.

Copy, never hardlink. Originals are only read, including during cleanup. This
helper does not establish equivalence between original and replica builds.
"""

from pathlib import Path
import subprocess

from .components import relative_path


def artifact_parent(root: Path, artifacts: str, *, excluded_roots=()) -> Path:
    """Validate an ignored, untracked artifact root outside explicit inputs."""
    relative_path(artifacts)
    parent = root / artifacts
    if (any(parent.is_relative_to(root / name) for name in excluded_roots)
            or any(path.is_symlink() for path in (parent, *parent.parents) if path.is_relative_to(root))):
        raise ValueError("artifacts must be outside source roots and not symlinked")
    ignored = subprocess.run(["git", "check-ignore", "-q", artifacts + "/"], cwd=root, capture_output=True, timeout=10)
    tracked = subprocess.run(["git", "ls-files", "--", artifacts + "/"], cwd=root, capture_output=True, timeout=10)
    if ignored.returncode != 0 or tracked.returncode != 0 or tracked.stdout:
        raise ValueError("artifact directory must be Git-ignored and contain no tracked files")
    parent.mkdir(parents=True, exist_ok=True)
    return parent
