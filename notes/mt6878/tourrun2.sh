#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# tourrun2.sh NAME SCENES...: tours in the running boot (Settings in front), fetched and analysed one by one
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1; W=$(cd "$(dirname "$0")" && pwd); N=$1; shift
for s in "$@"; do O=$W/../logs/ab/$N-$s; mkdir -p "$O"; bash "$W/tour2.sh" "$O" "$W/scenes/$s.txt" 1 | grep -E "INVALID|temperature|banner"; [ "${PIPESTATUS[0]}" = 0 ] || exit 1; BAD=$(grep -c INVALID "$O/tour.txt")
  adb pull -q /data/local/tmp/idroid-probes/lag/. "$(cygpath -w "$O")" >/dev/null; adb exec-out run-as dev.idroid.panel tail -c 6000000 files/gpu-host.log > "$O/gpu-host.log"
  python "$(cygpath -w "$W/tour.py")" "$(cygpath -w "$O")"; [ "$BAD" = 0 ] || exit 1; done
