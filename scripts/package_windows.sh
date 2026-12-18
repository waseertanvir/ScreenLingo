#!/usr/bin/env bash
# Collects the MinGW cross-build into a folder that runs on any 64-bit Windows
# 10 or 11 machine as it is, and zips it.
# Usage: scripts/package_windows.sh [MODEL_GROUPS]
#   MODEL_GROUPS: models to bundle, as for setup_models.cmake's ONLY
#   (default "Latin;de;fr;es"); "none" bundles no models.
set -euo pipefail
cd "$(dirname "$0")/.."

model_groups=${1:-"Latin;de;fr;es"}
build=build/mingw-release
installed=build/vcpkg_installed/x64-mingw-dynamic-release
package=build/package/ScreenLingo-windows
gcc_runtime=$(dirname "$(x86_64-w64-mingw32-g++-posix -print-libgcc-file-name)")

rm -rf "$package" "$package.zip"
mkdir -p "$package/platforms" "$package/styles"

cp "$build"/bin/screenlingo.exe "$build"/bin/screenlingo-cli.exe "$build"/bin/*.dll "$package/"
cp "$installed"/bin/*.dll "$package/"
# Qt loads its Windows backend and native widget style as plugins from
# folders next to the executable.
cp "$installed"/Qt6/plugins/platforms/qwindows.dll "$package/platforms/"
cp "$installed"/Qt6/plugins/styles/*.dll "$package/styles/" 2>/dev/null || rmdir "$package/styles"
# The GCC runtime the MinGW compiler links everything against.
cp "$gcc_runtime"/libstdc++-6.dll "$gcc_runtime"/libgcc_s_seh-1.dll \
   /usr/x86_64-w64-mingw32/lib/libwinpthread-1.dll "$package/"

if [ "$model_groups" != "none" ]; then
    # Reuse models already downloaded for the tests; setup_models.cmake then
    # only verifies their checksums and fetches whatever is missing.
    if [ -d build/models ]; then
        mkdir -p "$package/models/tesseract/script" "$package/models/translation"
        cp build/models/tesseract/osd.traineddata "$package/models/tesseract/" 2>/dev/null || true
        IFS=';' read -ra groups <<< "$model_groups"
        for group in "${groups[@]}"; do
            cp "build/models/tesseract/script/$group.traineddata" \
                "$package/models/tesseract/script/" 2>/dev/null || true
            cp -r "build/models/translation/$group-en" "$package/models/translation/" 2>/dev/null || true
        done
    fi
    cmake "-DMODELS_DIR=$package/models" "-DONLY=$model_groups" -P scripts/setup_models.cmake
fi

(cd "$(dirname "$package")" && rm -f "$(basename "$package").zip" &&
    zip -qr "$(basename "$package").zip" "$(basename "$package")")
echo "$package.zip"
du -sh "$package" "$package.zip"
