# The original game: what the build takes from it, and what the result must be.
#
# Sets OPENSMACX_ORIGINAL_IMAGE to the original executable, or to nothing when
# only a changed one is there, and OPENSMACX_ICON to the icon taken from it.
include_guard(GLOBAL)

# The game as Firaxis linked it on 1999-12-20, with its copy protection removed.
set(OPENSMACX_ORIGINAL_SHA256 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf)
set(OPENSMACX_ICON_SHA256 f41b29ec1e453fe218f16f1790c63b1864a598cd8e23101fc513930ae5b6715c)

# The recovery tools read the same hash from this file.
file(STRINGS "${PROJECT_SOURCE_DIR}/game/IMAGE_PIN" pin REGEX "^sha256 ")
if(NOT pin STREQUAL "sha256 ${OPENSMACX_ORIGINAL_SHA256}")
    message(FATAL_ERROR "game/IMAGE_PIN and cmake/OriginalGame.cmake name different executables.")
endif()

if(IS_DIRECTORY "${PROJECT_SOURCE_DIR}/.opensmacx/game")
    set(default_game "${PROJECT_SOURCE_DIR}/.opensmacx/game")
endif()
set(OPENSMACX_GAME_DIR "${default_game}" CACHE PATH "Folder of the original Alien Crossfire installation")

set(OPENSMACX_ORIGINAL_IMAGE "")
set(any_image "")
if(DEFINED ENV{OPENSMACX_IMAGE})
    set(OPENSMACX_ORIGINAL_IMAGE "$ENV{OPENSMACX_IMAGE}")
    file(SHA256 "${OPENSMACX_ORIGINAL_IMAGE}" hash)
    if(NOT hash STREQUAL OPENSMACX_ORIGINAL_SHA256)
        message(FATAL_ERROR "OPENSMACX_IMAGE (${OPENSMACX_ORIGINAL_IMAGE}) is not the original executable.")
    endif()
    set(any_image "${OPENSMACX_ORIGINAL_IMAGE}")
elseif(OPENSMACX_GAME_DIR)
    # Many installations have a patched terranx.exe and the original under
    # another name, so every candidate is checked.
    file(GLOB candidates "${OPENSMACX_GAME_DIR}/[Tt][Ee][Rr][Rr][Aa][Nn][Xx]*.[Ee][Xx][Ee]")
    if(NOT candidates)
        message(FATAL_ERROR
            "There is no terranx.exe in OPENSMACX_GAME_DIR:\n  ${OPENSMACX_GAME_DIR}\n"
            "Give the folder where Alien Crossfire is installed.")
    endif()
    foreach(candidate IN LISTS candidates)
        file(SHA256 "${candidate}" hash)
        if(hash STREQUAL OPENSMACX_ORIGINAL_SHA256)
            set(OPENSMACX_ORIGINAL_IMAGE "${candidate}")
        endif()
    endforeach()
    list(GET candidates 0 any_image)
    if(OPENSMACX_ORIGINAL_IMAGE)
        set(any_image "${OPENSMACX_ORIGINAL_IMAGE}")
        message(STATUS "Original game: ${OPENSMACX_ORIGINAL_IMAGE}")
    else()
        message(STATUS "Original game: ${any_image} (a changed copy; only its icon is used)")
    endif()
endif()

# The icon is the one part of the executable that has no source.
set(OPENSMACX_ICON "")
if(any_image)
    set(OPENSMACX_ICON "${PROJECT_BINARY_DIR}/terranx.ico")
    execute_process(COMMAND "${OPENSMACX_HOST_PYTHON}" -I "${CMAKE_CURRENT_LIST_DIR}/extract_icon.py"
                            "${any_image}" 101 "${OPENSMACX_ICON}"
                    RESULT_VARIABLE status ERROR_VARIABLE reason)
    if(NOT status EQUAL 0)
        message(FATAL_ERROR "Could not take the icon from the game:\n${reason}")
    endif()
    file(SHA256 "${OPENSMACX_ICON}" hash)
    if(NOT hash STREQUAL OPENSMACX_ICON_SHA256)
        message(WARNING "${any_image} has another icon than the original, so the result will differ from it.")
    endif()
else()
    message(WARNING
        "No original game given, so the program gets no icon and cannot be identical to the original.\n"
        "Give its folder with -DOPENSMACX_GAME_DIR=/path/to/the/game")
endif()

# opensmacx_check_result(<target> <file>)
# Compares the finished program with the original in every build.
set(OPENSMACX_HASH_CHECK ERROR CACHE STRING
    "What to do when the result differs from the original: ERROR, WARN or OFF")
set_property(CACHE OPENSMACX_HASH_CHECK PROPERTY STRINGS ERROR WARN OFF)
function(opensmacx_check_result target file)
    if(OPENSMACX_HASH_CHECK STREQUAL "OFF" OR NOT OPENSMACX_ICON OR NOT CMAKE_BUILD_TYPE STREQUAL "Release")
        return()
    endif()
    add_custom_target(check_original ALL
        COMMAND "${CMAKE_COMMAND}" -DFILE=${file} -DEXPECTED=${OPENSMACX_ORIGINAL_SHA256}
                -DMODE=${OPENSMACX_HASH_CHECK} -P "${PROJECT_SOURCE_DIR}/cmake/CheckHash.cmake"
        DEPENDS ${target}
        COMMENT "Comparing with the original"
        VERBATIM)
endfunction()
