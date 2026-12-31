#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# lagfetch.sh OUTDIR: fetches what lagq.sh or homeq.sh left on the phone, with the logs, and analyses it
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1; O=$1; D=$(dirname "$0")
timeout 60 adb pull -q /data/local/tmp/idroid-probes/lag "$(cygpath -w "$O")" >/dev/null && mv "$O"/lag/* "$O/" && rmdir "$O/lag" && adb shell rm -r /data/local/tmp/idroid-probes/lag
adb exec-out run-as dev.idroid.panel tail -c 3000000 files/gpu-host.log > "$O/gpu-host.log" &
adb exec-out run-as dev.idroid.panel tail -c 1000000 files/ikernel.log > "$O/ikernel.log" &
adb exec-out run-as dev.idroid.panel sh -c 'for p in /proc/[0-9]*; do echo "${p#/proc/} $(tr "\0" " " < $p/cmdline 2>/dev/null | cut -c1-600)"; done' > "$O/cmdlines" 2>/dev/null & wait
python "$(cygpath -w "$D/abq.py")" "$(cygpath -w "$O")"
