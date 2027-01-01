#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# schedtrace.sh OUT.pftrace SECONDS: what every thread does (running, waiting for a CPU, asleep and why), the CPUs' and the GPU's clocks
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
adb shell "printf '%s\n' 'buffers { size_kb: 196608 fill_policy: DISCARD }' 'buffers { size_kb: 4096 }' 'data_sources { config { name: \"linux.ftrace\" target_buffer: 0 ftrace_config { ftrace_events: \"sched/sched_switch\" ftrace_events: \"sched/sched_waking\" ftrace_events: \"sched/sched_blocked_reason\" ftrace_events: \"power/cpu_frequency\" ftrace_events: \"power/gpu_frequency\" buffer_size_kb: 16384 drain_period_ms: 250 compact_sched { enabled: true } } } }' 'data_sources { config { name: \"linux.process_stats\" target_buffer: 1 process_stats_config { scan_all_processes_on_start: true } } }' 'duration_ms: ${2}000' | perfetto --txt -c - -o /data/misc/perfetto-traces/idroid-sched.pftrace 2>&1 | tail -1"
adb pull -q /data/misc/perfetto-traces/idroid-sched.pftrace "$(cygpath -w "$(dirname "$1")")\\$(basename "$1")" >/dev/null; adb shell 'rm -f /data/misc/perfetto-traces/idroid-sched.pftrace'
