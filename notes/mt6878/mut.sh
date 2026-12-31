#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# mut.sh: does framehinttest notice when a part of the change is broken? Copies only.
D=$(mktemp -d); L=/mnt/c/Users/soham/idroid-lab/hint15; mkdir -p $D/gpu/host $D/tests/host; for f in gpu/host/frame_hint.hpp gpu/host/guest_work.hpp tests/host/framehinttest.cpp; do tr -d '\r' < $L/$f > $D/$f; done; cd $D; cp gpu/host/frame_hint.hpp orig
t() { cp orig gpu/host/frame_hint.hpp; python3 - "$2" "$3" <<'P' || return
import sys; p='gpu/host/frame_hint.hpp'; s=open(p).read(); assert s.count(sys.argv[1])==1, sys.argv[1]; open(p,'w').write(s.replace(sys.argv[1],sys.argv[2]))
P
 g++ -std=gnu++20 -O1 -fno-exceptions -fno-rtti -pthread tests/host/framehinttest.cpp -o t -ldl 2>&1 | grep error; ./t > out 2>&1; echo "$1: $(grep -c ^FAIL out) checks fail"; }
t "all named threads count" "for (int32_t tid : guest_tids_) {
      if (!seams_.held_down(tid)) continue;" "for (const Guest& g : guests_) {
      const int32_t tid = g.tid;
      if (!seams_.held_down(tid)) continue;"
t "any thread, not the same one" "const auto before = held_down_since_.find(tid);" "const auto before = held_down_since_.begin();"
t "one let go does not start anew" "std::unordered_map<int32_t, int64_t> since;" "auto since = held_down_since_;"
t "one read is enough" "lasting |= now - at >= kThreadRefreshNs;" "lasting = true;"
t "never closed" "if (guests_held_down(now)) {" "if (false && guests_held_down(now)) {"
t "asked for again" "if (guests_given_up_) return;" ""
