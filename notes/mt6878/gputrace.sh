#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# gputrace.sh OUT.pftrace SECONDS: the GPU's clock, load and MediaTek's reasons for them (GED's trace events), through Android's perfetto
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
adb shell "printf '%s\n' 'buffers { size_kb: 65536 fill_policy: RING_BUFFER }' 'data_sources { config { name: \"linux.ftrace\" ftrace_config { ftrace_events: \"power/gpu_frequency\" ftrace_events: \"ged/*\" } } }' 'duration_ms: ${2}000' | perfetto --txt -c - -o /data/misc/perfetto-traces/idroid-gpu.pftrace >/dev/null 2>&1"
adb pull -q /data/misc/perfetto-traces/idroid-gpu.pftrace "$(cygpath -w "$(dirname "$1")")\\$(basename "$1")" >/dev/null; adb shell 'rm -f /data/misc/perfetto-traces/idroid-gpu.pftrace'
