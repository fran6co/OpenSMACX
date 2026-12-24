cmake_minimum_required(VERSION 3.20)

# ---------------------------------------------------------------------------
# THE TOOLCHAIN IS DEFAULTED IN HERE, not passed on the command line.
#
# Everything VC6-specific - the cross system, the wrappers, the forced
# compiler id, the depfile and /Z7 and /Zm corrections - lives in
# cmake/toolchains/vc6.cmake, where anyone reading CMAKE_TOOLCHAIN_FILE can
# find it: CLion resolving <windows.h>, a future second toolchain, a human.
# It was hardcoded in this file until 2026-08-15, and as long as it was, the
# include search paths reached the compiler only through the wrapper's
# environment and no tool outside the build could see them.
#
# The default is a default, not a cage: -DCMAKE_TOOLCHAIN_FILE=... overrides
# it, and the guard stands aside for anything the user passes. CMakePresets
# stay retired (AGENTS.md, 2026-08-12) - this default is what they were
# rejected for providing, provided without one more file to forget.
# `cmake -B build` is still the whole invocation.
# ---------------------------------------------------------------------------
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/cmake/toolchains/vc6.cmake"
        CACHE FILEPATH "VC6 under wine is the only toolchain this tree builds with")
endif()

# THE BUILD'S OWN FLAGS, WRITTEN DOWN WHERE A TOOL CAN READ THEM.
#
# `recover measure` groups mapped bodies by their source translation unit
# and obtains compiler recipes through the configured environment. It must
# compile that file the way the build compiles it. Older tools approximated: copy the
# file's own directory beside it and hope. That resolves `#include "win.h"`
# and nothing else, so `src/basewin.cpp` died on
# `C1083: Cannot open include file: 'cstdint'` - which is supplied by
# `cmake/vc6-include`, added below, along with a forced include of
# `src/vc6_compat.h`.
#
# Mirroring those two into the tool would be a second copy of this file's
# decisions, and the copy goes stale the first time an include path is added.
# CMake already knows; this makes it say so.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL
    "write compiler recipes for the configured match-recovery environment"
    FORCE)

# RELEASE BY DEFAULT. The matching milestone is the linked executable, and
# `recover measure`/`record` and `recover prepare` all use the Release recipe
# (recovery/prepare.json, recovery/build.json). Left unset, CMake's
# Windows-MSVC platform module initializes CMAKE_BUILD_TYPE to Debug during
# project(), so a plain `cmake -B build` produced `/Od /Ob0 /GZ` objects
# whose claimed functions did not match (2026-11-08: 4,561 of 4,824
# measured-exact claims differed; the Release tree differed in none). A
# Debug tree also rewrote build/compile_commands.json with Debug recipes
# (-DBUILD_DEBUG, no /DNDEBUG) that measurement then read. Debug stays
# available for winedbg/gdb with an explicit -DCMAKE_BUILD_TYPE=Debug in a
# separate directory; it no longer exports a recipe database (after
# project(), where the toolchain turns the export on).
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING
        "Release reproduces the measured matching recipe; Debug is for debugging only")
endif()

# `C` AS WELL AS `CXX`, for zlib. zlib 1.0.2 uses K&R parameter definitions,
# which no C++ compiler will parse - `byte_match.compile_unit` already writes
# each vendored unit under its own `.c` suffix for exactly this reason. The
# toolchain has defined `CMAKE_C_COMPILER` all along; only this line was
# keeping the language out.
project(OpenSMACX VERSION 0.2.3 LANGUAGES CXX C)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    # Debug recipes are not matching recipes; never replace the measured database.
    set(CMAKE_EXPORT_COMPILE_COMMANDS OFF)
    set(CMAKE_EXPORT_COMPILE_COMMANDS OFF CACHE BOOL
        "Debug recipes are not matching recipes" FORCE)
endif()

# ASM_MASM for the routines the original wrote as MASM modules and VC6 inline
# asm cannot express (AGENTS.md, "Inline assembly"; user decision 2026-11-07).
# The toolchain points it at ML 6.11d under the same wine wrapper as cl.
# C/C++-only options below are scoped with COMPILE_LANGUAGE so they never
# reach it.
enable_language(ASM_MASM)

# The original allocator includes the static multithreaded CRT's lock and
# small-block-heap code (recovery/components/vc6-runtime.recovery.h). CMake's default
# DLL runtime instead links import thunks, even when application bodies match.
# Keep this runtime in every configuration; debug code generation must not
# silently select a different allocator. This project decision applies to zlib
# as well as C++ and is exported in the compilation database for measurements.
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
endif()

# The forced cross-toolchain skips normal compiler viability checks. If its
# identification command cannot run, CMake can still succeed with generic
# recipes (including -o instead of /Fo). Those recipes are unusable for
# matching; refuse them before preparation can publish a replacement database.
if(NOT CMAKE_CXX_COMPILER_ID OR NOT CMAKE_C_COMPILER_ID)
    message(FATAL_ERROR
        "Compiler identification failed; refusing to generate recovery recipes. "
        "Check compiler access and the configured toolchain environment "
        "(VC6/Wine and VC6_PREFIX for the default toolchain).")
endif()

if(NOT WIN32)
    message(FATAL_ERROR
        "The current OpenSMACX target is a Windows application. "
        "Use cmake/toolchains/vc6.cmake, which drives cl 12.00.8168 under "
        "wine, when building from macOS or Linux.")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR
        "OpenSMACX recovers a 32-bit x86 application and must be built for x86.")
endif()

