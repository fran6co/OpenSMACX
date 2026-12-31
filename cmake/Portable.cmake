# Where a build gets the routines from that the original has in assembly. Every library that has assembly, and the
# game, has them twice:
#
#   *.asm       whole files; blocks of inline assembly that a C++ file includes are in assembly/
#   portable/   the same in C++, under the same names
#
# VC6 has only the assembly: its result must be the original's. The builds for the systems of today have no assembler
# for their processor. For them, assembly/ makes C++ from the original's assembly: translate.py from the files and
# blocks.py from the blocks.
option(OPENSMACX_PORTABLE "Use the C++ in portable/ in place of the assembly" OFF)
if(OPENSMACX_PORTABLE AND OPENSMACX_HISTORICAL_RECONSTRUCTION)
    message(FATAL_ERROR "The original has the assembly. OPENSMACX_PORTABLE needs "
                        "-DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF.")
endif()

set(OPENSMACX_TRANSLATOR "${PROJECT_SOURCE_DIR}/cmake/assembly")
file(GLOB OPENSMACX_TRANSLATOR_FILES CONFIGURE_DEPENDS "${OPENSMACX_TRANSLATOR}/*.py")

# opensmacx_assembly(<variable> ...)
# Each variable has assembly files of this folder. Puts the files there that this build compiles in their place.
function(opensmacx_assembly)
    if(OPENSMACX_HISTORICAL_RECONSTRUCTION)
        return()
    endif()
    foreach(variable IN LISTS ARGN)
        set(sources)
        foreach(file IN LISTS ${variable})
            cmake_path(REPLACE_EXTENSION file LAST_ONLY cpp OUTPUT_VARIABLE source)
            if(OPENSMACX_PORTABLE)
                list(APPEND sources "portable/${source}")
                continue()
            endif()
            set(source "${CMAKE_CURRENT_BINARY_DIR}/${source}")
            add_custom_command(OUTPUT "${source}"
                COMMAND "${OPENSMACX_HOST_PYTHON}" "${OPENSMACX_TRANSLATOR}/translate.py"
                    "${CMAKE_CURRENT_SOURCE_DIR}/${file}" "${source}" "${source}.d"
                    "${CMAKE_CURRENT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/libs/jackal"
                DEPENDS "${file}" ${OPENSMACX_TRANSLATOR_FILES}
                DEPFILE "${source}.d"
                COMMENT "Translating ${file}" VERBATIM)
            set_property(SOURCE "${source}" PROPERTY INCLUDE_DIRECTORIES "${OPENSMACX_TRANSLATOR}")
            list(APPEND sources "${source}")
        endforeach()
        set(${variable} "${sources}" PARENT_SCOPE)
    endforeach()
endfunction()

# opensmacx_inline_assembly(<target> <folder>)
# Lets the C++ files of the folder find their blocks.
function(opensmacx_inline_assembly target folder)
    set(folder "${PROJECT_SOURCE_DIR}/${folder}")
    if(OPENSMACX_HISTORICAL_RECONSTRUCTION)
        target_include_directories(${target} PRIVATE "${folder}/assembly")
        return()
    elseif(OPENSMACX_PORTABLE)
        target_include_directories(${target} PRIVATE "${folder}/portable")
        return()
    endif()
    set(output "${CMAKE_CURRENT_BINARY_DIR}/${target}-assembly")
    file(GLOB blocks CONFIGURE_DEPENDS "${folder}/assembly/*.inc")
    list(TRANSFORM blocks REPLACE "^.*/" "${output}/" OUTPUT_VARIABLE translated)
    add_custom_command(OUTPUT ${translated}
        COMMAND "${OPENSMACX_HOST_PYTHON}" "${OPENSMACX_TRANSLATOR}/blocks.py" "${folder}/assembly" "${output}"
        DEPENDS ${blocks} ${OPENSMACX_TRANSLATOR_FILES}
        COMMENT "Translating the inline assembly of ${target}" VERBATIM)
    add_custom_target(${target}-assembly DEPENDS ${translated})
    add_dependencies(${target} ${target}-assembly)
    target_include_directories(${target} PRIVATE "${output}")
    target_compile_options(${target} PRIVATE
        "SHELL:$<$<COMPILE_LANGUAGE:CXX>:-include ${OPENSMACX_TRANSLATOR}/x86.h>")
endfunction()
