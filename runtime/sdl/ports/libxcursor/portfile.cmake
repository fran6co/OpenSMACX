vcpkg_download_distfile(archive
    URLS "https://www.x.org/releases/individual/lib/libXcursor-${VERSION}.tar.xz"
    FILENAME "libXcursor-${VERSION}.tar.xz"
    SHA512 069a1eb27a0ee1b29b251bb6c2d0688543a791d6862fad643279e86736e1c12ca6fc02b85b8611c225a9735dc00efab84672d42b547baa97304362f0c5ae0b5a
)
vcpkg_extract_source_archive(SOURCE_PATH ARCHIVE "${archive}")
vcpkg_make_configure(SOURCE_PATH "${SOURCE_PATH}")
vcpkg_make_install()
vcpkg_fixup_pkgconfig()
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/COPYING")
