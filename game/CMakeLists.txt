# Alpha Centauri itself. The order of the sources is the order LINK places them
# in, so it is part of matching the original.
set(GAME_SOURCES
    stringstruct.cpp
    amenu.cpp
    amovie.cpp
    apopup.cpp
    asave.cpp
    basewin.cpp
    battlewin.cpp
    colortables.cpp
    councwin.cpp
    credits.cpp
    datalink.cpp
    deswin.cpp
    diplopop.cpp
    diplowin.cpp
    energy.cpp
    fx.cpp
    hallfame.cpp
    help.cpp
    help_dialog.cpp
    icons.cpp
    infowin.cpp
    interface.cpp
    interlude.cpp
    main.cpp
    console_menu_policy.cpp
    mapwin.cpp
    messagewin.cpp
    monument.cpp
    multiwin.cpp
    netmsg.cpp
    netwin.cpp
    newtechwin.cpp
    picktech.cpp
    pickwin.cpp
    planwin.cpp
    popup.cpp
    prefwin.cpp
    prodpicker.cpp
    quayle.cpp
    reports.cpp
    setupwin.cpp
    socwin.cpp
    statwin.cpp
    textcolor.cpp
    tutor.cpp
    uv2player.cpp
    vehdraw.cpp
    worldwin.cpp
    node.cpp
    sounddevice.cpp
    sound.cpp
    terraforming_actions.cpp
    console_commands.cpp
    alphanet.cpp
    base.cpp
    base_build.cpp
    battle.cpp
    bitmask.cpp
    aggression.cpp
    console.cpp
    control.cpp
    council.cpp
    cursors.cpp
    daemon.cpp
    danger.cpp
    faction.cpp
    draw.cpp
    faction_treaty.cpp
    enemy.cpp
    goals.cpp
    file_header.cpp
    veh.cpp
    init.cpp
    language.cpp
    lock.cpp
    lookup.cpp
    map_grid.cpp
    application_math.cpp
    message.cpp
    orders.cpp
    path.cpp
    basepop.cpp
    popmenu.cpp
    prefs.cpp
    probe.cpp
    vehicle_cost.cpp
    radius.cpp
    game.cpp
    score.cpp
    replaywin.cpp
    setup.cpp
    social.cpp
    sort.cpp
    stack.cpp
    tech.cpp
    rules_state.cpp
    interface_palette.cpp
    terran.cpp
    veh_queries.cpp
    world.cpp
    game_calendar.cpp
    map.cpp
    zoom.cpp
    gamma.cpp
    multidebug.cpp
    # Two original objects left only their count in the Rich header, as the usual
    # precompiled header sources do; these two are inferred from it. Jackal's is
    # here because LINK takes from a library only the objects something asks for.
    StdAfx.cpp
    "${PROJECT_SOURCE_DIR}/libs/jackal/stdafx.cpp"
    # A third object is known only from that count: an empty stand-in, not recovered.
    "${PROJECT_SOURCE_DIR}/libs/uv/unrecovered/unidentified_object.cpp"
    # Invented filler for lost library code, not recovered source. LINK drops all
    # of it. Last, so that no game object's place depends on it.
    "${PROJECT_SOURCE_DIR}/libs/uv/unrecovered/movie_request.cpp")

# The original keeps an ebp frame in every function of the game's own files.
# These few were built without it.
set(GAME_FRAMELESS_SOURCES
    node.cpp basepop.cpp rules_state.cpp StdAfx.cpp
    "${PROJECT_SOURCE_DIR}/libs/jackal/stdafx.cpp"
    "${PROJECT_SOURCE_DIR}/libs/uv/unrecovered/unidentified_object.cpp"
    "${PROJECT_SOURCE_DIR}/libs/uv/unrecovered/movie_request.cpp")
foreach(source IN LISTS GAME_SOURCES)
    if(source IN_LIST GAME_FRAMELESS_SOURCES)
        set_property(SOURCE ${source} APPEND PROPERTY COMPILE_OPTIONS
            "$<$<CONFIG:Release,RelWithDebInfo>:/Oy>")
    else()
        set_property(SOURCE ${source} APPEND PROPERTY COMPILE_OPTIONS "/Oy-")
    endif()
endforeach()

# The image emits ??_GHeapNew behind ClassList<StringStruct>::add, which VC6 does
# only when the headers come from a precompiled header. That it ends at
# graphicwin.h follows from the position alone (recovery/COMPILER_EVIDENCE.md).
set_property(SOURCE stringstruct.cpp APPEND PROPERTY COMPILE_OPTIONS "/Ycgraphicwin.h")

