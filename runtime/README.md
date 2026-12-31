# The game on today's systems

The game is a 32-bit program: its source keeps pointers in 32-bit numbers, and its files have the sizes of 32-bit
structures. Today's systems want 64-bit programs. So the source is compiled unchanged for WebAssembly, a 32-bit
processor that exists only on paper, and a 64-bit program runs the result.

```
 game.wasm, the same for every system           opensmacx, one for each system
 game/  libs/  sdl/  wasm/                      native/ and linux/, windows/ or macos/
 FreeType  mpg123  C and C++ library   <---->   SDL3  Wasmtime
```

- `sdl/` does with SDL3, FreeType and mpg123 what the game asks of Windows: windows, drawing, sound, films, DirectPlay.
- `wasm/` has the rest that the game needs inside: files, threads, what VC6's C library has and others lack. It is also
  the inner side of the bridge.
- `native/` is the program: the outer side of the bridge, the files, the network (`sdl/network.cpp`) and `main()`. The
  build translates `game.wasm` to machine code with [Wasmtime](https://wasmtime.dev), and this becomes a part of the
  program. Nothing is translated when the game starts.
- [`linux/`](linux/README.md), [`windows/`](windows/README.md) and [`macos/`](macos/README.md) have the settings and the
  few functions that depend on the system.

## The bridge

- A function that `game.wasm` lacks is an import. `native/` defines it under the same name with `BRIDGE(...)`
  (`native/bridge.h`). A new function of SDL needs a line in `wasm/sdl_functions.txt` and one in `native/sdl.cpp`;
  when it has more than numbers and data, it needs help in `wasm/sdl.cpp`.
- A pointer from inside is a position in the memory of the game. `In<T>` turns it into a real one, after checking that
  it is within the memory. A thing of SDL, such as a window, is a number inside.
- Every thread of the game is a real thread with its own instance of `game.wasm`; all use the same memory. SDL's own
  threads cannot run the game's code. Their calls wait for a thread of the game (`Calls` in `native/bridge.h`).
- The C library inside asks for files and the time with the functions of WASI, preview 1 (`native/wasi.cpp`). The game
  sees all files of the system.
