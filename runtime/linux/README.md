# The game on Linux without Wine

Single-player and network games work, with sound, music and films. Missing: talking to other players in a network game
(the backslash key), because its codec is in the game's `soundx.dll`.

```sh
sudo apt install clang lld llvm cmake ninja-build git curl zip unzip pkg-config python3-venv \
    autoconf autoconf-archive automake libtool autopoint gettext bison flex gperf xsltproc
cmake -B build-linux -G Ninja -DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF
cmake --build build-linux
```

The first build takes several minutes. It gets these, in fixed versions:

- vcpkg, or uses the one in `VCPKG_ROOT`. It builds FreeType, mpg123 (LGPL), SDL3 and what SDL3 needs
  (`../sdl/vcpkg.json`). After a change there, configure with `--fresh`.
- the [WASI SDK](https://github.com/WebAssembly/wasi-sdk), clang with a C and C++ library for WebAssembly (190 MB).
- the headers of [Wine](https://www.winehq.org) (LGPL), from Ubuntu's package.
- [Wasmtime](https://wasmtime.dev) (Apache 2.0 with the LLVM exception), which runs WebAssembly.

To run, the game needs the libraries of the desktop, which SDL3 loads: X11 or Wayland, OpenGL, and PulseAudio (also for
PipeWire) or ALSA. Every desktop has them.

Start `build-linux/opensmacx` in the folder of the game. It fills the screen; `OPENSMACX_WINDOW=1024x768` in front of
the command plays in a window of that size.

Network games use TCP/IP and Microsoft's DirectPlay 4 protocol, so Windows versions of the game can join. To join a game
outside the local network, enter the address of its host; an empty address searches the local network. Every player
connects to every other one, so each must be reachable on TCP ports 2300 to 2400, and the host on UDP port 47624 too.

The result is a 64-bit program for x86-64 with the game inside as WebAssembly: [how it works](../README.md).

- Only the declarations of Windows come from Wine (LGPL); no code of Wine is used.
- `../sdl/directplay.cpp` follows Microsoft's description of the protocol, [MC-DPL4CS], and `../sdl/network.cpp` carries
  its messages.
- `../sdl/soundx.cpp` takes the place of the game's `soundx.dll`. `../sdl/score.cpp` plays the music (`.amb`): MIDI
  tracks and the samples for them, which the game starts and stops in groups. In Wine, `soundx.dll` repeats the end of
  some long samples forever, and later notes are lost; here they end and the later notes sound.
