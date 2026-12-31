#!/system/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# onlist.sh: whether iOS shows the top of Settings main list (the colours of three of its icons), from one screenshot; exit 1 where not
screencap /data/local/tmp/idroid-probes/ol.raw; px() { dd if=/data/local/tmp/idroid-probes/ol.raw bs=1 skip=$((16 + ($2 * 1080 + $1) * 4)) count=3 2>/dev/null | od -An -tu1 | tr -s " "; }
a=$(px 104 869); b=$(px 104 1013); c=$(px 104 1301); rm -f /data/local/tmp/idroid-probes/ol.raw; [ -z "$1" ] || echo "airplane$a wlan$b battery$c"
near() { [ $(($1 > $4 ? $1 - $4 : $4 - $1)) -lt 30 ] && [ $(($2 > $5 ? $2 - $5 : $5 - $2)) -lt 30 ] && [ $(($3 > $6 ? $3 - $6 : $6 - $3)) -lt 30 ]; }
near $a 255 150 40 && near $b 0 136 255 && near $c 52 199 89
