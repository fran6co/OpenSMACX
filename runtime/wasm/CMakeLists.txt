# game.wasm: the game, its libraries, ../sdl/, FreeType, mpg123 and the C and C++ library, for a 32-bit processor that
# does not exist. ../native/ is the program that runs it, and its build starts this one (../README.md).
#
# It compiles the source of the game unchanged. The declarations of Windows are Wine's; no code of Wine is used. They
# come from Ubuntu's package, because Wine's own archives lack those that its build generates.
include(../Download.cmake)
opensmacx_download(wine wine-headers-10.0
    https://launchpad.net/ubuntu/+archive/primary/+files/libwine-dev_10.0~repack-12ubuntu1_amd64.deb
    f5e401c986e55ab256249ce3fd90bd73ef2be16c6f31c8c3dd7f91d5b7af27c0)
set(WINE_HEADERS "${wine}/include/wine/wine/windows")
set(SDL_HEADERS "" CACHE PATH "The folder with SDL3/SDL.h, of the SDL that runs outside")

# Wine's winnt.h stops with an error for a processor that Windows does not run on: about the registers, and about a
# function that nothing here calls.
file(READ "${WINE_HEADERS}/winnt.h" text)
string(REGEX REPLACE "# *error You must define NtCurrentTeb[^\n]*" "struct _TEB *NtCurrentTeb(void);" text "${text}")
string(REGEX REPLACE "# *error You need to define a CONTEXT[^\n]*" "typedef struct _CONTEXT CONTEXT, *PCONTEXT;"
    text "${text}")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/include/winnt.h" CONTENT "@text@" @ONLY)

find_package(freetype CONFIG REQUIRED)
find_package(mpg123 CONFIG REQUIRED)

add_library(platform INTERFACE)
target_include_directories(platform INTERFACE "${CMAKE_CURRENT_BINARY_DIR}/include")
target_include_directories(platform SYSTEM INTERFACE "${WINE_HEADERS}" "${SDL_HEADERS}")
# The game asks for signals and for the time that it used, which this C library has only when told.
target_compile_definitions(platform INTERFACE _WASI_EMULATED_SIGNAL _WASI_EMULATED_PROCESS_CLOCKS
    _WINSOCKAPI_)  # windows.h then leaves the sockets out, which get in the way of those of the C library
target_link_libraries(platform INTERFACE freetype MPG123::libmpg123
    wasi-emulated-signal wasi-emulated-process-clocks)

set(ROOT "${PROJECT_SOURCE_DIR}")
set(SDL_FOLDER "${ROOT}/runtime/sdl")

add_compile_options(-fdeclspec -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-sized-deallocation)

# The options for the source of the game and of its libraries
add_library(game_options INTERFACE)
target_link_libraries(game_options INTERFACE platform)
# -iquote: jackal has a strings.h, which must not stand in for the system's.
foreach(folder cmake/vc6-include game libs libs/jackal libs/uv libs/caviar libs/zlib)
    target_compile_options(game_options INTERFACE "-iquote${ROOT}/${folder}")
endforeach()
target_include_directories(game_options INTERFACE "${SDL_FOLDER}/include" include)
target_compile_options(game_options INTERFACE "-iquote${OPENSMACX_TABLES_DIR}"
    "SHELL:$<$<COMPILE_LANGUAGE:CXX>:-include cstring>"
    "SHELL:-include ${SDL_FOLDER}/include/prelude.h"
    "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/include/c_library.h"
    -fms-extensions -Wno-c++11-narrowing -w
    # clang then reads the source as VC6 did. The C library's headers must not
    # expect GCC's inline functions from it.
    "$<$<COMPILE_LANGUAGE:CXX>:-std=gnu++11;-fms-compatibility;-fms-compatibility-version=19.20;-U__OPTIMIZE__>"
    # What VC6 does without being asked:
    # - signed numbers wrap, pointers of any type may name the same object, and `this` may be null;
    # - ten functions with a result can end without one, and their callers ignore it.
    # The game also reads some variables that it never set, as WinMain does with DirectDraw=0. clang may do anything
    # then, so it sets them to zero.
    -fwrapv -fno-strict-aliasing -fno-delete-null-pointer-checks -ftrivial-auto-var-init=zero
    "SHELL:-Xclang -fno-strict-return")
