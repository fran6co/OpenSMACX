cmake_minimum_required(VERSION 3.24)

include(cmake/Python.cmake)

# On: Visual C++ 6.0 rebuilds the original byte for byte, and the result is compared with it. There is one way to do that,
# so it has no other settings. Off: clang-cl builds a program that works like the original, with any build type.
option(OPENSMACX_HISTORICAL_RECONSTRUCTION "Rebuild the original with Visual C++ 6.0 and compare the result with it" ON)
if(OPENSMACX_HISTORICAL_RECONSTRUCTION)
    if(CMAKE_BUILD_TYPE AND NOT CMAKE_BUILD_TYPE STREQUAL "Release")
        message(FATAL_ERROR "The original is a Release build. For ${CMAKE_BUILD_TYPE} use a new folder and "
                            "-DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF.")
    endif()
    include(cmake/toolchain/SetupToolchain.cmake)
    set(toolchain vc6)
    set(compiler MSVC)
else()
    set(toolchain clang-cl)
    set(compiler Clang)
endif()
set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/cmake/toolchain/${toolchain}.cmake"
    CACHE FILEPATH "Chosen by OPENSMACX_HISTORICAL_RECONSTRUCTION" FORCE)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Debug, Release or RelWithDebInfo" FORCE)
endif()

# C for zlib's K&R sources, MASM for the routines the original wrote in assembly.
project(OpenSMACX VERSION 0.2.3 LANGUAGES CXX C ASM_MASM)

# When Wine cannot run the compiler, CMake goes on with commands for another one.
if(NOT CMAKE_CXX_COMPILER_ID OR NOT CMAKE_C_COMPILER_ID)
    message(FATAL_ERROR "Compiler identification failed: ${CMAKE_CXX_COMPILER} does not run. "
                        "Try it with \"${CMAKE_CXX_COMPILER} /?\" to see why.")
endif()

# A build folder keeps the compiler of its first run.
if(NOT CMAKE_CXX_COMPILER_ID STREQUAL compiler)
    message(FATAL_ERROR "This folder was set up for the other compiler. Use a new one for "
                        "OPENSMACX_HISTORICAL_RECONSTRUCTION=${OPENSMACX_HISTORICAL_RECONSTRUCTION}.")
endif()

# The recovery tools compile single files with the recipes recorded here.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# The original contains the static multithreaded CRT, in every configuration.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

include(cmake/OriginalGame.cmake)
include(cmake/CompileOptions.cmake)
include(cmake/GeneratedTables.cmake)

add_subdirectory(libs/zlib)
add_subdirectory(libs/caviar)
add_subdirectory(libs/jackal)
add_subdirectory(libs/uv)
add_subdirectory(game)
