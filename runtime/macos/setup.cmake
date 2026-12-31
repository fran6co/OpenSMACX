# The compiler for macOS, which is Apple's. The main CMakeLists.txt includes this before project().
if(NOT CMAKE_HOST_APPLE)
    message(FATAL_ERROR "SDL3 needs Apple's SDK, which is only for Macs: runtime/macos/README.md")
endif()
set(CMAKE_OSX_ARCHITECTURES arm64)
set(CMAKE_OSX_DEPLOYMENT_TARGET 12.0)
set(VCPKG_TARGET_TRIPLET arm64-osx-opensmacx)
include(runtime/sdl/SetupVcpkg.cmake)
