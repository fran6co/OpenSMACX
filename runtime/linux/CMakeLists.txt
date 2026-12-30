# The game as a 32-bit Linux program, without Wine: README.md.
#
#   cmake -S runtime/linux -B build-linux -G Ninja
#
# It compiles the source of the game unchanged. In place of Windows it gets
# win32/, which does with SDL3 what the game asks of Windows. The declarations
# are Wine's (package libwine-dev); no code of Wine is used.
cmake_minimum_required(VERSION 3.24)
set(CMAKE_C_COMPILER clang CACHE STRING "")
set(CMAKE_CXX_COMPILER clang++ CACHE STRING "")
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "")
endif()
project(OpenSMACXLinux LANGUAGES CXX C)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(WINE_HEADERS /usr/include/wine/wine/windows CACHE PATH "The folder with Wine's windows.h")
if(NOT EXISTS "${WINE_HEADERS}/windows.h")
    message(FATAL_ERROR "No windows.h in ${WINE_HEADERS}: install libwine-dev or set WINE_HEADERS.")
endif()
set(TABLES "${ROOT}/build/recovery/preparation/terrain-data")
if(NOT EXISTS "${TABLES}")
    message(FATAL_ERROR "Configure the normal build once: it generates the lookup tables in ${TABLES}.")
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

find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(OBJCOPY NAMES llvm-objcopy REQUIRED)
find_path(FREETYPE_HEADERS ft2build.h PATHS /usr/include/freetype2 REQUIRED)
find_library(FREETYPE NAMES freetype libfreetype.so.6 PATHS /usr/lib/i386-linux-gnu NO_DEFAULT_PATH REQUIRED)
find_path(MPG123_HEADERS mpg123.h PATHS /usr/include/i386-linux-gnu REQUIRED)
find_library(MPG123 NAMES mpg123 libmpg123.so.0 PATHS /usr/lib/i386-linux-gnu NO_DEFAULT_PATH REQUIRED)
find_library(SDL3 NAMES SDL3 PATHS /usr/lib/i386-linux-gnu NO_DEFAULT_PATH REQUIRED)

file(GLOB sources CONFIGURE_DEPENDS "${ROOT}/game/*.cpp" "${ROOT}/libs/jackal/*.cpp" "${ROOT}/libs/uv/*.cpp"
    "${ROOT}/libs/caviar/*.cpp" "${ROOT}/libs/caviar/*.c" "${ROOT}/libs/zlib/*.c")
file(GLOB assembly CONFIGURE_DEPENDS "${ROOT}/libs/uv/*.asm" "${ROOT}/libs/caviar/*.asm")
list(FILTER sources EXCLUDE REGEX "/interface_assets\\.cpp$")

foreach(source IN LISTS assembly)
    get_filename_component(name "${source}" NAME)
    get_filename_component(folder "${source}" DIRECTORY)
    file(GLOB includes CONFIGURE_DEPENDS "${folder}/*.inc")
    set(object "${CMAKE_CURRENT_BINARY_DIR}/asm/${name}.o")
    add_custom_command(OUTPUT "${object}"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/assemble.py" "${OBJCOPY}" "${source}" "${object}"
                "-I${ROOT}/libs" "-I${ROOT}/libs/jackal" "-I${folder}" "-I${TABLES}"
        DEPENDS "${source}" ${includes} "${CMAKE_CURRENT_SOURCE_DIR}/assemble.py"
        VERBATIM)
    list(APPEND assembled "${object}")
endforeach()

add_compile_options(-m32 -march=pentium4 -fdeclspec -fno-pic
    -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-sized-deallocation)

add_library(game OBJECT ${sources} service_list.cpp)
# -iquote: jackal has a strings.h, which must not stand in for the system's.
foreach(folder cmake/vc6-include game libs libs/jackal libs/uv libs/caviar libs/zlib)
    target_compile_options(game PRIVATE "-iquote${ROOT}/${folder}")
endforeach()
target_include_directories(game PRIVATE include "${CMAKE_CURRENT_BINARY_DIR}/include")
# The assembly returns small structures in registers, as VC6 does. The C++ library does not, and win32/ uses it.
target_compile_options(game PRIVATE -freg-struct-return)
target_compile_options(game PRIVATE "-iquote${TABLES}" -isystem "${WINE_HEADERS}"
    "SHELL:$<$<COMPILE_LANGUAGE:CXX>:-include cstring>"
    -include "${CMAKE_CURRENT_SOURCE_DIR}/include/prelude.h"
    -fms-extensions -fasm-blocks -Wno-c++11-narrowing -w
    # clang then reads the source as VC6 did. The C library's headers must not
    # expect GCC's inline functions from it.
    "$<$<COMPILE_LANGUAGE:CXX>:-std=gnu++11;-fms-compatibility;-fms-compatibility-version=19.20;-U__OPTIMIZE__>"
    # As in cmake/toolchain/clang-cl.cmake: what VC6 does without being asked.
    -fwrapv -fno-strict-aliasing -fno-delete-null-pointer-checks -ftrivial-auto-var-init=zero
    "SHELL:-Xclang -fno-strict-return")
target_compile_definitions(game PRIVATE $<$<COMPILE_LANGUAGE:C>:STDC>)  # zlib asks for it
# For the reasons see game/CMakeLists.txt.
set_property(SOURCE "${ROOT}/game/sound.cpp" PROPERTY COMPILE_OPTIONS -ftrivial-auto-var-init=pattern)
set_property(SOURCE "${ROOT}/game/game.cpp" PROPERTY COMPILE_DEFINITIONS fwrite=fwrite_workaround)

file(GLOB win32 CONFIGURE_DEPENDS win32/*.cpp)
add_library(win32 OBJECT ${win32})
target_include_directories(win32 PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/include")
target_compile_options(win32 PRIVATE -frtti -Wall)
target_include_directories(win32 SYSTEM PRIVATE "${WINE_HEADERS}" "${FREETYPE_HEADERS}" "${MPG123_HEADERS}")

# Uses the headers of the game, but is written in today's C++.
add_library(soundx OBJECT soundx.cpp)
target_compile_options(soundx PRIVATE -Wall -Wno-overloaded-virtual -Wno-unused-value
    "-iquote${ROOT}/game" "-iquote${ROOT}/libs/jackal")
target_include_directories(soundx PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/include")
target_include_directories(soundx SYSTEM PRIVATE "${WINE_HEADERS}")

# The game's global objects still use win32/ while the program ends. What comes first here is destroyed last.
add_executable(opensmacx $<TARGET_OBJECTS:win32> $<TARGET_OBJECTS:soundx> $<TARGET_OBJECTS:game> ${assembled})
target_link_options(opensmacx PRIVATE -m32 -no-pie -fuse-ld=lld -Wl,-z,notext
    # File names: win32/files.cpp
    -Wl,--wrap=fopen,--wrap=open,--wrap=remove,--wrap=rename)
target_link_libraries(opensmacx PRIVATE "${SDL3}" "${FREETYPE}" "${MPG123}" m)
