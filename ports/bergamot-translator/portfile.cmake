# bergamot-translator has no install rules and pulls its dependencies in as git
# submodules, which vcpkg does not fetch. Each submodule is downloaded at the
# commit the pinned bergamot revision records, then the static libraries and
# headers are installed by hand.

# Unoptimized Marian is too slow to be useful, so debug consumers link this too.
set(VCPKG_BUILD_TYPE release)

vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO browsermt/bergamot-translator
    REF 9271618ebbdc5d21ac4dc4df9e72beb7ce644774
    SHA512 e3e1ce15001b1b9ab2004171f3380bc7ab72324eb5830bf0b55570d74247431393903c5bfcbd254c3b624a32e3d2045afb62aa257518fd15b098641a47460d15
    HEAD_REF main
)

function(add_submodule destination repo ref sha512)
    vcpkg_from_github(OUT_SOURCE_PATH submodule_path REPO "${repo}" REF "${ref}" SHA512 "${sha512}")
    file(REMOVE_RECURSE "${destination}")
    file(COPY "${submodule_path}/" DESTINATION "${destination}")
endfunction()

set(MARIAN "${SOURCE_PATH}/3rd_party/marian-dev")
add_submodule("${MARIAN}" browsermt/marian-dev 2781d735d4a10dca876d61be587afdab2726293c
    3b84529a762b11a771932d554f6bc332f5cd5c46e2c50528cc5ddafc28b8fb28af9ca3277c6656ae4e146611534e4298e6aa491b3b8f8a976b8cc1cfc3e781d9)
add_submodule("${SOURCE_PATH}/3rd_party/ssplit-cpp" browsermt/ssplit-cpp a311f9865ade34db1e8e080e6cc146f55dafb067
    ae841e320654169ae7cf30e9f5f333d16e83938ff1c306d7abc73c83fd1cf72bd5df1064e1a3acab996527dadc23cc48acb854ba60eb61a1425c896bc8750d6b)
add_submodule("${MARIAN}/src/3rd_party/intgemm" kpu/intgemm f7401513da71758dacce52fed1c7855549abee59
    cd9d57fa9f00f47b9b51b5b1693f1fb432877b7e6c8df4e6692ddc0ae14134d3183adae4276865a705a726a190d0f31ab731107b3ab04fe031f1b526134bfd0b)
add_submodule("${MARIAN}/src/3rd_party/onnxjs" browsermt/onnxjs 924924b08e9596b41aeebada4a172f026be95f5a
    65d31b950be9473514e02265577e6fab56c96dd3b5435f678d353ed6f0c178d26a168a23478aa0366a9db89503d4321d4d2dbff84e79cbc1b3b9dad6e7366970)
add_submodule("${MARIAN}/src/3rd_party/onnxjs/deps/eigen" abhi-agg/eigen-git-mirror fff37f4ca0397af9ed7e04f3bd6b893a1ea2b08e
    0d55cbc13846dddb3388df378b26932b2316bd41681ab5ee783d6a568720c2848c5c953535fddd53eddf140eb327629bec48dda951832cc1dc874050e788d710)
add_submodule("${MARIAN}/src/3rd_party/sentencepiece" browsermt/sentencepiece ae41b7740d7006596bb9257e83340b2620db9d00
    b22b332f01cbee34a112d8534fec9908131342f40542cdb300dea5fc45d8d77b0f2ec45b927b2a652feee8817207eca8729768192ab054a7d2faec259ae1f2af)
add_submodule("${MARIAN}/src/3rd_party/simd_utils" browsermt/simd_utils d0793d86aea9036a5bc77b9ca7791dff024168ca
    d0baa7aa40840a552c12375815084c7e3995727341ef3def12611b4c7007abbff33d5dd5046d3d3a921e86a7e27a7d2f8d3c210a3418c29a6944c5402fd44c4b)

# Marian generates its version header by running git, but a source archive has
# no git metadata. Write the header here and retarget the generating rule to an
# output nothing depends on, so it never runs.
file(MAKE_DIRECTORY "${MARIAN}/.git/logs")
file(TOUCH "${MARIAN}/.git/logs/HEAD")
file(WRITE "${MARIAN}/src/common/git_revision.h" "#define GIT_REVISION \"2781d735 2024\"\n")
vcpkg_replace_string("${MARIAN}/src/CMakeLists.txt"
    "add_custom_command(OUTPUT \${CMAKE_CURRENT_SOURCE_DIR}/common/git_revision.h"
    "add_custom_command(OUTPUT \${CMAKE_CURRENT_BINARY_DIR}/unused_git_revision.h")

# ssplit downloads PCRE2 while building unless its sources are already in
# place. Fetching it here verifies it and keeps the build itself offline.
vcpkg_download_distfile(PCRE2_ARCHIVE
    URLS "https://github.com/PhilipHazel/pcre2/releases/download/pcre2-10.39/pcre2-10.39.tar.gz"
    FILENAME "pcre2-10.39.tar.gz"
    SHA512 fe17ea0191a91d4e4fe88a44a07883db594941376a6e38556e03ff3b594820596fd3e43be2d73b700ca68cd0c44e38c33cc891a57b8ed65e34cd832196bc09b2
)
set(SSPLIT "${SOURCE_PATH}/3rd_party/ssplit-cpp")
set(PCRE2 "${SSPLIT}/src/3rd-party/pcre2-10.39")
file(REMOVE_RECURSE "${PCRE2}")
file(ARCHIVE_EXTRACT INPUT "${PCRE2_ARCHIVE}" DESTINATION "${SSPLIT}/src/3rd-party")

