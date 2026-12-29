#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# m2vdev7.sh: the runtime's device tests (--cfg m2v_gpu) for the phone, with the compute fix and without it
set -uo pipefail
. ~/env.sh
cd ~/iDroid-new && . gpu/env.sh
O=$LAB/wsl/m2v7; S=$(ls -d ~/android-sdk/ndk/*/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip | tail -1)
export CARGO_PROFILE_DEV_RUSTFLAGS='--cfg m2v_gpu'
one() { s=$(date +%s); (cd $2 && CARGO_TARGET_DIR=~/target-m2v-$1 CARGO_BUILD_JOBS=4 nice cargo test --no-run --target aarch64-linux-android -p metal2vulkan-runtime --lib --message-format=json-render-diagnostics > ~/m2vd-$1.json 2> ~/m2vd-$1.err); echo "$1 exit $? in $(( $(date +%s) - s )) s"
  e=$(grep -o '"executable":"/[^"]*"' ~/m2vd-$1.json | tail -1 | cut -d'"' -f4); [ -n "$e" ] && $S -o $O/dev-$1 "$e" || tail -30 ~/m2vd-$1.err; }
one fix ~/iDroid-new/work/src/metal2vulkan & one base ~/wt-m2v-base & wait; ls -la $O | grep dev-; sha256sum $O/dev-* | cut -c1-20
