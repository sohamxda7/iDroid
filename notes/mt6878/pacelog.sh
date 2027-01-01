#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# pacelog.sh NAME SCENES: one boot with ikernel --log frames, a warm-up round and two that count, and the log's lines on the pacer. files/ikernel.args is removed afterwards;
# one that is there already stops the script.
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1; W=$(cd "$(dirname "$0")" && pwd); N=$1; S=$2; O=$W/../logs/ab/$N-$S
adb shell 'dumpsys window | grep mCurrentFocus' | grep -q dev.idroid.panel || { echo "INVALID: iDroid is not in front"; exit 1; }
adb shell 'run-as dev.idroid.panel ls files/ikernel.args 2>/dev/null' | grep -q . && { echo "INVALID: files/ikernel.args is there already"; exit 1; }
trap 'adb shell "run-as dev.idroid.panel rm -f files/ikernel.args"' EXIT
adb shell "am force-stop dev.idroid.panel; run-as dev.idroid.panel sh -c 'printf \"%s\n\" --log frames ${IKMORE:-} > files/ikernel.args; printf \"%s\n\" --trace-frames -v > files/gpu-host.args; rm -f files/gpu-host.log'; am start -n dev.idroid.panel/.MainActivity >/dev/null"
adb shell 'i=0; while [ $i -lt 45 ]; do n=$(run-as dev.idroid.panel grep -a -c "frame: " files/gpu-host.log 2>/dev/null); [ "${n:-0}" -gt 60 ] && sh /data/local/tmp/idroid-probes/athome.sh && break; sleep 2; i=$((i+1)); done; echo "Home after about $((i*2)) s"; sleep 15'
MODES="${MODES:-w M M}" bash "$W/tourrun2.sh" "$N" "$S" | grep -E "INVALID|temperature"
adb exec-out run-as dev.idroid.panel sh -c 'grep -aE "frame (pace|phase|info): " files/ikernel.log | tail -n 30000' | tr -d '\r' > "$O/pace.log"; wc -l < "$O/pace.log"
