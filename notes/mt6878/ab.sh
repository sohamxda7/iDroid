#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later

# ab.sh OUT A.apk B.apk [home|widgets]: two builds of the app compared on ANDROID_SERIAL, one boot of
# iOS each in the order A B B A, ROUNDS times. The same file twice gives the noise a gain has to beat.
# Give both builds one signing key: they install over each other and keep iOS's data.
# Each drag appends a line to OUT/runs.tsv; ab_report.py says what the lines mean.
#   ROUNDS=2       of four boots: two rounds give the four boots an arm that a claim needs
#   DRAGS=3        measurements a boot
#   RATE=60        the display's refresh rate that a run has to keep
#   COOL=360       battery temperature (tenths of a degree) a boot starts at or below
#   HOT=420        and that a measurement has to stay below
#   QUIET=60       percent of one CPU iOS has to fall below before the first drag
set -euo pipefail
OUT=${1:?usage: ab.sh OUT A.apk B.apk [home|widgets]} A=${2:?} B=${3:?} PAGE=${4:-home}
: "${ANDROID_SERIAL:?the device}"
ROUNDS=${ROUNDS:-2} DRAGS=${DRAGS:-3} RATE=${RATE:-60} COOL=${COOL:-360} HOT=${HOT:-420} QUIET=${QUIET:-60}
export IDROID_TARGET=app
REPO=${REPO:-$HOME/iDroid}
PKG=dev.idroid.panel
mkdir -p "$OUT"
[ -s "$OUT/runs.tsv" ] || printf 'arm\tboot\tdrag\tfps\tp95\tgpu_ms\tbattery\tskin\trate\tstate\n' > "$OUT/runs.tsv"
sha256sum "$A" "$B" >> "$OUT/builds.txt"

battery() { adb shell dumpsys battery | tr -d '\r' | awk '$1 == "temperature:" {print $2}'; }
skin() { adb shell dumpsys thermalservice | tr -d '\r' | sed -n 's/.*mValue=\([0-9.]*\), mType=3,.*/\1/p' | sort -n | tail -1; }
rate() { adb shell dumpsys display | tr -d '\r' | sed -n 's/.*mActiveRenderFrameRate=\([0-9]*\).*/\1/p' | head -1; }
in_app() { adb shell run-as $PKG "$@"; }

# gpu-host says the GPU's time only with -v. The file is put back as it was.
had=$(in_app sh -c '"cat files/gpu-host.args 2>/dev/null"' | tr -d '\r' || true)
restore() {
  if [ -n "$had" ]; then printf '%s\n' "$had" | in_app tee files/gpu-host.args >/dev/null; else in_app rm -f files/gpu-host.args; fi
}
trap restore EXIT
printf '%s\n-v\n' "$had" | sed '/^$/d' | sort -u | in_app tee files/gpu-host.args >/dev/null

boot=0 installed=
for arm in $(for ((i = 0; i < ROUNDS; i++)); do echo A B B A; done); do
  boot=$((boot + 1)) apk=$A
  [ $arm = B ] && apk=$B
  adb shell am force-stop $PKG
  if [ "$installed" != "$apk" ]; then adb install -r -d "$apk" >/dev/null; installed=$apk; fi
  for ((i = 0; i < 90; i++)); do t=$(battery); [ "$t" -le "$COOL" ] && break; sleep 10; done
  echo "boot $boot, arm $arm: battery $t"
  bash "$REPO/gpu/perf/boot-wait.sh" > "$OUT/boot-$boot.txt" 2>&1 || { echo "boot $boot failed: $(tail -1 "$OUT/boot-$boot.txt")" >&2; exit 1; }
  quiet=0
  for ((i = 0; i < 60 && quiet < 2; i++)); do
    use=$(bash "$REPO/gpu/perf/cpu.sh" 5 2>/dev/null | sed -n 's/^the system: \([0-9]*\)%.*/\1/p' || true)
    if [ -n "$use" ] && [ "$use" -lt "$QUIET" ]; then quiet=$((quiet + 1)); else quiet=0; fi
  done
  for ((d = 1; d <= DRAGS; d++)); do
    f=$OUT/boot-$boot-drag-$d.txt state=valid
    [ $quiet -ge 2 ] || state=never-quiet
    bash "$REPO/gpu/perf/app-drag.sh" "$PAGE" > "$f" 2>&1 || state=drag-failed
    t=$(battery) s=$(skin) r=$(rate)
    [ "$r" = "$RATE" ] || state=wrong-rate
    [ "$t" -lt "$HOT" ] || state=hot
    fps=$(sed -n 's/.* \([0-9.]*\) FPS delivered.*/\1/p' "$f") p95=$(sed -n 's/.*p95 \([0-9.]*\) ms.*/\1/p' "$f")
    gpu=$(sed -n 's/^\([0-9.]*\) ms GPU time.*/\1/p' "$f")
    printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' $arm $boot $d "${fps:--}" "${p95:--}" "${gpu:--}" "$t" "${s:--}" "${r:--}" $state | tee -a "$OUT/runs.tsv"
    sleep 15
  done
  in_app cat files/gpu-host.log > "$OUT/boot-$boot-gpu-host.log"
  in_app sh -c '"grep -a -i jetsam files/ikernel.log || true"' > "$OUT/boot-$boot-jetsam.txt"
done
python3 "$(dirname "$0")/ab_report.py" "$OUT/runs.tsv"
