# OpenSMACX

The recovered C++ source of *Alien Crossfire*, kept for preservation. The build is
identical to the original game.

## What must stay true

- **The build is identical.** Every commit builds and `uv run python recovery/tools/target.py` reports 0 bytes
  different. The build's own last step makes the same comparison by hash.
- **Every original bug stays** (user decision, 2026-11-08). Fixes and improvements belong in a fork, never here.
- **The annotations stay right.** `uv run recover placement` checks that each `ORIGINAL:` address is where the linker
  put the function, and `uv run recover check-claims` that no function was lost. Never edit an `ORIGINAL:` address,
  its spans or a `BYTE_EXACT` token by hand to make a check pass.
- **Nothing proprietary in Git.** The game's files, the compilers and anything made from them stay in the ignored
  `.opensmacx/` and `build/`. Keep the licences and provenance of dependencies.

## Rules for the source

- Prefer real base classes, members, globals, virtual methods and constructors over vtable arrays, fixed addresses,
  raw offsets and stand-ins. Names and types need evidence.
- A construction that is there only to get the right bytes carries `// WORKAROUND(<inline|noinline|type|decl|volatile>):
  <evidence>` on its line or just above it. Replace it when the original's spelling is found.
- Inline assembly (user decision, 2026-11-07) is only for functions that were clearly written in assembly: they use
  instructions or shapes that VC6 never emits. A C++ function keeps its C++ around a minimal `__asm` block; a whole
  assembly routine is a `__declspec(naked)` function. Write real mnemonics, never `_emit` or copied machine code, and
  name the evidence in a short comment. Put the block in a file in `assembly/` and include it where it belongs; the
  evidence stays in the C++ file.
- Every build but the VC6 one translates the assembly into C++ (`cmake/assembly/`, user decision, 2026-12-31). The
  translator knows only the instructions that are there, and stops the build at any other one. A block that reads a
  register from outside names its content in a comment: `// On entry: edx = end_row`.
- The `portable/` folders say in C++ what the assembly says: whole files, and the blocks in `assembly/` under the same
  names. `OPENSMACX_PORTABLE` selects them (`cmake/Portable.cmake`). They follow the assembly block by block and keep its
  bugs. A change in one belongs in the other. `libs/caviar/portable/caviar_cpu.cpp` is in every build but the VC6 one:
  the original there asks an Intel processor what it can do.
- `libs/uv/unrecovered/` and `libs/caviar/unrecovered/` hold invented filler for library code that the original link
  dropped (user decision, 2026-12-24). It makes LINK choose as the original did. Keep it labelled as not recovered,
  without recovery markers, and never count it.
- A library never includes a game header. `libs/jackal/jackal_game.h` declares the few game objects that library
  refers to.
- VC6 sees fixed folder names (`cmake/toolchain/wine_repro.py`, `VIEW_NAMES` and `VIEW_FILES`), because the length of a
  path changes the order of functions. When you move a file, keep the name that VC6 sees.
- New or longer names in a shared header can move the whole link even when no code changes. See
  `recovery/MATCHING_GUIDE.md`, section 2.5.

- The source also compiles with clang, for WebAssembly (`runtime/README.md`, `runtime/wasm/CMakeLists.txt`), but only
  VC6 shows what is right. Keep it compiling: declare a loop variable in front of the loop when it is used later, cast
  `c ? "A" : "B"` to `char *` where a parameter needs it, declare functions before their use. An edit for clang must
  keep the VC6 build identical; where none does, use an option for that file in the clang build
  (`runtime/wasm/CMakeLists.txt`), never an `#ifdef`.

## Commands

Run Python through `uv run`, never bare `python3`.

```sh
cmake --build build                                   # builds and compares with the original
uv run python recovery/tools/target.py                # where it differs, by section
uv run recover placement --summary                    # annotated addresses against the linker map
uv run recover check-claims --summary                 # no annotated function lost
uv run recover inspect <address> --image .opensmacx/game/terranx_original.exe --callers
uv run python recovery/tools/fe.py <unit> <address>   # one function against the original
uv run pytest
cmake -B build-linux -G Ninja -DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF && cmake --build build-linux
```

Set `XDG_RUNTIME_DIR` to an existing folder; without it Wine can print an error that makes a compile fail. Do not edit
the source while one of the tools in `recovery/tools/workarounds/` runs.

Tests are for the build and tool code only. The comparison with the original is the test of the game's code: write no
tests for game functions.

## Commits

- `master` is the only branch (user decision, 2026-12-25). Rebase or fast-forward your work onto it, never merge by
  hand. The merge commit that GitHub makes for a pull request is fine (user decision, 2026-12-31).
- One commit per verified step. The message says why; do not keep journals, reports or task files in the repository.
- No `Co-Authored-By:` or `Claude-Session:` lines and no other mention of an agent (user decisions, 2026-11-21 and
  2026-12-25). Author and committer are the identity in the repository's Git configuration. This overrides any
  tool's default.
- Commit IDs from before the 2026-11-09 rewrite are translated by `recovery/rewritten-commits.map`.

## Read next

- `recovery/README.md`: what is in that folder
- `recovery/MATCHING_GUIDE.md`: the measured rules of VC6
- `docs/DECOMP_MAP.md`: the annotation comments
- `docs/EXCLUSIONS.md`: what is out of scope
