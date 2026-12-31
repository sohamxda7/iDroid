#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# barq.sh: the build left on the phone, traced; then today's build with its shaders kept, and with one driver feature hidden each time
cd "$(dirname "$0")/.."; O=logs/blackbar/queue.txt; : > $O; : "${ANDROID_SERIAL:?}"; export ANDROID_SERIAL MSYS_NO_PATHCONV=1
cool() { local t=$(adb shell 'dumpsys battery | grep "  temperature"' | tr -dc 0-9); echo "temperature $t" >> $O; [ "${t:-999}" -lt 415 ] || { echo "stopped: the phone is hot or gone" >> $O; exit 1; }; }
S=/data/data/dev.idroid.panel/files/dev/spv
cool; TAKE=1 bash wsl/bararm.sh nobar G3-nobar --trace-draws >> $O 2>&1
adb shell "run-as dev.idroid.panel mkdir -p files/dev/spv"
cool; bash wsl/bararm.sh dump N8-count --trace-draws --env M2V_DUMP_SPIRV=$S >> $O 2>&1
cool; bash wsl/bararm.sh noorder N8-count --env IDROID_VULKAN_HIDE_EXTENSIONS=VK_EXT_rasterization_order_attachment_access >> $O 2>&1
cool; bash wsl/bararm.sh noloop N8-count --env IDROID_VULKAN_HIDE_FEEDBACK_LOOP=1 >> $O 2>&1; echo finished >> $O
