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
- Without a game folder only the [builds for today's systems](#building-for-todays-systems) work. The one for Windows then has no
  icon.

### Options

| Option | Meaning |
|---|---|
| `OPENSMACX_GAME_DIR` | folder of the original game |
| `OPENSMACX_HISTORICAL_RECONSTRUCTION` | `ON` (default): rebuild the original. `OFF`: [build for a system of today](#building-for-todays-systems) |
| `OPENSMACX_PLATFORM` | with `OFF`: `linux`, `windows` or `macos`; the default is the system you build on |
| `OPENSMACX_ACCEPT_MICROSOFT_LICENSE` | allows the one-time download of the compilers |

The build fails when the result differs from the original. After a change to the source the program is there all the same.
Set the environment variable `OPENSMACX_TOOLCHAIN` to keep the compilers in another folder.

### Building for today's systems

With `OPENSMACX_HISTORICAL_RECONSTRUCTION=OFF` clang builds the same source as a program for Linux, Windows or macOS,
with SDL3 in place of DirectX. It is a 64-bit program with [the game as WebAssembly](runtime/README.md) inside. It needs
none of the original compilers and compares nothing. `OPENSMACX_PLATFORM` names the system when it is not the one you
build on. `-DCMAKE_BUILD_TYPE=Debug` gives an unoptimized program for debugging.

```sh
cmake -B build-linux -G Ninja -DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF
cmake --build build-linux
```

What to install and how to play: [Linux](runtime/linux/README.md), [Windows](runtime/windows/README.md),
[macOS](runtime/macos/README.md). They use the original's assembly files too: `cmake/assembly/translate.py` turns each
instruction into a line of C++ while the game is built. The short blocks of inline assembly come from the `portable/`
folders, which say the same in C++. With `-DOPENSMACX_PORTABLE=ON` the whole files come from there as well.

## The source

| Folder | Content | Original compiler |
|---|---|---|
| `game/` | the game | Visual C++ 6.0 |
| `libs/jackal/` | Jackal, Firaxis' windows, graphics, sound and network library | Visual C++ 6.0 SP3 |
| `libs/zlib/` | zlib 1.0.2 | Visual C++ 6.0 SP3 |
| `libs/caviar/` | Caviar, the voxel renderer | Visual C++ 5.0 SP3, assembler |
| `libs/uv/` | the movie decoder | Visual C++ 6.0, assembler |
| `runtime/` | what [today's systems](runtime/README.md) need in place of the Windows of 1999: [Linux](runtime/linux/README.md), [Windows with SDL3](runtime/windows/README.md) | |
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
