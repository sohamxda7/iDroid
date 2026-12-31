# SPDX-License-Identifier: GPL-3.0-or-later
"""diag-apps.py TREE: local test only. files/swaps-ahead (the MODES of tour.sh, power.sh, play.sh) 0: the apps' threads stay in iOS's session; 3: iOS has no
session; anything else: as the code has it. Read at each refresh of iOS's threads (2 s): the first scene of an arm is a warm-up."""
import os, sys
p = os.path.join(sys.argv[1], 'gpu/host/frame_hint.hpp'); s = open(p).read()
def sub(a, b):
    global s
    assert s.count(a) == 1, a; s = s.replace(a, b)
sub('    if (apps_held_down_) return ranked;\n', '''    {
      int fd = open("/data/data/dev.idroid.panel/files/swaps-ahead", O_RDONLY | O_CLOEXEC); char c = '1';
      if (fd >= 0) { if (read(fd, &c, 1) != 1) c = '1'; close(fd); }
      if (apps_held_down_ && c == '3') return {};
      if (apps_held_down_ && c != '0') return ranked;
    }
''')
open(p, 'w').write(s)
