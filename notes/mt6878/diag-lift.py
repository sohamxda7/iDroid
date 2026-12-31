# SPDX-License-Identifier: GPL-3.0-or-later
"""diag-lift.py TREE: local test only. files/swaps-ahead (the MODES of tour.sh, lagq.sh, power.sh) 0: the limits are left as they are; anything else: lifted"""
import os, sys
p = os.path.join(sys.argv[1], 'gpu/host/frame_hint.hpp'); s = open(p).read(); a = '    if (left > 0) return left;\n    if (!parked && '; assert s.count(a) == 1
open(p, 'w').write(s.replace(a, '''    if (left > 0) return left;
    {
      int fd = open("/data/data/dev.idroid.panel/files/swaps-ahead", O_RDONLY | O_CLOEXEC); char c = '1';
      if (fd >= 0) { if (read(fd, &c, 1) != 1) c = '1'; close(fd); }
      if (c == '0') { idle_check_due_ = false; return 0; }
    }
    if (!parked && '''))
