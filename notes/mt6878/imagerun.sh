#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# imagerun.sh NAME APK SCENES: one boot of a build with diag-images.py, one round of the scenes, and the pictures the library made, counted by how they are made
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1; W=$(cd "$(dirname "$0")" && pwd)
COOL=430 MODES="w" bash "$W/libarm.sh" "$3" "$1=$2" | grep -E 'INVALID|Home|temper'
adb exec-out run-as dev.idroid.panel sh -c 'grep -a IMAGEDIAG files/gpu-host.log files/ikernel.log' | tr -d '\r' > "$W/../logs/ab/$1-$3/images.log"; wc -l < "$W/../logs/ab/$1-$3/images.log"
python - "$(cygpath -w "$W/../logs/ab/$1-$3/images.log")" <<'PY'
import collections, re, sys
C = collections.Counter(); A = collections.Counter()
for l in open(sys.argv[1], errors='replace'):
    m = re.search(r'IMAGEDIAG (\d+)x(\d+) (\S+) samples=(\S+) .*tiling=(\S+) storage=(\S+) .*from=(\S+) metal=(.*) mode=(\S+)', l)
    if m:
        k = (m[5], 'storage' if m[6] == 'true' else '-', m[7], m[3], m[4], m[8][:40], m[9]); C[k] += 1; A[k] += int(m[1]) * int(m[2])
T = {'0': 'optimal', '1': 'LINEAR', '1000158000': 'DRM'}; F = {'37': 'RGBA8', '44': 'BGRA8', '64': 'RGB10A2', '58': 'BGR10A2', '97': 'RGBA16F', '9': 'R8', '122': 'R11G11B10F'}
for k, a in A.most_common(24): print(f"{C[k]:5d} pictures {a/1e6:8.1f} Mpx  " + '  '.join((T.get(k[0], k[0]), k[1], k[2], F.get(k[3], 'format ' + k[3]), 'x' + k[4]) + k[5:]))
PY
