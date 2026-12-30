# The assembler for the renderers and the film decoder, built once from its source and kept beside the original
# compilers.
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
