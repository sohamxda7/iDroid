#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Builds the probes and runs them on ANDROID_SERIAL, from /data/local/tmp (no iDroid needed).
# NDK: an Android NDK 29. BIN and TOOLS: its host's tools (default: Windows).
set -eu
cd "$(dirname "$0")"
: "${NDK:?}" "${ANDROID_SERIAL:?}"
BIN="${BIN:-$NDK/toolchains/llvm/prebuilt/windows-x86_64/bin}"
TOOLS="${TOOLS:-$NDK/shader-tools/windows-x86_64}"
# (Git Bash rewrites /data/... for Windows programs, which only the device's paths must not be.)
on_device() { MSYS_NO_PATHCONV=1 adb "$@"; }
D=/data/local/tmp/idroid-probes
O="${O:-../../../build/probes}"
mkdir -p "$O"
"$TOOLS/glslc" --target-env=vulkan1.3 -mfmt=num -o "$O/compute_feedback.spv.inc" compute_feedback.comp
"$TOOLS/glslc" --target-env=vulkan1.3 -mfmt=num -o "$O/input_attachment.spv.inc" input_attachment.frag
on_device shell mkdir -p $D
for p in compute_feedback mali_tile_image_repro tile_image_salt input_attachment trapcost; do
  "$BIN/clang" --target=aarch64-linux-android33 -O2 -Wall -Wextra -Werror -I "$O" "$p.c" -o "$O/$p" -ldl -lm -lvulkan
  (cd "$O" && on_device push "$p" $D/ >/dev/null)
  echo "== $p"
  on_device shell "chmod 755 $D/$p && $D/$p"
done
