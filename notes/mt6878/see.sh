#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# see.sh OUT.jpg WAIT [COMMAND...]: plays touches ("tap X Y", "swipe X1 Y1 X2 Y2 S", in pixels; "home" goes to iOS's Home) through UidTap, only while
# iDroid is in front, waits and takes one small picture. For finding the way by eye: look at the picture before the next tap.
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1; O=$1; S=$2; shift 2; W=$(cd "$(dirname "$0")" && pwd); C=$(printf '%s\n' "$@")
adb shell "S=$S; C='$C'"'; cd /data/local/tmp/idroid-probes; front() { dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel; }
front || { echo "INVALID: iDroid is not in front"; exit 1; }
if [ -n "$C" ]; then U=$(pm list packages -U dev.idroid.panel | sed "s/.*uid://")
 (CLASSPATH=$PWD/uidtap.jar exec app_process / UidTap $U 2>/dev/null) |&
 exec 8>&p 9<&p
 echo "$C" | while read -r c; do case "$c" in home) run-as dev.idroid.panel sh -c "echo swipe 0.5 0.995 0.5 0.4 0.2 | files/dev/iostap files/panel.sock" </dev/null >/dev/null;; wait*) sleep ${c#wait };; *) echo "$c" >&8; read -r A <&9; [ "$A" != refused ] && [ -n "$A" ] || { echo "refused: $c"; exit 1; };; esac; sleep 0.7; done || exit 1; fi
sleep $S; front && screencap -p see.png || echo "INVALID: not in front"' || exit 1
T=$(mktemp -d); adb pull -q /data/local/tmp/idroid-probes/see.png "$(cygpath -w "$T")\\s.png" >/dev/null; adb shell 'rm -f /data/local/tmp/idroid-probes/see.png'
"$W/../pvenv/Scripts/python.exe" -c "
import sys; from PIL import Image; i=Image.open(sys.argv[1]).convert('RGB'); i.resize((540,i.height*540//i.width)).save(sys.argv[2],quality=75)" "$(cygpath -w "$T/s.png")" "$(cygpath -w "$O")"; rm -rf "$T"
