# Every first-party target opts in with screenlingo_enable_warnings(<target>).
# Third-party headers come in as SYSTEM includes through vcpkg, so they stay quiet.
option(SCREENLINGO_WARNINGS_AS_ERRORS "Fail the build on compiler warnings" ON)

function(screenlingo_enable_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8 /Zc:__cplusplus)
    # getenv and friends are standard C++; MSVC's "unsafe function" advice does not apply.
    target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
    if(SCREENLINGO_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target} PRIVATE
      -Wall -Wextra -Wpedantic $<$<BOOL:${SCREENLINGO_WARNINGS_AS_ERRORS}>:-Werror>
      -Wshadow -Wconversion -Wsign-conversion -Wold-style-cast
      -Wnon-virtual-dtor -Woverloaded-virtual -Wnull-dereference
      -Wcast-align -Wdouble-promotion -Wimplicit-fallthrough)
  endif()
endfunction()