# ZLIB IS A DEPENDENCY, NOT A RECOVERY. `terranx.exe` statically links zlib
# 1.0.2 and says so in its own strings, and `src/vendor/zlib-1.0.2/` holds
# that release unmodified - see PROVENANCE.md there. Thirty-nine functions
# in the image are its code, and for a while each carried an annotation
# under that directory claiming a byte-exact RECOVERY. They were never
# recoveries: nobody here wrote them, and the same argument
# `docs/EXCLUSIONS.md` section 1 makes about the CRT applies - code that can
# be compiled or linked is not code to rewrite.
#
# So it is built, as its own target with its own flags, and DECLARED BEFORE
# the `include_directories` and `add_compile_options` below. Those are
# directory-scope and reach every target created after them, including the
# `/FI src/vc6_compat.h` that pulls in `<new>` - which is how a C target
# ends up on `eh.h(32): fatal error C1189: "eh.h is only for C++!"`. zlib
# 1.0.2 must compile as C: it uses K&R parameter definitions that no C++
# compiler will parse.
add_library(zlib OBJECT
    src/vendor/zlib-1.0.2/adler32.c
    src/vendor/zlib-1.0.2/compress.c
    src/vendor/zlib-1.0.2/deflate.c
    src/vendor/zlib-1.0.2/infblock.c
    src/vendor/zlib-1.0.2/infcodes.c
    src/vendor/zlib-1.0.2/inffast.c
    src/vendor/zlib-1.0.2/inflate.c
    src/vendor/zlib-1.0.2/inftrees.c
    src/vendor/zlib-1.0.2/infutil.c
    src/vendor/zlib-1.0.2/trees.c
    src/vendor/zlib-1.0.2/uncompr.c
    src/vendor/zlib-1.0.2/zutil.c
)
target_include_directories(zlib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src/vendor/zlib-1.0.2")
# `/W0` and no forced include: PROVENANCE.md's whole point is that these
# files are the release and not a copy somebody tidied, so the build adapts
# to them rather than the other way round. The original was compiled without
# /Ob2: its static helpers (putShortMSB, flush_pending, bi_*, ...) stay out of
# line, so /Ob1 overrides CMake's default C release flags.
# The image records 12 VC6 SP3 C objects and 132 RTM C objects. The twelve
# zlib members of Jackal account for the SP3 group. Their linked sections
# are identical under both compilers, but the compiler records differ.
target_compile_options(zlib PRIVATE --compiler=vc6sp3 /W0 $<$<NOT:$<CONFIG:Debug>>:/Ob1>)

# stringstruct.cpp holds all five ClassList specializations. The image puts
# their deleting destructors (0x004029F0..0x00402BB0) together behind every
# member, which VC6 does only inside one translation unit, and one unit also
# reproduces the vftable and vbtable order at 0x6693A0..0x669450.
set(OPENSMACX_SOURCES
    src/stringstruct.cpp
    src/amenu.cpp
    src/amovie.cpp
    src/apopup.cpp
    src/asave.cpp
    src/basewin.cpp
    src/battlewin.cpp
    src/colortables.cpp
    src/councwin.cpp
    src/credits.cpp
    src/datalink.cpp
    src/deswin.cpp
    src/diplopop.cpp
    src/diplowin.cpp
    src/energy.cpp
    src/fx.cpp
    src/hallfame.cpp
    src/help.cpp
    src/help_dialog.cpp
    src/icons.cpp
    src/infowin.cpp
    src/interface.cpp
    src/interlude.cpp
    src/main.cpp
    src/console_menu_policy.cpp
    src/mapwin.cpp
    src/mapwin_terrain.cpp
    src/messagewin.cpp
    src/monument.cpp
    src/multiwin.cpp
    src/netmsg.cpp
    src/netwin.cpp
    src/newtechwin.cpp
    src/picktech.cpp
    src/pickwin.cpp
    src/planwin.cpp
    src/popup.cpp
    src/prefwin.cpp
    src/prodpicker.cpp
    src/quayle.cpp
    src/reports.cpp
    src/setupwin.cpp
    src/socwin.cpp
    src/statwin.cpp
    # The text colour unwind block ends before the tutorial destructor block.
    src/textcolor.cpp
    src/tutor.cpp
    src/uv2player.cpp
    src/vehdraw.cpp
    src/worldwin.cpp
    src/node.cpp
    src/sounddevice.cpp
    src/sound.cpp
    src/terraforming_actions.cpp
    src/console_commands.cpp
    src/alphanet.cpp
    src/base.cpp
    src/base_build.cpp
    src/battle.cpp
    src/bitmask.cpp
    src/aggression.cpp
    src/console.cpp
    src/control.cpp
    src/council.cpp
    src/cursors.cpp
    src/daemon.cpp
    src/danger.cpp
    src/faction.cpp
    src/draw.cpp
    src/faction_treaty.cpp
    src/enemy.cpp
    src/goals.cpp
    # The Mac build separates file headers from prototype design. Keep the
    # rating functions visible to prune_protos and propose_proto for inlining.
    src/file_header.cpp
    src/veh.cpp
    src/init.cpp
    src/language.cpp
    src/lock.cpp
    src/lookup.cpp
    src/map_grid.cpp
    src/application_math.cpp
    src/message.cpp
    src/orders.cpp
    src/path.cpp
    src/basepop.cpp
    src/popmenu.cpp
    src/prefs.cpp
    src/probe.cpp
    src/vehicle_cost.cpp
    src/radius.cpp
    src/game.cpp
    src/score.cpp
    src/replaywin.cpp
    src/setup.cpp
    src/social.cpp
    src/sort.cpp
    src/stack.cpp
    src/tech.cpp
    src/rules_state.cpp
    src/interface_palette.cpp
    src/terran.cpp
    src/veh_queries.cpp
    src/world.cpp
    src/game_calendar.cpp
    src/map.cpp
    src/zoom.cpp
    src/gamma.cpp
    src/multidebug.cpp
    # Inferred: two original objects left only their count in the Rich header,
    # as the usual precompiled header sources do. Jackal's is listed here
    # because LINK takes from a library only the objects something asks for.
    # Its lower-case name keeps the two apart in the debug sidecar, which finds
    # objects by base name.
    src/StdAfx.cpp
    src/jackal/stdafx.cpp
    # Invented filler for lost library code, not recovered source. LINK drops
    # all of it. Last, so that no game object's place depends on it.
    src/unrecovered/movie_request.cpp
)

# `<stdint.h>` and `<cstdint>` are C99 and C++11; cl 12.00.8168 ships neither,
# and thirteen `C1083: Cannot open include file` came from that alone. The
# shims are put on the include path rather than spliced into each includer so
# the source keeps saying the standard thing and there is nothing to undo when
# this compiler is retired. Guarded by version, so a modern build never
# shadows its own headers with these.
#
# DIRECTORY SCOPE, NOT PER TARGET. This was attached to `OpenSMACX` alone, which
# is a hand-maintained list of one: every target added afterwards that spelled
# `<cstdint>` broke in exactly the same way with exactly the same error, and one
# did - the since-retired `recovery-gameplay-tests`, which failed under the vc6
# preset with `C1083: Cannot open include file: 'cstdint'`. Directory scope is
# kept because the next target to be added will spell it too. Declared before
# the first target so every target in this directory inherits it.
#
# `src` is not optional: the two shims include "vc6_compat.h" by quoted name and
# no copy of it lives beside them.
if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS 13)
    include_directories("${CMAKE_CURRENT_SOURCE_DIR}/cmake/vc6-include"
                        "${CMAKE_CURRENT_SOURCE_DIR}/src")
    # The C++11 spellings the shim supplies - `nullptr`, `constexpr`,
    # `static_assert`, the `namespace std` using-declarations - reach the DLL
    # through `src/stdafx.h`, which every one of its sources includes. The test
    # targets have no such header, so `src/globals_diff.h` and
    # `tests/globals_diff_tests.cpp` failed on `'std' : is not a class or
    # namespace name` and `'nullptr' : undeclared identifier`. Force-including
    # it here delivers the same shim to every target without a per-file edit,
    # which is the rule this directory already follows for the include path.
    # `#pragma once` in the header makes the double delivery to `stdafx.h`
    # sources a no-op, and `recovery/environment/wine.py` already translates `/FI`.
    add_compile_options("$<$<COMPILE_LANGUAGE:C,CXX>:/FI${CMAKE_CURRENT_SOURCE_DIR}/src/vc6_compat.h>")
