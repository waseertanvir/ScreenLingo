# Imported target for the statically built bergamot-translator.
#
# The libraries carry their own copies of protobuf-lite (inside sentencepiece)
# and PCRE2. Link them into a shared library built with
# -Wl,--exclude-libs,ALL so those symbols cannot clash with other copies in the
# same process.

include(CMakeFindDependencyMacro)
find_dependency(Threads)

get_filename_component(_bergamot_prefix "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)

if(NOT TARGET unofficial::bergamot-translator::bergamot-translator)
    set(_bergamot_libraries)
    # Ordered so each library comes before the ones it uses.
    foreach(_library IN ITEMS bergamot-translator marian ssplit sentencepiece_train sentencepiece intgemm onnx-sgemm pcre2-8)
        if(WIN32)
            file(GLOB _found "${_bergamot_prefix}/lib/bergamot/${_library}.lib"
                             "${_bergamot_prefix}/lib/bergamot/${_library}-static.lib")
            list(APPEND _bergamot_libraries ${_found})
            unset(_found)
        else()
            list(APPEND _bergamot_libraries "${_bergamot_prefix}/lib/bergamot/lib${_library}.a")
        endif()
    endforeach()
    if(WIN32)
        # Marian uses PathMatchSpec and friends from the shell light-weight API.
        list(APPEND _bergamot_libraries shlwapi)
    endif()

    set(_bergamot_include "${_bergamot_prefix}/include/bergamot")
    set(_marian_include "${_bergamot_include}/3rd_party/marian-dev/src")
    add_library(unofficial::bergamot-translator::bergamot-translator INTERFACE IMPORTED)
    set_target_properties(unofficial::bergamot-translator::bergamot-translator PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES
            "${_bergamot_include};${_marian_include};${_marian_include}/3rd_party;${_marian_include}/3rd_party/intgemm;${_bergamot_include}/ssplit"
        # Must match the build: several of these change class layouts in the headers.
        INTERFACE_COMPILE_DEFINITIONS
            "COMPILE_CPU=1;USE_INTGEMM=1;USE_ONNX_SGEMM=1;USE_SENTENCEPIECE;USE_SSE2;WASM_COMPATIBLE_SOURCE;_USE_INTERNAL_STRING_VIEW;$<$<PLATFORM_ID:Windows>:PCRE2_STATIC>"
        INTERFACE_LINK_LIBRARIES "${_bergamot_libraries};Threads::Threads")
    unset(_bergamot_libraries)
    unset(_bergamot_include)
    unset(_marian_include)
endif()
unset(_bergamot_prefix)
