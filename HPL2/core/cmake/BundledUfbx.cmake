# AMFP-2026: ufbx (MIT / public domain, single C file) reads the game's .FBX animations and
# meshes on every platform, in place of the Autodesk FBX SDK the original exe used.
# Pinned release, verified by hash.
include(FetchContent)

FetchContent_Declare(ufbx
    URL https://github.com/ufbx/ufbx/archive/refs/tags/v0.23.1.tar.gz
    URL_HASH SHA256=21edd1021dfb430e37aa6214c9b3bbaa5634b1859cbbef7231e738af4f19c956
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_GetProperties(ufbx)
if(NOT ufbx_POPULATED)
    FetchContent_MakeAvailable(ufbx) # no CMakeLists in the archive: this only downloads it
endif()

add_library(ufbx STATIC "${ufbx_SOURCE_DIR}/ufbx.c")
target_include_directories(ufbx PUBLIC "${ufbx_SOURCE_DIR}")
set_target_properties(ufbx PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(ufbx PRIVATE /w)
else()
    target_compile_options(ufbx PRIVATE -w)
endif()
