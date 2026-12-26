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
# objects. A single archive reproduces the relative order of SP3 C++
# and C records in the Rich header and the interleaved extraction of
# toolkit and vendor members. The original member order is inferred.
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
    text.cpp palette.cpp mci_video.cpp filefind.cpp whitespace.cpp
    basepop.cpp scroll.cpp basebutton.cpp flatbutton.cpp
    stringlist.cpp dialog.cpp listbox.cpp radiobut.cpp checkbox.cpp
    spritebox.cpp editgroup.cpp dialogs.cpp filewin.cpp editbox.cpp time.cpp
    strings.cpp labels.cpp caviar.cpp
    font.cpp texture.cpp imagebutton.cpp
    random.cpp parse.cpp log.cpp polygon.cpp graphics_language.cpp
    # The Mac build groups integer conversion and quick_root with the general
    # helpers. The Windows image places the media check between RGB_to_HSV
    # and quick_root in that same run.
    popup_api.cpp filemap.cpp general.cpp stringbox.cpp
    flic.cpp
    buttongroup.cpp autosound.cpp pushbutton.cpp directdraw.cpp
    jackal.cpp jackal_version.cpp net_class.cpp checkbutton.cpp net_fifo.cpp vector.cpp
    env_open.cpp filebox.cpp texheap.cpp ddinit.cpp video.cpp cursor.cpp
    trig.cpp net_session_picker.cpp video_queue.cpp)
# JACKAL.LIB was built with the VC6 SP3 back end (build 8447), the game with
# RTM (8168): the image's Rich header has 66 C++ objects at 8447 beside 126 at
# 8168, and a paired whole-tree screen (2026-11-21) lost no Jackal function
# under SP3 and gained ClassList<JackalVoiceRx>::add 0x00633180, while the
# application lost 30. The wrapper's explicit recipe option selects the SP3
# BIN (cmake/toolchain/wine.py, ~/opt/vc6sp3/PROVENANCE.md).
opensmacx_recovered_sources(jackal)
opensmacx_force_compat_header(jackal)
target_include_directories(jackal PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
    "$<TARGET_PROPERTY:caviar,INTERFACE_INCLUDE_DIRECTORIES>"
    "$<TARGET_PROPERTY:zlib,INTERFACE_INCLUDE_DIRECTORIES>")
get_target_property(_jackal_sources jackal SOURCES)
set_property(SOURCE ${_jackal_sources} APPEND PROPERTY COMPILE_OPTIONS "--compiler=vc6sp3")
target_include_directories(jackal PRIVATE "${OPENSMACX_TABLES_DIR}")
# As the game: no string pooling, no intrinsics (see game/CMakeLists.txt).
opensmacx_release_options(jackal /Og /Ot /Oy /Gs /Ob2)
target_sources(jackal PRIVATE $<TARGET_OBJECTS:caviar> $<TARGET_OBJECTS:zlib>)

# Native member-reference verification needs these owners' actual CodeView types.
# Qualified /Z7 controls preserve their runtime code, data, EH and FPO content.
set_property(SOURCE checkbox.cpp radiobut.cpp filewin.cpp palette.cpp
    strings.cpp labels.cpp buffer.cpp caviar.cpp log.cpp sprite.cpp texheap.cpp
    ddinit.cpp filefind.cpp whitespace.cpp parse.cpp trig.cpp menu.cpp window.cpp mem_get.cpp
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
