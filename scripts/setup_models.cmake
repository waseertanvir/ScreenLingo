# Downloads the OCR models listed in models/models.lock.json and verifies each
# one against its pinned SHA-256. This is the only part of ScreenLingo that
# touches the network; the application itself never does.
#
# Usage:
#   cmake -DMODELS_DIR=<dir> [-DONLY=Latin;Cyrillic] -P scripts/setup_models.cmake
#
# MODELS_DIR defaults to the per-user data directory. ONLY limits the download
# to the named scripts; the script detector (osd) is always included.

cmake_minimum_required(VERSION 3.25)

set(LOCK_FILE "${CMAKE_CURRENT_LIST_DIR}/../models/models.lock.json")

function(default_models_dir out_var)
  if(WIN32)
    set(${out_var} "$ENV{LOCALAPPDATA}/ScreenLingo/models" PARENT_SCOPE)
  elseif(APPLE)
    set(${out_var} "$ENV{HOME}/Library/Application Support/ScreenLingo/models" PARENT_SCOPE)
  elseif(DEFINED ENV{XDG_DATA_HOME} AND NOT "$ENV{XDG_DATA_HOME}" STREQUAL "")
    set(${out_var} "$ENV{XDG_DATA_HOME}/screenlingo/models" PARENT_SCOPE)
  else()
    set(${out_var} "$ENV{HOME}/.local/share/screenlingo/models" PARENT_SCOPE)
  endif()
endfunction()

function(is_requested path out_var)
  if(NOT DEFINED ONLY OR path STREQUAL "osd.traineddata")
    set(${out_var} TRUE PARENT_SCOPE)
    return()
  endif()
  get_filename_component(script_name "${path}" NAME_WE)
  if(script_name IN_LIST ONLY)
    set(${out_var} TRUE PARENT_SCOPE)
  else()
    set(${out_var} FALSE PARENT_SCOPE)
  endif()
endfunction()

function(has_expected_hash file expected_sha256 out_var)
  set(${out_var} FALSE PARENT_SCOPE)
  if(EXISTS "${file}")
    file(SHA256 "${file}" actual_sha256)
    if(actual_sha256 STREQUAL expected_sha256)
      set(${out_var} TRUE PARENT_SCOPE)
    endif()
  endif()
endfunction()

function(download_verified url destination expected_sha256)
  has_expected_hash("${destination}" "${expected_sha256}" already_present)
  if(already_present)
    message(STATUS "up to date  ${destination}")
    return()
  endif()
  message(STATUS "downloading ${url}")
  set(partial "${destination}.part")
  file(DOWNLOAD "${url}" "${partial}" TLS_VERIFY ON STATUS download_status)
  list(GET download_status 0 error_code)
  if(NOT error_code EQUAL 0)
    file(REMOVE "${partial}")
    message(FATAL_ERROR "download failed: ${url}: ${download_status}")
  endif()
  # Verified here rather than with EXPECTED_HASH, which aborts before the
  # partial file can be removed.
  file(SHA256 "${partial}" actual_sha256)
  if(NOT actual_sha256 STREQUAL expected_sha256)
    file(REMOVE "${partial}")
    message(FATAL_ERROR "checksum mismatch for ${url}\n  expected ${expected_sha256}\n  received ${actual_sha256}")
  endif()
  file(RENAME "${partial}" "${destination}")
endfunction()

function(install_tesseract_models lock_json models_dir)
  string(JSON base_url GET "${lock_json}" tesseract baseUrl)
  string(JSON file_count LENGTH "${lock_json}" tesseract files)
  math(EXPR last_index "${file_count} - 1")
  foreach(index RANGE ${last_index})
    string(JSON path GET "${lock_json}" tesseract files ${index} path)
    string(JSON sha256 GET "${lock_json}" tesseract files ${index} sha256)
    is_requested("${path}" requested)
    if(requested)
      download_verified("${base_url}${path}" "${models_dir}/tesseract/${path}" "${sha256}")
    endif()
  endforeach()
endfunction()

if(NOT DEFINED MODELS_DIR)
  default_models_dir(MODELS_DIR)
endif()
file(READ "${LOCK_FILE}" lock_json)
install_tesseract_models("${lock_json}" "${MODELS_DIR}")
message(STATUS "models installed in ${MODELS_DIR}")
