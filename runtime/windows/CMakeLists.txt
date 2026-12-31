# The game as a 64-bit Windows program with SDL3: README.md.
#
#   cmake -B build-windows -G Ninja -DOPENSMACX_HISTORICAL_RECONSTRUCTION=OFF -DOPENSMACX_PLATFORM=windows
#
# clang builds it with the free headers and libraries of MinGW-w64.
set(WASMTIME_LIBRARY x86_64-mingw-c-api.zip)
set(WASMTIME_HASH 0225cb1e9f4a2f7f6f6dbba68c17dd24df80821aeb4908fc7d54d717701b6294)
set(WASMTIME_TARGET x86_64-pc-windows-gnu)
# Debug information for Visual Studio and WinDbg
add_compile_options($<$<CONFIG:Debug,RelWithDebInfo>:-gcodeview>)
add_subdirectory(../native native)
target_compile_definitions(opensmacx PRIVATE WASM_API_EXTERN= NOMINMAX)  # not from a DLL
target_link_libraries(opensmacx PRIVATE
    ws2_32 iphlpapi advapi32 userenv ntdll shell32 ole32 bcrypt winpthread)
# The stack of a thread is as large as on Linux: the game may use 4 MB of it.
target_link_options(opensmacx PRIVATE -static -Wl,--pdb= -Wl,--stack,8388608)
set_target_properties(opensmacx PROPERTIES WIN32_EXECUTABLE ON)
if(OPENSMACX_ICON)
    enable_language(RC)
    configure_file(../../game/terranx.rc "${PROJECT_BINARY_DIR}/terranx.rc" COPYONLY)
    add_library(icon OBJECT "${PROJECT_BINARY_DIR}/terranx.rc")
    set_property(SOURCE "${PROJECT_BINARY_DIR}/terranx.rc" PROPERTY OBJECT_DEPENDS "${OPENSMACX_ICON}")
    target_link_libraries(opensmacx PRIVATE icon)
endif()
