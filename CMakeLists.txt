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

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  find_package(Qt6 CONFIG REQUIRED COMPONENTS Core DBus Gui Widgets)
  # PipeWire and the X11 libraries belong to the running desktop, so they come
  # from the system rather than vcpkg.
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(PipeWire REQUIRED IMPORTED_TARGET libpipewire-0.3)
  pkg_check_modules(Xcb REQUIRED IMPORTED_TARGET xcb xcb-randr)
elseif(WIN32)
  find_package(Qt6 CONFIG REQUIRED COMPONENTS Core Gui Widgets)
  # Windows finds DLLs next to the executable, so the translation DLL goes
  # where every executable, tests included, can load it. vcpkg copies its own
  # DLLs and the Qt plugins there after each link.
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
  # Windows 10 1703 or newer, for per-monitor DPI awareness v2.
  add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE
                          _WIN32_WINNT=0x0A00 WINVER=0x0A00)
  # Marian's headers produce more sections than an object file holds by default.
  if(MSVC)
    add_compile_options(/bigobj)
  else()
    add_compile_options(-Wa,-mbig-obj)
  endif()
else()
  message(FATAL_ERROR "Only Linux and Windows are supported so far.")
endif()

add_subdirectory(src)

if(SCREENLINGO_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
