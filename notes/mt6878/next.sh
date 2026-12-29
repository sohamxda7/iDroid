#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# next.sh [PART...]: the next phone session, parts in order:
#   probe           the driver's freed-image fault: what it hangs on (seconds, no iOS)
#   views pools     the bar with no image view ever destroyed; with every command pool's memory released at its reset
#   two one blur    the bar with one kind of draw left out
#   order loop      the bar with a driver feature hidden, this time with the library's own line as proof
#   tint            every trace, the tints' vertex data and blend
#   tests lag       the queue limit: 134 host tests, two latency runs
cd "$(dirname "$0")/.."; O=logs/next.txt; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
P=${*:-probe views pools two one}
cool() { local t; t=$(adb shell 'dumpsys battery | grep "  temperature"' | tr -dc 0-9); echo "[$1] temperature $t" >> $O; [ "${t:-999}" -lt 415 ] || { echo "stopped: the phone is hot or gone" >> $O; exit 1; }; }
arm() { local n=$1; shift; TAKE=1 bash wsl/bararm.sh $n T10-tint --trace-pipelines "$@" >> $O 2>&1; adb exec-out "run-as dev.idroid.panel grep -a -E '^diag: |metal2vulkan: device' files/gpu-host.log" > logs/blackbar/$n/diag.txt
  { grep -m1 -oE "feedback_loop=.*" logs/blackbar/$n/diag.txt; grep -E "diag: (views are|pools are)" logs/blackbar/$n/diag.txt; grep "views made" logs/blackbar/$n/diag.txt | tail -1; echo "pipelines masked: $(grep -c 'writes no colour' logs/blackbar/$n/diag.txt)"; } >> $O; }
S="--env IDROID_VULKAN_HIDE_EXTENSIONS=none"
echo "start $(date +%T): $P" >> $O
for p in $P; do cool $p; case $p in
  probe) D=/data/local/tmp/idroid-probes; adb push -q "$(cygpath -w wsl/kept_alpha)" $D/kept_alpha > /dev/null
    adb shell "cd $D; chmod 755 kept_alpha; "'for h in none keep v i m p b vi im vm r R o ov; do ./kept_alpha 0 3 $h | tail -1; done' >> $O 2>&1 ;;
  views) arm views $S --env IDROID_DIAG_KEEP_VIEWS=1 ;;
  pools) arm pools $S --env IDROID_DIAG_RELEASE_POOLS=1 ;;
  two) arm two $S --env IDROID_DIAG_MASK=fixed_frag:2 ;;
  one) arm one $S --env IDROID_DIAG_MASK=fixed_frag:1 ;;
  blur) arm blur $S --env IDROID_DIAG_MASK=variable_blur:2 ;;
  order) arm order --env IDROID_VULKAN_HIDE_EXTENSIONS=VK_EXT_rasterization_order_attachment_access ;;
  loop) arm loop --env IDROID_VULKAN_HIDE_FEEDBACK_LOOP=1 ;;
  tint) TAKE=1 bash wsl/barfull.sh tint T10-tint >> $O 2>&1 ;;
  tests) bash wsl/suite7.sh push >> $O 2>&1; bash wsl/suite7.sh host > logs/host10.txt 2>&1; echo "host tests: $(grep -c "^0 " logs/host10.txt) passed, failed: $(grep -E "^[1-9][0-9]* [0-9]+ " logs/host10.txt | cut -c1-120)" >> $O ;;
  lag) bash wsl/ab7.sh queue10 N10-queue 2 >> $O 2>&1 ;;
  back) adb install -r -d "$(cygpath -w builds/G3-nobar.apk)" >> $O 2>&1 ;;
esac; done
echo "finished $(date +%T)" >> $O
