# The game as a 32-bit Linux program, without Wine: README.md.
#
#   cmake -S runtime/linux -B build-linux -G Ninja
#
# It compiles the source of the game unchanged. In place of Windows it gets
# ../sdl/ and the files here. The declarations are Wine's (package
# libwine-dev); no code of Wine is used.
cmake_minimum_required(VERSION 3.24)
set(CMAKE_C_COMPILER clang CACHE STRING "")
set(CMAKE_CXX_COMPILER clang++ CACHE STRING "")
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "")
endif()
set(CMAKE_C_FLAGS_INIT -m32)
set(CMAKE_CXX_FLAGS_INIT -m32)
set(VCPKG_TARGET_TRIPLET x86-linux-opensmacx)
include(../sdl/SetupVcpkg.cmake)
project(OpenSMACXLinux LANGUAGES CXX C)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(WINE_HEADERS /usr/include/wine/wine/windows CACHE PATH "The folder with Wine's windows.h")
if(NOT EXISTS "${WINE_HEADERS}/windows.h")
    message(FATAL_ERROR "No windows.h in ${WINE_HEADERS}: install libwine-dev or set WINE_HEADERS.")
endif()
# Two of Wine's headers expect GCC or Microsoft's compiler. winnt.h stops with an
# error about a function that nothing here calls. windef.h makes the calling
# conventions empty, but clang has them.
file(READ "${WINE_HEADERS}/winnt.h" text)
string(REGEX REPLACE "# *error You must define NtCurrentTeb[^\n]*" "struct _TEB *NtCurrentTeb(void);" text "${text}")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/include/winnt.h" CONTENT "@text@" @ONLY)
file(READ "${WINE_HEADERS}/windef.h" text)
string(REPLACE "#if !defined(_MSC_VER) && !defined(__MINGW32__)\n\n#undef __stdcall" "#if 0\n\n#undef __stdcall"
    text "${text}")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/include/windef.h" CONTENT "@text@" @ONLY)

find_package(SDL3 CONFIG REQUIRED)
find_package(freetype CONFIG REQUIRED)
find_package(mpg123 CONFIG REQUIRED)

add_library(platform INTERFACE)
target_compile_options(platform INTERFACE -fno-pic)
target_include_directories(platform INTERFACE "${CMAKE_CURRENT_BINARY_DIR}/include")
target_include_directories(platform SYSTEM INTERFACE "${WINE_HEADERS}")
target_link_libraries(platform INTERFACE SDL3::SDL3 freetype MPG123::libmpg123 m)

set(ASSEMBLY_FORMAT elf)
include(../sdl/game.cmake)
target_include_directories(game PRIVATE include)
target_compile_options(game PRIVATE "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/include/c_library.h"
    # The assembly returns small structures in registers, as VC6 does. The C++ library does not, and ../sdl/ uses it.
    -freg-struct-return)

file(GLOB system CONFIGURE_DEPENDS *.cpp)
add_library(system OBJECT ${system})
target_link_libraries(system PRIVATE platform)
target_include_directories(system PRIVATE ../sdl)
target_compile_definitions(system PRIVATE NOMINMAX)
target_compile_options(system PRIVATE -frtti -Wall)

add_executable(opensmacx $<TARGET_OBJECTS:system> ${GAME_OBJECTS})
target_link_options(opensmacx PRIVATE -no-pie -fuse-ld=lld -Wl,-z,notext
    # The system then needs no 32-bit C++ library.
    -static-libstdc++ -static-libgcc
    # File names: files.cpp
    -Wl,--wrap=fopen,--wrap=open,--wrap=remove,--wrap=rename)
target_link_libraries(opensmacx PRIVATE platform)
