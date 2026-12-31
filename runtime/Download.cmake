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
        if(url MATCHES "\\.deb$")  # Debian's packages have their files in an archive of their own
            file(GLOB data "${folder}.new/data.tar.*")
            file(ARCHIVE_EXTRACT INPUT "${data}" DESTINATION "${folder}.new")
        endif()
        file(GLOB files LIST_DIRECTORIES false "${folder}.new/*")
        file(REMOVE ${files})
        # The archive has one folder, and everything is in it.
        file(GLOB unpacked LIST_DIRECTORIES true "${folder}.new/*/")
        file(RENAME "${unpacked}" "${folder}")
        file(REMOVE_RECURSE "${folder}.new")
    endif()
    set(${result} "${folder}" PARENT_SCOPE)
endfunction()