target_compile_definitions(game_options INTERFACE $<$<COMPILE_LANGUAGE:C>:STDC>)  # zlib asks for it

file(GLOB sources CONFIGURE_DEPENDS "${ROOT}/game/*.cpp")
# The game compiled these files of Jackal itself (game/CMakeLists.txt), so libs/jackal leaves them out.
foreach(name gamma multidebug sound sounddevice stringstruct)
    list(APPEND sources "${ROOT}/libs/jackal/${name}.cpp")
endforeach()
add_library(game OBJECT ${sources} "${SDL_FOLDER}/service_list.cpp")
# The destructor of ProdPicker is inline in basewin.cpp, but prodpicker.cpp uses it too. Together they are one file.
set_target_properties(game PROPERTIES UNITY_BUILD ON UNITY_BUILD_MODE GROUP)
set_property(SOURCE "${ROOT}/game/basewin.cpp" "${ROOT}/game/prodpicker.cpp" PROPERTY UNITY_GROUP prodpicker)
opensmacx_inline_assembly(game game)
add_subdirectory("${ROOT}/libs" libs)
foreach(target game jackal uv caviar zlib)
    target_link_libraries(${target} PRIVATE game_options)
endforeach()
# Midi::load returns a variable that it did not set. VC6 finds the filename pointer there and stops; any value but zero
# does the same.
set_property(SOURCE "${ROOT}/libs/jackal/sound.cpp" PROPERTY COMPILE_OPTIONS -ftrivial-auto-var-init=pattern)
# Sets the header of a save, which game_data leaves unset.
set_property(SOURCE "${ROOT}/game/game.cpp" PROPERTY COMPILE_DEFINITIONS fwrite=fwrite_workaround)

file(GLOB sdl CONFIGURE_DEPENDS "${SDL_FOLDER}/*.cpp")
list(FILTER sdl EXCLUDE REGEX "/(service_list|soundx|network)\\.cpp$")
add_library(sdl OBJECT ${sdl})
target_link_libraries(sdl PRIVATE platform)
target_compile_definitions(sdl PRIVATE NOMINMAX)
target_compile_options(sdl PRIVATE -frtti -Wall)

# Uses the headers of the game, but is written in today's C++.
add_library(soundx OBJECT "${SDL_FOLDER}/soundx.cpp")
target_link_libraries(soundx PRIVATE platform)
target_compile_definitions(soundx PRIVATE NOMINMAX)
target_compile_options(soundx PRIVATE -Wall -Wno-overloaded-virtual -Wno-unused-value
    "-iquote${ROOT}/game" "-iquote${ROOT}/libs/jackal")

file(GLOB system CONFIGURE_DEPENDS *.cpp)
add_library(system OBJECT ${system})
target_link_libraries(system PRIVATE platform)
target_include_directories(system PRIVATE include)
target_compile_options(system PRIVATE "-iquote${SDL_FOLDER}" -frtti -Wall)
target_compile_definitions(system PRIVATE NOMINMAX)

# The game's global objects still use the others while the program ends. What comes first here is destroyed last.
add_executable(game.wasm $<TARGET_OBJECTS:system> $<TARGET_OBJECTS:sdl> $<TARGET_OBJECTS:soundx>
    $<TARGET_OBJECTS:game>)
target_link_options(game.wasm PRIVATE
    # As much memory as the game may ever have, and a stack as large as on Linux
    -Wl,--max-memory=1073741824 -Wl,-z,stack-size=8388608
    # The other functions from outside name their module where they are declared (host.h).
    "-Wl,--allow-undefined-file=${CMAKE_CURRENT_SOURCE_DIR}/sdl_functions.txt"
    # File names: files.cpp
    -Wl,--wrap=fopen,--wrap=open,--wrap=remove,--wrap=rename)
set_property(TARGET game.wasm PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/sdl_functions.txt")
target_link_libraries(game.wasm PRIVATE jackal uv platform setjmp)
set_target_properties(game.wasm PROPERTIES SUFFIX "" RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
