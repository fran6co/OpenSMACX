# Finds the compilers of 1998 and 1999 that built the original, or downloads them.
#
# They live in one folder shared by all build trees: $OPENSMACX_TOOLCHAIN, or
# ~/.cache/opensmacx/toolchain. The compiler wrapper (wine.py) looks there too.
#   vc6         Visual C++ 6.0: the game, uv, and every header, library and link
#   vc6sp3      Visual C++ 6.0 Service Pack 3: jackal and zlib
#   vc5sp3      Visual C++ 5.0 Service Pack 3: caviar
#   ml          Macro Assembler 6.11d
#   wineprefix  the Wine configuration the tools run in
# A folder you already have can be put or linked there; anything missing is
# downloaded once, after -DOPENSMACX_ACCEPT_MICROSOFT_LICENSE=ON.
include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/Location.cmake")

option(OPENSMACX_ACCEPT_MICROSOFT_LICENSE
       "You have the right to use these Microsoft compilers and accept their licenses" OFF)

# The files whose exact version decides the bytes of the result.
set(_vc6_files
    "BIN/CL.EXE d9220fdfaf355c81f26e7b03c5dc628ec72ff81c99dc38ed98b1ad4bdbbb309c"
    "BIN/C1.DLL ee14a2603a1339f95db2e396751f7e51b50e421731229fb2416a01f974689d80"
    "BIN/C1XX.DLL 4095e9e8de5ac4b13dbfe310abb8de711475b1a92c5f94375919947937f3237e"
    "BIN/C2.DLL 45187b0b6288240f73272a7c61e6329c50048a76e57db3bb87b6f0229e09e27d"
    "BIN/LINK.EXE 08d3a4c9701c8f6c871b2c48bd74d07422aa1f86e5d9a4ddb2c9bd6a88b857e7"
    "BIN/LIB.EXE 35aa049482a40f3ce04028200151cd6f1d417dc50de6bc7951e310654f167df9"
    "BIN/CVTRES.EXE 5e8377423582f57a94432209405fc3a96615e1799cbfab62787bed6ff40f8fe5"
    "BIN/MSPDB60.DLL 7c90b80d42914562332e28c253415e72a80c6651003d08a9ffdc4ba6e27fc37c"
    "BIN/RC.EXE 582d0e68739b1128199d0ffc12eb62f48a17a3216a791fd6be948ff9e2eb2ffa"
    "BIN/RCDLL.DLL 5932342fc326b056988cebc710b414592b81c9ba18b9ae247b838a6021f2e434"
    "INCLUDE/WINNT.H ce23a7e01c506110b4c33ff36a9451f00c847a68c0a0fd9448963558a8fe64e5"
    "LINKCRT/MSVCRT.DLL fb6260b07c05bdbcb6928156da514be5b6b69f095b335692ba46c561d85bd5f8")
set(_vc6sp3_files
    "BIN/CL.EXE d9220fdfaf355c81f26e7b03c5dc628ec72ff81c99dc38ed98b1ad4bdbbb309c"
    "BIN/C1.DLL d1b25d84da1d3d0d460996ea298488cb183b857e1b90628147983114ac4ab55f"
    "BIN/C1XX.DLL 28c355499c2f8090910624734faff31fe719a69a8aac7dd44b2ce64addf96ee2"
    "BIN/C2.DLL a0cc45f83fd0ed009aa4f43df5598105a1049ad9675de0b1089be7cce7d3c153"
    "BIN/MSPDB60.DLL 7c90b80d42914562332e28c253415e72a80c6651003d08a9ffdc4ba6e27fc37c")
set(_vc5sp3_files
    "BIN/CL.EXE bf9f9c74f756fed96e13f7f9a4273495c7dde0a1fb968e3ef6d760ad6d73dfeb"
    "BIN/C1.DLL 7f12a4a889c5a0277f12c391ca462657dc81ef7be769faf629331bd117983d5d"
    "BIN/C1XX.DLL e27df3bb9a37058c85dad3fb7d1ed30b9e52d38fb6c0f66c8fdba0a11111d3d9"
    "BIN/C2.EXE e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae"
    "BIN/MSPDB50.DLL 06aaaca9c928bdef790259c9c30328529e10d1ec2f77da09c4ff74de7734fe69")
