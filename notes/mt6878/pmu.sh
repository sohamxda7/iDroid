#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# pmu.sh OUT PIDNAME SECONDS EVENTS: hardware counters of one iOS process' main thread, as the app (simpleperf stat). perf_harden is put
# back to 1 at the end whatever happens.
set -u
: "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
trap 'adb shell setprop security.perf_harden 1; echo "perf_harden is $(adb shell getprop security.perf_harden)"' EXIT
adb shell 'setprop debug.perf_event_max_sample_rate 10000; setprop debug.perf_cpu_time_max_percent 25; setprop security.perf_harden 0; sleep 1'
timeout 60 adb shell "NAME=$2; SEC=$3; EV=$4"'; dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel || { echo "iDroid is not in front"; exit 1; }
D=/data/local/tmp/idroid-probes; run-as dev.idroid.panel sh -c "[ -x files/dev/simpleperf ] || { mkdir -p files/dev; cat > files/dev/simpleperf; chmod 700 files/dev/simpleperf; }" < $D/simpleperf
P=$(ps -A -T -o PID,TID,CMD | awk -v n=$NAME "\$1==\$2 && \$3==n{print \$1}" | tail -1); echo "$NAME is $P"
run-as dev.idroid.panel files/dev/simpleperf stat --in-app -t $P --duration $SEC -e $EV 2>&1' | tee "$1"
