# game.wasm: the game, its libraries, ../sdl/, FreeType, mpg123 and the C and C++ library, for a 32-bit processor that
# does not exist. ../native/ is the program that runs it, and its build starts this one (../README.md).
#
# It compiles the source of the game unchanged. The declarations of Windows are Wine's (package libwine-dev); no code of
# Wine is used.
set(WINE_HEADERS /usr/include/wine/wine/windows CACHE PATH "The folder with Wine's windows.h")
if(NOT EXISTS "${WINE_HEADERS}/windows.h")
    message(FATAL_ERROR "No windows.h in ${WINE_HEADERS}: install libwine-dev or set WINE_HEADERS.")
endif()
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

include(../sdl/game.cmake)
target_include_directories(game_options INTERFACE include)
target_compile_options(game_options INTERFACE "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/include/c_library.h")
# The destructor of ProdPicker is inline in basewin.cpp, but prodpicker.cpp uses it too. Together they are one file.
set_target_properties(game PROPERTIES UNITY_BUILD ON UNITY_BUILD_MODE GROUP)
set_property(SOURCE "${ROOT}/game/basewin.cpp" "${ROOT}/game/prodpicker.cpp" PROPERTY UNITY_GROUP prodpicker)

file(GLOB system CONFIGURE_DEPENDS *.cpp)
add_library(system OBJECT ${system})
target_link_libraries(system PRIVATE platform)
target_include_directories(system PRIVATE include)
target_compile_options(system PRIVATE "-iquote${CMAKE_CURRENT_SOURCE_DIR}/../sdl" -frtti -Wall)
target_compile_definitions(system PRIVATE NOMINMAX)

add_executable(game.wasm $<TARGET_OBJECTS:system> ${GAME_OBJECTS})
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
