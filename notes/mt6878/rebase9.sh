#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# rebase9.sh: the rebased compute fix in WSL: the whole patch list applied to the sources and saved back must give the same files
set -uo pipefail
. ~/env.sh
cd ~/iDroid-new; git log --format='was %h %s' -1 | cat; git branch --show-current
git -c safe.directory='*' fetch -q /mnt/c/Users/soham/Downloads/iDroid gpu-compute-stage-feedback:refs/heads/fb9 || exit 1
git checkout -q fb9 && git log --oneline -3 | cat
(cd work/src/metal2vulkan && git status --short | head -3; git branch -f keep-n8 HEAD)
s=$(date +%s); scripts/gpu-sources.sh reims-vgpu metal2vulkan 2>&1 | tail -4; echo "sources after $(( $(date +%s) - s )) s"
for d in reims-vgpu metal2vulkan; do (cd work/src/$d; echo "$d: $(git log --oneline -1) on $(git branch --show-current), $(git log --oneline refs/idroid/base..HEAD | wc -l) patches; series $(wc -l < ~/iDroid-new/gpu/patches/$d/series)"); done
scripts/gpu-sources.sh save metal2vulkan 2>&1 | tail -2; git status --short | head; echo "saved back: $(git status --short | wc -l) files differ"
python3 scripts/check-pr-hygiene.py --help >/dev/null 2>&1 && echo "hygiene script there"
