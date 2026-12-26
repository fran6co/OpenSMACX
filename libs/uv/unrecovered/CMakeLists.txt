# Invented filler for library code that the original link dropped, not recovered
# source. Everything here is droppable, so no byte of it reaches the executable.
# movie_request.cpp belongs to the application target; see the parent list. The
# caviar_*_dropped.inc files are included by the Caviar sources they belong to.

# The lost movie library object was loaded before the movie player's own first
# object, so it needs an archive ahead of uv.
add_library(uv_unrecovered STATIC movie_stream_open.cpp)
opensmacx_recovered_sources(uv_unrecovered)
opensmacx_force_compat_header(uv_unrecovered)
target_compile_options(uv_unrecovered PRIVATE "/Gy"
    "$<$<CONFIG:Release,RelWithDebInfo>:/O2>")
