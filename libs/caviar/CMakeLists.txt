# The AnimaTek Caviar/VOX voxel library (0x00627D00..0x00640A42 and its
# _SELFMOD kernels at 0x00664000), compiled separately from Firaxis's
# Jackal-side Caviar class (libs/jackal/caviar.cpp, 0x00616AA0..0x00618E9E). The original was a
# separately built library: its C translation units were compiled by Visual
# C++ 5.0 SP3 (C1/C1XX/C2 from Visual Studio 97 SP3, CL 11.00.7022) at /O2
# /Ob1 - recovery/COMPILER_EVIDENCE.md, "Caviar library compiler" - while the hand-written MASM modules are assembled by ML
# 6.11d like the application's. The linker stays LINK 6.00.
#
# Each unit's compiler is a measured per-unit fact, selected by the wrapper's
# explicit `--compiler=vc5sp3` recipe option (recovery/environment/wine.py); the
# units without it stay VC6. Not every Caviar range ends in VC5's nop padding.
# VC5 has no /GZ (D4002), so this directory's debug profile omits it.
set(CMAKE_CXX_FLAGS_DEBUG "/Z7 /Ob0 /Od /Oy-")
add_library(caviar OBJECT
    # One geometry member keeps rotation through visibility together.
    caviar_geometry.cpp
    caviar_loader.cpp
    caviar_scene.cpp
    caviar_dispatch.cpp
    caviar_state.c
    caviar_blit.asm
    caviar_cpu.cpp
    caviar_angles.cpp
    caviar_raster.cpp
    caviar_part_s1a_clipped.asm
    caviar_part_s1a_contained.asm
    caviar_part_s1o_clipped.asm
    caviar_part_s1o_contained.asm
    caviar_part_s2a_clipped.asm
    caviar_part_s2a_contained.asm
    caviar_shadow_clipped.asm
    caviar_shadow_contained.asm
    caviar_part_s2o_clipped.asm
    caviar_part_s2o_contained.asm)
target_include_directories(caviar PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(caviar PRIVATE $<$<CONFIG:Debug>:BUILD_DEBUG>)
target_compile_options(caviar PRIVATE
    "$<$<COMPILE_LANGUAGE:C,CXX>:/W4;--repro-root=${PROJECT_SOURCE_DIR}>"
    "$<$<COMPILE_LANGUAGE:ASM_MASM>:-nologo;-coff>")

# The raster unit uses only the VOX headers. The other C++ units include
# vc6_compat.h through stdafx.h. VC5 keys
# `#pragma once` on the include spelling, so the forced
# absolute spelling plus stdafx.h's relative one would expand it twice under
# the reproducibility check's relative-source preprocessing pass.
get_target_property(_caviar_options caviar COMPILE_OPTIONS)
list(FILTER _caviar_options EXCLUDE REGEX "/FI")
set_property(TARGET caviar PROPERTY COMPILE_OPTIONS ${_caviar_options})

# Measured per unit (2026-11-07); see recovery/COMPILER_EVIDENCE.md.
set(CAVIAR_VC5_SOURCES
    caviar_state.c
    caviar_geometry.cpp
    caviar_loader.cpp
    caviar_angles.cpp
    caviar_raster.cpp caviar_scene.cpp caviar_dispatch.cpp)
# The library was built without automatic inlining (/Ob1): the image calls
# small helpers out of line where /Ob2 would inline them. The root profile
# spells out the VC5 optimizations so ordinary routines share a code section.
set_property(SOURCE ${CAVIAR_VC5_SOURCES} APPEND PROPERTY COMPILE_OPTIONS "--compiler=vc5sp3" "$<$<CONFIG:Release,RelWithDebInfo>:/Ob1>")

# The expansion retains the inverse rotation, palette search and shadow
# quality constants while dropping the routines. VC5 /O2 enables /Gy.
# Not caviar_dispatch.cpp: the image keeps set_pentium_callbacks (0x0063AD60)
# and set_pentmmx_callbacks (0x0063AE20) apart although their bytes are
# identical, and /OPT:ICF folds such a pair once each has its own section.
set_property(SOURCE caviar_geometry.cpp caviar_loader.cpp caviar_scene.cpp APPEND PROPERTY COMPILE_OPTIONS
    "$<$<CONFIG:Release,RelWithDebInfo>:/Gy>")

# The image pads behind vox_detect_cpu with the linker's int3 bytes, so its
# object ended at the ret (0xEE bytes). VC6 /O2 rounds that section up with
# nops; the size setting does not. The original tool is not established.
set_property(SOURCE caviar_cpu.cpp APPEND PROPERTY COMPILE_OPTIONS
    "$<$<CONFIG:Release,RelWithDebInfo>:/Os>")

# Native member-reference verification needs these owners' CodeView types.
set_property(SOURCE caviar_angles.cpp caviar_scene.cpp caviar_dispatch.cpp caviar_raster.cpp caviar_loader.cpp
    APPEND PROPERTY COMPILE_OPTIONS "/Z7")

# MASM reports no include dependencies.
get_target_property(_caviar_asm_sources caviar SOURCES)
list(FILTER _caviar_asm_sources INCLUDE REGEX "\\.asm$")
set_property(SOURCE ${_caviar_asm_sources} APPEND PROPERTY OBJECT_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/caviar_selfmod.inc")
