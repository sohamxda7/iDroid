#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# peek.sh OUT.jpg WAIT "NAME X Y"...: opens each app from Home's first page (only where athome.sh recognises it), waits, takes a picture, goes Home
# again; one contact sheet. It presses nothing inside an app.
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1; O=$1; S=$2; shift 2; W=$(cd "$(dirname "$0")" && pwd); C=$(printf '%s\n' "$@")
adb shell "S=$S; C='$C'"'; export A="74 233 101" B="0 148 255" D="0 141 247"; export C1="$C"; cd /data/local/tmp/idroid-probes; rm -f pk-*.png
front() { dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel; }
home() { front && run-as dev.idroid.panel sh -c "echo swipe 0.5 0.995 0.5 0.4 0.2 | files/dev/iostap files/panel.sock" </dev/null >/dev/null; sleep 1.6; front && C="83 240 109" sh athome.sh; }
U=$(pm list packages -U dev.idroid.panel | sed "s/.*uid://"); (CLASSPATH=$PWD/uidtap.jar exec app_process / UidTap $U 2>/dev/null) |&
exec 8>&p 9<&p
echo "$C1" | while read -r n x y; do home || home || { echo "INVALID: not at Home before $n"; exit 1; }; echo "tap $x $y" >&8; read -r R <&9; [ "$R" != refused ] && [ -n "$R" ] || { echo "refused $n"; exit 1; }; sleep $S; front && screencap -p pk-$n.png && echo "ok $n"; done; home; ls pk-*.png' | tr -d '\r' | grep -v '^pk-'
T=$(mktemp -d); for c in "$@"; do n=${c%% *}; adb pull -q /data/local/tmp/idroid-probes/pk-$n.png "$(cygpath -w "$T")\\$n.png" >/dev/null 2>&1; done; adb shell 'rm -f /data/local/tmp/idroid-probes/pk-*.png'
"$W/../pvenv/Scripts/python.exe" - "$(cygpath -w "$O")" "$(cygpath -w "$T")" "$@" <<'PY'
import os, sys; from PIL import Image
o, t, *c = sys.argv[1:]; I = [Image.open(p).convert('RGB') for p in (os.path.join(t, x.split()[0] + '.png') for x in c) if os.path.exists(p)]
I = [i.resize((400, i.height * 400 // i.width)) for i in I]; s = Image.new('RGB', (408 * len(I), I[0].height), 'red')
for k, i in enumerate(I): s.paste(i, (408 * k, 0))
s.save(o, quality=75)
PY
rm -rf "$T"
