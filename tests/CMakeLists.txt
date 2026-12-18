find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

set(SCREENLINGO_TEST_MODELS_DIR "${PROJECT_SOURCE_DIR}/build/models"
    CACHE PATH "Models used by the OCR and translation integration tests")

add_executable(screenlingo_tests
  core/block_translator_test.cpp
  core/chip_layout_test.cpp
  core/geometry_test.cpp
  core/image_test.cpp
  core/raw_frame_test.cpp
  core/scan_pipeline_test.cpp
  core/text_layout_test.cpp
  core/text_test.cpp
  cli/block_format_test.cpp
  cli/command_line_test.cpp
  engines/image_file_test.cpp
  engines/language_detector_impl_test.cpp
  engines/model_files_test.cpp
  engines/ocr_engine_impl_test.cpp
  engines/translator_impl_test.cpp
  test_paths.cpp)
target_include_directories(screenlingo_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(screenlingo_tests PRIVATE
  SCREENLINGO_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
  SCREENLINGO_TEST_MODELS_DIR="${SCREENLINGO_TEST_MODELS_DIR}")
target_link_libraries(screenlingo_tests PRIVATE
  screenlingo_cli_lib screenlingo_leptonica screenlingo_tesseract screenlingo_cld3
  screenlingo_bergamot screenlingo_bergamot_models
  GTest::gtest GTest::gtest_main)
screenlingo_enable_warnings(screenlingo_tests)

# A cross-built test binary runs through an emulator (Wine), which is only
# guaranteed to be set up when the tests run, not while building.
if(CMAKE_CROSSCOMPILING)
  gtest_discover_tests(screenlingo_tests DISCOVERY_MODE PRE_TEST)
else()
  gtest_discover_tests(screenlingo_tests)
endif()
