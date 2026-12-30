# The libraries in the game, for both kinds of build.

# VC6 has only the assembly: its result must be the original's. The builds for the systems of today have only the C++:
# they come without an assembler, and later versions are not for 32-bit Intel processors.
if(OPENSMACX_HISTORICAL_RECONSTRUCTION)
    set(portable OFF)
else()
    set(portable ON)
endif()
option(OPENSMACX_PORTABLE_LIBS "Use the C++ in portable/ in place of the assembly of uV and Caviar" ${portable})
if(OPENSMACX_PORTABLE_LIBS AND OPENSMACX_HISTORICAL_RECONSTRUCTION)
    message(FATAL_ERROR "The original has the assembly. OPENSMACX_PORTABLE_LIBS needs "
                        "-DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF.")
elseif(NOT OPENSMACX_PORTABLE_LIBS AND NOT OPENSMACX_HISTORICAL_RECONSTRUCTION)
    message(FATAL_ERROR "Only the VC6 build has an assembler. Leave OPENSMACX_PORTABLE_LIBS on.")
endif()

add_subdirectory(zlib)
add_subdirectory(caviar)
add_subdirectory(jackal)
add_subdirectory(uv)
