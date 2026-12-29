# A second compiler: clang-cl, lld and UASM, with the headers and libraries of
# Visual C++ 6.0. The result is a 32-bit Windows program that works like the
# original but does not have its bytes. Only vc6.cmake can show what is right.
#
#   cmake -B build-clang -G Ninja -DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86)
include("${CMAKE_CURRENT_LIST_DIR}/SetupClang.cmake")

set(CMAKE_C_COMPILER "${CMAKE_CURRENT_LIST_DIR}/clang-cl")
set(CMAKE_CXX_COMPILER "${CMAKE_CURRENT_LIST_DIR}/clang-cl")
set(CMAKE_C_COMPILER_TARGET i686-pc-windows-msvc)
set(CMAKE_CXX_COMPILER_TARGET i686-pc-windows-msvc)
set(CMAKE_LINKER "${CMAKE_CURRENT_LIST_DIR}/lld-link" CACHE FILEPATH "lld, without the original linker's options")
find_program(CMAKE_AR NAMES llvm-lib REQUIRED)
find_program(CMAKE_MT NAMES llvm-mt REQUIRED)
find_program(OPENSMACX_RC NAMES llvm-rc REQUIRED)

set(CMAKE_ASM_MASM_COMPILER "${CMAKE_CURRENT_LIST_DIR}/uasm.py")
set(CMAKE_ASM_MASM_COMPILER_ID MSVC)
set(CMAKE_ASM_MASM_COMPILER_FORCED TRUE)
foreach(configuration "" _DEBUG _RELEASE _RELWITHDEBINFO _MINSIZEREL)
    set(CMAKE_ASM_MASM_FLAGS${configuration}_INIT "")
endforeach()

# CMake's test program would need the startup object below.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# What VC6 does without being asked:
# - signed numbers wrap, and pointers of any type may name the same object;
# - no processor newer than the Pentium, no stack cookies, no thread-safe statics;
# - `this` may be null.
# - ten functions with a result can end without one, and their callers ignore it.
# The game also reads some variables that it never set, as WinMain does with
# DirectDraw=0. clang may do anything then, so it sets them to zero.
# Nothing in the source throws or catches, and the runtime of 1998 does not know
# the tables that clang writes for it, so exceptions are off.
string(CONCAT _flags "/DWIN32 /D_WINDOWS /X -imsvc ${OPENSMACX_TOOLCHAIN}/vc6/INCLUDE -fmsc-version=1200 "
    "/arch:IA32 /GS- /EHs-c- /Zc:threadSafeInit- /Zc:sizedDealloc- -Xclang -fwrapv -fno-strict-aliasing "
    "-fno-delete-null-pointer-checks -ftrivial-auto-var-init=zero -Xclang -fno-strict-return -w")
set(CMAKE_C_FLAGS "${_flags}" CACHE STRING "" FORCE)
set(CMAKE_CXX_FLAGS "${_flags} -Xclang -std=c++98" CACHE STRING "" FORCE)
foreach(language C CXX)
    set(CMAKE_${language}_FLAGS_RELEASE "/O2 /DNDEBUG" CACHE STRING "" FORCE)
    set(CMAKE_${language}_FLAGS_RELWITHDEBINFO "/O2 /Z7 /DNDEBUG" CACHE STRING "" FORCE)
    set(CMAKE_${language}_FLAGS_DEBUG "/Od /Z7" CACHE STRING "" FORCE)
endforeach()

string(CONCAT CMAKE_EXE_LINKER_FLAGS_INIT "/libpath:${OPENSMACX_TOOLCHAIN}/clang-lib "
    "${OPENSMACX_TOOLCHAIN}/clang-lib/wincrt0.obj /entry:WinMainCRTStartup /nodefaultlib:libcpmt "
    "/safeseh:no /manifest:no /opt:noicf")
# CMake's defaults for a compiler this old are options lld does not have.
set(CMAKE_EXE_LINKER_FLAGS_DEBUG "/DEBUG" CACHE STRING "" FORCE)
set(CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO "/DEBUG" CACHE STRING "" FORCE)

# CMake reads a dependency file from this compiler but does not ask for one.
# Without it an edited header would rebuild nothing.
foreach(language C CXX)
    set(CMAKE_DEPFILE_FLAGS_${language} "-clang:-MD -clang:-MT -clang:<DEP_TARGET> -clang:-MF -clang:<DEP_FILE>")
endforeach()
