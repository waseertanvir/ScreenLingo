#!/usr/bin/env bash
# Samples a running process and prints its average CPU use and memory.
# Usage: scripts/measure_process.sh PID [SECONDS]   (Linux only, reads /proc)
set -euo pipefail

pid=${1:?usage: measure_process.sh PID [SECONDS]}
seconds=${2:-60}
ticks_per_second=$(getconf CLK_TCK)

cpu_ticks() {
    # Fields 14 and 15 of /proc/PID/stat are user and system time in clock ticks.
    awk '{ print $14 + $15 }' "/proc/$pid/stat"
}

memory_kb() {
    awk -v key="$1" '$1 == key":" { print $2 }' "/proc/$pid/$2"
}

start_ticks=$(cpu_ticks)
sleep "$seconds"
end_ticks=$(cpu_ticks)

awk -v ticks=$((end_ticks - start_ticks)) -v hz="$ticks_per_second" -v s="$seconds" \
    'BEGIN { printf "cpu      %.2f %% of one core over %d s\n", 100 * ticks / hz / s, s }'
echo "rss      $(memory_kb VmRSS status) kB"
echo "peak rss $(memory_kb VmHWM status) kB"
echo "pss      $(memory_kb Pss smaps_rollup) kB"