# Only the libraries are needed; the command-line demo would only slow the build.
vcpkg_replace_string("${SOURCE_PATH}/CMakeLists.txt" "add_subdirectory(app)" "")

if(VCPKG_TARGET_IS_WINDOWS)
    # PCRE2 is linked statically, which its header must know before it is included.
    vcpkg_replace_string("${SSPLIT}/src/ssplit/regex.h"
        "#define PCRE2_CODE_UNIT_WIDTH 8" "#define PCRE2_STATIC\n#define PCRE2_CODE_UNIT_WIDTH 8")
    # Aligned allocation is a Windows question, not an MSVC one; only the
    # header that defines _HAS_EXCEPTIONS is MSVC's own.
    set(ALIGNED "${SOURCE_PATH}/src/translator/aligned.h")
    vcpkg_replace_string("${ALIGNED}" "#ifdef _MSC_VER\n" "#ifdef _WIN32\n")
    vcpkg_replace_string("${ALIGNED}" "#include <vcruntime.h>\n"
        "#  ifdef _MSC_VER\n#include <vcruntime.h>\n#  endif\n")
endif()

# A template-id as constructor name is ill-formed in C++20, which GCC 13 rejects
# in ScreenLingo's own (C++20) code including this header.
set(SPDLOG_REGISTRY "${MARIAN}/src/3rd_party/spdlog/details/registry.h")
vcpkg_replace_string("${SPDLOG_REGISTRY}" "    registry_t<Mutex>() {}" "    registry_t() {}")
vcpkg_replace_string("${SPDLOG_REGISTRY}"
    "    registry_t<Mutex>(const registry_t<Mutex>&) = delete;"
    "    registry_t(const registry_t<Mutex>&) = delete;")

if(VCPKG_TARGET_IS_MINGW)
    # PCRE2 is a separate CMake run, which would otherwise build it with the
    # Linux host compiler.
    vcpkg_replace_string("${SSPLIT}/cmake/FindPCRE2.cmake"
        "-DCMAKE_TOOLCHAIN_FILE=\${CMAKE_TOOLCHAIN_FILE}"
        "-DCMAKE_TOOLCHAIN_FILE=${SCRIPTS}/toolchains/mingw.cmake -DVCPKG_TARGET_ARCHITECTURE=${VCPKG_TARGET_ARCHITECTURE}")
    # Marian and intgemm treat warnings as errors, and MinGW warns about things
    # that are fine at run time (e.g. strftime's %F, which the UCRT supports).
    vcpkg_replace_string("${MARIAN}/CMakeLists.txt" "-Wall; -Werror;" "-Wall;")
    vcpkg_replace_string("${MARIAN}/src/3rd_party/intgemm/CMakeLists.txt"
        "-pedantic -Werror" "-pedantic")
    # Windows' file system ignores case; the MinGW headers on Linux are lowercase.
    foreach(source IN ITEMS
            src/3rd_party/ExceptionWithCallStack.cpp
            src/3rd_party/spdlog/include/spdlog/sinks/msvc_sink.h
            src/3rd_party/spdlog/sinks/msvc_sink.h
            src/3rd_party/pathie-cpp/src/temp.cpp
            src/3rd_party/pathie-cpp/src/entry_iterator.cpp
            src/command/marian_decoder.cpp)
        file(READ "${MARIAN}/${source}" contents)
        string(REGEX REPLACE "include ([<\"])Windows\\.h" "include \\1windows.h" contents "${contents}")
        string(REGEX REPLACE "include ([<\"])WinBase\\.h" "include \\1winbase.h" contents "${contents}")
        string(REGEX REPLACE "include ([<\"])DbgHelp\\.h" "include \\1dbghelp.h" contents "${contents}")
        file(WRITE "${MARIAN}/${source}" "${contents}")
    endforeach()
endif()

if(VCPKG_TARGET_IS_WINDOWS AND NOT VCPKG_TARGET_IS_MINGW)
    # Marian, bergamot and SentencePiece force the static C runtime (/MT) and
    # link-time code generation. ScreenLingo and every other vcpkg library use
    # the DLL runtime (/MD), and a library mixing the two will not link.
    foreach(cmake_file IN ITEMS
            "${SOURCE_PATH}/CMakeLists.txt"
            "${MARIAN}/CMakeLists.txt")
        vcpkg_replace_string("${cmake_file}" "/MT " "/MD ")
        vcpkg_replace_string("${cmake_file}" "/MTd " "/MDd ")
        vcpkg_replace_string("${cmake_file}" " /GL " " ")
        vcpkg_replace_string("${cmake_file}" "/LTCG:incremental" "")
        vcpkg_replace_string("${cmake_file}" " /NODEFAULTLIB:MSVCRTD\")" "\")")
        vcpkg_replace_string("${cmake_file}" " /NODEFAULTLIB:MSVCRT\")" "\")")
    endforeach()
    vcpkg_replace_string("${MARIAN}/src/3rd_party/sentencepiece/CMakeLists.txt"
        "string(REPLACE \"/MD\" \"/MT\"" "string(REPLACE \"/MD\" \"/MD\"")
    # ssplit expects the static library under the name other compilers give it.
    vcpkg_replace_string("${PCRE2}/CMakeLists.txt"
        "PROPERTIES OUTPUT_NAME pcre2-8-static" "PROPERTIES OUTPUT_NAME pcre2-8")
