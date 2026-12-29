#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# dualsrc.sh DUMP...: of each saved shader set (logs/blackbar/DUMP/spv), how many fragment shaders have a second blend source (Index 1), by their number of colour outputs
. ~/env.sh; L=/mnt/c/Users/soham/idroid-lab/logs/blackbar
DIS=$(command -v spirv-dis || find ~/ -name spirv-dis -type f -perm -u+x 2>/dev/null | head -1); echo "spirv-dis: $DIS"
[ -n "$DIS" ] || exit 1
for d in "$@"; do ( [ -d $L/$d/spv ] || { echo "$d: no shaders"; exit; }; T=$(mktemp -d); ls $L/$d/spv | grep -E '\.spv$' | xargs -P4 -I{} sh -c "$DIS --no-color '$L/$d/spv/{}' > '$T/{}.txt' 2>/dev/null"
  python3 - $T $d <<'PY'
import sys, os, re, collections
t, d = sys.argv[1:]; n = collections.Counter(); ex = {}
for f in sorted(os.listdir(t)):
    s = open(os.path.join(t, f)).read()
    if 'OpEntryPoint Fragment' not in s: continue
    out = {m for m in re.findall(r'(%\S+) = OpVariable %\S+ Output', s)}
    loc = {v: int(l) for v, l in re.findall(r'OpDecorate (%\S+) Location (\d+)', s) if v in out}
    two = [v for v, i in re.findall(r'OpDecorate (%\S+) Index (\d+)', s) if i == '1' and v in out]
    k = (len(set(loc.values())), bool(two), 'SubpassData' in s); n[k] += 1; ex.setdefault(k, f)
print(d); [print(f'  {c:4} shaders: {k[0]} targets written, second source {k[1]}, reads target {k[2]}  e.g. {ex[k]}') for k, c in sorted(n.items())]
PY
  rm -rf $T ) & done; wait
