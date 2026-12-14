if(NOT SCREENLINGO_CLANG_TIDY)
  return()
endif()

find_program(CLANG_TIDY_EXECUTABLE NAMES clang-tidy REQUIRED)
set(CMAKE_CXX_CLANG_TIDY "${CLANG_TIDY_EXECUTABLE};--warnings-as-errors=*")
