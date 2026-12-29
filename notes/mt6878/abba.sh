#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# abba.sh ROUND ORDER...: one boot per arm. old = as released, renew = fix, noapps = fix + app threads left out, off = no hints
set -u
R=$1; shift; W=$(dirname "$0")
for a in "$@"; do
  case $a in
    warm) args= ;; renew) args= ;; old) args="--env IDROID_TEST_NO_RENEW=1" ;;
    noapps) args="--env IDROID_TEST_NO_APPS=1" ;; off) args=--no-frame-hint ;;
  esac
  echo "=== $a round $R $(date +%T)"; bash "$W/arm.sh" "$a$R" $args || { echo "series stopped at $a round $R"; exit 1; }
done
