# The game on Linux without Wine

Single-player and network games work, with sound, music and films. Missing: talking to other players in a network game
(the backslash key), because its codec is in the game's `soundx.dll`.

```sh
sudo apt install clang lld llvm cmake ninja-build gcc-multilib g++-multilib libsdl3-dev:i386 \
    libfreetype-dev:i386 libmpg123-dev:i386 libwine-dev
cmake -S runtime/linux -B build-linux -G Ninja
cmake --build build-linux
```

Configure the normal build once before: it installs UASM (with `clang-cl.cmake`) and generates the lookup tables.

Start `build-linux/opensmacx` in the folder of the game. It fills the screen; `OPENSMACX_WINDOW=1024x768` in front of
the command plays in a window of that size.

Network games use TCP/IP and Microsoft's DirectPlay 4 protocol, so Windows versions of the game can join. To join a game
outside the local network, enter the address of its host; an empty address searches the local network. Every player
connects to every other one, so each must be reachable on TCP ports 2300 to 2400, and the host on UDP port 47624 too.

The result is a 32-bit program, because the source keeps pointers in 32-bit numbers and draws with 32-bit assembly. The
source of the game is compiled unchanged.

- `win32/` does with SDL3, FreeType and mpg123 what the game asks of Windows. Only the declarations come from
  Wine (LGPL, `libwine-dev`); no code of Wine is used.
- `win32/directplay.cpp` follows Microsoft's description of the protocol, [MC-DPL4CS], and `win32/network.cpp` carries
  its messages. Only the original build in Wine was tested as a Windows player, and only as a guest.
- `soundx.cpp` takes the place of the game's `soundx.dll`. `win32/score.cpp` plays the music (`.amb`): MIDI tracks and
  the samples for them, which the game starts and stops in groups. In Wine, `soundx.dll` repeats the end of some long
  samples forever, and later notes are lost; here they end and the later notes sound.
- `assemble.py` translates the names in the assembly files, which are those of VC6.
- `include/` has what VC6's C library declares and Linux's does not.
