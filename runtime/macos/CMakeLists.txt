# The game as a program for Macs with Apple Silicon: README.md.
#
#   cmake -B build-macos -G Ninja -DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF
set(WASMTIME_LIBRARY aarch64-macos-c-api.tar.xz)
set(WASMTIME_HASH 225fea0c00601820a3e6a61a6cc1ad7556c48c4aaab18058901470aaf2524fbf)
set(WASMTIME_TARGET aarch64-apple-darwin)
add_subdirectory(../native native)
