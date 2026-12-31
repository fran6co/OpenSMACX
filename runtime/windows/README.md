# The game on Windows with SDL3

The same 64-bit program as [on Linux](../linux/README.md), with the same `game.wasm` inside:
[how it works](../README.md). It needs no files of Microsoft's compilers. It is built on Linux:

```sh
sudo apt install clang lld llvm cmake ninja-build g++-mingw-w64-x86-64-posix libwine-dev git make gcc \
    python3-venv curl zip unzip pkg-config
cmake -B build-windows -G Ninja -DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF -DOPENSMACX_PLATFORM=windows
cmake --build build-windows
```

The first build takes several minutes and downloads the same things as the one for Linux. The program gets its icon
from the game, whose folder is `OPENSMACX_GAME_DIR`; without that it has none.

Copy `build-windows/opensmacx.exe` into the folder of the game and start it there; it needs no DLL besides those of
Windows. It fills the screen; with the environment variable `OPENSMACX_WINDOW=1024x768` it plays in a window of that
size. `opensmacx.pdb` has the debug information for Visual Studio and WinDbg. It does not cover the game itself,
which is WebAssembly.

So far it was tested in Wine only.

`files.h` and `sockets.h` are what differs from Linux.
