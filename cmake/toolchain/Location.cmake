# The folder all build trees share for the original compilers. The compiler
# wrapper (wine.py) looks in the same places.
if(DEFINED ENV{OPENSMACX_TOOLCHAIN})
    set(OPENSMACX_TOOLCHAIN "$ENV{OPENSMACX_TOOLCHAIN}")
elseif(DEFINED ENV{XDG_CACHE_HOME})
    set(OPENSMACX_TOOLCHAIN "$ENV{XDG_CACHE_HOME}/opensmacx/toolchain")
else()
    set(OPENSMACX_TOOLCHAIN "$ENV{HOME}/.cache/opensmacx/toolchain")
endif()