# Type information in the object, read by the recovery reference checks.
set_property(SOURCE
    init.cpp language.cpp prefs.cpp base.cpp base_build.cpp faction.cpp danger.cpp aggression.cpp
    score.cpp tutor.cpp file_header.cpp veh.cpp goals.cpp orders.cpp battle.cpp stack.cpp enemy.cpp
    sounddevice.cpp fx.cpp sound.cpp netmsg.cpp reports.cpp console.cpp statwin.cpp credits.cpp
    radius.cpp game.cpp control.cpp setup.cpp social.cpp sort.cpp colortables.cpp game_calendar.cpp
    icons.cpp interface.cpp map.cpp zoom.cpp map_grid.cpp mapwin.cpp cursors.cpp
    daemon.cpp prefwin.cpp newtechwin.cpp console_commands.cpp terraforming_actions.cpp world.cpp
    datalink.cpp deswin.cpp diplowin.cpp energy.cpp infowin.cpp messagewin.cpp netwin.cpp socwin.cpp
    vehdraw.cpp
    APPEND PROPERTY COMPILE_OPTIONS "/Z7")

set_property(SOURCE "${PROJECT_SOURCE_DIR}/libs/uv/unrecovered/movie_request.cpp"
    APPEND PROPERTY COMPILE_OPTIONS "/Gy")

add_executable(OpenSMACX WIN32 ${GAME_SOURCES})
opensmacx_recovered_sources(OpenSMACX)
opensmacx_force_compat_header(OpenSMACX)
target_include_directories(OpenSMACX PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${OPENSMACX_TABLES_DIR}" "${PROJECT_SOURCE_DIR}/libs/uv")
# No /O2: it implies /Gf, and the original does not pool the game's strings. No
# /Oi either: the original calls the CRT for memcpy, strlen and the like. No /Gy:
# with it LINK would drop functions and imports the original kept.
opensmacx_release_options(OpenSMACX /Og /Ot /Gs /Ob2)

# The module name. LINK runs in the top build folder and gets this and the
# resources by relative name, after the compiled objects.
configure_file(terranx.def "${PROJECT_BINARY_DIR}/terranx.def" COPYONLY)
set_property(TARGET OpenSMACX APPEND PROPERTY LINK_DEPENDS "${PROJECT_BINARY_DIR}/terranx.def")
target_link_options(OpenSMACX PRIVATE "/DEF:terranx.def")

if(OPENSMACX_ICON)
    configure_file(terranx.rc "${PROJECT_BINARY_DIR}/terranx.rc" COPYONLY)
    add_custom_command(OUTPUT "${PROJECT_BINARY_DIR}/terranx.res"
        COMMAND "${OPENSMACX_RC}" /fo terranx.res terranx.rc
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}"
        DEPENDS "${OPENSMACX_ICON}" "${PROJECT_BINARY_DIR}/terranx.rc" "${OPENSMACX_RC}"
        VERBATIM)
    add_custom_target(terranx_resources DEPENDS "${PROJECT_BINARY_DIR}/terranx.res")
    add_dependencies(OpenSMACX terranx_resources)
    set_property(TARGET OpenSMACX APPEND PROPERTY LINK_DEPENDS "${PROJECT_BINARY_DIR}/terranx.res")
    target_link_options(OpenSMACX PRIVATE "terranx.res")
endif()

# The order of the libraries is the order LINK scans them in:
# - dxguid follows uv: the movie constants precede the DirectDraw interface IDs.
# - jackal stands between gdi32 and winmm: the import names put its GDI calls on
#   the second scan of the libraries and its multimedia calls on the first.
# - oldnames precedes dsound: its empty 16-aligned sections leave the padding
#   the original has before the DirectSoundCreate stub.
target_link_libraries(OpenSMACX PRIVATE
    advapi32 shell32 uv_unrecovered uv dxguid ddraw dplayx kernel32 user32 gdi32 jackal winmm vfw32
    libcmt oldnames dsound comdlg32)

target_link_options(OpenSMACX PRIVATE
    # The map is read by the post-link patches, the recovery tools and the gdb sidecar.
    "/MAP:${PROJECT_BINARY_DIR}/OpenSMACX.map" "/MAPINFO:LINES"
    # The original keeps its relocations, which LINK would drop.
    "/FIXED:NO"
    # Caviar's renderers patch their own instructions.
    "/SECTION:_SELFMOD,ERW")

