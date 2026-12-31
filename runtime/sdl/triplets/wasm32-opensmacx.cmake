# The libraries in game.wasm
set(VCPKG_TARGET_ARCHITECTURE wasm32)
set(VCPKG_CRT_LINKAGE static)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_CMAKE_SYSTEM_NAME WASI)
set(VCPKG_CHAINLOAD_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/../../wasm/toolchain.cmake")
set(VCPKG_BUILD_TYPE release)
if(PORT STREQUAL "mpg123")
    set(VCPKG_C_FLAGS "-DNO_CATCHSIGNAL")  # WebAssembly has no signals
    set(VCPKG_CXX_FLAGS "")
endif()