set(_ml_files
    "BIN/ML.EXE 33455c7e38348ffda7b73eb66b818f0c00e5d8d52f08eae665616e3a5c9c9b8b"
    "BIN/ML.ERR 6d8ca8b5e41c601531639814bf8fa3b6c7db289c83bcfeee5c9fdab79905431f")

# Sets <result> to what is wrong with an installed tool folder, or to nothing.
function(_opensmacx_check name folder result)
    set(${result} "" PARENT_SCOPE)
    foreach(entry IN LISTS _${name}_files)
        separate_arguments(entry)
        list(GET entry 0 file)
        list(GET entry 1 expected)
        if(NOT EXISTS "${folder}/${file}")
            set(${result} "${folder}/${file} is missing" PARENT_SCOPE)
            return()
        endif()
        file(SHA256 "${folder}/${file}" actual)
        if(NOT actual STREQUAL expected)
            set(${result} "${folder}/${file} is not the version that built the original" PARENT_SCOPE)
            return()
        endif()
    endforeach()
endfunction()

# Downloads one file, or takes it from the downloads folder when it is there.
function(_opensmacx_fetch file size sha256 url)
    set(path "${_downloads}/${file}")
    if(EXISTS "${path}")
        file(SHA256 "${path}" actual)
        if(actual STREQUAL sha256)
            return()
        endif()
    endif()
    message(STATUS "Downloading ${file} (${size})")
    file(DOWNLOAD "${url}" "${path}.part" STATUS status SHOW_PROGRESS TLS_VERIFY ON INACTIVITY_TIMEOUT 120)
    list(GET status 0 code)
    list(GET status 1 reason)
    if(NOT code EQUAL 0)
        file(REMOVE "${path}.part")
        message(FATAL_ERROR
            "Could not download ${file}: ${reason}\nFrom: ${url}\n"
            "Run cmake again to retry. You can also save it yourself as\n  ${path}")
    endif()
    file(SHA256 "${path}.part" actual)
    if(NOT actual STREQUAL sha256)
        file(REMOVE "${path}.part")
        message(FATAL_ERROR
            "${file} arrived damaged or was changed at its source.\n"
            "From: ${url}\nExpected SHA-256 ${sha256}\nReceived SHA-256 ${actual}")
    endif()
    file(RENAME "${path}.part" "${path}")
endfunction()

# Puts <source> into the folder under construction as <target>.
function(_opensmacx_place source target)
    get_filename_component(folder "${_new}/${target}" DIRECTORY)
    file(MAKE_DIRECTORY "${folder}")
    file(COPY_FILE "${source}" "${_new}/${target}")
endfunction()

function(_opensmacx_install_vc6)
    _opensmacx_fetch(vs6-disc1.iso "613 MB" fbcc23765fd3377b8e05f4c1f90151e2f7b3c928b1d4f2595242c92ebe99fab8
        "${_archive}/visualstudiov60enterpriseedition_199807/Visual%20Studio%20v6.0%20Enterprise%20Edition%20%28Disc%201%29%28X03-78941%29%28Microsoft%20Corporation%29%28August%201998%29.iso")
    file(ARCHIVE_EXTRACT INPUT "${_downloads}/vs6-disc1.iso" DESTINATION "${_work}/disc"
        PATTERNS VC98/BIN VC98/INCLUDE VC98/LIB COMMON/MSDEV98/BIN/MSPDB60.DLL
                 COMMON/MSDEV98/BIN/RC.EXE COMMON/MSDEV98/BIN/RCDLL.DLL OS/SYSTEM/MSVCRT.DLL)
    foreach(folder BIN INCLUDE LIB)
        file(RENAME "${_work}/disc/VC98/${folder}" "${_new}/${folder}")
    endforeach()
    foreach(file MSPDB60.DLL RC.EXE RCDLL.DLL)
        _opensmacx_place("${_work}/disc/COMMON/MSDEV98/BIN/${file}" BIN/${file})
    endforeach()
    _opensmacx_place("${_work}/disc/OS/SYSTEM/MSVCRT.DLL" LINKCRT/MSVCRT.DLL)
    # A later pressing had a shorter WINNT.H. Its declarations number the symbols
    # differently, which shows in the original's register choices.
    _opensmacx_fetch(WINNT.H "240 KB" ce23a7e01c506110b4c33ff36a9451f00c847a68c0a0fd9448963558a8fe64e5
        "${_archive}/visual-c-6.0-introductory-edition/Visual%20C%2B%2B%206.0%20Intro.iso/VC98%2FINCLUDE%2FWINNT.H")
    file(REMOVE "${_new}/INCLUDE/WINNT.H")
    _opensmacx_place("${_downloads}/WINNT.H" INCLUDE/WINNT.H)
    # The disc shortens these names; Microsoft's installer restores them.
    foreach(pair ALGRITHM:ALGORITHM FCTIONAL:FUNCTIONAL STDXCEPT:STDEXCEPT
                 STREAMBF:STREAMBUF STRSTREM:STRSTREAM XCEPTION:EXCEPTION)
        string(REPLACE ":" ";" pair "${pair}")
        list(GET pair 0 short)
        list(GET pair 1 full)
        file(RENAME "${_new}/INCLUDE/${short}" "${_new}/INCLUDE/${full}")
    endforeach()
    # Wine ignores case. Editors on Linux need the names that #include lines use.
    file(GLOB_RECURSE headers LIST_DIRECTORIES true RELATIVE "${_new}/INCLUDE" "${_new}/INCLUDE/*")
    foreach(header IN LISTS headers)
        get_filename_component(folder "${header}" DIRECTORY)
        get_filename_component(name "${header}" NAME)
        string(TOLOWER "${name}" lower)
        if(NOT EXISTS "${_new}/INCLUDE/${folder}/${lower}")
            file(CREATE_LINK "${name}" "${_new}/INCLUDE/${folder}/${lower}" SYMBOLIC)
        endif()
    endforeach()
