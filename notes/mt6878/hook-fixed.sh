# F: Android's fixed performance mode on; any other mode: off. A test only.
# SPDX-License-Identifier: GPL-3.0-or-later
case $1 in F) cmd power set-fixed-performance-mode-enabled true;; *) cmd power set-fixed-performance-mode-enabled false;; esac; sleep 1
