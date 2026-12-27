# match-recovery

Reads the `ORIGINAL:` annotations of the recovered source ([format](../../docs/DECOMP_MAP.md)) and the files of VC6:
objects, libraries, debug information, linker maps and the executable.

| Command | Use |
|---|---|
| `recover placement [--map build/OpenSMACX.map]` | fails unless the linker put every annotated function at its original address |
| `recover check-claims` | fails if an annotated original function was lost since the baseline revision in `recovery/project.json` |
| `recover inventory` | lists the annotations |
| `recover inspect <address or symbol> [--image <original>] [--callers]` | a function's source, original code and calls |
| `recover apply-image-patches` | build step: writes the changes made to the original after it was linked |
| `recover debug-sidecar` | build step: symbols and source lines for gdb |

`placement`, `check-claims` and `inspect` exit with 0 for a pass; 3 means that something could not be checked.
`placement` and `check-claims` exit with 1 for a failure. `--summary` shortens the first two.

`debug-sidecar` writes what VC6's debug information says. It is a help for debugging, not evidence about the original.

Only `inspect --image` needs a dependency, Capstone (the `x86` extra). Tests: `uv run pytest packages/match-recovery/tests`.
