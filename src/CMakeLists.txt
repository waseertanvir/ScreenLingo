add_library(screenlingo_core STATIC
  core/block_translator.cpp
  core/chip_layout.cpp
  core/geometry.cpp
  core/image.cpp
  core/overlay.cpp
  core/raw_frame.cpp
  core/scan_pipeline.cpp
  core/screen_capture.cpp
  core/text.cpp
  core/text_layout.cpp)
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
# A Windows DLL exports only what is marked __declspec(dllexport) anyway.
if(NOT WIN32)
  target_link_options(screenlingo_bergamot PRIVATE LINKER:--exclude-libs,ALL)
endif()
screenlingo_enable_warnings(screenlingo_bergamot)

add_library(screenlingo_engines STATIC engines/engine_set.cpp)
target_link_libraries(screenlingo_engines PUBLIC
  screenlingo_core screenlingo_tesseract screenlingo_cld3 screenlingo_bergamot)
screenlingo_enable_warnings(screenlingo_engines)

if(WIN32)
  add_library(screenlingo_platform STATIC
    platform/windows/data_directory.cpp
    platform/windows/process_hardening.cpp
    platform/windows/system_language.cpp)
  target_link_libraries(screenlingo_platform PRIVATE advapi32 ole32 shell32 uuid)
else()
  add_library(screenlingo_platform STATIC
    platform/linux/data_directory.cpp
    platform/linux/process_hardening.cpp
    platform/linux/system_language.cpp)
endif()
target_include_directories(screenlingo_platform PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
screenlingo_enable_warnings(screenlingo_platform)

# Window tracking and screen capture.
if(WIN32)
  # Win32: the foreground window, GetCursorPos and GDI screen copies.
  add_library(screenlingo_desktop STATIC
    platform/windows/desktop_session.cpp
    platform/windows/pointer_tracker_impl.cpp
    platform/windows/screen_capture_impl.cpp
    platform/windows/window_tracker_impl.cpp)
  target_link_libraries(screenlingo_desktop
    PUBLIC screenlingo_core screenlingo_platform
    PRIVATE Qt6::Core gdi32 user32)
else()
  # Wayland goes through xdg-desktop-portal (Qt D-Bus) and PipeWire; X11
  # through xcb. GNOME needs the bundled extension to know the focused window.
  add_library(screenlingo_desktop STATIC
    platform/linux/desktop_session.cpp
    platform/linux/gnome/pointer_tracker_impl.cpp
    platform/linux/gnome/window_tracker_impl.cpp
    platform/linux/wayland/pipewire_stream.cpp
    platform/linux/wayland/portal_request.cpp
    platform/linux/wayland/portal_screen_cast.cpp
    platform/linux/wayland/screen_capture_impl.cpp
    platform/linux/x11/connection.cpp
    platform/linux/x11/pointer_tracker_impl.cpp
    platform/linux/x11/screen_capture_impl.cpp
    platform/linux/x11/window_tracker_impl.cpp)
  set_target_properties(screenlingo_desktop PROPERTIES AUTOMOC ON)
  target_link_libraries(screenlingo_desktop
    PUBLIC screenlingo_core screenlingo_platform
    PRIVATE Qt6::Core Qt6::DBus PkgConfig::PipeWire PkgConfig::Xcb)
endif()
screenlingo_enable_warnings(screenlingo_desktop)

add_library(screenlingo_cli_lib STATIC
  cli/block_format.cpp
  cli/command_line.cpp)
target_link_libraries(screenlingo_cli_lib PUBLIC screenlingo_core)
screenlingo_enable_warnings(screenlingo_cli_lib)

add_executable(screenlingo-cli cli/main.cpp)
target_link_libraries(screenlingo-cli PRIVATE
  screenlingo_cli_lib screenlingo_engines screenlingo_leptonica screenlingo_desktop
  screenlingo_platform Qt6::Core)
screenlingo_enable_warnings(screenlingo-cli)

# The overlay: translucent, click-through chip windows.
add_library(screenlingo_ui STATIC
  ui/chip_window.cpp
  ui/overlay_impl.cpp)
target_link_libraries(screenlingo_ui PUBLIC screenlingo_core Qt6::Widgets)
screenlingo_enable_warnings(screenlingo_ui)

add_executable(screenlingo
  app/main.cpp
  app/scan_loop.cpp)
target_link_libraries(screenlingo PRIVATE
  screenlingo_ui screenlingo_engines screenlingo_desktop screenlingo_platform Qt6::Widgets)
screenlingo_enable_warnings(screenlingo)

