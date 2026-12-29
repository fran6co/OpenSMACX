# What the clang build needs beside LLVM: the headers and libraries of Visual
# C++ 6.0, and UASM. They live in the folder that Location.cmake names:
#   vc6        put there by SetupToolchain.cmake
#   uasm       built here from its source, once
#   clang-lib  links to the libraries of vc6 under the names lld looks for
include("${CMAKE_CURRENT_LIST_DIR}/Location.cmake")

if(NOT EXISTS "${OPENSMACX_TOOLCHAIN}/vc6/INCLUDE/windows.h")
    message(FATAL_ERROR
        "The clang build uses the headers and libraries of Visual C++ 6.0, which are not in\n"
        "  ${OPENSMACX_TOOLCHAIN}/vc6\nConfigure the normal build once to install them (README.md).")
endif()

# UASM 2.63, https://github.com/Terraspace/UASM, Sybase Open Watcom Public
# License. Git checks the content against the commit's hash.
set(_uasm_commit 77cb377e067a2078ed1dee9e15d24685771a7b98)
if(NOT EXISTS "${OPENSMACX_TOOLCHAIN}/uasm/uasm")
    message(STATUS "Building UASM in ${OPENSMACX_TOOLCHAIN}/uasm")
    set(_work "${OPENSMACX_TOOLCHAIN}/uasm.work")
    file(REMOVE_RECURSE "${_work}")
    file(MAKE_DIRECTORY "${_work}")
    foreach(step "git init -q"
                 "git fetch -q --depth 1 https://github.com/Terraspace/UASM ${_uasm_commit}"
                 "git checkout -q ${_uasm_commit}"
                 "make -f Makefile-Linux-GCC-64.mak -j4 OUTD=result")
        separate_arguments(step)
        execute_process(COMMAND ${step} WORKING_DIRECTORY "${_work}"
                        RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE output)
        if(NOT status EQUAL 0)
            message(FATAL_ERROR "Could not build UASM; it needs git, make and gcc.\n${output}")
        endif()
    endforeach()
    file(MAKE_DIRECTORY "${OPENSMACX_TOOLCHAIN}/uasm")
    file(COPY_FILE "${_work}/License.txt" "${OPENSMACX_TOOLCHAIN}/uasm/License.txt")
    file(COPY_FILE "${_work}/result/uasm" "${OPENSMACX_TOOLCHAIN}/uasm/uasm")
    file(REMOVE_RECURSE "${_work}")
endif()

if(NOT EXISTS "${OPENSMACX_TOOLCHAIN}/clang-lib/wincrt0.obj")
    set(_new "${OPENSMACX_TOOLCHAIN}/clang-lib.new")
    file(REMOVE_RECURSE "${_new}")
    file(MAKE_DIRECTORY "${_new}")
    # Linux tells upper from lower case; the disc has the names in upper case.
    file(GLOB _libraries RELATIVE "${OPENSMACX_TOOLCHAIN}/vc6/LIB" "${OPENSMACX_TOOLCHAIN}/vc6/LIB/*")
    foreach(library IN LISTS _libraries)
        string(TOLOWER "${library}" lower)
        file(CREATE_LINK "../vc6/LIB/${library}" "${_new}/${lower}" SYMBOLIC)
    endforeach()
    # The library has one startup object for each kind of program, with some of
    # the same names. lld takes the first and then the right one as well, so the
    # right one is given to it as a file.
    find_program(OPENSMACX_LLVM_AR NAMES llvm-ar REQUIRED NO_CMAKE_FIND_ROOT_PATH)
    execute_process(COMMAND "${OPENSMACX_LLVM_AR}" p "${_new}/libcmt.lib" "build\\intel\\mt_obj\\wincrt0.obj"
                    OUTPUT_FILE "${_new}/wincrt0.obj" RESULT_VARIABLE status ERROR_VARIABLE reason)
    if(NOT status EQUAL 0)
        message(FATAL_ERROR "Could not take wincrt0.obj from LIBCMT.LIB:\n${reason}")
    endif()
    file(REMOVE_RECURSE "${OPENSMACX_TOOLCHAIN}/clang-lib")
    file(RENAME "${_new}" "${OPENSMACX_TOOLCHAIN}/clang-lib")
endif()