endfunction()

function(_opensmacx_install_vc6sp3)
    set(disc "${_archive}/ms-technet-tnsb9908/TNSB9908.iso/VSTUDIO%2FSP3%2F")
    _opensmacx_fetch(VS6SP3_1.EXE "12 MB" 00e25cbb652960a5dd6e9370248054ffcf0f275d1c929387442ea92265745b0a
        "${disc}VS6SP3_1.EXE")
    _opensmacx_fetch(VS6SP3_5.EXE "10 MB" dfaad8de57fc29253c3c14269b4a33743df71578aa0066bda1267be9787d58d3
        "${disc}VS6SP3_5.EXE")
    # The service pack hides the new C2.DLL under this name.
    file(ARCHIVE_EXTRACT INPUT "${_downloads}/VS6SP3_1.EXE" DESTINATION "${_work}/sp3" PATTERNS msvcep.dll)
    file(ARCHIVE_EXTRACT INPUT "${_downloads}/VS6SP3_5.EXE" DESTINATION "${_work}/sp3" PATTERNS VS6sp3_4.cab)
    _opensmacx_place("${_work}/sp3/msvcep.dll" BIN/C2.DLL)
    _opensmacx_cabinet("${_work}/sp3/VS6sp3_4.cab" vc98/bin/c1.dll vc98/bin/c1xx.dll)
    foreach(file CL.EXE MSPDB60.DLL)
        _opensmacx_place("${OPENSMACX_TOOLCHAIN}/vc6/BIN/${file}" BIN/${file})
    endforeach()
endfunction()

function(_opensmacx_install_vc5sp3)
    set(disc "${_archive}/microsoft-visual-cpp-5.0-enterprise/microsoft-visual-c%2B%2B-5.0-enterprise-edition-cd1.iso/DEVSTUDIO%2F")
    _opensmacx_fetch(vssp3_6.cab "10 MB" 01f11c548c52408081454eaf053dd4a468f2facc462a998299b64a50dded0121
        "${_archive}/vs97sp3/vs97sp3.zip/vssp3_6.cab")
    _opensmacx_fetch(vc5-cl.exe "45 KB" bf9f9c74f756fed96e13f7f9a4273495c7dde0a1fb968e3ef6d760ad6d73dfeb
        "${disc}VC%2FBIN%2FCL.EXE")
    _opensmacx_fetch(vc5-mspdb50.dll "164 KB" 06aaaca9c928bdef790259c9c30328529e10d1ec2f77da09c4ff74de7734fe69
        "${disc}SHAREDIDE%2FBIN%2FMSPDB50.DLL")
    _opensmacx_cabinet("${_downloads}/vssp3_6.cab"
        VS97_SP3/enu/vc/bin/c1.dll VS97_SP3/enu/vc/bin/c1xx.dll VS97_SP3/enu/vc/bin/c2.exe)
    _opensmacx_place("${_downloads}/vc5-cl.exe" BIN/CL.EXE)
    _opensmacx_place("${_downloads}/vc5-mspdb50.dll" BIN/MSPDB50.DLL)
