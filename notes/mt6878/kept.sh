#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# kept.sh: builds probes/kept_alpha for the phone, and for this PC (lavapipe, with the validation layer where there is one)
set -euo pipefail
. ~/env.sh; P=/mnt/c/Users/soham/idroid-lab/notes/notes/mt6878/probes; O=/mnt/c/Users/soham/idroid-lab/wsl; T=$(mktemp -d); cd $T; tr -d '\r' < $P/kept_alpha.c > k.c
glslangValidator -V --target-env vulkan1.3 -x -o kept_alpha.vert.h $P/kept_alpha.vert > /dev/null
grep -n "FORM\|#if\|#define" $P/kept_alpha.frag | head -5
D=$(grep -oE "#if(def)? +[A-Z]+|defined\([A-Z]+\)" $P/kept_alpha.frag | grep -oE "[A-Z]{2,}" | head -1)
for i in 0 1 2; do glslangValidator -V --target-env vulkan1.3 -D$D=$i -x -o kept_alpha$i.frag.h $P/kept_alpha.frag > /dev/null; done
for h in *.h; do { echo "{"; grep -v "^\s*//" $h; echo "}"; } > h.tmp; mv h.tmp $h; done
CC=$(ls ~/android-sdk/ndk/*/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android33-clang | tail -1); $CC -std=gnu11 -O2 -Wall -I. k.c -o $O/kept_alpha -lvulkan -lm && ls -la $O/kept_alpha
VK_LAYERS=$(ls /usr/share/vulkan/explicit_layer.d/*validation* 2>/dev/null | head -1); echo "validation layer: ${VK_LAYERS:-none here}"; rm -rf $T
