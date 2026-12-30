# The compiler for Linux. The main CMakeLists.txt includes this before project().
set(CMAKE_C_COMPILER clang CACHE STRING "")
set(CMAKE_CXX_COMPILER clang++ CACHE STRING "")
set(CMAKE_C_FLAGS_INIT -m32)
set(CMAKE_CXX_FLAGS_INIT -m32)
set(VCPKG_TARGET_TRIPLET x86-linux-opensmacx)
include(runtime/sdl/SetupVcpkg.cmake)
