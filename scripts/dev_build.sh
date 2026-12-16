#!/usr/bin/env bash
# Configures and builds one preset, printing only diagnostics.
# Usage: scripts/dev_build.sh PRESET [TARGET...]
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
if [ -f ../screenlingo-env.sh ]; then
    source ../screenlingo-env.sh
fi
preset=${1:?usage: dev_build.sh PRESET [TARGET...]}
shift
targets=()
for target in "$@"; do
    targets+=(--target "$target")
done
cmake --preset "$preset" > "build/$preset-configure.log" 2>&1 || {
    grep -A8 -E "CMake Error" "build/$preset-configure.log" | head -40
    exit 1
}
cmake --build --preset "$preset" "${targets[@]}" -- -k 0 > "build/$preset-build.log" 2>&1
status=$?
grep -E "error|warning:" "build/$preset-build.log" | grep -v "^ninja: build stopped" | head -60
echo "build exit $status"
exit $status
