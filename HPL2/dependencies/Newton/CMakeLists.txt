cmake_minimum_required (VERSION 3.10)
project (Newton)

set(Newton_VERSION_MAJOR 2)
set(Newton_VERSION_MINOR 31)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/core)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/physics)

if(NOT MSVC) # AMFP-2026: on MSVC this would wipe /EHsc and the other default flags
  set(CMAKE_CXX_FLAGS "-Wno-extern-c-compat")
endif()

add_library(Newton STATIC
  core/dg.cpp
  core/dgAABBPolygonSoup.cpp
  core/dgConvexHull3d.cpp
  core/dgConvexHull4d.cpp
  core/dgCRC.cpp
  core/dgDebug.cpp
  core/dgDelaunayTetrahedralization.cpp
  core/dgGeneralMatrix.cpp
  core/dgGeneralVector.cpp
  core/dgGoogol.cpp
  core/dgIntersections.cpp
  core/dgMatrix.cpp
  core/dgMemory.cpp
  core/dgNode.cpp
  core/dgPolygonSoupBuilder.cpp
  core/dgPolyhedra.cpp
  core/dgPolyhedraMassProperties.cpp
  core/dgQuaternion.cpp
  core/dgRandom.cpp
  core/dgRef.cpp
  core/dgRefCounter.cpp
  core/dgSmallDeterminant.cpp
  core/dgSPDMatrix.cpp
  core/dgSphere.cpp
  core/dgThreads.cpp
  core/dgTree.cpp
  core/dgTypes.cpp

  physics/dgBallConstraint.cpp
  physics/dgBilateralConstraint.cpp
  physics/dgBody.cpp
  physics/dgBodyMasterList.cpp
  physics/dgBroadPhaseCollision.cpp
  physics/dgCollision.cpp
  physics/dgCollisionBox.cpp
  physics/dgCollisionBVH.cpp
  physics/dgCollisionCapsule.cpp
  physics/dgCollisionChamferCylinder.cpp
  physics/dgCollisionCompound.cpp
  physics/dgCollisionCompoundBreakable.cpp
  physics/dgCollisionCone.cpp
  physics/dgCollisionConvex.cpp
  physics/dgCollisionConvexHull.cpp
  physics/dgCollisionConvexModifier.cpp
  physics/dgCollisionCylinder.cpp
  physics/dgCollisionEllipse.cpp
  physics/dgCollisionHeightField.cpp
  physics/dgCollisionMesh.cpp
  physics/dgCollisionNull.cpp
  physics/dgCollisionScene.cpp
  physics/dgCollisionSphere.cpp
  physics/dgCollisionUserMesh.cpp
  physics/dgConnectorConstraint.cpp
  physics/dgConstraint.cpp
  physics/dgContact.cpp
  physics/dgCorkscrewConstraint.cpp
  physics/dgHingeConstraint.cpp
  physics/dgMeshEffect.cpp
  physics/dgMeshEffect2.cpp
  physics/dgMinkowskiConv.cpp
  physics/dgNarrowPhaseCollision.cpp
  physics/dgPointToCurveConstraint.cpp
  physics/dgSlidingConstraint.cpp
  physics/dgUniversalConstraint.cpp
  physics/dgUpVectorConstraint.cpp
  physics/dgUserConstraint.cpp
#  physics/dgVehicleConstraint.cpp
  physics/dgWorld.cpp
  physics/dgWorldDynamicUpdate.cpp
  
  newton/Newton.cpp
  newton/NewtonClass.cpp
  )

# AMFP-2026: MSVC. Newton 2.x picks its Windows code paths (SSE intrinsics, 16-byte
# __declspec(align), Win32 threads) from _WIN_32_VER / _WIN_64_VER; Newton.h makes every
# MSVC consumer dllimport the API unless _NEWTON_USE_LIB says it is a static library.
if(MSVC)
  if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    target_compile_definitions(Newton PRIVATE _WIN_64_VER)
  else()
    target_compile_definitions(Newton PRIVATE _WIN_32_VER)
  endif()
  target_compile_definitions(Newton PUBLIC _NEWTON_USE_LIB)
endif()

# AMFP-2026: macOS. Newton's Mac code paths (pthreads, OSAtomic, 64-bit memory alignment in
# dgMemory.h) are switched on by _MAC_VER, which nothing else defines.
if(APPLE)
  target_compile_definitions(Newton PUBLIC _MAC_VER)
endif()

# AMFP-2026: Newton's SIMD code is SSE only. On other CPUs (Apple Silicon, Linux aarch64)
# build the plain scalar code, the same maths the default (non-SIMD) platform setting runs.
if(NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64|i[3-6]86|x86)$"
   OR CMAKE_OSX_ARCHITECTURES MATCHES "arm64")
  target_compile_definitions(Newton PUBLIC _SCALAR_ARITHMETIC_ONLY)
endif()
