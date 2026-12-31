#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
echo "blocked: this script taps through Android and can reach other apps: move it to c/iostap.c first"; exit 1
# look.sh OUTDIR: open Settings from the Home Screen, scroll it, take pictures while it moves and at rest.
set -u
: "${ANDROID_SERIAL:?}"; export ANDROID_SERIAL MSYS_NO_PATHCONV=1
O=$1; mkdir -p "$O/burst"
timeout 60 adb shell "TAP='${2:-no}'"';D=/data/local/tmp/idroid-probes/shots; rm -rf $D; mkdir -p $D
dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel || { echo "iDroid is not in front"; exit 1; }
[ "$TAP" = no ] || { input tap $TAP; sleep 6; }; screencap -p $D/rest-top.png
(for k in 1 2 3; do input swipe 540 1700 540 700 700; sleep 0.3; input swipe 540 800 540 1800 700; sleep 0.3; done) &
for n in 01 02 03 04 05 06 07 08 09; do screencap -p $D/burst-$n.png; done; wait
input swipe 540 1900 540 500 400; sleep 2; screencap -p $D/rest-low.png; ls $D | wc -l'
timeout 60 adb pull -q /data/local/tmp/idroid-probes/shots "$(cygpath -w "$O")" >/dev/null && adb shell rm -r /data/local/tmp/idroid-probes/shots
mv "$O"/shots/burst-*.png "$O/burst/" 2>/dev/null; mv "$O"/shots/*.png "$O/" 2>/dev/null; rmdir "$O/shots" 2>/dev/null
timeout 30 adb exec-out run-as dev.idroid.panel cat files/gpu-host.log > "$O/gpu-host.log"
echo "compute crashes: $(grep -a -c 'ended vkCreateComputePipelines' "$O/gpu-host.log"), graphics: $(grep -a -c 'ended vkCreateGraphicsPipelines' "$O/gpu-host.log")"
