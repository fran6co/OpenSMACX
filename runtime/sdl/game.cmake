# The game with SDL3 in place of Windows, for every platform. The CMakeLists.txt of the platform includes this file.
# Before that it defines
#
#   platform          an interface library with the target, the headers of the system and the libraries
#   ASSEMBLY_FORMAT   elf or coff
#
# Afterwards it may add to `game_options`, and it links ${GAME_OBJECTS}, jackal, uv
# and its own files.

get_filename_component(ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(SDL_FOLDER "${CMAKE_CURRENT_LIST_DIR}")

include("${SDL_FOLDER}/SetupUasm.cmake")
find_program(OBJCOPY NAMES llvm-objcopy REQUIRED)

# The film decoder of uV is still assembly.
file(GLOB assembly CONFIGURE_DEPENDS "${ROOT}/libs/uv/*.asm")
foreach(source IN LISTS assembly)
    get_filename_component(name "${source}" NAME)
    get_filename_component(folder "${source}" DIRECTORY)
    file(GLOB includes CONFIGURE_DEPENDS "${folder}/*.inc")
    set(object "${CMAKE_CURRENT_BINARY_DIR}/asm/${name}.o")
    add_custom_command(OUTPUT "${object}"
        COMMAND "${OPENSMACX_HOST_PYTHON}" "${SDL_FOLDER}/assemble.py" ${ASSEMBLY_FORMAT}
                "${OPENSMACX_TOOLCHAIN}/uasm/uasm" "${OBJCOPY}" "${source}" "${object}"
                "-I${ROOT}/libs" "-I${ROOT}/libs/jackal" "-I${folder}" "-I${OPENSMACX_TABLES_DIR}"
        DEPENDS "${source}" ${includes} "${SDL_FOLDER}/assemble.py"
        VERBATIM)
    list(APPEND assembled "${object}")
endforeach()

add_compile_options(-march=pentium4 -fdeclspec
    -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-sized-deallocation)

# The options for the source of the game and of its libraries. The file of the platform adds its own.
add_library(game_options INTERFACE)
target_link_libraries(game_options INTERFACE platform)
# -iquote: jackal has a strings.h, which must not stand in for the system's.
foreach(folder cmake/vc6-include game libs libs/jackal libs/uv libs/caviar libs/zlib)
    target_compile_options(game_options INTERFACE "-iquote${ROOT}/${folder}")
endforeach()
target_include_directories(game_options INTERFACE "${SDL_FOLDER}/include")
target_compile_options(game_options INTERFACE "-iquote${OPENSMACX_TABLES_DIR}"
    "SHELL:$<$<COMPILE_LANGUAGE:CXX>:-include cstring>"
    "SHELL:-include ${SDL_FOLDER}/include/prelude.h"
    -fms-extensions -fasm-blocks -Wno-c++11-narrowing -w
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
add_library(game OBJECT ${sources} "${SDL_FOLDER}/service_list.cpp")
add_subdirectory("${ROOT}/libs" libs)
foreach(target game jackal uv caviar zlib)
    target_link_libraries(${target} PRIVATE game_options)
endforeach()
# Midi::load returns a variable that it did not set. VC6 finds the filename pointer there and stops; any value but zero
# does the same.
set_property(SOURCE "${ROOT}/game/sound.cpp" PROPERTY COMPILE_OPTIONS -ftrivial-auto-var-init=pattern)
# Sets the header of a save, which game_data leaves unset.
set_property(SOURCE "${ROOT}/game/game.cpp" PROPERTY COMPILE_DEFINITIONS fwrite=fwrite_workaround)

file(GLOB sdl CONFIGURE_DEPENDS "${SDL_FOLDER}/*.cpp")
list(FILTER sdl EXCLUDE REGEX "/(service_list|soundx)\\.cpp$")
add_library(sdl OBJECT ${sdl})
target_link_libraries(sdl PRIVATE platform)
target_include_directories(sdl PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")  # sockets.h
target_compile_definitions(sdl PRIVATE NOMINMAX)
target_compile_options(sdl PRIVATE -frtti -Wall)

# Uses the headers of the game, but is written in today's C++.
add_library(soundx OBJECT "${SDL_FOLDER}/soundx.cpp")
target_link_libraries(soundx PRIVATE platform)
target_compile_definitions(soundx PRIVATE NOMINMAX)
target_compile_options(soundx PRIVATE -Wall -Wno-overloaded-virtual -Wno-unused-value
    "-iquote${ROOT}/game" "-iquote${ROOT}/libs/jackal")

# The game's global objects still use the others while the program ends. What comes first here is destroyed last.
set(GAME_OBJECTS $<TARGET_OBJECTS:sdl> $<TARGET_OBJECTS:soundx> $<TARGET_OBJECTS:game> ${assembled})
