cmake_minimum_required(VERSION 3.25)

project(ScreenLingo VERSION 0.1.0 LANGUAGES CXX)

option(SCREENLINGO_BUILD_TESTS "Build the test suite" ON)
option(SCREENLINGO_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(SCREENLINGO_CLANG_TIDY "Run clang-tidy on every translation unit" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(cmake/CompilerWarnings.cmake)
include(cmake/Sanitizers.cmake)
include(cmake/ClangTidy.cmake)

find_package(Leptonica CONFIG REQUIRED)
find_package(Tesseract CONFIG REQUIRED)
find_package(unofficial-cld3 CONFIG REQUIRED)
find_package(unofficial-bergamot-translator CONFIG REQUIRED)
find_package(Qt6 CONFIG REQUIRED COMPONENTS Core DBus Gui Widgets)

# PipeWire and the X11 libraries belong to the running desktop, so they come
# from the system rather than vcpkg.
find_package(PkgConfig REQUIRED)
pkg_check_modules(PipeWire REQUIRED IMPORTED_TARGET libpipewire-0.3)
pkg_check_modules(Xcb REQUIRED IMPORTED_TARGET xcb xcb-randr)

add_subdirectory(src)

if(SCREENLINGO_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
