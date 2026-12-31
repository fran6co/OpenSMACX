# The game as a 64-bit Linux program, without Wine: README.md.
#
#   cmake -B build-linux -G Ninja -DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF
set(WASMTIME_LIBRARY x86_64-linux-c-api.tar.xz)
set(WASMTIME_HASH a700878350b2bd6ac51396504acb7c5ef89817dd8e72f9e8a7be5888396c65e2)
set(WASMTIME_TARGET x86_64-unknown-linux-gnu)
add_subdirectory(../native native)
target_link_libraries(opensmacx PRIVATE ${CMAKE_DL_LIBS} pthread m)
target_link_options(opensmacx PRIVATE -fuse-ld=lld -static-libstdc++ -static-libgcc)
