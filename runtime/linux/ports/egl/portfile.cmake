# vcpkg's own port expects libegl-dev and libgl-dev of the system. SDL3 loads these libraries when the game runs, so it
# needs only the headers: those of EGL from egl-registry, and those of OpenGL from libglvnd.
vcpkg_download_distfile(archive
    URLS "https://gitlab.freedesktop.org/glvnd/libglvnd/-/archive/v1.7.0/libglvnd-v1.7.0.tar.gz"
    FILENAME "libglvnd-v1.7.0.tar.gz"
    SHA512 7b6eb8e075b48f1d915b892044adc3260547d74ed61d1e2fa6c5f0f8c3527754abea314181e088626d4fd58bb221085e5288c4758d828e171c7dcb0e4991745c
)
vcpkg_extract_source_archive(SOURCE_PATH ARCHIVE "${archive}")
file(INSTALL "${SOURCE_PATH}/include/GL" DESTINATION "${CURRENT_PACKAGES_DIR}/include" FILES_MATCHING PATTERN "*.h")
file(WRITE "${CURRENT_PACKAGES_DIR}/lib/pkgconfig/egl.pc" "prefix=\${pcfiledir}/../..
Name: egl
Description: Headers of EGL
Version: 1.5
Cflags: -I\${prefix}/include
")
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/README.md")
