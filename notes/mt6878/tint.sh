#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# tint.sh [SAMPLES]: a spot that is white on the Home Screen and in Settings, beside the light sensor's last readings
timeout 90 adb shell "N=${1:-20}"';i=0; while [ $i -lt $N ]; do dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel || { echo "INVALID: iDroid is not in front"; break; }
PX=$(screencap | tail -c +$(( (440*1080+900)*4+17 )) | head -c 3 | od -An -tu1)
LX=$(dumpsys sensorservice | sed -n "/stk35f62_als: last/,/^[^\t ]/p" | grep wall= | tail -10 | sed -E "s/.*\) ([0-9.]+),.*/\1/" | tr "\n" " ")
echo "$(date +%T) white shows as $PX | lux, last 2 s: $LX"; sleep 1; i=$((i+1)); done'