endif()

# The bundled PCRE2 is configured by a nested CMake run that does not see
# command-line cache variables, so the CMake 4 compatibility floor goes in the environment.
set(ENV{CMAKE_POLICY_VERSION_MINIMUM} 3.5)

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        # Uses the portable GEMM fallback instead of a BLAS library.
        -DUSE_WASM_COMPATIBLE_SOURCE=ON
        # Portable baseline; intgemm still selects AVX2/AVX-512 kernels at run time.
        -DBUILD_ARCH=x86-64-v2
        -DCOMPILE_TESTS=OFF
        -DCOMPILE_PYTHON=OFF
        -DSSPLIT_USE_INTERNAL_PCRE2=ON
        -DCMAKE_POLICY_VERSION_MINIMUM=3.5
)
vcpkg_cmake_build()

set(BUILD_DIR "${CURRENT_BUILDTREES_DIR}/${TARGET_TRIPLET}-rel")

# MSVC names static libraries "name.lib" and PCRE2 calls its own "pcre2-8-static.lib".
foreach(library IN ITEMS bergamot-translator marian ssplit sentencepiece_train sentencepiece intgemm onnx-sgemm pcre2-8)
    file(GLOB_RECURSE found LIST_DIRECTORIES false
        "${BUILD_DIR}/lib${library}.a" "${BUILD_DIR}/${library}.lib" "${BUILD_DIR}/${library}-static.lib")
    if(NOT found)
        message(FATAL_ERROR "bergamot build produced no ${library} library")
    endif()
    list(GET found 0 first)
    # Private copies (PCRE2, SentencePiece, ...) go in their own folder so they
    # never collide with the regular vcpkg ports of the same libraries.
    file(INSTALL "${first}" DESTINATION "${CURRENT_PACKAGES_DIR}/lib/bergamot")
endforeach()

function(install_headers source destination)
    file(GLOB_RECURSE headers RELATIVE "${source}" LIST_DIRECTORIES false
        "${source}/*.h" "${source}/*.hpp" "${source}/*.hh" "${source}/*.inl" "${source}/*.ipp" "${source}/*.tcc")
    foreach(header IN LISTS headers)
        get_filename_component(directory "${header}" DIRECTORY)
        file(INSTALL "${source}/${header}" DESTINATION "${destination}/${directory}")
    endforeach()
endfunction()

# Headers keep their source-tree paths: bergamot includes some Marian headers as
# "3rd_party/marian-dev/src/...".
set(INCLUDE_ROOT "${CURRENT_PACKAGES_DIR}/include/bergamot")
set(MARIAN_INCLUDE "${INCLUDE_ROOT}/3rd_party/marian-dev/src")
install_headers("${SOURCE_PATH}/src/translator" "${INCLUDE_ROOT}/translator")
install_headers("${MARIAN}/src" "${MARIAN_INCLUDE}")
install_headers("${SOURCE_PATH}/3rd_party/ssplit-cpp/src/ssplit" "${INCLUDE_ROOT}/ssplit")
# A few headers include their implementation as a source file.
file(INSTALL "${SOURCE_PATH}/src/translator/threadsafe_batching_pool.cpp"
     DESTINATION "${INCLUDE_ROOT}/translator")
file(INSTALL "${MARIAN}/src/3rd_party/spdlog/details/format.cc"
     DESTINATION "${MARIAN_INCLUDE}/3rd_party/spdlog/details")
file(INSTALL "${MARIAN}/src/3rd_party/spdlog/include/spdlog/fmt/bundled/format.cc"
             "${MARIAN}/src/3rd_party/spdlog/include/spdlog/fmt/bundled/ostream.cc"
     DESTINATION "${MARIAN_INCLUDE}/3rd_party/spdlog/include/spdlog/fmt/bundled")
file(INSTALL "${BUILD_DIR}/src/translator/project_version.h" DESTINATION "${INCLUDE_ROOT}/translator")
file(INSTALL "${BUILD_DIR}/3rd_party/marian-dev/src/3rd_party/intgemm/intgemm/intgemm_config.h"
     DESTINATION "${MARIAN_INCLUDE}/3rd_party/intgemm/intgemm")

file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/unofficial-bergamot-translator-config.cmake"
     DESTINATION "${CURRENT_PACKAGES_DIR}/share/unofficial-bergamot-translator")
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/usage" DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE" "${MARIAN}/LICENSE.md")
