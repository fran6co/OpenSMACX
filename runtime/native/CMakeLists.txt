# The program that runs game.wasm, for every system. The system's CMakeLists.txt includes this directory. Before that it
# names Wasmtime's C library for it (WASMTIME_LIBRARY, WASMTIME_HASH) and its own name in Wasmtime's words
# (WASMTIME_TARGET). Afterwards it adds to `opensmacx` what only this system needs.
include(ExternalProject)
include(../Download.cmake)
set(version 52.0.1)
set(url "https://github.com/bytecodealliance/wasmtime/releases/download/v${version}/wasmtime-v${version}")
opensmacx_download(library "wasmtime-${version}-${OPENSMACX_PLATFORM}" "${url}-${WASMTIME_LIBRARY}" ${WASMTIME_HASH})
# The same as a program for the system that builds the game
if(CMAKE_HOST_APPLE)
    set(program aarch64-macos.tar.xz)
    set(program_hash 3b4db97627b6f58737f9fda994a861a49a38044382eaf357625233361fa57ef3)
else()
    set(program x86_64-linux.tar.xz)
    set(program_hash d9ba28a44c5eef07c6ca9290264433087895a601aef48ba7ea37d92922fdca9b)
endif()
opensmacx_download(translator "wasmtime-${version}-program" "${url}-${program}" ${program_hash})

find_package(SDL3 CONFIG REQUIRED)
get_target_property(sdl_headers SDL3::Headers INTERFACE_INCLUDE_DIRECTORIES)
list(GET sdl_headers 0 sdl_headers)

# The game itself, with another compiler
ExternalProject_Add(game
    SOURCE_DIR "${PROJECT_SOURCE_DIR}"
    BINARY_DIR "${PROJECT_BINARY_DIR}/wasm"
    CMAKE_ARGS -DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF -DOPENSMACX_PLATFORM=wasm
        -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE} -DOPENSMACX_PORTABLE=${OPENSMACX_PORTABLE}
        -DSDL_HEADERS=${sdl_headers}
    BUILD_ALWAYS ON
    BUILD_BYPRODUCTS "${PROJECT_BINARY_DIR}/wasm/game.wasm"
    INSTALL_COMMAND ""
    USES_TERMINAL_CONFIGURE ON
    USES_TERMINAL_BUILD ON)

# Translating takes half a second, so it happens here and not at every start. main.cpp turns the same features on.
set(code "${CMAKE_CURRENT_BINARY_DIR}/game.code")
add_custom_command(OUTPUT "${code}"
    COMMAND "${translator}/wasmtime" compile --target ${WASMTIME_TARGET} -W threads,shared-memory,exceptions
        -o "${code}" "${PROJECT_BINARY_DIR}/wasm/game.wasm"
    DEPENDS game "${PROJECT_BINARY_DIR}/wasm/game.wasm" VERBATIM)

set_property(SOURCE code.cpp PROPERTY COMPILE_DEFINITIONS "GAME_CODE=\"${code}\"")
set_property(SOURCE code.cpp PROPERTY OBJECT_DEPENDS "${code}")
add_executable(opensmacx main.cpp sdl.cpp wasi.cpp network.cpp ../sdl/network.cpp code.cpp)
target_compile_features(opensmacx PRIVATE cxx_std_20)
target_include_directories(opensmacx PRIVATE . "../${OPENSMACX_PLATFORM}")  # files.h, sockets.h
target_include_directories(opensmacx SYSTEM PRIVATE "${library}/include")
target_compile_options(opensmacx PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Wall>)
target_link_libraries(opensmacx PRIVATE "${library}/lib/libwasmtime.a" SDL3::SDL3)
set_target_properties(opensmacx PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
