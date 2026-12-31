# The game on a Mac with SDL3

The same 64-bit program as [on Linux](../linux/README.md), with the same `game.wasm` inside:
[how it works](../README.md). It is for Macs with Apple Silicon and macOS 12 or later.

It is built on a Mac, because SDL3 needs Apple's SDK:

```sh
xcode-select --install
brew install cmake ninja pkgconf python
cmake -B build-macos -G Ninja -DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF
cmake --build build-macos
```

The first build takes several minutes and downloads the same things as the one for Linux.

Put `build-macos/opensmacx` into the folder of the game, beside `terranx.exe`. The program is not signed by a developer
that Apple knows. When the Mac has marked a copy as downloaded, it refuses to start it, until

```sh
xattr -d com.apple.quarantine opensmacx
```

Start `./opensmacx` in the Terminal or with a double click, which opens a Terminal window too. It fills the screen;
`OPENSMACX_WINDOW=1024x768` in front of the command plays in a window of that size.

It was not played on a Mac yet.

`files.h` and `sockets.h` are what differs from Linux.
