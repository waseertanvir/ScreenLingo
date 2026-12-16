if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
  message(FATAL_ERROR "Only Linux is supported so far; Windows and macOS arrive in milestone 7.")
endif()

add_library(screenlingo_core STATIC
  core/block_translator.cpp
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

add_library(screenlingo_cld3 STATIC engines/cld3/language_detector_impl.cpp)
target_link_libraries(screenlingo_cld3 PUBLIC screenlingo_core PRIVATE unofficial::cld3::cld3)
screenlingo_enable_warnings(screenlingo_cld3)

# Finding model files needs no Marian headers, so it is testable on its own.
add_library(screenlingo_bergamot_models STATIC engines/bergamot/model_files.cpp)
target_include_directories(screenlingo_bergamot_models PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(screenlingo_bergamot_models PROPERTIES POSITION_INDEPENDENT_CODE ON)
screenlingo_enable_warnings(screenlingo_bergamot_models)

# bergamot links its own copies of protobuf-lite and PCRE2, and CLD3 links a
# different protobuf. Keeping bergamot in a shared library that exports only
# makeTranslator() stops the two protobufs from resolving to each other.
add_library(screenlingo_bergamot SHARED
  engines/bergamot/translator_factory.cpp
  engines/bergamot/translator_impl.cpp)
target_include_directories(screenlingo_bergamot PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(screenlingo_bergamot PRIVATE SCREENLINGO_BERGAMOT_BUILDING)
target_link_libraries(screenlingo_bergamot PRIVATE
  screenlingo_bergamot_models unofficial::bergamot-translator::bergamot-translator)
set_target_properties(screenlingo_bergamot PROPERTIES
  CXX_VISIBILITY_PRESET hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_link_options(screenlingo_bergamot PRIVATE LINKER:--exclude-libs,ALL)
screenlingo_enable_warnings(screenlingo_bergamot)

add_library(screenlingo_platform STATIC
  platform/linux/data_directory.cpp
  platform/linux/process_hardening.cpp
  platform/linux/system_language.cpp)
target_include_directories(screenlingo_platform PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
screenlingo_enable_warnings(screenlingo_platform)

add_library(screenlingo_cli_lib STATIC
  cli/block_format.cpp
  cli/command_line.cpp)
target_link_libraries(screenlingo_cli_lib PUBLIC screenlingo_core)
screenlingo_enable_warnings(screenlingo_cli_lib)

add_executable(screenlingo-cli cli/main.cpp)
target_link_libraries(screenlingo-cli PRIVATE
  screenlingo_cli_lib screenlingo_leptonica screenlingo_tesseract screenlingo_cld3
  screenlingo_bergamot screenlingo_platform)
screenlingo_enable_warnings(screenlingo-cli)
