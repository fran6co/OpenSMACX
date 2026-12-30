#!/usr/bin/env python3
"""UASM with the command line that CMake writes for MASM.

UASM refuses lines over 1024 characters, as ML does over 512. Only comments with annotations are that long, so it gets
ML's copy of the source, in which they are shortened.
"""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

from wine import assembler_source_copy


def main(arguments: list) -> int:
    words, iterator, source, output = [], iter(arguments), None, None
    for word in iterator:
        if word in ("-Fo", "/Fo"):
            output = Path(next(iterator)).resolve()
        elif word.lower().endswith(".asm") and Path(word).is_file():
            source = Path(word).resolve()
        else:
            words.append(word)
    if source is None or output is None:
        print("uasm.py needs one .asm source and -Fo <object>", file=sys.stderr)
        return 3
    output.parent.mkdir(parents=True, exist_ok=True)
    # UASM writes its .err file to the current folder, so it runs in the temporary one.
    with tempfile.TemporaryDirectory(prefix="uasm-", dir=output.parent) as temporary:
        copy = assembler_source_copy(source, Path(temporary))
        finished = subprocess.run(
            [os.environ.get("OPENSMACX_UASM") or toolchain() / "uasm/uasm", "-q", *words, f"-I{source.parent}",
             f"-Fo{output}", copy],
            cwd=temporary, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if finished.returncode:
        print(finished.stdout, file=sys.stderr)
    return finished.returncode


def toolchain() -> Path:
    """The folder that Location.cmake names."""
    if folder := os.environ.get("OPENSMACX_TOOLCHAIN"):
        return Path(folder)
    return Path(os.environ.get("XDG_CACHE_HOME") or Path.home() / ".cache") / "opensmacx/toolchain"


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
