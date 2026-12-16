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

add_subdirectory(src)

if(SCREENLINGO_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
