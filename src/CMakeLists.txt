if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
  message(FATAL_ERROR "Only Linux is supported so far; Windows and macOS arrive in milestone 7.")
endif()

add_library(screenlingo_core STATIC
  core/text_layout.cpp
  core/geometry.cpp
  core/image.cpp
  core/text.cpp)
target_include_directories(screenlingo_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
screenlingo_enable_warnings(screenlingo_core)

add_library(screenlingo_tesseract STATIC engines/tesseract/ocr_engine_impl.cpp)
target_link_libraries(screenlingo_tesseract PUBLIC screenlingo_core PRIVATE Tesseract::libtesseract)
screenlingo_enable_warnings(screenlingo_tesseract)

add_library(screenlingo_leptonica STATIC engines/leptonica/image_file.cpp)
target_link_libraries(screenlingo_leptonica PUBLIC screenlingo_core PRIVATE leptonica)
# The Leptonica package exports its headers through a variable, not through its target.
target_include_directories(screenlingo_leptonica SYSTEM PRIVATE ${Leptonica_INCLUDE_DIRS})
screenlingo_enable_warnings(screenlingo_leptonica)

add_library(screenlingo_platform STATIC
  platform/linux/data_directory.cpp
  platform/linux/process_hardening.cpp)
target_include_directories(screenlingo_platform PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
screenlingo_enable_warnings(screenlingo_platform)

add_library(screenlingo_cli_lib STATIC
  cli/block_format.cpp
  cli/command_line.cpp)
target_link_libraries(screenlingo_cli_lib PUBLIC screenlingo_core)
screenlingo_enable_warnings(screenlingo_cli_lib)

add_executable(screenlingo-cli cli/main.cpp)
target_link_libraries(screenlingo-cli PRIVATE
  screenlingo_cli_lib screenlingo_leptonica screenlingo_tesseract screenlingo_platform)
screenlingo_enable_warnings(screenlingo-cli)
