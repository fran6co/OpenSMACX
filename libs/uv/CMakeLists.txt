# EA UK's uV/uV2 movie player library ("Play uV/uV2 Version 1.50, Martin
# Griffiths, Electronic Arts UK 1997", at 0x00691F08 just before its data).
# Image boundary: 0x005C9EC0..0x005D44FB, directly after the last game object.
# Direct objects reorder the Rich records and change which game COMDATs
# survive identical code folding. Preserve the archive boundary.
#
# Four of its files are assembly; portable/ has them in C++.
if(OPENSMACX_PORTABLE)
    set(UV_ADPCM portable/movie_media_adpcm.cpp)
    set(UV_IDCT portable/movie_media_idct.cpp)
    set(UV_DECODER portable/movie_media_decoder_uv.cpp)
    set(UV_OUTPUT portable/movie_media_output.cpp)
else()
    set(UV_ADPCM movie_media_adpcm.asm)
    set(UV_IDCT movie_media_idct.asm)
    set(UV_DECODER movie_media_decoder_uv.asm)
    set(UV_OUTPUT movie_media_output.asm)
endif()
add_library(uv STATIC
    movie_media.cpp
    ${UV_ADPCM}
    ${UV_IDCT}
    movie_media_hresult.cpp
    ${UV_DECODER}
    movie_media_decoder.cpp
    movie_media_decoder_g6.cpp
    ${UV_OUTPUT})
opensmacx_inline_assembly(uv libs/uv)

# The other builds set their options in runtime/wasm/CMakeLists.txt.
if(OPENSMACX_HISTORICAL_RECONSTRUCTION)
    # LINK 6 searches an archive by unresolved symbol, ignoring member order.
    # Express the observed player, ADPCM, IDCT, HRESULT and transform sequence
    # using existing entry points. All five members are also pulled without
    # /INCLUDE, but IDCT then follows the decoders. The remaining three members
    # follow naturally. The original mechanism for ordering them is unknown.
    target_link_options(uv INTERFACE
        "$<$<CONFIG:Release>:/INCLUDE:_media_is_playing>"
        "$<$<CONFIG:Release>:/INCLUDE:?media_decode_ima_stereo@@YAXPAEPAFHPAH2@Z>"
        "$<$<CONFIG:Release>:/INCLUDE:?decode_coefficients@movie_decoder_huffman@@YAHXZ>"
        "$<$<CONFIG:Release>:/INCLUDE:@media_hresult_text@4>"
        "$<$<CONFIG:Release>:/INCLUDE:?media_decode_tile_16@@YAXPAEPAXH@Z>")

    opensmacx_recovered_sources(uv)
    opensmacx_force_compat_header(uv)
    # The player uses intrinsics and only explicit inlining. /Gf emits the 101
    # DirectDraw and setup strings in reverse order, then the lookup fallback.
    opensmacx_release_options(uv /Og /Oi /Ot /Oy /Gs /Gf /Ob1)
    target_include_directories(uv PRIVATE "${PROJECT_SOURCE_DIR}/libs/jackal" "${OPENSMACX_TABLES_DIR}")

    # The decoder's C owners 0x005D3980..0x005D4231 carry Pentium Pro instruction
    # scheduling; 0x005D2E00, 0x005D2E70 and 0x005D35B0 measure closer without it
    # (all three live in movie_media_decoder.cpp). The split unit is an inferred
    # boundary, not a historical filename.
    set_source_files_properties(movie_media_decoder_g6.cpp PROPERTIES COMPILE_OPTIONS "/G6")

    add_subdirectory(unrecovered)
endif()
