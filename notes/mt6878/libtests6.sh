#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# libtests6.sh: the GPU library's own tests, built for Android from the compute fix's branch
set -uo pipefail
. ~/env.sh
cd ~/iDroid-new && git log -1 --format='%h %s' && . gpu/env.sh && cd work/src/reims-vgpu || exit 1
git log -1 --format='reims %h %s'; git -C ../metal2vulkan log -1 --format='m2v %h %s'
s=$(date +%s)
CARGO_BUILD_JOBS=6 nice cargo test --no-run --target aarch64-linux-android -p reims-vgpu-vulkan -p reims-vgpu-graphics -p reims-vgpu -p reims-vgpu-c -p reims-vgpu-window \
  --features reims-vgpu-vulkan/testkit,reims-vgpu/testkit --message-format=json-render-diagnostics > ~/libtests6.json 2> ~/libtests6.err
echo "exit $? in $(( $(date +%s) - s )) s"; tail -3 ~/libtests6.err; grep -c '"executable":"/' ~/libtests6.json
