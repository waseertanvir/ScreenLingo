# vcpkg's community x64-mingw-dynamic-release triplet, plus one Qt setting for
# cross-building from Linux.
set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE dynamic)
set(VCPKG_ENV_PASSTHROUGH_UNTRACKED PATH)

set(VCPKG_CMAKE_SYSTEM_NAME MinGW)
set(VCPKG_POLICY_DLLS_WITHOUT_LIBS enabled)

set(VCPKG_BUILD_TYPE release)

# Qt would build its WebAssembly deployment tool for Windows, which requires a
# Linux copy of it among the host tools; ScreenLingo needs neither.
if(PORT STREQUAL "qtbase")
    list(APPEND VCPKG_CMAKE_CONFIGURE_OPTIONS -DFEATURE_wasmdeployqt=OFF)
endif()
