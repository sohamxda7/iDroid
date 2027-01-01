#!/system/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# athome.sh: whether iOS shows the first page of Home (the colours of four of its icons), from one screenshot; exit 1 where not
A=${A:-74 233 101}; B=${B:-0 148 255}; C=${C:-83 240 109}; D=${D:-0 141 247}
F=/data/local/tmp/idroid-probes/ah.raw; screencap $F; px() { dd if=$F bs=1 skip=$((16 + ($2 * 1080 + $1) * 4)) count=3 2>/dev/null | od -An -tu1 | tr -s " "; }
a=$(px 120 810); b=$(px 120 1100); c=$(px 110 2200); d=$(px 610 1380); rm -f /data/local/tmp/idroid-probes/ah.raw; [ -z "$1" ] || echo "facetime$a mail$b phone$c appstore$d"
near() { [ $(($1 > $4 ? $1 - $4 : $4 - $1)) -lt 40 ] && [ $(($2 > $5 ? $2 - $5 : $5 - $2)) -lt 40 ] && [ $(($3 > $6 ? $3 - $6 : $6 - $3)) -lt 40 ]; }
near $a $A && near $b $B && near $c $C && near $d $D
