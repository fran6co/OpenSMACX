# cmake -DFILE=<path> -DEXPECTED=<sha256> -P CheckHash.cmake
file(SHA256 "${FILE}" actual)
if(NOT actual STREQUAL EXPECTED)
    message(FATAL_ERROR "The result differs from the original game.\n"
            "  original ${EXPECTED}\n  this     ${actual}\n"
            "The program is there and may work:\n  ${FILE}\n"
            "recovery/tools/target.py shows where it differs.")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" -E echo "Identical to the original game: ${FILE}")
