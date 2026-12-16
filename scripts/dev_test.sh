#!/usr/bin/env bash
# Builds a preset and runs its tests, printing a short summary.
# Usage: scripts/dev_test.sh PRESET
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
preset=${1:?usage: dev_test.sh PRESET}
scripts/dev_build.sh "$preset" || exit 1
ctest --preset "$preset" > "build/$preset-test.log" 2>&1
status=$?
grep -E "tests passed|\*\*\*Failed|\*\*\*Exception|Not Run|Skipped" "build/$preset-test.log" | head -30
if [ "$status" -ne 0 ]; then
    grep -B2 -A12 -E "Failure|ERROR: AddressSanitizer|runtime error" "build/$preset-test.log" | head -80
fi
echo "test exit $status"
exit $status
