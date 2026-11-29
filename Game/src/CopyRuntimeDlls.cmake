# AMFP-2026: post-build step for Windows. Copies the DLLs the game exe needs (SDL2 / SDL3,
# OpenAL, GLEW, Ogg / Vorbis, zlib ... and what those need in turn) from the pixi
# environment next to the exe, so it runs from the build folder.
# Usage: cmake -DEXE=<exe> -DDLL_DIR=<conda>/Library/bin -DDUMPBIN=<dumpbin.exe> -P CopyRuntimeDlls.cmake
set(CMAKE_GET_RUNTIME_DEPENDENCIES_PLATFORM "windows+pe")
set(CMAKE_GET_RUNTIME_DEPENDENCIES_TOOL "dumpbin")
set(CMAKE_GET_RUNTIME_DEPENDENCIES_COMMAND "${DUMPBIN}")
if(POLICY CMP0207)
    cmake_policy(SET CMP0207 NEW) # compare paths with forward slashes
endif()
file(TO_CMAKE_PATH "${DLL_DIR}" DLL_DIR)

# conda-forge's sdl2 is sdl2-compat: SDL2.dll loads SDL3.dll at run time (LoadLibrary), so
# the import tables do not show it.
set(extra_libs "")
if(EXISTS "${DLL_DIR}/SDL3.dll")
    list(APPEND extra_libs "${DLL_DIR}/SDL3.dll")
endif()

file(GET_RUNTIME_DEPENDENCIES
    EXECUTABLES "${EXE}"
    LIBRARIES ${extra_libs}
    RESOLVED_DEPENDENCIES_VAR resolved
    UNRESOLVED_DEPENDENCIES_VAR unresolved # Windows system DLLs: not searched, not copied
    DIRECTORIES "${DLL_DIR}"
    # The MSVC / UCRT runtime comes from the system (VC++ redistributable, newer than the
    # conda copy and matching the v145 toolset), never from the environment.
    PRE_EXCLUDE_REGEXES "^api-ms-" "^ext-ms-" "^ucrtbase" "^vcruntime" "^msvcp" "^concrt"
                        "^vccorlib" "^vcomp"
    # Windows' own DLLs are neither copied nor scanned further.
    POST_EXCLUDE_REGEXES "^[A-Za-z]:/[Ww][Ii][Nn][Dd][Oo][Ww][Ss]/"
)

# The exe folder is searched first, so a DLL may resolve to an earlier copy: always take
# the file by name from the environment (refreshes it when the environment changes).
get_filename_component(exe_dir "${EXE}" DIRECTORY)
set(copied "")
foreach(dll ${resolved} ${extra_libs})
    get_filename_component(dll_name "${dll}" NAME)
    if(EXISTS "${DLL_DIR}/${dll_name}")
        file(COPY_FILE "${DLL_DIR}/${dll_name}" "${exe_dir}/${dll_name}" ONLY_IF_DIFFERENT)
        list(APPEND copied "${dll_name}")
    endif()
endforeach()
if(unresolved)
    message(WARNING "DLLs not found (the exe may not start): ${unresolved}")
endif()
list(SORT copied CASE INSENSITIVE)
string(REPLACE ";" " " copied "${copied}")
message(STATUS "runtime DLLs: ${copied}")
