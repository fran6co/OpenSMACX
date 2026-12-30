# The game on Linux without Wine

Single-player and network games work, with sound, music and films. Missing: talking to other players in a network game
(the backslash key), because its codec is in the game's `soundx.dll`.

```sh
sudo apt install clang lld llvm cmake ninja-build gcc-multilib g++-multilib libwine-dev git curl zip unzip \
    pkg-config python3-venv autoconf autoconf-archive automake libtool autopoint gettext bison flex gperf xsltproc
cmake -B build-linux -G Ninja -DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF
cmake --build build-linux
```

The first configuration takes several minutes. It builds the assembler [UASM](https://github.com/Terraspace/UASM), and
it gets vcpkg, or uses the one in `VCPKG_ROOT`, which then builds FreeType, mpg123 (LGPL), SDL3 and what SDL3 needs, in
the versions that `../sdl/vcpkg.json` fixes. After a change there, configure with `--fresh`.

To run, the game needs the 32-bit libraries of the desktop, which SDL3 loads: X11 or Wayland, OpenGL, and PulseAudio
(also for PipeWire) or ALSA. On Ubuntu:

```sh
sudo apt install libx11-6:i386 libxext6:i386 libxcursor1:i386 libxi6:i386 libxfixes3:i386 libxrandr2:i386 \
    libwayland-client0:i386 libwayland-cursor0:i386 libwayland-egl1:i386 libxkbcommon0:i386 \
    libgl1:i386 libegl1:i386 libpulse0:i386 libasound2t64:i386 libdbus-1-3:i386
```

Start `build-linux/opensmacx` in the folder of the game. It fills the screen; `OPENSMACX_WINDOW=1024x768` in front of
the command plays in a window of that size.

Network games use TCP/IP and Microsoft's DirectPlay 4 protocol, so Windows versions of the game can join. To join a game
outside the local network, enter the address of its host; an empty address searches the local network. Every player
connects to every other one, so each must be reachable on TCP ports 2300 to 2400, and the host on UDP port 47624 too.

The result is a 32-bit program, because the source keeps pointers in 32-bit numbers and draws and decodes films with
32-bit assembly; the voxel renderer is in C++ already. The source of the game is compiled unchanged.

- `../sdl/` does with SDL3, FreeType and mpg123 what the game asks of Windows. The [version for
  Windows](../windows/README.md) uses it too. The files here do the rest: file names, threads, the C library. Only the
  declarations come from Wine (LGPL, `libwine-dev`); no code of Wine is used.
- `../sdl/directplay.cpp` follows Microsoft's description of the protocol, [MC-DPL4CS], and `../sdl/network.cpp` carries
  its messages. Of the Windows versions, the original build was tested as a guest and the one with SDL3 as a host, both
  in Wine.
- `../sdl/soundx.cpp` takes the place of the game's `soundx.dll`. `../sdl/score.cpp` plays the music (`.amb`): MIDI
  tracks and the samples for them, which the game starts and stops in groups. In Wine, `soundx.dll` repeats the end of
  some long samples forever, and later notes are lost; here they end and the later notes sound.
- `../sdl/assemble.py` translates the names in the assembly files, which are those of VC6.
- `include/` has what VC6's C library declares and Linux's does not.
