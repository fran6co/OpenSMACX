# Options shared by the game and its libraries.

# opensmacx_release_options(<target> <flag>...)
# C++ code generation flags for the configurations that match the original.
# Per-source options follow these, so a source can still override them.
function(opensmacx_release_options target)
    target_compile_options(${target} PRIVATE
        "$<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CONFIG:Release,RelWithDebInfo>>:${ARGN}>")
endfunction()

# opensmacx_recovered_sources(<target>)
# Settings every recovered target needs. vc6-include has the <cstdint> that VC6
# lacks. The compiler wrapper uses --repro-root to compile from a view of the tree with fixed names.
# Assembly sources take none of this.
function(opensmacx_recovered_sources target)
    target_include_directories(${target} PRIVATE
        "${PROJECT_SOURCE_DIR}/cmake/vc6-include"
        "${PROJECT_SOURCE_DIR}/game"
        "${PROJECT_SOURCE_DIR}/libs")
    target_compile_definitions(${target} PRIVATE $<$<CONFIG:Debug>:BUILD_DEBUG>)
    target_compile_options(${target} PRIVATE
        "$<$<COMPILE_LANGUAGE:ASM_MASM>:-nologo;-coff>"
        "$<$<COMPILE_LANGUAGE:C,CXX>:/W4;--repro-root=${PROJECT_SOURCE_DIR}>")
endfunction()

# opensmacx_force_compat_header(<target>)
# VC6 has no C++11 spellings (nullptr, static_assert); vc6_compat.h supplies them.
function(opensmacx_force_compat_header target)
    target_compile_options(${target} PRIVATE
        "$<$<COMPILE_LANGUAGE:C,CXX>:/FI${PROJECT_SOURCE_DIR}/game/vc6_compat.h>")
endfunction()
