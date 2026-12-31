# The compiler for WebAssembly. The main CMakeLists.txt includes this before project().
set(VCPKG_TARGET_TRIPLET wasm32-opensmacx)
set(VCPKG_CHAINLOAD_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/toolchain.cmake")
include(runtime/sdl/SetupVcpkg.cmake)
