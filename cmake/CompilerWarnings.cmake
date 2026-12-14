# Every first-party target opts in with screenlingo_enable_warnings(<target>).
# Third-party headers come in as SYSTEM includes through vcpkg, so they stay quiet.
function(screenlingo_enable_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive-)
  else()
    target_compile_options(${target} PRIVATE
      -Wall -Wextra -Wpedantic -Werror
      -Wshadow -Wconversion -Wsign-conversion -Wold-style-cast
      -Wnon-virtual-dtor -Woverloaded-virtual -Wnull-dereference
      -Wcast-align -Wdouble-promotion -Wimplicit-fallthrough)
  endif()
endfunction()
