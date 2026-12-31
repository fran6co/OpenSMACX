# The compiler for Linux. The main CMakeLists.txt includes this before project().
set(CMAKE_C_COMPILER clang CACHE STRING "")
set(CMAKE_CXX_COMPILER clang++ CACHE STRING "")
set(VCPKG_TARGET_TRIPLET x64-linux-opensmacx)
include(runtime/sdl/SetupVcpkg.cmake)
