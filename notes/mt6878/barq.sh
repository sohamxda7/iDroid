#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# barq.sh: waits for the run under way, then: today's build with a driver feature hidden, one each; last night's graphics files traced
cd "$(dirname "$0")/.."; O=logs/blackbar/queue.txt; : > $O; export ANDROID_SERIAL=192.168.29.160:33313
while [ -z "$(ls logs/blackbar/cbbd/4-*.png 2>/dev/null)" ]; do sleep 3; done; sleep 12
t() { adb shell 'dumpsys battery | grep temperature' | tr -dc 0-9; }
[ "$(t)" -lt 420 ] || { echo "stopped: the phone is hot" >> $O; exit 1; }
bash wsl/bararm.sh noorder N8-count --env IDROID_VULKAN_HIDE_EXTENSIONS=VK_EXT_rasterization_order_attachment_access >> $O 2>&1
bash wsl/bararm.sh noloop N8-count --env IDROID_VULKAN_HIDE_FEEDBACK_LOOP=1 >> $O 2>&1
[ "$(t)" -lt 420 ] || { echo "stopped: the phone is hot" >> $O; exit 1; }
bash wsl/bararm.sh oldtrace G1-oldgpu --trace-draws >> $O 2>&1; echo finished >> $O
