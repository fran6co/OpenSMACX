# EA UK's uV/uV2 movie player library ("Play uV/uV2 Version 1.50, Martin
# Griffiths, Electronic Arts UK 1997", at 0x00691F08 just before its data).
# Image boundary: 0x005C9EC0..0x005D44FB, directly after the last game object.
# The decoder contributions follow the player in this order. Ordinary
# archive extraction pulls the IDCT kernels after their callers instead.
# Keep these third-party inputs together at the end of the game objects.
target_sources(OpenSMACX PRIVATE
    movie_media.cpp
    movie_media_adpcm.asm
    movie_media_idct.asm
    movie_media_hresult.cpp
    movie_media_decoder_uv.asm
    movie_media_decoder.cpp
    movie_media_decoder_g6.cpp
    movie_media_output.asm)

# Native member-reference verification needs this owner's CodeView types.
set_property(SOURCE movie_media.cpp TARGET_DIRECTORY OpenSMACX APPEND PROPERTY COMPILE_OPTIONS "/Z7")
# The decoder's C owners 0x005D3980..0x005D4231 carry Pentium Pro instruction
# scheduling; 0x005D2E00, 0x005D2E70 and 0x005D35B0 measure closer without it
# (all three live in movie_media_decoder.cpp). The split unit is an inferred
# boundary, not a historical filename.
set_source_files_properties(movie_media_decoder_g6.cpp TARGET_DIRECTORY OpenSMACX PROPERTIES COMPILE_OPTIONS "/G6")