endfunction()

function(_opensmacx_install_ml)
    _opensmacx_fetch(win98se_ddk.exe "25 MB" 08318354cbac0b17d2e976a70b901ceb336947e76e4af8c869efdc6327a6a5dc
        "${_archive}/win98se_ddk.exe/win98se_ddk.exe")
    file(ARCHIVE_EXTRACT INPUT "${_downloads}/win98se_ddk.exe" DESTINATION "${_work}/ddk" PATTERNS BINS_DDK.CAB)
    file(ARCHIVE_EXTRACT INPUT "${_work}/ddk/BINS_DDK.CAB" DESTINATION "${_work}/ddk"
        PATTERNS BIN_WIN98_ML.EXE BIN_WIN98_ML.ERR)
    _opensmacx_place("${_work}/ddk/BIN_WIN98_ML.EXE" BIN/ML.EXE)
    _opensmacx_place("${_work}/ddk/BIN_WIN98_ML.ERR" BIN/ML.ERR)
endfunction()

# Extracts members of a multi-volume cabinet, which CMake cannot read.
function(_opensmacx_cabinet cabinet)
    execute_process(COMMAND "${OPENSMACX_HOST_PYTHON}" -I "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/cabinet.py"
                            "${cabinet}" "${_work}/cabinet" ${ARGN}
                    RESULT_VARIABLE status ERROR_VARIABLE reason)
    if(NOT status EQUAL 0)
        message(FATAL_ERROR "Could not extract ${cabinet}:\n${reason}")
    endif()
    foreach(member IN LISTS ARGN)
        get_filename_component(name "${member}" NAME)
        string(TOUPPER "${name}" upper)
        _opensmacx_place("${_work}/cabinet/${name}" BIN/${upper})
    endforeach()
endfunction()

function(_opensmacx_create_wine_prefix prefix)
    message(STATUS "Creating the Wine configuration in ${prefix}")
    file(REMOVE_RECURSE "${prefix}.new")
    set(quiet WINEDEBUG=-all DISPLAY= WAYLAND_DISPLAY= VK_DRIVER_FILES=/dev/null VK_ICD_FILENAMES=/dev/null
        "WINEDLLOVERRIDES=mscoree,mshtml=")
    # Newer Wine builds without separate 32-bit support refuse WINEARCH=win32
    # and run 32-bit programs in an ordinary configuration.
    foreach(arch WINEARCH=win32 --unset=WINEARCH)
        execute_process(
            COMMAND "${CMAKE_COMMAND}" -E env "WINEPREFIX=${prefix}.new" ${quiet} ${arch}
                    "${OPENSMACX_WINE}" wineboot.exe --init
            OUTPUT_QUIET ERROR_VARIABLE reason RESULT_VARIABLE status TIMEOUT 300)
        if(status EQUAL 0 AND EXISTS "${prefix}.new/drive_c/windows/system32/kernel32.dll")
            break()
        endif()
        file(REMOVE_RECURSE "${prefix}.new")
    endforeach()
    if(NOT EXISTS "${prefix}.new")
        message(FATAL_ERROR "Wine could not create its configuration:\n${reason}")
    endif()
    # The compiler hands the names of its temporary files around, and their length
    # shows in the order of its output. The default holds the user's name, so use
    # a fixed folder. Its length must stay 21 characters.
    file(MAKE_DIRECTORY "${prefix}.new/drive_c/opensmacx-compiler")
    foreach(variable TEMP TMP)
        execute_process(
            COMMAND "${CMAKE_COMMAND}" -E env "WINEPREFIX=${prefix}.new" ${quiet}
                    "${OPENSMACX_WINE}" reg.exe add "HKCU\\Environment" /v ${variable} /t REG_SZ
                    /d "C:\\opensmacx-compiler" /f
            OUTPUT_QUIET ERROR_VARIABLE reason RESULT_VARIABLE status TIMEOUT 120)
        if(NOT status EQUAL 0)
            message(FATAL_ERROR "Wine could not store the compiler's temporary folder:\n${reason}")
        endif()
    endforeach()
    # Wine writes its registry a few seconds after the last program ends.
    foreach(attempt RANGE 30)
        if(EXISTS "${prefix}.new/user.reg")
            file(STRINGS "${prefix}.new/user.reg" stored REGEX "^\"TMP\"=.*opensmacx-compiler")
            if(stored)
                break()
            endif()
        endif()
        execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1)
    endforeach()
    if(NOT stored)
        message(FATAL_ERROR "Wine did not write its configuration to ${prefix}.new")
    endif()
    file(RENAME "${prefix}.new" "${prefix}")
