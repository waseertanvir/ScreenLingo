#!/usr/bin/env bash
# Formats the sources with clang-format, then runs the clang-tidy build.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
mapfile -t sources < <(find src tests -name '*.cpp' -o -name '*.h')
clang-format -i "${sources[@]}"
scripts/dev_build.sh lint > /dev/null
status=$?
grep -E "warning:|error:" build/lint-build.log | sed "s|$PWD/||" | sort -u | head -60
echo "lint exit $status"
exit $status
