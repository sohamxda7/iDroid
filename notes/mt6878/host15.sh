#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# host15.sh OUTDIR [DIAG.py [WORKTREE]]: gpu-host from a Windows worktree (hint15) against the library of the official v0.15.1 APK;
# DIAG.py changes the copy for a measurement (never proposed)
set -uo pipefail
. ~/env.sh; export ANDROID_NDK=$ANDROID_HOME/ndk/30.0.16248370; L=/mnt/c/Users/soham/idroid-lab; O=$1; s=$(date +%s); cd ~/iDroid-15 || exit 1
D=build/gpu/dist; mkdir -p $D/lib $D/bin $D/include /tmp/apk15; [ -s $D/lib/libreims_vgpu.so ] || {
  python3 -I - <<P
import zipfile
z=zipfile.ZipFile('$L/dl-0151/iDroid-v0.15.1.apk')
for a,b in (('lib/arm64-v8a/libreims_vgpu.so','lib/libreims_vgpu.so'),('lib/arm64-v8a/libreims_vgpu_compile.so','bin/reims-vgpu-compile')): open('$D/'+b,'wb').write(z.read(a))
P
  echo "local build" > $D/LICENSES.txt; cp work/src/reims-vgpu/crates/reims-vgpu-c/include/reims_vgpu.h $D/include/; }
for f in gpu/host/frame_hint.hpp gpu/host/guest_work.hpp gpu/host/gpu-host.cpp tests/host/framehinttest.cpp; do tr -d "\r" < $L/${3:-hint15}/$f > $f; done
[ -z "${2:-}" ] || python3 "$2" . || exit 1
git diff --stat | cat; nice scripts/build-gpu.sh host > /tmp/h15.log 2>&1; rc=$?; echo "host exit $rc"; [ $rc = 0 ] || { grep -E 'error' -A5 /tmp/h15.log | head -30; exit 1; }
rm -rf "$O"; mkdir -p "$O"; cp -r build/gpu/host/bin build/gpu/host/lib "$O"/; ls -la "$O"/bin; echo "took $(( $(date +%s) - s )) s"
