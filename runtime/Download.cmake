include("${CMAKE_CURRENT_LIST_DIR}/../cmake/toolchain/Location.cmake")

# opensmacx_download(<result> <name> <url> <sha256>)
# Downloads and unpacks an archive once, beside the original compilers. <result> gets the folder.
function(opensmacx_download result name url hash)
    set(folder "${OPENSMACX_TOOLCHAIN}/${name}")
    if(NOT EXISTS "${folder}")
        message(STATUS "Downloading ${url}")
        file(REMOVE_RECURSE "${folder}.new")
        file(DOWNLOAD "${url}" "${folder}.new/archive" EXPECTED_HASH SHA256=${hash} TLS_VERIFY ON)
        file(ARCHIVE_EXTRACT INPUT "${folder}.new/archive" DESTINATION "${folder}.new")
        # The archive has one folder, and everything is in it.
        file(GLOB unpacked LIST_DIRECTORIES true "${folder}.new/*/")
        list(REMOVE_ITEM unpacked "${folder}.new/archive")
        file(RENAME "${unpacked}" "${folder}")
        file(REMOVE_RECURSE "${folder}.new")
    endif()
    set(${result} "${folder}" PARENT_SCOPE)
endfunction()
