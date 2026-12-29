#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# bararm.sh NAME BUILD [HOST_ARG...]: installs builds/BUILD.apk over iDroid, boots it, repeats bar.sh's scroll and measures the top.
set -u
cd "$(dirname "$0")/.."; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1; N=$1; B=$2; shift 2
[ "${TAKE:-0}" = 1 ] || adb shell 'dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel' || { echo "INVALID: iDroid is not in front"; exit 3; }
adb install -r -d "$(cygpath -w builds/$B.apk)" 2>&1 | tail -1; TAKE=1 bash wsl/start.sh "$N" "$@" 2>&1 | tail -3
bash wsl/bar.sh "logs/blackbar/$N" 2>&1 | grep -E "INVALID|done"; echo "== $N ($B)"
python "$(cygpath -w wsl/topbar.py)" $(for f in logs/blackbar/$N/*.png; do cygpath -w "$f"; done)
echo "compute creates that crashed: $(adb exec-out run-as dev.idroid.panel grep -a -c 'ended vkCreateComputePipelines' files/gpu-host.log)"
