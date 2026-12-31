# The compiler for game.wasm: the WASI SDK, clang with a C and C++ library for WebAssembly that has threads. vcpkg uses
# this file too.
include("${CMAKE_CURRENT_LIST_DIR}/../Download.cmake")
opensmacx_download(WASI_SDK_PREFIX wasi-sdk-35
    https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-35/wasi-sdk-35.0-x86_64-linux.tar.gz
    92848e3c1e3ba924d88489232ab916af7e7ff143ae9dd5f0e437ee0ba4e88d72)
set(CMAKE_SYSTEM_NAME WASI)
set(CMAKE_SYSTEM_PROCESSOR wasm32)
set(CMAKE_AR "${WASI_SDK_PREFIX}/bin/llvm-ar")
set(CMAKE_RANLIB "${WASI_SDK_PREFIX}/bin/llvm-ranlib")
foreach(language C CXX)
    set(CMAKE_${language}_COMPILER_TARGET wasm32-wasip1-threads)
    # Threads, and setjmp with the instructions of the standard
    set(CMAKE_${language}_FLAGS_INIT
        "-pthread -mllvm -wasm-enable-sjlj -mllvm -wasm-use-legacy-eh=false ${VCPKG_${language}_FLAGS}")
endforeach()
set(CMAKE_C_COMPILER "${WASI_SDK_PREFIX}/bin/clang")
set(CMAKE_CXX_COMPILER "${WASI_SDK_PREFIX}/bin/clang++")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-Wl,--import-memory,--export-memory")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
