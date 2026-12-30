# Whether a build gets the original's assembly or the same routines in C++. Every library that has assembly, and the
# game, has the two versions in folders of its own:
#
#   assembly/   blocks of inline assembly that a C++ file includes; whole files in assembly are next to it
#   portable/   the same in C++, under the same names

# VC6 has only the assembly: its result must be the original's. The builds for the systems of today have only the C++:
# they come without an assembler, and later versions are not for 32-bit Intel processors.
if(OPENSMACX_HISTORICAL_RECONSTRUCTION)
    set(portable OFF)
else()
    set(portable ON)
endif()
option(OPENSMACX_PORTABLE "Use the C++ in portable/ in place of the assembly" ${portable})
if(OPENSMACX_PORTABLE AND OPENSMACX_HISTORICAL_RECONSTRUCTION)
    message(FATAL_ERROR "The original has the assembly. OPENSMACX_PORTABLE needs "
                        "-DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF.")
elseif(NOT OPENSMACX_PORTABLE AND NOT OPENSMACX_HISTORICAL_RECONSTRUCTION)
    message(FATAL_ERROR "Only the VC6 build has an assembler. Leave OPENSMACX_PORTABLE on.")
endif()

# opensmacx_inline_assembly(<target> <folder>)
# Lets the C++ files of the folder find their blocks.
function(opensmacx_inline_assembly target folder)
    if(OPENSMACX_PORTABLE)
        target_include_directories(${target} PRIVATE "${PROJECT_SOURCE_DIR}/${folder}/portable")
    else()
        target_include_directories(${target} PRIVATE "${PROJECT_SOURCE_DIR}/${folder}/assembly")
    endif()
endfunction()
