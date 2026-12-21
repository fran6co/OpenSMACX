# JACKAL.LIB, Firaxis's GUI/system toolkit: reconstructed code that stays in
# recovery scope, not under the vendor exclusion.
#
# Membership is image evidence, not filenames:
# - Library members follow every game object in .text. Jackal starts with
#   mem_get at 0x005D4510, after the uV library and ddraw.lib's
#   DirectDrawCreate thunk, and ends before vfw32.lib's thunks and the CRT at
#   0x00644DC0.
# - The data and bss contributions follow the same order.
#
# The original archive also held the AnimaTek Caviar (VC5) and zlib 1.0.2
# objects. In the image their members interleave with Jackal's in
# dependency-resolution waves, which LINK produces only within one archive.
# Keep the compiler settings on the individual object targets. The linker
# searches the geometry object with the visual controls and the remaining
# AnimaTek and zlib objects with the final group.
#
# The member list is in image order (each unit's main .text run, tumap.py);
# LINK takes archive members by need, so the order records the evidence and
# does not reproduce the layout.
#
# Where a member's header-inline copies landed in game objects, the copies stay
# measured in game units: a compile_context fact, or a small src/ residual for
# bodies that are still out of line.
add_library(jackal STATIC
    mem_get.cpp heap.cpp net_lists.cpp graphicwin.cpp buffer.cpp sprite.cpp
    window.cpp pulldown.cpp spot.cpp menu.cpp win_input.cpp
    text.cpp palette.cpp mci_video.cpp filefind.cpp
    basepop.cpp scroll.cpp basebutton.cpp flatbutton.cpp
    stringlist.cpp dialog.cpp listbox.cpp radiobut.cpp checkbox.cpp
    spritebox.cpp editgroup.cpp dialogs.cpp filewin.cpp editbox.cpp time.cpp
    strings.cpp caviar.cpp)

# Reconstruct the extraction boundary after Caviar (0x616AA0..0x618EA0).
# BaseWin's generated cleanup references ~Font before its constructor calls
# Caviar. A single archive therefore puts Font's 0x7B0 bytes before Caviar.
# These search boundaries reproduce layout. The historical archive count is unknown.
add_library(jackal_visual STATIC
    font.cpp texture.cpp imagebutton.cpp
    random.cpp parse.cpp log.cpp polygon.cpp graphics_language.cpp
    popup_api.cpp filemap.cpp general.cpp stringbox.cpp
    flic.cpp)

# Datalink constructs Flic first, but VC6 lists the ButtonGroup constructor
# first in COFF. Finish the visual group before resolving ButtonGroup.
add_library(jackal_tail STATIC
    buttongroup.cpp autosound.cpp pushbutton.cpp directdraw.cpp
    jackal.cpp net_class.cpp checkbutton.cpp net_fifo.cpp vector.cpp
    env_open.cpp filebox.cpp texheap.cpp ddinit.cpp video.cpp cursor.cpp
    trig.cpp net_session_picker.cpp video_queue.cpp)