set_target_properties(OpenSMACX PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")

if(OPENSMACX_HISTORICAL_RECONSTRUCTION)
    # LINK sorts identical functions with its C runtime's qsort, so the runtime of
    # June 1998 decides which copy survives. It is used for LINK alone.
    set(link_dir "${PROJECT_BINARY_DIR}/vc6-link-runtime")
    foreach(tool LINKCRT/MSVCRT.DLL BIN/LINK.EXE BIN/MSPDB60.DLL BIN/CVTRES.EXE)
        get_filename_component(name "${tool}" NAME)
        configure_file("${VC6_ROOT}/${tool}" "${link_dir}/${name}" COPYONLY)
        set_property(TARGET OpenSMACX APPEND PROPERTY LINK_DEPENDS "${link_dir}/${name}")
    endforeach()
    target_link_options(OpenSMACX PRIVATE --vc6-link-runtime)

    # The shipped program was changed after it was linked. The same steps turn
    # OpenSMACX.exe, which stays as LINK wrote it, into OpenSMACX.patched.exe:
    # - RECOVERY_IMAGE_PATCH lines in the source: instructions overwritten with nops.
    # - Both headers record 1999-12-20 20:30:55 UTC.
    # - The resources end with this piece of an ownership notice.
    # - protect_imports.py: the import table was rewritten.
    # A patch that does not fit is only reported here; the comparison then fails.
    set(program "${PROJECT_BINARY_DIR}/OpenSMACX.patched.exe")
    add_custom_command(TARGET OpenSMACX POST_BUILD
        COMMAND ${OPENSMACX_RUN_PYTHON} -m match_recovery apply-image-patches
                --root "${PROJECT_SOURCE_DIR}"
                --exe "$<TARGET_FILE:OpenSMACX>"
                --map "${PROJECT_BINARY_DIR}/OpenSMACX.map"
                --out "${program}"
                --pe-timestamp 0x385e91ff
                --resource-tail "property of their respective owners"
                --summary --warn-only
        COMMAND ${OPENSMACX_RUN_PYTHON} "${PROJECT_SOURCE_DIR}/recovery/tools/protect_imports.py"
                "${program}"
                "${program}"
        BYPRODUCTS "${program}"
        COMMENT "Applying the declared post-link image patches"
        VERBATIM)

    add_custom_target(check_original ALL
        COMMAND "${CMAKE_COMMAND}" -DFILE=${program} -DEXPECTED=${OPENSMACX_ORIGINAL_SHA256}
                -P "${PROJECT_SOURCE_DIR}/cmake/CheckHash.cmake"
        DEPENDS OpenSMACX
        COMMENT "Comparing with the original"
        VERBATIM)
else()
    # Not to be taken for the original.
    set_target_properties(OpenSMACX PROPERTIES OUTPUT_NAME OpenSMACX-clang)
    set(program "$<TARGET_FILE:OpenSMACX>")
    # Midi::load returns a variable that it did not set. VC6 finds the filename
    # pointer there and stops; any value but zero does the same.
    set_property(SOURCE sound.cpp APPEND PROPERTY COMPILE_OPTIONS -ftrivial-auto-var-init=pattern)
    # Sets the header of a save, which game_data leaves unset.
    target_sources(OpenSMACX PRIVATE fwrite_workaround.cpp)
    set_property(SOURCE game.cpp APPEND PROPERTY COMPILE_DEFINITIONS fwrite=fwrite_workaround)
    # Keeps one copy of ~Dialogs for the units that only call it (dialogs.h).
    set_property(SOURCE apopup.cpp APPEND PROPERTY COMPILE_OPTIONS /Ob0)
endif()

# An ELF file with the names and lines of the map, which gdb loads beside winedbg.
option(OPENSMACX_DEBUG_SIDECAR "Write OpenSMACX.sym for gdb after every link" OFF)
if(OPENSMACX_DEBUG_SIDECAR)
    add_custom_command(TARGET OpenSMACX POST_BUILD
        COMMAND ${OPENSMACX_RUN_PYTHON} -m match_recovery debug-sidecar
                --exe "$<TARGET_FILE:OpenSMACX>"
                --map "${PROJECT_BINARY_DIR}/OpenSMACX.map"
                --out "${PROJECT_BINARY_DIR}/OpenSMACX.sym"
                --build-root "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles"
                --comp-dir "${PROJECT_SOURCE_DIR}"
                --path-map "z:/=/"
                --frame-base "$<IF:$<CONFIG:Debug>,ebp,none>"
                --summary
        BYPRODUCTS "${PROJECT_BINARY_DIR}/OpenSMACX.sym"
        COMMENT "Building the gdb sidecar"
        VERBATIM)
endif()

# Starts the program in the game's folder, where it also keeps its settings and
# saved games. Nothing is copied there.
if(OPENSMACX_GAME_DIR)
    find_program(OPENSMACX_WINE NAMES wine32 wine NO_CMAKE_FIND_ROOT_PATH DOC "Wine, able to run 32-bit programs")
    add_custom_target(run
        COMMAND "${OPENSMACX_WINE}" "${program}"
        DEPENDS OpenSMACX
        WORKING_DIRECTORY "${OPENSMACX_GAME_DIR}"
        USES_TERMINAL VERBATIM)
endif()

install(TARGETS OpenSMACX RUNTIME DESTINATION .)
