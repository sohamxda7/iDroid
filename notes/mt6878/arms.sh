#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# arms.sh SERIES ARM...: one boot for each ARM (NAME=HOST_ARG,HOST_ARG or NAME= for none), two latency runs in each.
# Stops where iDroid is no longer in front, or the battery reaches 41.5 C.
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
S=$1; shift; W=$(dirname "$0"); L=$W/../logs/ab; k=0
for a in "$@"; do k=$((k+1)); n=${a%%=*}; args=${a#*=}
  T=$(adb shell dumpsys battery | awk '/  temperature/{print $2}' | tr -d '\r'); [ "$T" -lt 415 ] || { echo "INVALID: ${T} is too hot"; exit 5; }
  bash "$W/start.sh" "$S-$k-$n" ${args//,/ } 2>&1 | tail -2 || exit 4
  for r in 1 2; do O=$L/$S-$k-$n-$r; mkdir -p "$O"
    FETCH=0 MODES="- -" bash "$W/lagq.sh" "$O" 4 > "$O.txt" 2>&1; grep INVALID "$O.txt" && exit 3
    bash "$W/lagfetch.sh" "$O" >> "$O.txt" 2>&1; echo "== $S-$k-$n-$r temp $T"; grep -E "^(back|open) " "$O.txt"
  done
done; echo finished
