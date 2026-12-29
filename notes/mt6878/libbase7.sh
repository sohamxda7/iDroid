#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# libbase7.sh: the GPU library's tests again, with metal2vulkan as it is without the compute fix
set -uo pipefail
. ~/env.sh
cd ~/iDroid-new && . gpu/env.sh
W=~/wt7; mkdir -p $W
[ -d $W/metal2vulkan ] || git -C work/src/metal2vulkan worktree add -f --detach -q $W/metal2vulkan HEAD~1
[ -d $W/reims-vgpu ] || git -C work/src/reims-vgpu worktree add -f --detach -q $W/reims-vgpu HEAD
git -C $W/metal2vulkan log -1 --format='m2v %h %s'; git -C $W/reims-vgpu log -1 --format='reims %h %s'
grep -rn "metal2vulkan.*path" $W/reims-vgpu/Cargo.toml | head -3; ls -a $W/reims-vgpu/.cargo 2>/dev/null; ls -a work/src/reims-vgpu/.cargo 2>/dev/null
s=$(date +%s); cd $W/reims-vgpu
CARGO_TARGET_DIR=~/target-lib7base CARGO_BUILD_JOBS=8 nice cargo test --no-run --target aarch64-linux-android -p reims-vgpu-vulkan -p reims-vgpu-graphics -p reims-vgpu -p reims-vgpu-c -p reims-vgpu-window \
  --features reims-vgpu-vulkan/testkit,reims-vgpu/testkit --message-format=json-render-diagnostics > ~/lib7base.json 2> ~/lib7base.err; echo "exit $? in $(( $(date +%s) - s )) s"; tail -2 ~/lib7base.err
S=$(ls -d ~/android-sdk/ndk/*/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip | tail -1); O=$LAB/wsl/lib7base; rm -rf $O; mkdir -p $O
python3 - ~/lib7base.json > /tmp/l7 <<'PY'
import json, sys
for line in open(sys.argv[1]):
    if not line.startswith("{"): continue
    m = json.loads(line)
    if m.get("reason") == "compiler-artifact" and m.get("executable") and m["profile"]["test"]:
        print(m["executable"], m["manifest_path"].rsplit("/", 2)[-2], m["target"]["name"], m["target"]["kind"][0])
PY
while read -r e c t k; do $S -o $O/$c-$t-$k "$e"; done < /tmp/l7; tar -C $O -czf $O.tgz .; ls -la $O.tgz; ls $O | wc -l
