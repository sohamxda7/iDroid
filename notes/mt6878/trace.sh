#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# trace.sh OUT.pftrace [ROUNDS]: a system trace (scheduler, CPU and GPU clocks, MediaTek's GED and FPSGO) while Settings opens a
# page and goes back ROUNDS times. Starts on Settings' main list; touches through UidTap alone; ends when iDroid is not in front.
set -u
: "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
O=$1; N=${2:-3}
timeout 80 adb shell "N=$N"'; D=/data/local/tmp/idroid-probes; T=/data/misc/perfetto-traces/idroid.pftrace; rm -f $T
front() { dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel; }; touch_it() { echo "$*" >&8; read -r AT <&9; [ "$AT" != refused ] && [ -n "$AT" ]; }
front || { echo "iDroid is not in front"; exit 1; }
(cd $D; U=$(pm list packages -U dev.idroid.panel | sed "s/.*uid://"); CLASSPATH=$PWD/uidtap.jar exec app_process / UidTap $U 2>/dev/null) |&
exec 8>&p 9<&p
cat > $D/trace.cfg <<C
buffers { size_kb: 98304 fill_policy: DISCARD }
data_sources { config { name: "linux.process_stats" process_stats_config { scan_all_processes_on_start: true } } }
data_sources { config { name: "linux.ftrace" ftrace_config { buffer_size_kb: 16384 drain_period_ms: 250
 ftrace_events: "sched/sched_switch" ftrace_events: "sched/sched_waking" ftrace_events: "power/cpu_frequency" ftrace_events: "power/gpu_frequency"
 ftrace_events: "power/cpu_frequency_limits" ftrace_events: "power/gpu_work_period" ftrace_events: "ged/*" ftrace_events: "fpsgo/*" ftrace_events: "touch_boost_trace_event/*" ftrace_events: "ftrace/print" } } }
duration_ms: $((N*3600+1500))
C
cat $D/trace.cfg | perfetto --txt -c - -o $T >/dev/null 2>$D/trace.err & sleep 1.2
k=0; while [ $k -lt $N ]; do for w in "open 400 1710" "back 105 190"; do set -- $w; front || { echo "INVALID: iDroid left the front"; break 2; }; touch_it tap $2 $3 || { echo "INVALID: refused"; break 2; }; echo "== $1 $AT"; sleep 1.6; done; k=$((k+1)); done
wait %2 2>/dev/null; wait; tail -3 $D/trace.err; ls -la $T' | tee "$O.txt"
adb pull -q /data/misc/perfetto-traces/idroid.pftrace "$(cygpath -w "$O")" | tail -1; ls -la "$O"
