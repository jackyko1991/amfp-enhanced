# AMFP Enhanced: one CMake build for Windows, Linux and macOS.
# Configure with a preset (CMakePresets.json): cmake --preset linux | macos | windows
# or through pixi: pixi run build / pixi run test-cpp
cmake_minimum_required(VERSION 3.25)
project(AMFPEnhanced VERSION 0.1.0 LANGUAGES C CXX) # shown on the title menu

enable_testing() # ctest from the build folder root finds the unit tests in Game/src

add_subdirectory(Game/src)
