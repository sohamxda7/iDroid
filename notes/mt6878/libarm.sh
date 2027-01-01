#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# libarm.sh SCENES NAME=APK...: one boot of iOS per APK (files of builds/, installed over each other), one round of the scenes to warm up and three that count.
# HOSTMORE: more of the GPU host's arguments. It taps nothing: a round starts only where Home's first page is recognised. It stops where iDroid is no longer in front.
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1; W=$(cd "$(dirname "$0")" && pwd); S=$1; shift
front() { adb shell 'dumpsys window | grep mCurrentFocus' | grep -q dev.idroid.panel; }
front || { echo "INVALID: iDroid is not in front"; exit 1; }
for a in "$@"; do n=${a%%=*}; front || { echo "INVALID: iDroid is not in front before $n"; exit 1; }
  adb shell 'i=0; while t=$(dumpsys battery | sed -n "s/^  temperature: //p"); [ "$t" -gt '"${COOL:-385}"' ] && [ $i -lt 30 ]; do sleep 10; i=$((i+1)); done; echo "starts at $t after $((i*10)) s of cooling"; [ "$t" -le '"${COOL:-385}"' ]' || { echo "INVALID: $n: still too warm"; exit 1; }
  front || { echo "INVALID: iDroid is not in front before $n"; exit 1; }
  adb install -r "$(cygpath -w "$W/../builds/${a#*=}")" 2>&1 | grep -q Success || { echo "INVALID: $a not installed"; exit 1; }
  adb shell "am force-stop dev.idroid.panel; run-as dev.idroid.panel sh -c 'printf \"%s\n\" --trace-frames -v ${HOSTMORE:-} > files/gpu-host.args; rm -f files/gpu-host.log'; am start -n dev.idroid.panel/.MainActivity >/dev/null"
  adb shell 'i=0; while [ $i -lt 45 ]; do n=$(run-as dev.idroid.panel grep -a -c "frame: " files/gpu-host.log 2>/dev/null); [ "${n:-0}" -gt 60 ] && sh /data/local/tmp/idroid-probes/athome.sh && break; sleep 2; i=$((i+1)); done; echo "Home after about $((i*2)) s"; sleep 20; sh /data/local/tmp/idroid-probes/athome.sh' || { echo "INVALID: $n: not at Home"; exit 1; }
  echo "=== $n"; MODES="${MODES:-w M M M}" bash "$W/tourrun2.sh" "$n" "$S" | grep -E "INVALID|temperature"; [ "${PIPESTATUS[0]}" = 0 ] || exit 1
  python "$(cygpath -w "$W/gpubusy.py")" "$(cygpath -w "$W/../logs/ab/$n-$S")"; done
