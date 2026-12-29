#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# m2vtests7.sh: metal2vulkan-runtime's own tests, which make compute pipelines, for the phone: with the fix and without it
set -uo pipefail
. ~/env.sh
cd ~/iDroid-new && . gpu/env.sh && cd work/src/metal2vulkan || exit 1
git status --short | head -5; git log -2 --format='%h %s'; ls crates | tr '\n' ' '; echo; which cargo-nextest
O=$LAB/wsl/m2v7; mkdir -p $O; S=$(ls -d ~/android-sdk/ndk/*/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip | tail -1)
one() { # NAME DIR
  s=$(date +%s); (cd $2 && CARGO_TARGET_DIR=~/target-m2v-$1 CARGO_BUILD_JOBS=4 nice cargo test --no-run --target aarch64-linux-android -p metal2vulkan-runtime --lib --message-format=json-render-diagnostics > ~/m2v-$1.json 2> ~/m2v-$1.err); echo "$1 exit $? in $(( $(date +%s) - s )) s"
  e=$(grep -o '"executable":"/[^"]*"' ~/m2v-$1.json | tail -1 | cut -d'"' -f4); [ -n "$e" ] && $S -o $O/m2v-$1 "$e" || tail -5 ~/m2v-$1.err
}
rm -rf ~/wt-m2v-base; git worktree prune; git worktree add -f --detach -q ~/wt-m2v-base HEAD~1
one fix $PWD & one base ~/wt-m2v-base & wait; ls -la $O; git worktree list
