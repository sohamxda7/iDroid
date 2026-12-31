#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# renewloop.sh BATCHES: batches of four scrolls and pauses with the fix on, then what the hint still does
set -u; export MSYS_NO_PATHCONV=1; W=$(dirname "$0"); M() { adb shell "run-as dev.idroid.panel sh -c 'echo $1 > files/swaps-ahead'"; }
for b in $(seq 1 $1); do M 1; adb shell 'run-as dev.idroid.panel sh -c "for i in 1 2 3 4; do echo swipe 0.5 0.7 0.5 0.4 0.15 | files/dev/iostap files/panel.sock >/dev/null; sleep 1.5; done"'; M 0; echo "batch $b: $(bash "$W/watchall.sh" 1 | tr '\n' ';')"; done
