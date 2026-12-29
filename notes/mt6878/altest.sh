#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# altest.sh: AmbientLightTest as a dex, with AmbientLight.java as it is upstream (old) and with the fix (new); same test in both
set -eu
W=/mnt/c/Users/soham/idroid-lab; . ~/env.sh 2>/dev/null || true
J=$(ls -d ~/android-sdk/platforms/android-*/android.jar | sort -V | tail -1); D=$(ls -d ~/android-sdk/build-tools/*/d8 | sort -V | tail -1); mkdir -p $W/wsl/altest
one() { T=$(mktemp -d); mkdir -p $T/s/dev/idroid/panel $T/c
  tr -d '\r' < "$2" > $T/s/dev/idroid/panel/AmbientLight.java; tr -d '\r' < $W/dark/tests/android/AmbientLightTest.java > $T/s/dev/idroid/panel/AmbientLightTest.java
  # the two classes AmbientLight names, as far as it uses them
  echo 'package dev.idroid.panel; final class MotionSensors { static final int AMBIENT_LIGHT = 6; }' > $T/s/dev/idroid/panel/MotionSensors.java
  echo 'package dev.idroid.panel; final class PanelLink { void sensor(long n, int s, float x, float y, float z) {} }' > $T/s/dev/idroid/panel/PanelLink.java
  javac -nowarn -source 17 -target 17 -cp $J -d $T/c $T/s/dev/idroid/panel/*.java 2>&1 | grep -v "^Note\|warning" || true
  $D --lib $J --min-api 33 --output $W/wsl/altest/$1.jar $(find $T/c -name '*.class'); ls -la $W/wsl/altest/$1.jar; }
cd $W/dark; G=/tmp/AmbientLight.old.java; cp $W/wsl/altest-old.java $G; one old $G; one new $W/dark/app/src/dev/idroid/panel/AmbientLight.java
