# The recovery tools compare library code in the original with the libraries of
# the compiler, and read only files inside the source tree. Ignored by Git.
option(OPENSMACX_RECOVERY_INPUTS "Copy the compiler's libraries for the recovery tools" OFF)
if(OPENSMACX_RECOVERY_INPUTS)
    file(MAKE_DIRECTORY "${PROJECT_SOURCE_DIR}/build/recovery/archives")
    foreach(name OLDNAMES LIBCMT DXGUID DDRAW VFW32 DSOUND COMDLG32 DPLAYX KERNEL32)
        file(COPY_FILE "${VC6_ROOT}/LIB/${name}.LIB"
             "${PROJECT_SOURCE_DIR}/build/recovery/archives/${name}.LIB" ONLY_IF_DIFFERENT)
    endforeach()
endif()
