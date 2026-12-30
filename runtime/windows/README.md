# The game on Windows with SDL3

The same game as [on Linux](../linux/README.md), with the same code in place of DirectDraw, DirectSound, DirectPlay and
the drawing functions of Windows. It needs no files of Microsoft's compilers. It is built on Linux:

```sh
sudo apt install clang lld llvm cmake ninja-build g++-mingw-w64-i686-posix git make gcc \
    python3-venv curl zip unzip pkg-config
cmake -B build-windows -G Ninja -DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF -DOPENSMACX_PLATFORM=windows
cmake --build build-windows
```

The first configuration takes several minutes. It builds the assembler [UASM](https://github.com/Terraspace/UASM), and
it gets vcpkg, or uses the one in `VCPKG_ROOT`, which then builds FreeType, mpg123 (LGPL) and SDL3 in the versions that
`../sdl/vcpkg.json` fixes. After a change there, configure with `--fresh`. The program gets its icon from the game,
whose folder is `OPENSMACX_GAME_DIR`; without that it has none.

Copy `build-windows/opensmacx.exe` into the folder of the game and start it there; it needs no DLL besides those of
Windows. It fills the screen; with the environment variable `OPENSMACX_WINDOW=1024x768` it plays in a window of that
size. `opensmacx.pdb` has the debug information for Visual Studio and WinDbg.

So far it was tested in Wine only: a film, a new game, saving and loading, and a network game with the Linux version.

- `../sdl/` is what this version shares with the one for Linux.
- `files.cpp` and `sockets.h` are what differs. Files, threads and the registry are those of Windows.
- The functions of Windows that `../sdl/` replaces get another name (`CMakeLists.txt`), because SDL3 and the C++ library
  are in the program too and need the real ones.
