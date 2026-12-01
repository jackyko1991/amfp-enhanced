# AMFP-2026: DevIL (image loading, incl. the game's DXT .dds textures) is not packaged on
# conda-forge, so when no system copy is found the IL library is built from the official
# 1.8.0 source (LGPL-2.1), pinned by hash. Only IL is needed (no ILU / ILUT).
include(FetchContent)

set(BUILD_SHARED_LIBS OFF)
# DevIL 1.8.0 asks for CMake 2.6; CMake 4 needs a stated policy floor for it.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
# Its option(BUILD_SHARED_LIBS ... ON) must not override the OFF above: under the old
# CMP0077 behaviour the first configure of a fresh build folder built a shared IL.
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
# Only the formats the game uses (DDS, TGA and the like built in; PNG and JPEG from pixi). Never
# pick up optional libraries from the system (e.g. an old Homebrew in /usr/local).
set(_il_optional TIFF Jasper libSquish NVTT OpenEXR LCMS2 MNG)
foreach(_pkg IN LISTS _il_optional)
    set(CMAKE_DISABLE_FIND_PACKAGE_${_pkg} TRUE)
endforeach()
FetchContent_Declare(devil
    URL https://github.com/DentonW/DevIL/archive/refs/tags/v1.8.0.tar.gz
    URL_HASH SHA256=52129f247b26fcb5554643c9e6bbee75c4b9717735fdbf3c6ebff08cee38ad37
    SOURCE_SUBDIR DevIL/src-IL
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(devil)
unset(CMAKE_POLICY_VERSION_MINIMUM)
unset(CMAKE_POLICY_DEFAULT_CMP0077)
foreach(_pkg IN LISTS _il_optional)
    unset(CMAKE_DISABLE_FIND_PACKAGE_${_pkg})
endforeach()
# Its C++ uses the 'register' keyword, an error from C++17 on (Clang).
set_target_properties(IL PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED ON)

# Old code: silence its warnings, never let them fail the build.
if(MSVC)
    target_compile_options(IL PRIVATE /w)
    # Its version resource (msvc/IL.rc) includes MFC's afxres.h; a static lib needs no
    # resource, and Build Tools without MFC cannot compile it.
    get_target_property(_il_sources IL SOURCES)
    list(FILTER _il_sources EXCLUDE REGEX "\\.rc$")
    set_property(TARGET IL PROPERTY SOURCES ${_il_sources})
else()
    target_compile_options(IL PRIVATE -w)
endif()
target_compile_definitions(IL PUBLIC IL_STATIC_LIB)
target_include_directories(IL PUBLIC "${devil_SOURCE_DIR}/DevIL/include")

set(DEVIL_INCLUDE_DIR "${devil_SOURCE_DIR}/DevIL/include")
set(DEVIL_LIBRARY IL)
set(DEVIL_FOUND ON)
