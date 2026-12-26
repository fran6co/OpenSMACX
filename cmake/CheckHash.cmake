# cmake -DFILE=<path> -DEXPECTED=<sha256> -DMODE=<ERROR|WARN> -P CheckHash.cmake
file(SHA256 "${FILE}" actual)
if(actual STREQUAL EXPECTED)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E echo "Identical to the original game: ${FILE}")
elseif(MODE STREQUAL "ERROR")
    message(FATAL_ERROR "The result differs from the original game.\n"
            "  original ${EXPECTED}\n  this     ${actual}\n"
            "The program is there and may work:\n  ${FILE}\n"
            "To build changed source, configure with -DOPENSMACX_HASH_CHECK=WARN.")
else()
    message(WARNING "The result differs from the original game: ${FILE}")
endif()
