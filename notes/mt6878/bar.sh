#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# bar.sh OUTDIR: the bar at the top of a scrolled page. From wherever Settings is: back to the main list, scroll it, open General, scroll
# it, a picture at rest after each step and three while it moves. Touches go to iDroid's windows alone (UidTap); it ends when
# iDroid is not in front. topbar.py then tells how dark the top of each picture is.
set -u
: "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1; O=$1; mkdir -p "$O"
timeout 100 adb shell 'D=/data/local/tmp/idroid-probes/bar; rm -rf $D; mkdir -p $D; cd $D
front() { dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel; }; touch_it() { echo "$*" >&8; read -r AT <&9; [ "$AT" != refused ] && [ -n "$AT" ]; }
(cd /data/local/tmp/idroid-probes; U=$(pm list packages -U dev.idroid.panel | sed "s/.*uid://"); CLASSPATH=$PWD/uidtap.jar exec app_process / UidTap $U 2>/dev/null) |&
exec 8>&p 9<&p
shot() { front && screencap -p $1.png || { echo "INVALID: iDroid is not in front"; exit 1; }; }
go() { front && touch_it "$@" || { echo "INVALID: touch refused"; exit 1; }; }
shot 0-found; go tap 105 190; sleep 2; go swipe 540 900 540 2000 0.2; sleep 2; shot 1-list-top
go swipe 540 1800 540 1300 0.5; sleep 1.5; shot 2-list-scrolled
(touch_it swipe 540 1900 540 900 1.6) & for n in 1 2 3; do shot 3-list-moving-$n; done; wait $!; sleep 1.5; shot 4-list-scrolled-more
exec 8>&-; echo done'
timeout 60 adb pull -q /data/local/tmp/idroid-probes/bar "$(cygpath -w "$O")" >/dev/null && mv "$O"/bar/* "$O/" && rmdir "$O/bar" && adb shell rm -r /data/local/tmp/idroid-probes/bar
adb exec-out run-as dev.idroid.panel tail -c 1500000 files/gpu-host.log > "$O/gpu-host.log"; ls "$O"
