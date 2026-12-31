#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# barfull.sh NAME BUILD [HOST_ARG...]: bararm.sh with every trace on and the shaders kept; the whole log and the shaders are fetched
cd "$(dirname "$0")/.."; : "${ANDROID_SERIAL:?}"; export ANDROID_SERIAL MSYS_NO_PATHCONV=1; N=$1; O=logs/blackbar/$N; mkdir -p $O/spv
t=$(adb shell 'dumpsys battery | grep "  temperature"' | tr -dc 0-9); echo "temperature $t"; [ "${t:-999}" -lt 415 ] || { echo "stopped: the phone is hot or gone"; exit 1; }
adb shell "run-as dev.idroid.panel sh -c 'rm -rf files/dev/spv; mkdir -p files/dev/spv'"
bash wsl/bararm.sh "$@" --trace-draws --trace-pipelines --env M2V_DUMP_SPIRV=/data/data/dev.idroid.panel/files/dev/spv
adb exec-out "run-as dev.idroid.panel gzip -c files/gpu-host.log" > $O/full.log.gz; adb exec-out "run-as dev.idroid.panel tar -C files/dev/spv -czf - ." > $O/spv.tgz; tar -C $O/spv -xzf $O/spv.tgz
gzip -dc $O/full.log.gz > $O/full.log; ls $O/spv | wc -l; ls -la $O/full.log; grep -a "metal2vulkan: device" $O/full.log | head -1; grep -a -c "metal2vulkan: pipeline:" $O/full.log
