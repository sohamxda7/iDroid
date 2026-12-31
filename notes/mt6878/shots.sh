#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# shots.sh OUTDIR < lines "NAME SECONDS touch|ios COMMAND": plays them and takes a small picture after each (local only)
set -u; export MSYS_NO_PATHCONV=1; O=$1; mkdir -p "$O"; tr -d '\r' > "$O/lines"; adb push -q "$(cygpath -w "$O/lines")" /data/local/tmp/idroid-probes/lines >/dev/null
adb shell 'cd /data/local/tmp/idroid-probes; rm -rf shots; mkdir shots; (U=$(pm list packages -U dev.idroid.panel | sed "s/.*uid://"); CLASSPATH=$PWD/uidtap.jar exec app_process / UidTap $U 2>/dev/null) |&
exec 8>&p 9<&p; while read -r n s how cmd; do dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel || { echo "INVALID: not in front"; break; }
if [ "$how" = ios ]; then run-as dev.idroid.panel sh -c "echo $cmd | files/dev/iostap files/panel.sock" </dev/null >/dev/null; else echo "$cmd" >&8; read -r AT <&9; echo "$n $AT"; fi; sleep $s; screencap -p shots/$n.png </dev/null; done < lines; exec 8>&-'
adb pull -q /data/local/tmp/idroid-probes/shots "$(cygpath -w "$O")" >/dev/null; adb shell rm -r /data/local/tmp/idroid-probes/shots; ls "$O/shots"
