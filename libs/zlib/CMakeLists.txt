# zlib 1.0.2, unmodified. Jackal's archive takes these objects.
add_library(zlib OBJECT
    adler32.c compress.c deflate.c infblock.c infcodes.c inffast.c
    inflate.c inftrees.c infutil.c trees.c uncompr.c zutil.c)

# The other builds set their options in runtime/wasm/CMakeLists.txt.
if(OPENSMACX_HISTORICAL_RECONSTRUCTION)
    target_include_directories(zlib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(zlib PRIVATE --compiler=vc6sp3 /W0 $<$<NOT:$<CONFIG:Debug>>:/Ob1>)
endif()