# JACKAL.LIB was built with the VC6 SP3 back end (build 8447), the game with
# RTM (8168): the image's Rich header has 66 C++ objects at 8447 beside 126 at
# 8168, and a paired whole-tree screen (2026-11-21) lost no Jackal function
# under SP3 and gained ClassList<JackalVoiceRx>::add 0x00633180, while the
# application lost 30. The wrapper's explicit recipe option selects the SP3
# BIN (recovery/environment/wine.py, ~/opt/vc6sp3/PROVENANCE.md).
foreach(part IN ITEMS jackal jackal_visual jackal_tail)
    target_include_directories(${part} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
    get_target_property(_jackal_sources ${part} SOURCES)
    set_property(SOURCE ${_jackal_sources} APPEND PROPERTY COMPILE_OPTIONS "--compiler=vc6sp3")
    target_compile_definitions(${part} PRIVATE $<$<CONFIG:Debug>:BUILD_DEBUG>)
    target_compile_options(${part} PRIVATE /W4 "--repro-root=${PROJECT_SOURCE_DIR}")
endforeach()
# Firaxis's Caviar wrapper (caviar.cpp) drives the AnimaTek library and
# includes its headers.
set(geometry_object "/caviar_geometry[.]cpp[.]obj$")
target_sources(jackal_visual PRIVATE "$<FILTER:$<TARGET_OBJECTS:caviar>,INCLUDE,${geometry_object}>")
# The CPU detector and raster kernels follow the session picker. Resolving
# the preference override in the same archive pulls the detector before Cursor.
set(angle_object "/caviar_angles[.]cpp[.]obj$")
set(renderer_objects "/caviar_(cpu|raster)[.]cpp[.]obj$")
target_sources(jackal_tail PRIVATE "$<FILTER:$<TARGET_OBJECTS:caviar>,EXCLUDE,${geometry_object}|${renderer_objects}|${angle_object}>")
add_library(caviar_renderer STATIC "$<FILTER:$<TARGET_OBJECTS:caviar>,INCLUDE,${renderer_objects}>")
set_target_properties(caviar_renderer PROPERTIES LINKER_LANGUAGE CXX)
target_link_libraries(jackal_tail PUBLIC caviar_renderer)
target_include_directories(jackal_tail PUBLIC "$<TARGET_PROPERTY:caviar,INTERFACE_INCLUDE_DIRECTORIES>")
# The two streams precede the CPU detector, while the transitive zlib
# dependencies start after the raster routines.
set(stream_objects "/(compress|uncompr|deflate|inflate)[.]c[.]obj$")
target_include_directories(jackal_tail PUBLIC "$<TARGET_PROPERTY:zlib,INTERFACE_INCLUDE_DIRECTORIES>")
target_sources(jackal_tail PRIVATE "$<FILTER:$<TARGET_OBJECTS:zlib>,INCLUDE,${stream_objects}>")
# The renderer references its angle rows before the block inflater pulls
# in the Huffman trees. Keep both dependencies in the same archive search.
add_library(jackal_support STATIC
    "$<FILTER:$<TARGET_OBJECTS:caviar>,INCLUDE,${angle_object}>"
    "$<FILTER:$<TARGET_OBJECTS:zlib>,EXCLUDE,${stream_objects}>")
set_target_properties(jackal_support PROPERTIES LINKER_LANGUAGE CXX)
target_link_libraries(jackal_tail PUBLIC jackal_support)
target_link_libraries(jackal_visual PUBLIC jackal_tail)
target_link_libraries(jackal PUBLIC jackal_visual)

# Native member-reference verification needs these owners' actual CodeView types.
# Qualified /Z7 controls preserve their runtime code, data, EH and FPO content.
set_property(SOURCE checkbox.cpp radiobut.cpp filewin.cpp palette.cpp
    strings.cpp buffer.cpp caviar.cpp log.cpp sprite.cpp texheap.cpp
    ddinit.cpp filefind.cpp parse.cpp trig.cpp menu.cpp window.cpp mem_get.cpp
    env_open.cpp general.cpp net_class.cpp net_lists.cpp
    APPEND PROPERTY COMPILE_OPTIONS "/Z7")
# Buffer's original hline5E1B94 and init5D77C3 call the CRT memset.
# Keep memory-call selection at TU scope; this is an evidence-led build policy,
# not proof of the original command line. Source byte loops retain inline fills.
set_property(SOURCE buffer.cpp APPEND PROPERTY COMPILE_OPTIONS "/Oi-")
# Preserve original out-of-line close/bit-helper calls in this owner.
# This optimized matching exception must not override Debug's /Ob0.
set_property(SOURCE pulldown.cpp
    APPEND PROPERTY COMPILE_OPTIONS "$<$<NOT:$<CONFIG:Debug>>:/Ob1>")
