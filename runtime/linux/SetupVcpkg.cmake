# vcpkg builds SDL3, FreeType and mpg123 (vcpkg.json). It is the one in VCPKG_ROOT, or else a copy beside the original
# compilers. Git checks its content against the commit's hash, and vcpkg checks what it downloads. The platform sets
# VCPKG_TARGET_TRIPLET, to one of triplets/, and includes this file before project().
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/toolchain/Location.cmake")
file(READ "${CMAKE_CURRENT_LIST_DIR}/vcpkg.json" _manifest)
string(JSON _commit GET "${_manifest}" builtin-baseline)
if(DEFINED ENV{VCPKG_ROOT})
    set(VCPKG_FOLDER "$ENV{VCPKG_ROOT}")
else()
    set(VCPKG_FOLDER "${OPENSMACX_TOOLCHAIN}/vcpkg-${_commit}")
endif()
if(NOT EXISTS "${VCPKG_FOLDER}/scripts/buildsystems/vcpkg.cmake")
    message(STATUS "Installing vcpkg in ${VCPKG_FOLDER}")
    file(REMOVE_RECURSE "${VCPKG_FOLDER}.new")
    file(MAKE_DIRECTORY "${VCPKG_FOLDER}.new")
    foreach(step "git init -q"
                 "git fetch -q --depth 1 https://github.com/microsoft/vcpkg ${_commit}"
                 "git checkout -q ${_commit}"
                 "./bootstrap-vcpkg.sh -disableMetrics")
        separate_arguments(step)
        execute_process(COMMAND ${step} WORKING_DIRECTORY "${VCPKG_FOLDER}.new"
                        RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE output)
        if(NOT status EQUAL 0)
            message(FATAL_ERROR "Could not install vcpkg.\n${output}")
        endif()
    endforeach()
    file(RENAME "${VCPKG_FOLDER}.new" "${VCPKG_FOLDER}")
endif()
set(VCPKG_MANIFEST_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(VCPKG_OVERLAY_TRIPLETS "${CMAKE_CURRENT_LIST_DIR}/triplets")
set(VCPKG_OVERLAY_PORTS "${CMAKE_CURRENT_LIST_DIR}/ports")
set(VCPKG_INSTALL_OPTIONS --disable-metrics)
set(CMAKE_TOOLCHAIN_FILE "${VCPKG_FOLDER}/scripts/buildsystems/vcpkg.cmake")
