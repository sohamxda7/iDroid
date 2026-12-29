#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# base7.sh: ikernel of today's upstream without the fix, and with it, from clean worktrees, for one A/B on the phone
set -uo pipefail
. ~/env.sh
cd ~/iDroid-new && git fetch -q origin 2>/dev/null; git remote -v | head -4
O=$LAB/wsl/k7; mkdir -p $O
one() { # NAME REF
  rm -rf ~/wt-$1; git worktree add -f --detach -q ~/wt-$1 $2 || return 1
  (cd ~/wt-$1 && git log -1 --format="$1 %h %s" && nice scripts/build.sh > /tmp/wt-$1.log 2>&1; echo "$1 build exit $?"; cp build/android/ikernel $O/ikernel-$1; grep -c "warning:" /tmp/wt-$1.log)
}
one base e0f0716f & 
one queue d88248e9 & wait
sha256sum $O/*; ls -la $O
