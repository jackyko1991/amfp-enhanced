cmake_minimum_required (VERSION 3.10)
project(Amnesia)

include_directories(
	${HPL2_INCLUDE_DIR}
	${DEP_INCLUDE_DIR}
)

link_directories(
    ${DEP_LIB_DIR}
)

file(GLOB all_sources RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    *.cpp
    *.h
)
file(GLOB excluded_source RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    LuxProp_OilBarrel.cpp
    LuxInsanityHandler.cpp
)
list(REMOVE_ITEM all_sources ${excluded_source})

if (APPLE)
    set(mac_assets
        aamfp.icns
    )
    list(APPEND all_sources
        ${mac_assets}
    )
    set_source_files_properties(${mac_assets}
        PROPERTIES
            MACOSX_PACKAGE_LOCATION Resources
    )
endif()

set(compile_defs "")
set(demo_compile_defs "LUX_DEMO_VERSION")

list(APPEND compile_defs ${HPL2_DEFINES})

option(USE_GAMEPAD "Enable gamepad support" ON)
if(USE_GAMEPAD)
	list(APPEND compile_defs USE_GAMEPAD)
	list(APPEND demo_compile_defs USE_GAMEPAD)
endif()

set(full_sources ${all_sources})

add_executable(Amnesia MACOSX_BUNDLE
    ${full_sources}
)
target_link_libraries(Amnesia HPL2 hpl_cjk_text ${CMAKE_DL_LIBS}) # AMFP-2026: Rust text lib
add_dependencies(Amnesia amfp_version)
target_include_directories(Amnesia PRIVATE ${AMFP_GENERATED_DIR}) # AmfpVersion.h
if(WIN32)
  # AMFP-2026: icon and the DPI-aware manifest (were in the old Lux.vcxproj)
  target_sources(Amnesia PRIVATE Lux.rc amfp2026.manifest)
endif()
if(UNIX AND NOT APPLE)
  target_link_libraries(Amnesia pthread)
endif()
if(WIN32)
  # AMFP-2026: GUI subsystem (the engine provides WinMain); dbghelp for the crash minidump.
  set_target_properties(Amnesia PROPERTIES WIN32_EXECUTABLE ON)
  target_link_libraries(Amnesia dbghelp)
  # Copy the environment's runtime DLLs next to the exe (lib\..\bin of the conda prefix).
  get_filename_component(amfp_lib_dir "${OPENAL_LIBRARY}" DIRECTORY)
  get_filename_component(amfp_dll_dir "${amfp_lib_dir}/../bin" ABSOLUTE)
  get_filename_component(amfp_linker_dir "${CMAKE_LINKER}" DIRECTORY)
  find_program(AMFP_DUMPBIN dumpbin HINTS "${amfp_linker_dir}" REQUIRED)
  add_custom_command(TARGET Amnesia POST_BUILD
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:Amnesia> -DDLL_DIR=${amfp_dll_dir}
            -DDUMPBIN=${AMFP_DUMPBIN} -P ${CMAKE_CURRENT_SOURCE_DIR}/../CopyRuntimeDlls.cmake
    COMMENT "Copying runtime DLLs next to AmnesiaAMFP.exe"
    VERBATIM)
endif()
set_target_properties(Amnesia PROPERTIES
	OUTPUT_NAME "AmnesiaAMFP"
	COMPILE_DEFINITIONS "${compile_defs}"
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Game-Info.plist"
	MACOSX_BUNDLE_ICON_FILE "aamfp.icns"
	MACOSX_BUNDLE_BUNDLE_VERSION ${VERSION}
	MACOSX_BUNDLE_SHORT_VERSION_STRING ${VERSION}
	# AMFP-2026: our own identity, not Frictional's (unofficial fork)
	MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.amfp-enhanced.game"
	MACOSX_BUNDLE_DISPLAY_NAME "AMFP Enhanced"
    MACOSX_BUNDLE_BUNDLE_NAME "AMFP Enhanced"
)

add_executable(AmnesiaDemo MACOSX_BUNDLE EXCLUDE_FROM_ALL
    ${all_sources}
)
target_link_libraries(AmnesiaDemo HPL2)
set_target_properties(AmnesiaDemo PROPERTIES
	OUTPUT_NAME "AmnesiaAMFPDemo"
	COMPILE_DEFINITIONS "${demo_compile_defs}"
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Game-Info.plist"
	MACOSX_BUNDLE_ICON_FILE "aamfp.icns"
	MACOSX_BUNDLE_BUNDLE_VERSION ${VERSION}
	MACOSX_BUNDLE_SHORT_VERSION_STRING "${VERSION}-demo"
	MACOSX_BUNDLE_GUI_IDENTIFIER "com.frictionalgames.aamfp-game-demo"
    MACOSX_BUNDLE_BUNDLE_NAME "Amnesia: A Machine for Pigs - Demo"
)

IF(APPLE)
	# AMFP-2026: PostBuildMacBundle (copying the bundled 2013 frameworks) came from the old root
	# CMakeLists and is gone; libraries now come from conda-forge. Release bundling comes later.
	install(TARGETS Amnesia
		RUNTIME DESTINATION "${CMAKE_CURRENT_SOURCE_DIR}/../../redist"
		BUNDLE DESTINATION "${CMAKE_CURRENT_SOURCE_DIR}/../../redist"
	)
ENDIF()

# vim: noet ts=4:
