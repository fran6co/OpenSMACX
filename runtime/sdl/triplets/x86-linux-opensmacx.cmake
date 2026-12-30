# 32-bit Linux. SDL3, FreeType and mpg123 become a part of the program. The others are for building SDL3 only: when the
# game runs, SDL3 loads those of the system. The graphics drivers use the same ones, and two copies would not mix.
set(VCPKG_TARGET_ARCHITECTURE x86)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE dynamic)
set(VCPKG_CMAKE_SYSTEM_NAME Linux)
set(VCPKG_BUILD_TYPE release)
# Without these vcpkg expects the packages of the system for developers.
set(X_VCPKG_FORCE_VCPKG_X_LIBRARIES ON)
set(X_VCPKG_FORCE_VCPKG_WAYLAND_LIBRARIES ON)
if(PORT MATCHES "^(sdl3|freetype|mpg123)$")
    set(VCPKG_LIBRARY_LINKAGE static)
endif()
