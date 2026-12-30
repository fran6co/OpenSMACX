# Recovery tools and evidence

| Path | Content |
|---|---|
| `tools/workarounds/`, `tools/target.py`, `tools/fe.py` | the tools for the remaining work; see `tools/README.md` |
| `tools/protect_imports.py`, `terrain_data.py` | run by the build |
| `tools/unrecovered.py` | writes the filler in `libs/*/unrecovered/` |
| `MATCHING_GUIDE.md` | how VC6 turns source into code, measured |
| `COMPILER_EVIDENCE.md`, `CAVIAR_EVIDENCE.md` | which compilers, flags and linker made the original |
| `components/` | which original functions come from the C runtime, the system libraries and zlib |
| `project.json` | where the annotated source is, for `recover` |
| `rewritten-commits.map` | old commit IDs and their new ones |
| `tests/` | tests of the compiler wrapper and of `terrain_data.py` |

The `recover` command is in [`packages/match-recovery`](../packages/match-recovery/README.md).

Until 2026-12-27 `recover` could also measure and record single functions (`measure`, `diff`, `permute`,
`check-matches`, `record`) and run recovery agents. All functions match now, so that code was removed. Commit
`bb0c95272` is the last one with it. The guides still mention those commands where they say how a rule was found.

`tools/analysis/`, the experiments on VC6 and VC5 and the models of their code generators, was removed the same day.
Comments in the source and the guides cite its notes: "BACKEND 104.4" is section 104.4 of `vc6alloc/BACKEND.md`. To
read them:

```sh
git show bb0c95272:recovery/tools/analysis/vc6alloc/BACKEND.md
```

The tables in `docs/recovery/` were removed on 2026-12-27 and 2026-12-30 too, because the finished source replaces
them. Comments in the source still name them as evidence. `ghidra-functions.csv`, `ida9-functions.csv`,
`derived-prototypes.csv` and `agent-structure-observations.csv` are in commit `bb0c95272`, the others in `540dc259b`:

```sh
git show bb0c95272:docs/recovery/ghidra-functions.csv
git show 540dc259b:docs/recovery/member-accesses.csv
```