endfunction()

function(_opensmacx_setup_toolchain)
    if(NOT CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
        message(FATAL_ERROR "OpenSMACX builds on Linux, where its compilers run in Wine.")
    endif()
    find_program(OPENSMACX_WINE NAMES wine32 wine NO_CMAKE_FIND_ROOT_PATH DOC "Wine, able to run 32-bit programs")
    if(NOT OPENSMACX_WINE)
        message(FATAL_ERROR
            "Wine with 32-bit support is needed to run the compilers. For example:\n"
            "  Debian, Ubuntu  sudo dpkg --add-architecture i386 && sudo apt update && sudo apt install wine wine32:i386\n"
            "  Fedora          sudo dnf install wine\n"
            "  Arch            sudo pacman -S wine")
    endif()

    set(_archive "https://archive.org/download")
    set(_downloads "${OPENSMACX_TOOLCHAIN}/downloads")
    file(MAKE_DIRECTORY "${OPENSMACX_TOOLCHAIN}")
    file(LOCK "${OPENSMACX_TOOLCHAIN}/lock" GUARD FUNCTION)

    set(missing)
    foreach(name vc6 vc6sp3 vc5sp3 ml)
        _opensmacx_check(${name} "${OPENSMACX_TOOLCHAIN}/${name}" problem)
        if(problem AND EXISTS "${OPENSMACX_TOOLCHAIN}/${name}")
            message(FATAL_ERROR "${problem}.\nRemove ${OPENSMACX_TOOLCHAIN}/${name} to have it installed again.")
        elseif(problem)
            list(APPEND missing ${name})
        endif()
    endforeach()

    if(missing AND NOT OPENSMACX_ACCEPT_MICROSOFT_LICENSE)
        string(REPLACE ";" ", " names "${missing}")
        message(FATAL_ERROR
            "The original compilers are not installed yet (missing: ${names}).\n"
            "CMake can download them from archive.org, about 700 MB, once. They are Microsoft's "
            "Visual C++ 5.0 and 6.0 and Macro Assembler. Microsoft no longer sells them and has not "
            "made them free: whether you may use them depends on the licenses you hold, and "
            "downloading them does not give you one. If you may, run:\n"
            "  cmake -B build -G Ninja -DOPENSMACX_ACCEPT_MICROSOFT_LICENSE=ON\n"
            "If you have them already, put or link them in\n  ${OPENSMACX_TOOLCHAIN}\n"
            "as cmake/toolchain/SetupToolchain.cmake describes.")
    endif()

    foreach(name IN LISTS missing)
        set(_work "${OPENSMACX_TOOLCHAIN}/${name}.work")
        set(_new "${_work}/result")
        file(REMOVE_RECURSE "${_work}")
        file(MAKE_DIRECTORY "${_new}" "${_downloads}")
        cmake_language(CALL _opensmacx_install_${name})
        _opensmacx_check(${name} "${_new}" problem)
        if(problem)
            message(FATAL_ERROR "The downloaded files do not contain the expected tools: ${problem}.")
        endif()
        file(RENAME "${_new}" "${OPENSMACX_TOOLCHAIN}/${name}")
        # Files from a disc are read-only; make the folder removable first.
        file(CHMOD_RECURSE "${_work}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
        file(REMOVE_RECURSE "${_work}")
        message(STATUS "Installed ${OPENSMACX_TOOLCHAIN}/${name}")
    endforeach()
    if(missing)
        file(REMOVE_RECURSE "${_downloads}")
    endif()

    if(NOT DEFINED ENV{VC6_PREFIX} AND NOT EXISTS "${OPENSMACX_TOOLCHAIN}/wineprefix")
        _opensmacx_create_wine_prefix("${OPENSMACX_TOOLCHAIN}/wineprefix")
    endif()
endfunction()

_opensmacx_setup_toolchain()
