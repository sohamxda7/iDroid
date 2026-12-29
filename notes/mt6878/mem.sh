#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# mem.sh OUT [SECONDS] [EVERY]: the phone's memory while something else runs: one line every EVERY seconds (the GPU's
# largest user is iDroid's GPU host)
timeout $((${2:-60}+15)) adb shell "N=$((${2:-60}/${3:-5})); E=${3:-5}"';i=0
while [ $i -lt $N ]; do echo "$(date +%T) $(awk "/^MemAvailable|^SwapFree/{printf \"%s %d  \", \$1, \$2/1024}" /proc/meminfo) $(dumpsys gpu --gpumem 2>/dev/null | awk "/Global total/{g=\$3} /^Proc/{if (\$4>m) m=\$4} END {printf \"gpu-all %d  gpu-host %d  \", g/1048576, m/1048576}") $(awk "/^pswpin|^pswpout|^pgmajfault/{printf \"%s %d  \", \$1, \$2}" /proc/vmstat)"; sleep $E; i=$((i+1)); done' > "$1"
