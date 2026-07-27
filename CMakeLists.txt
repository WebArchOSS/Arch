cmake_minimum_required(VERSION 3.20)
project(Arch VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ARCH_BUILD_TESTS "Build the Arch test suite" ON)

add_subdirectory(engine)

if(ARCH_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

# Platform UI wrappers (platform/) are not built from this file: Windows and
# Linux link against the engine libraries defined here, but macOS, iOS, and
# Android build through Xcode and Gradle respectively. See docs/BUILDING.md.
