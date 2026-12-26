# A Python for the build steps, with the one package they need outside the
# standard library. No other tool has to be installed for it.
include_guard(GLOBAL)

find_program(OPENSMACX_HOST_PYTHON NAMES python3 python3.14 python3.13 python3.12
    NO_CMAKE_FIND_ROOT_PATH DOC "Python 3.12 or newer")
if(OPENSMACX_HOST_PYTHON)
    execute_process(COMMAND "${OPENSMACX_HOST_PYTHON}" -c "import sys; print('%d.%d' % sys.version_info[:2])"
                    OUTPUT_VARIABLE version OUTPUT_STRIP_TRAILING_WHITESPACE)
endif()
if(NOT OPENSMACX_HOST_PYTHON OR version VERSION_LESS 3.12)
    message(FATAL_ERROR "Python 3.12 or newer is needed (found: ${OPENSMACX_HOST_PYTHON} ${version}). "
                        "Name another one with -DOPENSMACX_HOST_PYTHON=/path/to/python3")
endif()

# The disassembler that checks the post-link patches. It is installed next to
# the compilers, once. A temporary environment provides pip, which Linux
# distributions leave out of their Python.
include("${CMAKE_CURRENT_LIST_DIR}/toolchain/Location.cmake")
set(requirement capstone==5.0.6)
set(packages "${OPENSMACX_TOOLCHAIN}/python-capstone-5.0.6")
if(NOT EXISTS "${packages}/capstone")
    message(STATUS "Installing ${requirement} in ${packages}")
    set(temporary "${CMAKE_BINARY_DIR}/python-setup")
    file(REMOVE_RECURSE "${temporary}")
    execute_process(COMMAND "${OPENSMACX_HOST_PYTHON}" -m venv "${temporary}"
                    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE output)
    if(NOT status EQUAL 0)
        message(FATAL_ERROR "Python could not create an environment. On Debian and Ubuntu, "
                            "install python3-venv first.\n${output}")
    endif()
    execute_process(COMMAND "${temporary}/bin/python" -m pip install --quiet --disable-pip-version-check
                            --only-binary :all: --target "${temporary}/packages" ${requirement}
                    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE output)
    if(NOT status EQUAL 0)
        message(FATAL_ERROR "Could not install ${requirement}:\n${output}")
    endif()
    file(MAKE_DIRECTORY "${OPENSMACX_TOOLCHAIN}")
    file(COPY "${temporary}/packages/" DESTINATION "${packages}.new")
    file(RENAME "${packages}.new" "${packages}")
    file(REMOVE_RECURSE "${temporary}")
endif()

# Runs a command with the project's own Python package.
set(OPENSMACX_RUN_PYTHON "${CMAKE_COMMAND}" -E env
    "PYTHONPATH=${CMAKE_CURRENT_LIST_DIR}/../packages/match-recovery/src:${packages}" PYTHONDONTWRITEBYTECODE=1
    "${OPENSMACX_HOST_PYTHON}")
