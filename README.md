# OpenSMACX

The C++ source of *Sid Meier's Alien Crossfire* (1999), recovered from the executable. Compiled
with the original compilers, it gives the original program, byte for byte.

The original here is `terranx.exe` as Firaxis linked it, with its copy protection removed. Its
bugs are kept: this repository preserves the game. Fixes and improvements belong in a fork.

## Building

You need Linux and your own copy of the game.

```sh
cmake -B build -G Ninja -DOPENSMACX_GAME_DIR=/path/to/the/game -DOPENSMACX_ACCEPT_MICROSOFT_LICENSE=ON
cmake --build build
```

The build takes about a minute and ends by comparing the result with the original:

```
Identical to the original game: build/OpenSMACX.patched.exe
```

`cmake --build build --target run` starts it from the game's folder. If it crashes in the opening
movie, which can happen in Wine, set `DisableOpeningMovie=1` in the game's `Alpha Centauri.Ini`.

### Requirements

- CMake 3.24 or newer, Ninja, Python 3.12 or newer
- Wine that can run 32-bit programs

| | |
|---|---|
| Debian, Ubuntu | `sudo dpkg --add-architecture i386 && sudo apt update`<br>`sudo apt install cmake ninja-build python3-venv wine wine32:i386` |
| Fedora | `sudo dnf install cmake ninja-build python3 wine` |
| Arch | `sudo pacman -S cmake ninja python wine` |

### The original compilers

Only the compilers of 1998 and 1999 give the original's bytes: Microsoft Visual C++ 6.0 with and
without Service Pack 3, Visual C++ 5.0 Service Pack 3 and Macro Assembler 6.11d. The first time,
CMake downloads them from archive.org (about 700 MB), checks every file, and keeps what it needs in
`~/.cache/opensmacx/toolchain`. Later builds, in any folder, use that copy.

**Microsoft has not made these compilers free.** Whether you may use them depends on the licenses
you hold, and downloading them does not give you one. That is why the first run needs
`-DOPENSMACX_ACCEPT_MICROSOFT_LICENSE=ON`: with it you say that you may use them. This project does
not distribute them.

If you have the compilers already, `cmake/toolchain/SetupToolchain.cmake` describes the folders it
expects.

### The game's files

`OPENSMACX_GAME_DIR` is the folder with `terranx.exe`. CMake reads two things from it and changes
nothing: the icon, which has no source, and the executable to check generated tables against.

- Many installations have a modified `terranx.exe`. If an unmodified copy lies beside it under
  another name (`terranx_original.exe`, for example), CMake finds it by its hash. With only a
  modified one, the build still works and still compares the result with the original's hash.
- Without a game folder only the [build with clang](#building-with-clang) works. Its program then has no icon.

### Options

| Option | Meaning |
|---|---|
| `OPENSMACX_GAME_DIR` | folder of the original game |
| `OPENSMACX_HISTORICAL_RECONSTRUCTION` | `ON` (default): rebuild the original. `OFF`: [build with clang](#building-with-clang) |
| `OPENSMACX_ACCEPT_MICROSOFT_LICENSE` | allows the one-time download of the compilers |
| `OPENSMACX_DEBUG_SIDECAR` | also writes `OpenSMACX.sym`, for gdb |

The build fails when the result differs from the original. After a change to the source the program is there all the same.
Set the environment variable `OPENSMACX_TOOLCHAIN` to keep the compilers in another folder.

### Building with clang

With `OPENSMACX_HISTORICAL_RECONSTRUCTION=OFF` the build uses clang-cl, lld and
[UASM](https://github.com/Terraspace/UASM) in place of the original compilers, and compares nothing.
`-DCMAKE_BUILD_TYPE=Debug` gives an unoptimized program for debugging.

```sh
sudo apt install clang lld llvm cmake ninja-build python3-venv git make gcc
cmake -B build-clang -G Ninja -DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF \
      -DOPENSMACX_GAME_DIR=/path/to/the/game
cmake --build build-clang
```

`build-clang/OpenSMACX-clang.exe` is a 32-bit Windows program too, so Linux still needs Wine to run it. It is not
identical to the original, and it is experimental: new games, some turns and the unit workshop work, and it exchanges saves
with the original, but nobody has played it to the end. The first run builds UASM from source.

It still uses the headers and libraries of Visual C++ 6.0. Configure the normal build once to install them.

### Debugging

```sh
winedbg --gdb --port 12345 --no-start build/OpenSMACX.exe
gdb -ex 'file build/OpenSMACX.sym' -ex 'target remote localhost:12345'
```

## The source

| Folder | Content | Original compiler |
|---|---|---|
| `game/` | the game | Visual C++ 6.0 |
| `libs/jackal/` | Jackal, Firaxis' windows, graphics, sound and network library | Visual C++ 6.0 SP3 |
| `libs/zlib/` | zlib 1.0.2 | Visual C++ 6.0 SP3 |
| `libs/caviar/` | Caviar, the voxel renderer | Visual C++ 5.0 SP3, assembler |
| `libs/uv/` | the movie decoder | Visual C++ 6.0, assembler |
| `runtime/` | what other platforms need in place of Windows: [Linux](runtime/linux/README.md), [Windows with SDL3](runtime/windows/README.md) | |
| `cmake/` | the build: compilers, hash check, wrapper that runs the tools in Wine | |
| `recovery/`, `packages/match-recovery/` | tools and evidence for improving the source | |
| `docs/` | the source annotations, what is out of scope, and history | |

Every function has an `ORIGINAL:` comment with its address in the original.
[docs/DECOMP_MAP.md](docs/DECOMP_MAP.md) explains these comments.

`WORKAROUND(...)` comments mark places where the compiler gives the right bytes but the original
probably said it differently. `libs/caviar/unrecovered/` and
`libs/uv/unrecovered/` hold invented code in place of library code that the original program does
not contain.

## Working on the recovery

The tools need [uv](https://astral.sh/uv), a finished build and an unmodified executable at
`.opensmacx/game/terranx_original.exe`, which Git ignores.

```sh
uv sync
cmake -B build -G Ninja && cmake --build build
uv run python recovery/tools/target.py                        # where the result differs
uv run python recovery/tools/fe.py game/base.cpp 0x004E5250   # one function
uv run recover placement --summary                            # the annotated addresses
uv run pytest
```

[AGENTS.md](AGENTS.md) has the rules, [recovery/README.md](recovery/README.md) lists the tools and
[recovery/MATCHING_GUIDE.md](recovery/MATCHING_GUIDE.md) what we know about the compiler.

Never commit the game's files, the compilers, or anything made from them.

## History

OpenSMACX began as a DLL that replaced functions of the running game one at a time.
[docs/HISTORY.md](docs/HISTORY.md) has the release notes of that time. Discussion:
https://alphacentauri2.info/index.php?board=23.0
