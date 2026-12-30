# The game as a 32-bit Windows program with SDL3: README.md.
#
#   cmake -S runtime/windows -B build-windows -G Ninja
#
# It compiles the source of the game unchanged, with clang and the free headers
# and libraries of MinGW-w64. ../sdl/ takes the place of the window, drawing,
# sound, film and network functions of Windows. Files, threads and settings are
# those of Windows itself.
cmake_minimum_required(VERSION 3.24)
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86)
set(CMAKE_C_COMPILER clang CACHE STRING "")
set(CMAKE_CXX_COMPILER clang++ CACHE STRING "")
set(CMAKE_RC_COMPILER llvm-windres CACHE STRING "")
foreach(language C CXX RC)
    set(CMAKE_${language}_COMPILER_TARGET i686-w64-mingw32)
endforeach()
set(CMAKE_EXE_LINKER_FLAGS_INIT -fuse-ld=lld)
set(CMAKE_SHARED_LINKER_FLAGS_INIT -fuse-ld=lld)
set(VCPKG_TARGET_TRIPLET x86-mingw-opensmacx)
include(../sdl/SetupVcpkg.cmake)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "")
endif()
project(OpenSMACXWindows LANGUAGES CXX C)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# Debug information for Visual Studio and WinDbg
add_compile_options($<$<CONFIG:Debug,RelWithDebInfo>:-gcodeview>)

find_package(SDL3 CONFIG REQUIRED)
find_package(freetype CONFIG REQUIRED)
find_package(mpg123 CONFIG REQUIRED)

add_library(platform INTERFACE)
# The headers of MinGW-w64 are for GCC. The other options of the game hide that clang understands them.
target_compile_options(platform INTERFACE -fgnuc-version=4.2.1)
# Without these the headers say that the functions come from a DLL, but ../sdl/ has many of them.
target_compile_definitions(platform INTERFACE _USER32_ _GDI32_ _WINMM_ _KERNEL32_ _COMDLG32_)
target_link_libraries(platform INTERFACE SDL3::SDL3 freetype MPG123::libmpg123 ws2_32 iphlpapi winmm winpthread)

set(ASSEMBLY_FORMAT coff)
include(../sdl/game.cmake)
target_compile_options(game PRIVATE
    "SHELL:$<$<COMPILE_LANGUAGE:CXX>:-include ${CMAKE_CURRENT_SOURCE_DIR}/include/c_library.h>"
    # No variable of the game is in a DLL. If one could be, its address would take a register from the assembly.
    -fno-auto-import
    # Without optimization the headers would leave out ICDecompressEx, which exists only there.
    -U__NO_INLINE__)
# SDL3 and the C++ library are in the program too, and need the functions of Windows that ../sdl/ has under the same
# names. So ours get another name, also where the game calls them. The list is read from the files: such a function
# starts in the first column, a method does not. GetPrivateProfileStringA is in files.cpp.
file(GLOB files CONFIGURE_DEPENDS ../sdl/*.cpp)
set(functions GetPrivateProfileStringA)
foreach(file IN LISTS files)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${file}")
    file(STRINGS "${file}" lines REGEX "^[A-Za-z].* WINAPI [A-Za-z0-9_]+\\(")
    foreach(line IN LISTS lines)
        string(REGEX REPLACE "^.* WINAPI ([A-Za-z0-9_]+)\\(.*" "\\1" function "${line}")
        list(APPEND functions "${function}")
    endforeach()
endforeach()
list(TRANSFORM functions REPLACE "(.+)" "\\1=sdl_\\1")
foreach(target game sdl soundx)
    target_compile_definitions(${target} PRIVATE ${functions})
endforeach()

add_executable(opensmacx WIN32 files.cpp ${GAME_OBJECTS})
# GCC built the C++ library, and it passes an empty object in four bytes of the stack, where clang uses none. So the
# library must not get clang's copy of a function with such a parameter. With another name for the type it cannot.
foreach(target sdl soundx opensmacx)
    target_compile_definitions(${target} PRIVATE
        forward_iterator_tag=clang_forward_iterator_tag input_iterator_tag=clang_input_iterator_tag)
endforeach()
target_link_options(opensmacx PRIVATE -static -Wl,--pdb=
    # The voxel renderers change their own instructions.
    "SHELL:-Xlinker -Xlink=-section:_SELFMOD,ERW")
target_link_libraries(opensmacx PRIVATE platform)
