"""s2x.py: shim for `step2.py solve --target` (gt r105; folded into step2 by em r105, 2026-12-09).

    S2X_TGT=35:mem uv run python s2x.py solve TRACE_DIR CORPUS_DIR 0xADDR S2.pkl [options]
is
    uv run python step2.py solve TRACE_DIR CORPUS_DIR 0xADDR S2.pkl --target 35:mem [options]
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import step2  # noqa: E402


def main():
    spec = os.environ.get('S2X_TGT', '')
    if not spec:
        sys.exit('s2x: set S2X_TGT="INDEX:REG|mem,..." (or use step2.py solve --target)')
    sys.argv = ['step2.py'] + sys.argv[1:] + ['--target', spec]
    step2.main()


if __name__ == '__main__':
    main()