endif()

# AN EXECUTABLE, NOT A DLL, SINCE 2026-08-12. The shared library existed to be
# injected into the shipped executable through 2,049 fixed-address redirects;
# that route is retired while the recovery is finished by byte-matching, which
# runs nothing (docs/RETIRED_ROUTES.md). What the build still has to answer is
# "does the recovered tree compile, and does every symbol it names resolve" -
# and an executable answers it BETTER, because every object is linked directly
# rather than pulled from an archive on demand, so an undefined symbol anywhere
# is a link error. The DLL gave that guarantee only for the 488 names its `.def`
# exported.
#
# IT IS `OpenSMACX.exe` SINCE 2026-08-15, not `opensmacx-link-check.exe`. The
# link check was all it could be while `main()` returned 0 and nothing else was
# reachable; it now has the shipped entry point - the recovered `_WinMain@16`
# in src/main.cpp - and calls the game's own startup sequence from it. It is
# not yet a recovered or accepted game. But the artifact is the program
# being recovered rather than a probe, and its name should say so.
# JACKAL.LIB (Firaxis's toolkit) is a distinct library. Its whole-file members
# are archive inputs, with no synthetic retention anchor; src/jackal/CMakeLists.txt
# records the image evidence for its membership. Files that still mix
# library members with game-side inline copies remain application inputs until
# they are split. This is not a claim of complete JACKAL.LIB recovery.
# Preserve Caviar's own VC5 recipes while archiving the resulting objects
# with the toolkit that consumes them.
add_subdirectory(src/caviar)
add_subdirectory(src/jackal)
# These units were built /Oy- as a whole: every function in them keeps an
# ebp frame in the image (the per-function optimize("y", off) regions that
# stood in for this are gone).
set_source_files_properties(
    src/credits.cpp src/draw.cpp
    src/main.cpp src/console_menu_policy.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# The Midi, device-wrapper and sound-loader bodies also retain frame-based
# argument accesses in the measured application release profile.
set_source_files_properties(
    src/sounddevice.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve the frame-based argument accesses in these interface owners while
# keeping Win and the application-wide compiler defaults unchanged.
set_source_files_properties(
    src/datalink.cpp
    src/help.cpp
    src/help_dialog.cpp
    src/lookup.cpp
    src/interface.cpp
    src/console.cpp
    src/console_commands.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve original frame-based arguments in the map and base interface owners.
set_source_files_properties(
    src/mapwin.cpp
    src/mapwin_terrain.cpp
    src/basewin.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Keep the controlled diplomacy/network/overview owners on their measured
# frame-preserving source profiles; application defaults and link settings stay fixed.
set_source_files_properties(
    src/cursors.cpp
    src/daemon.cpp
    src/message.cpp
    src/diplowin.cpp
    src/energy.cpp
    src/diplopop.cpp
    src/worldwin.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve the original frame-based stack accesses in these mapped owners;
# leave the global compiler defaults unchanged.
set_source_files_properties(
    src/deswin.cpp
    src/textcolor.cpp
    src/tutor.cpp
    src/interface_palette.cpp
    src/terran.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# The co-located Sound-family lifetimes retain the original frame-based
# cleanup/deleting entries. Release already supplies /Ob2 for base inlining.
set_source_files_properties(src/sound.cpp PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve original frame-based argument and local-slot accesses in these core
# owners while keeping application-wide compiler defaults unchanged.
# World generation keeps its existing map.cpp profile after source separation;
# this does not establish the historical translation-unit boundary.
set_source_files_properties(
    src/map.cpp
    src/zoom.cpp
    src/map_grid.cpp
    src/world.cpp
    src/faction.cpp
    src/danger.cpp
    src/faction_treaty.cpp
    src/aggression.cpp
    src/file_header.cpp
    src/veh.cpp
    src/goals.cpp
    src/orders.cpp
    src/battle.cpp
    src/stack.cpp
    src/vehdraw.cpp
    src/veh_queries.cpp
    src/enemy.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve the mapped frame-based vehicle owners after their source split.
# Their original translation-unit names are unknown; other veh.cpp code stays
# on its existing owner profile.
set_source_files_properties(
    src/vehicle_cost.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve original frame-based accesses in the remaining application owners.
# Keep all other source recipes on their independently measured defaults.
# Newgame's original entries and the measured in-class Flic cleanup retain this
# source profile; this does not assert the original translation-unit boundary.
set_source_files_properties(
    src/radius.cpp
    src/game.cpp
    src/control.cpp
    src/setup.cpp
    src/social.cpp
    src/sort.cpp
    src/colortables.cpp
    src/icons.cpp
    src/game_calendar.cpp
    src/netwin.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve measured frame-based accesses across these application window owners.
# Keep all other compiler and measurement policies unchanged.
set_source_files_properties(
    src/reports.cpp
    src/statwin.cpp
    src/prodpicker.cpp
    src/amenu.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve measured frame-based accesses in the qualifying owner cohort.
# Generic Sprite implementation and networking retain their measured default recipes.
set_source_files_properties(
    src/stringstruct.cpp
    src/councwin.cpp
    src/planwin.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")

# The image emits ??_GHeapNew behind ClassList<StringStruct>::add, although the
# constructor before it already needs it. VC6 separates the two only when the
# headers come from a precompiled header. That it ends at graphicwin.h is
# chosen by the resulting position alone; see recovery/COMPILER_EVIDENCE.md.
set_property(SOURCE src/stringstruct.cpp APPEND PROPERTY COMPILE_OPTIONS "/Ycgraphicwin.h")
# Keep the application Popup on its measured frame-based profile while the
# generic modal API remains on the default frameless profile.
set_source_files_properties(
    src/apopup.cpp
    src/popup.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve the measured frame-based contexts for the PopMenu and SquareLock
# owners without changing their other compiler options.
set_source_files_properties(
    src/popmenu.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve measured frame-based accesses across the application owner batch.
# AlphaNet record/lifecycle code has its own default-profile owner below.
set_source_files_properties(
    src/infowin.cpp
    src/asave.cpp
    src/hallfame.cpp
    src/messagewin.cpp
    src/setupwin.cpp
    src/path.cpp
    src/picktech.cpp
    src/pickwin.cpp
    src/council.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve measured frame-based accesses in the remaining owner cohort.
# Credits retains its default TU optimization/frame policy.
set_source_files_properties(
    src/prefwin.cpp
    src/fx.cpp
    src/replaywin.cpp
    src/multidebug.cpp
    src/newtechwin.cpp
    src/quayle.cpp
    src/battlewin.cpp
    src/lock.cpp
    src/monument.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve measured frame-based accesses in the core application cohort.
# Mixed or non-improving owners retain their measured default recipes.
set_source_files_properties(
    src/interlude.cpp
    src/netmsg.cpp
    src/probe.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve Alpha's measured frame-based application context.
# Shared graphics language state and its setter have a separate library owner.
set_source_files_properties(src/init.cpp src/language.cpp src/prefs.cpp PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve the measured frame-based AlphaNet controller context. Its record
# and lifecycle owner remains on the default application profile.
set_source_files_properties(src/alphanet.cpp PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve measured frame-based accesses in the remaining application owners.
# Mixed generic/application owners retain their independently measured defaults.
set_source_files_properties(
    src/base.cpp
    src/base_build.cpp
    src/score.cpp
    src/multiwin.cpp
    src/socwin.cpp
    src/tech.cpp
    src/uv2player.cpp
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Preserve the original frame-based AlphaMovie owner context without changing
# its independently measured /Ob2 inlining policy.
set_source_files_properties(src/amovie.cpp PROPERTIES COMPILE_OPTIONS "/Oy-")
# Gamma's modal window keeps its measured frame context; the independent
# PushButton implementation retains its default frameless context.
set_source_files_properties(src/gamma.cpp PROPERTIES COMPILE_OPTIONS "/Oy-")
# Retain standalone compiler type evidence for these source-owned global/member
# groups. This adds observability, not a different optimization/frame policy;
# reference checks consume each production object's own types and relocations.
set_property(SOURCE
    src/init.cpp
    src/language.cpp
    src/prefs.cpp
    src/base.cpp
    src/base_build.cpp
    src/faction.cpp
    src/danger.cpp
    src/aggression.cpp
    src/score.cpp
    src/tutor.cpp
    src/file_header.cpp
    src/veh.cpp
    src/goals.cpp
    src/orders.cpp
    src/battle.cpp
    src/stack.cpp
    src/enemy.cpp
    src/sounddevice.cpp
    src/fx.cpp
    src/sound.cpp
    src/netmsg.cpp
    src/reports.cpp
    src/console.cpp
    src/statwin.cpp
    src/credits.cpp
    src/radius.cpp
    src/game.cpp
    src/control.cpp
    src/setup.cpp
    src/social.cpp
    src/sort.cpp
    src/colortables.cpp
    src/game_calendar.cpp
    src/icons.cpp
    src/interface.cpp
    src/map.cpp
    src/zoom.cpp
    src/map_grid.cpp
    src/mapwin.cpp
    src/mapwin_terrain.cpp
    src/cursors.cpp
    src/daemon.cpp
    src/prefwin.cpp
    src/newtechwin.cpp
    src/console_commands.cpp
    src/terraforming_actions.cpp
    src/world.cpp
    src/datalink.cpp
    src/deswin.cpp
    src/diplowin.cpp
    src/energy.cpp
    src/infowin.cpp
    src/messagewin.cpp
    src/netwin.cpp
    src/socwin.cpp
    src/vehdraw.cpp
    APPEND PROPERTY COMPILE_OPTIONS "/Z7")
# Application arithmetic and text utilities use the established frame profile.
# The remaining General helpers retain their existing source recipe.
set_source_files_properties(src/application_math.cpp src/bitmask.cpp 
    PROPERTIES COMPILE_OPTIONS "/Oy-")
# Terraforming providers and actions retain their pinned EBP-based frames.
set_property(SOURCE src/terraforming_actions.cpp APPEND PROPERTY COMPILE_OPTIONS "/Oy-")
add_executable(OpenSMACX ${OPENSMACX_SOURCES})
add_subdirectory(src/uv)
add_subdirectory(src/unrecovered)
set_property(SOURCE src/unrecovered/movie_request.cpp APPEND PROPERTY COMPILE_OPTIONS "/Gy")

# RC creates icon group 101 and its nine images. LINK consumes the .res
# through the VC6 resource converter.
set(icon_res "${CMAKE_CURRENT_BINARY_DIR}/terranx.res")
set(rc_wrapper "${CMAKE_CURRENT_SOURCE_DIR}/recovery/environment/vc6-rc")
configure_file(src/terranx.ico terranx.ico COPYONLY)
configure_file(src/terranx.rc terranx.rc COPYONLY)
add_custom_command(OUTPUT "${icon_res}"
    COMMAND "${CMAKE_COMMAND}" -E env "VC6_ROOT=${VC6_ROOT}"
            "${rc_wrapper}" /fo terranx.res terranx.rc
    DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/terranx.ico"
            "${CMAKE_CURRENT_BINARY_DIR}/terranx.rc"
            "${rc_wrapper}" "${VC6_ROOT}/BIN/RC.EXE"
    VERBATIM)
# The original names the module in an empty PE export directory. Pass RC
# output after the compiled objects, before LINK generates the export object.
configure_file(src/terranx.def terranx.def COPYONLY)
add_custom_target(terranx_resources DEPENDS "${icon_res}")
add_dependencies(OpenSMACX terranx_resources)
set_property(TARGET OpenSMACX APPEND PROPERTY LINK_DEPENDS
    "${CMAKE_CURRENT_BINARY_DIR}/terranx.def" "${icon_res}")
target_link_options(OpenSMACX PRIVATE "/DEF:terranx.def" "terranx.res")

# LINK's ICF tie order depends on its host CRT's qsort. Isolate that DLL
# from CL, the shared Wine prefix and the application's runtime.
find_file(VC6_LINK_CRT MSVCRT.DLL
    PATHS "${VC6_ROOT}/BIN" "$ENV{HOME}/opt/vc6-work/setup/OS/SYSTEM"
    NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH
    DOC "June 1998 VC6 media OS/SYSTEM/MSVCRT.DLL for LINK")
if(VC6_LINK_CRT)
    file(SHA256 "${VC6_LINK_CRT}" link_crt_hash)
    if(NOT link_crt_hash STREQUAL "fb6260b07c05bdbcb6928156da514be5b6b69f095b335692ba46c561d85bd5f8")
        message(FATAL_ERROR "Unexpected linker CRT. Set VC6_LINK_CRT to the June 1998 DLL or empty to use Wine.")
    endif()
    set(link_dir "${CMAKE_CURRENT_BINARY_DIR}/vc6-link-runtime")
    configure_file("${VC6_LINK_CRT}" "${link_dir}/MSVCRT.DLL" COPYONLY)
    foreach(tool LINK.EXE MSPDB60.DLL CVTRES.EXE)
        configure_file("${VC6_ROOT}/BIN/${tool}" "${link_dir}/${tool}" COPYONLY)
        set_property(TARGET OpenSMACX APPEND PROPERTY LINK_DEPENDS "${link_dir}/${tool}")
    endforeach()
    set_property(TARGET OpenSMACX APPEND PROPERTY LINK_DEPENDS "${link_dir}/MSVCRT.DLL")
    target_link_options(OpenSMACX PRIVATE
        "$<$<CONFIG:Release,RelWithDebInfo>:--vc6-link-runtime>")
else()
    message(WARNING "Using Wine's default linker CRT. Release function placement will differ.")
endif()

# Table generation is source-only. Recovery also verifies every generated
# value against the pinned executable before publishing the includes.
find_program(OPENSMACX_UV_EXECUTABLE NAMES uv REQUIRED)
option(OPENSMACX_VERIFY_TABLES "Verify generated data against the pinned executable" ON)
set(table_reference "")
if(OPENSMACX_VERIFY_TABLES)
    set(default_image "${CMAKE_CURRENT_SOURCE_DIR}/.opensmacx/game/terranx_original.exe")
    if(DEFINED ENV{OPENSMACX_IMAGE})
        set(default_image "$ENV{OPENSMACX_IMAGE}")
    endif()
    set(OPENSMACX_ORIGINAL_IMAGE "${default_image}" CACHE FILEPATH "Pinned original for verification")
    if(NOT EXISTS "${OPENSMACX_ORIGINAL_IMAGE}")
        message(FATAL_ERROR "Missing table reference: ${OPENSMACX_ORIGINAL_IMAGE}")
    endif()
    set(table_reference "${OPENSMACX_ORIGINAL_IMAGE}")
endif()
set(OPENSMACX_TERRAIN_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/build/recovery/preparation/terrain-data")
execute_process(
    COMMAND "${OPENSMACX_UV_EXECUTABLE}" run --project "${CMAKE_CURRENT_SOURCE_DIR}" python -c
        "import sys; from pathlib import Path; from runpy import run_path; run_path(sys.argv[1])['project_initializers'](Path(sys.argv[2]), Path(sys.argv[3]) if sys.argv[3] else None, Path(sys.argv[4]))"
        "${CMAKE_CURRENT_SOURCE_DIR}/recovery/terrain_data.py" "${CMAKE_CURRENT_SOURCE_DIR}"
        "${table_reference}" "${OPENSMACX_TERRAIN_DIRECTORY}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    RESULT_VARIABLE OPENSMACX_TERRAIN_RESULT ERROR_VARIABLE OPENSMACX_TERRAIN_ERROR)
if(NOT OPENSMACX_TERRAIN_RESULT EQUAL 0)
    message(FATAL_ERROR "Table generation failed: ${OPENSMACX_TERRAIN_ERROR}")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${table_reference}" "${CMAKE_CURRENT_SOURCE_DIR}/src/IMAGE_PIN"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/game.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/mapwin.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/interface_assets.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/mapwin_terrain.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/map.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/map_grid.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/uv/movie_media_decoder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/caviar/caviar_angles.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/jackal/graphicwin.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/recovery/terrain_data.py")
target_include_directories(OpenSMACX PRIVATE "${OPENSMACX_TERRAIN_DIRECTORY}" src/uv)
target_include_directories(uv PRIVATE "${OPENSMACX_TERRAIN_DIRECTORY}")
target_include_directories(caviar PRIVATE "${OPENSMACX_TERRAIN_DIRECTORY}")
target_include_directories(jackal PRIVATE "${OPENSMACX_TERRAIN_DIRECTORY}")

target_compile_definitions(OpenSMACX PRIVATE
    $<$<CONFIG:Debug>:BUILD_DEBUG>
)
# Stable logical TU identity and guarded /Brepro are shared with recovery
# recipes. VC6 otherwise time-seeds anonymous names and can reorder global
# storage between identical compilations. The wrapper refuses macro changes.
# PCH reuse cannot establish the fresh preprocessing evidence this requires.
target_compile_options(OpenSMACX PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:--repro-root=${CMAKE_CURRENT_SOURCE_DIR}>")
# `dxguid` carries the IIDs `Buffer::init` names - without it the link fails
# with `unresolved external symbol _IID_IDirectDrawSurface`, measured. It used
# to be a `#pragma comment(lib, "dxguid.lib")` in buffer.cpp, "so the
# dependency sits beside the code that needs it"; the Winmm pragma that
# comment cited as precedent turned out to be redundant with this line, so
# the precedent was one entry that did nothing.
# `ddraw` carries `DirectDrawCreate`, which `DDInit::init` names. It was a
# `#pragma comment(lib, "ddraw.lib")` in window.cpp for the same stated reason
# dxguid's was in buffer.cpp - "so the dependency sits beside the code that
# needs it" - and it belongs here for the same reason that one moved: a link
# input is the build's business, and a pragma hides it from anyone reading
# the build.

# The uV movie constants at 0x0066FBF0 precede the DirectDraw interface
# IDs at 0x0066FC28. The original .rdata import names put Jackal's GDI
# references on the second library scan and its multimedia calls on the
# first. Scanning Jackal between gdi32 and winmm reproduces all eleven DLL
# name offsets relative to the original descriptor array.
# `oldnames` stands before `dsound`: its alias objects have empty code sections
# aligned to 16, and the original pads to 16 (two int3 at 0x006501EE) right
# before the DirectSoundCreate stub. As a default library it would be scanned
# after comdlg32 and leave no padding there.
target_link_libraries(OpenSMACX PRIVATE
    advapi32 shell32 uv_unrecovered uv dxguid ddraw dplayx kernel32 user32 gdi32 jackal winmm vfw32
    libcmt oldnames dsound comdlg32)

# `/MAP /MAPINFO:LINES` is the only debug format in this toolchain that gdb can
# be taught to read. VC6's own three cannot be: the PDB is 2.0 (`JG`, which
# LLVM's reader refuses), the CodeView in `.debug$S` is signature 2 (LLVM
# handles 4), and `/debugtype:coff` segfaults gdb 15.1 on `file` alone -
# measured, all three. The map carries every public with its final address and,
# with `/MAPINFO:LINES`, a line table per source, which is what
# `recover debug-sidecar` turns into an ELF gdb loads beside a live winedbg.
# It is a side file: the linked bytes are the same with it and without.
target_link_options(OpenSMACX PRIVATE
    "/MAP:${CMAKE_CURRENT_BINARY_DIR}/OpenSMACX.map" "/MAPINFO:LINES"
    # The original retains absolute-pointer fixups. VC6's nonincremental
    # Release link otherwise drops them even when instruction operands agree.
    "/FIXED:NO"
    # The Caviar renderers patch their own immediates (src/caviar/caviar_part_*.asm,
    # src/caviar/caviar_shadow_*.asm): the original's _SELFMOD section is execute,
    # read and write (0xE0000020).
    "/SECTION:_SELFMOD,ERW"
    # Capture final-pass input labels separately from the debugger map. The
    # compiler wrapper owns this output; the recovery package parses it.
    "/VERBOSE" "--link-diagnostics=${CMAKE_CURRENT_BINARY_DIR}/OpenSMACX.link.log")

# The sidecar is DERIVED FROM THE LINK, so it is built by it. Left as a command
# to remember, it goes stale the moment anything moves, and a stale one is
# worse than none: gdb reads it without complaint and reports names for the
# addresses of an older build. It reads the executable, map and objects from
# this build. Source path mapping and frame-base guarantees are toolchain policy,
# not assumptions in the portable package; only Debug explicitly retains EBP.
add_custom_command(TARGET OpenSMACX POST_BUILD
    COMMAND "${OPENSMACX_UV_EXECUTABLE}" run --project "${CMAKE_CURRENT_SOURCE_DIR}"
            recover debug-sidecar
            --exe "$<TARGET_FILE:OpenSMACX>"
            --map "${CMAKE_CURRENT_BINARY_DIR}/OpenSMACX.map"
            --out "${CMAKE_CURRENT_BINARY_DIR}/OpenSMACX.sym"
            --build-root "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles"
            --comp-dir "${CMAKE_CURRENT_SOURCE_DIR}"
            --path-map "z:/=/"
            --frame-base "$<IF:$<CONFIG:Debug>,ebp,none>"
            --summary
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/OpenSMACX.sym"
    COMMENT "Building the gdb sidecar"
    VERBATIM)

# The shipped image was patched after it was linked (the `RECOVERY_IMAGE_PATCH`
# declarations in the source: instructions overwritten with nops in the file).
# Reproducing the shipped file therefore has the same second step. It writes
# OpenSMACX.patched.exe and leaves OpenSMACX.exe as the linker produced it:
# the MAP, the sidecar, the link observation and the linked recovery checks
# describe the linker's output, and the patcher itself must find the compiled
# instructions (not an earlier run's nops) to verify what it replaces. The
# source declarations are the only list. Patches are independent: a patch
# whose built bytes are not complete instructions covering its span is refused
# alone, the step prints the refused list, and the output holds the patches
# that verified (it is removed only when none did). A refusal fails the build
# only with -DOPENSMACX_REQUIRE_IMAGE_PATCHES=ON (exit 2: some refused, 1:
# nothing written), so reworking a patched function's body never stops the
# application from building and linking, nor withholds the other patches.
option(OPENSMACX_REQUIRE_IMAGE_PATCHES
       "Fail the build when a declared post-link image patch cannot be applied" OFF)
add_custom_command(TARGET OpenSMACX POST_BUILD
    COMMAND "${OPENSMACX_UV_EXECUTABLE}" run --project "${CMAKE_CURRENT_SOURCE_DIR}"
            recover apply-image-patches
            --root "${CMAKE_CURRENT_SOURCE_DIR}"
            --exe "$<TARGET_FILE:OpenSMACX>"
            --map "${CMAKE_CURRENT_BINARY_DIR}/OpenSMACX.map"
            --out "${CMAKE_CURRENT_BINARY_DIR}/OpenSMACX.patched.exe"
            # The shipped COFF and export headers both record 1999-12-20 20:30:55 UTC.
            # VC6 /Brepro still writes wall time in the export directory.
            --pe-timestamp 0x385e91ff
            # The shipped .rsrc extends beyond its 0x53d8 directory by
            # this ownership notice fragment (70 bytes, no terminator).
            --resource-tail "property of their respective owners"
            --summary
            "$<IF:$<BOOL:${OPENSMACX_REQUIRE_IMAGE_PATCHES}>,--summary,--warn-only>"
    # The shipped file's import table was rewritten after the link. The script
    # does the same to ours, from our own import table.
    COMMAND "${OPENSMACX_UV_EXECUTABLE}" run --project "${CMAKE_CURRENT_SOURCE_DIR}"
            python "${CMAKE_CURRENT_SOURCE_DIR}/recovery/tools/protect_imports.py"
            "${CMAKE_CURRENT_BINARY_DIR}/OpenSMACX.patched.exe"
            "${CMAKE_CURRENT_BINARY_DIR}/OpenSMACX.patched.exe"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/OpenSMACX.patched.exe"
    COMMENT "Applying the declared post-link image patches"
    VERBATIM)

# `/subsystem:windows`, because the entry point is `WinMain` and not `main`.
# Left at the default the linker looks for `main`, finds only `_WinMain@16` and
# fails with LNK2001 - the property is what selects which of the two CRT entry
# stubs is pulled in.
#
# NO `CXX_STANDARD`. It said 11, which was never true of anything here: cl
# 12.00.8168 predates every `/std:` switch, this file already sets
# CMAKE_CXX_STANDARD_DEFAULT to nothing for that reason, and the C++11
# spellings the tree uses arrive as macros from src/vc6_compat.h. CMake could
# only honour it by passing a flag VC6 has never heard of, so with
# `CXX_STANDARD_REQUIRED YES` beside it the setting was one CMake upgrade away
# from failing the configure over a standard nothing was asking for.
set_target_properties(OpenSMACX PROPERTIES
    WIN32_EXECUTABLE ON
)

# VC6 is the only compiler, so its warning level is unconditional rather than
# a branch. The GNU warning set that used to sit here went with the toolchain.
#
# There is no module definition file any more. src/OpenSMACX.def was never
# linked here - every line in it was an ALIAS bridging an Itanium-mangled GCC
# symbol to the MSVC name the patched image imported, and cl 12.00.8168 emits
# the MSVC name directly - so it described symbols this build does not produce.
# It went with the DLL it served on 2026-08-13 (docs/RETIRED_ROUTES.md). Exports
# rest on __declspec(dllexport) alone and the export SET is not pinned; nothing
# in this build needs it pinned, because nothing imports by name.
target_compile_options(OpenSMACX PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4>)

# Optimized C++ profile, per source. The original was built without string
# pooling (/Gf, implied by /O2) almost everywhere: identical literals sit at
# separate addresses per use ("{"/"}" five times at 0x6868E0-0x686904 for
# netwin's draw_session_info, net_class's "Oh no!! Send failed!" at 0x697700
# and 0x697738, terraforming_actions' "space_sm.pcx" once per popp arm), and
# literal addresses are almost never shared between units, which link-wide
# merged /Gf COMDATs would be. A 2026-11-11 scan of every mapped function's
# literal pushes found unpooled evidence in 46 units, too few repeats to tell
# in 59, and pooled evidence only in the AnimaTek Caviar library
# (caviar_loader pushes "CPU not supported" from two functions and "No room
# for color table" twice in one through a single address each). The uV
# error tables independently show pooling via their initializer order. VC6
# has no /Gf-, so the expansion is spelled out. /Oy and /Oi (UV only) are part of it
# except in units whose own options disable them (/Oy-, /Oi-): both spellings
# together make VC6 warn D4025, which fails the reproducibility pass. The profile is prepended so each unit's own
# options (/Oy-, /Oi-, /Ob1, /Z7) still follow it.
#
# Keep ordinary functions together in each object. /Gy lets /OPT:REF
# discard mapped bodies and 15 imports, including DirectDrawEnumerateA.
# The per-function measurement recipes still request /Gy to isolate COFF
# subjects. The Release MAP shows which bodies survive the application link.
function(opensmacx_apply_optimization target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "POOLED;NO_INTRINSICS" "" "")
    get_target_property(target_sources ${target} SOURCES)
    get_target_property(target_dir ${target} SOURCE_DIR)
    set(optimized "$<CONFIG:Release,RelWithDebInfo>")
    foreach(source IN LISTS target_sources)
        if(NOT source MATCHES "\\.cpp$")
            continue()
        endif()
        cmake_path(ABSOLUTE_PATH source BASE_DIRECTORY "${target_dir}" OUTPUT_VARIABLE absolute)
        get_property(existing SOURCE "${absolute}" TARGET_DIRECTORY ${target} PROPERTY COMPILE_OPTIONS)
        if(absolute MATCHES "/src/uv/[^/]+[.]cpp$")
            # The uV player uses intrinsics and only explicit inlining.
            # /Gf emits the 101 DirectDraw and setup strings in reverse
            # initializer order, followed by the lookup fallback literal.
            set(profile /Og /Oi /Ot /Oy /Gs /Gf /Ob1)
        elseif(arg_POOLED AND existing MATCHES "--compiler=vc5sp3")
            # /O2 also implies /Gy on VC5. The explicit expansion keeps the
            # four Caviar blitters following the two callback setup routines.
            set(profile /Og /Oi /Ot /Oy /Gs /Gf)
        elseif(arg_POOLED)
            set(profile /O2 /Ob2)
        else()
            set(profile /Og)
            # The game and Jackal were built without /Oi: the image calls the
            # CRT for every memcpy/memset/strlen/strcat/math call and has no
            # intrinsic expansion outside Caviar and UV (125 memcpy, 69
            # memset, 875 strlen calls; no repne scasb, fsqrt or fsin).
            if(NOT arg_NO_INTRINSICS AND NOT existing MATCHES "/Oi-")
                list(APPEND profile /Oi)
            endif()
            list(APPEND profile /Ot)
            if(NOT existing MATCHES "/Oy-")
                list(APPEND profile /Oy)
            endif()
            list(APPEND profile /Gs /Ob2)
        endif()
        set(options)
        foreach(flag IN LISTS profile)
            list(APPEND options "$<${optimized}:${flag}>")
        endforeach()
        set_property(SOURCE "${absolute}" TARGET_DIRECTORY ${target}
            PROPERTY COMPILE_OPTIONS ${options} ${existing})
    endforeach()
endfunction()
opensmacx_apply_optimization(OpenSMACX NO_INTRINSICS)
opensmacx_apply_optimization(jackal NO_INTRINSICS)
opensmacx_apply_optimization(uv)
opensmacx_apply_optimization(caviar POOLED)



install(TARGETS OpenSMACX
    RUNTIME DESTINATION .
    LIBRARY DESTINATION .
    ARCHIVE DESTINATION lib
)

# CMake builds the application. The installed recovery package owns verification:
# `uv run recover check --image <original>`; build success alone is not acceptance.
