cmake_minimum_required (VERSION 3.10)
project(Lux)

if(MSVC)
  # AMFP-2026: Windows x64 (VS 2026). MSVC predefines _WIN32 only; engine and game code test
  # WIN32 (e.g. the SDL1 gamepad order kept on Windows), so define it like the old vcxproj.
  # AMFP_CMAKE_BUILD drops the #pragma comment(lib) names of the old prebuilt 32-bit libs.
  add_definitions(-DWIN32 -D_WINDOWS -D_CRT_SECURE_NO_WARNINGS -DAMFP_CMAKE_BUILD)
  add_compile_options(/MP)
else()
# Well, first of all, disable some harmless warnings, which are really
# hard to get rid off (they are overall in the code).
set(CMAKE_CXX_FLAGS
  "${CMAKE_CXX_FLAGS} -Wno-switch -Wno-undefined-var-template -Wno-extern-c-compat")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -fno-strict-aliasing")
endif()

set(EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_BINARY_DIR})
# AMFP-2026: a Mac / Linux feature; the Windows exe (old vcxproj) never defined it.
if(WIN32)
  set(USERDIR_RESOURCES_DEFAULT OFF)
else()
  set(USERDIR_RESOURCES_DEFAULT ON)
endif()
OPTION(USERDIR_RESOURCES "Allow using local userdirectory resources" ${USERDIR_RESOURCES_DEFAULT})
option(SYSTEMWIDE_RESOURCES "Allow system-wide installation of game resources" OFF)
set(MACOSX_BUNDLE_COPYRIGHT "Copyright © 2010-2013 Frictional Games")

if (NOT DEFINED SYSTEMWIDE_RESOURCES_LOCATION)
  set (SYSTEMWIDE_RESOURCES_LOCATION "/usr/local/share/amnesia-amfp")
endif (NOT DEFINED SYSTEMWIDE_RESOURCES_LOCATION)

add_definitions(
  -DUSE_OALWRAPPER
  -DUSE_SDL2
)

add_subdirectory(../../HPL2/core core2)

if(USERDIR_RESOURCES)
    add_definitions(
        -DUSERDIR_RESOURCES
    )
endif()

set(VERSION "1.3.1")

# AMFP-2026: hpl-cjk-text (Rust staticlib: CJK line breaking / text decode), built by cargo.
set(AMFP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")
set(CJK_TARGET_DIR "${CMAKE_BINARY_DIR}/cargo")
set(CJK_LIB "${CJK_TARGET_DIR}/release/${CMAKE_STATIC_LIBRARY_PREFIX}hpl_cjk_text${CMAKE_STATIC_LIBRARY_SUFFIX}")
add_custom_command(OUTPUT "${CJK_LIB}"
    COMMAND cargo build --release -p hpl-cjk-text --manifest-path "${AMFP_ROOT}/Cargo.toml" --target-dir "${CJK_TARGET_DIR}"
    DEPENDS "${AMFP_ROOT}/crates/hpl-cjk-text/src/lib.rs"
    COMMENT "cargo: hpl-cjk-text"
    VERBATIM)
add_custom_target(hpl_cjk_text_build DEPENDS "${CJK_LIB}")
add_library(hpl_cjk_text STATIC IMPORTED GLOBAL)
set_target_properties(hpl_cjk_text PROPERTIES IMPORTED_LOCATION "${CJK_LIB}")
add_dependencies(hpl_cjk_text hpl_cjk_text_build)
if(MSVC)
  # A Rust staticlib on MSVC needs these Windows system libraries.
  set_target_properties(hpl_cjk_text PROPERTIES
    INTERFACE_LINK_LIBRARIES "ws2_32;userenv;ntdll;bcrypt;advapi32;synchronization") # newer Rust std: WaitOnAddress
endif()

# AMFP-2026: AmfpVersion.h (version + git commit) for the title menu, rewritten each build.
set(AMFP_GENERATED_DIR "${CMAKE_BINARY_DIR}/generated")
add_custom_target(amfp_version ALL
    COMMAND ${CMAKE_COMMAND} -DVERSION=${CMAKE_PROJECT_VERSION} -DSOURCE_DIR=${AMFP_ROOT}
            -DOUTPUT=${AMFP_GENERATED_DIR}/AmfpVersion.h -P ${AMFP_ROOT}/cmake/AmfpVersion.cmake
    BYPRODUCTS ${AMFP_GENERATED_DIR}/AmfpVersion.h
    COMMENT "AMFP Enhanced version")

add_subdirectory(game game)

# AMFP-2026: Windows root launcher (aamfp_enhanced.exe). The game and its DLLs install to
# amfp_enhanced/bin; this exe imports only Windows (static C runtime), so it can sit at the game
# root next to the original 32-bit DLLs, under the name Steam launch options and shortcuts use.
if(WIN32)
  add_executable(AmnesiaLauncher WIN32 launcher_stub/launcher_stub.c game/Lux.rc)
  set_target_properties(AmnesiaLauncher PROPERTIES
    OUTPUT_NAME "aamfp_enhanced"
    MSVC_RUNTIME_LIBRARY "MultiThreaded")
  target_compile_definitions(AmnesiaLauncher PRIVATE UNICODE _UNICODE)
  if(MSVC)
    target_link_options(AmnesiaLauncher PRIVATE /ENTRY:wWinMainCRTStartup)
  endif()
  add_dependencies(Amnesia AmnesiaLauncher)
  set_target_properties(AmnesiaLauncher PROPERTIES RUNTIME_OUTPUT_DIRECTORY "$<TARGET_FILE_DIR:Amnesia>")
endif()

add_custom_target(GameRelease
    DEPENDS Amnesia
)

install (TARGETS Amnesia
         RUNTIME DESTINATION bin
         BUNDLE DESTINATION .) # AMFP-2026: macOS app bundle

# AMFP-2026: the standalone C++ unit tests (tests/cpp), run with ctest / pixi run test-cpp.
option(AMFP_TESTS "Build the AMFP-2026 unit tests" ON)
if(AMFP_TESTS)
  enable_testing()
  file(GLOB amfp_tests "${AMFP_ROOT}/tests/cpp/test_*.cpp")
  foreach(test_src ${amfp_tests})
    get_filename_component(test_name ${test_src} NAME_WE)
    add_executable(${test_name} EXCLUDE_FROM_ALL ${test_src})
    target_link_libraries(${test_name} hpl_cjk_text ${CMAKE_DL_LIBS})
    if(UNIX AND NOT APPLE)
      target_link_libraries(${test_name} pthread)
    endif()
    if(test_name STREQUAL "test_script_calls")
      # Native script calls through the real AngelScript build (ARM64 port) and string add-on.
      target_sources(${test_name} PRIVATE "${AMFP_ROOT}/HPL2/core/sources/impl/scriptstdstring.cpp")
      target_include_directories(${test_name} PRIVATE
        "${AMFP_ROOT}/HPL2/dependencies/AngelScript/include" "${AMFP_ROOT}/HPL2/core/include")
      target_link_libraries(${test_name} AngelScript)
    endif()
    add_test(NAME ${test_name} COMMAND ${test_name})
    list(APPEND amfp_test_targets ${test_name})
  endforeach()
  add_custom_target(amfp_tests DEPENDS ${amfp_test_targets})
endif()
