cmake_minimum_required(VERSION 3.24)

include(cmake/Python.cmake)

# Only the original compilers reproduce the original, so they are the default.
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    include(cmake/toolchain/SetupToolchain.cmake)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/cmake/toolchain/vc6.cmake"
        CACHE FILEPATH "Visual C++ 6.0 under Wine")
endif()

# Release is the configuration that matches the original executable. Debug is
# for debuggers only; use a separate build directory for it.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Release matches the original; Debug is for debugging only")
endif()

# C for zlib's K&R sources, MASM for the routines the original wrote in assembly.
project(OpenSMACX VERSION 0.2.3 LANGUAGES CXX C ASM_MASM)

# When Wine cannot run the compiler, CMake goes on with commands for another one.
if(NOT CMAKE_CXX_COMPILER_ID OR NOT CMAKE_C_COMPILER_ID)
    message(FATAL_ERROR "Compiler identification failed: ${CMAKE_CXX_COMPILER} does not run. "
                        "Try it with \"${CMAKE_CXX_COMPILER} /?\" to see why.")
endif()

# The recovery tools compile single files with the recipes recorded here.
# Debug recipes do not match the original, so they are never recorded.
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(CMAKE_EXPORT_COMPILE_COMMANDS OFF CACHE BOOL "Debug recipes are not matching recipes" FORCE)
else()
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL "Record the matching recipes" FORCE)
endif()

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "OpenSMACX is a 32-bit Windows program; build it with cmake/toolchain/vc6.cmake.")
endif()

# The original contains the static multithreaded CRT, in every configuration.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

include(cmake/OriginalGame.cmake)
include(cmake/CompileOptions.cmake)
include(cmake/GeneratedTables.cmake)
include(cmake/RecoveryInputs.cmake)

add_subdirectory(libs/zlib)
add_subdirectory(libs/caviar)
add_subdirectory(libs/jackal)
add_subdirectory(libs/uv)
add_subdirectory(game)
