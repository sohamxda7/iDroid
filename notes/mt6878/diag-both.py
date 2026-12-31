# SPDX-License-Identifier: GPL-3.0-or-later
"""diag-both.py TREE: local test only. files/swaps-ahead (the MODES of tour.sh, lagq.sh, power.sh) 0: as upstream; 1: the limits left after the last
frame are lifted; 2: the compositor's CPU time counts as the guest's work; 3: both. Read again every half second."""
import os, sys
p = os.path.join(sys.argv[1], 'gpu/host/frame_hint.hpp'); s = open(p).read()
def sub(a, b):
    global s
    assert s.count(a) == 1, a; s = s.replace(a, b)
sub('    if (left > 0) return left;\n    if (!parked && ', '    if (left > 0) return left;\n    if (!(diag_mode() & 1)) { idle_check_due_ = false; return 0; }\n    if (!parked && ')
sub('      if (!g.compositor && !is_shell_guest(g.comm) &&', '      if ((!g.compositor || (diag_mode() & 2)) && !is_shell_guest(g.comm) &&')
sub('    int64_t guest_ns = reported_ns;\n', '''    int64_t guest_ns = reported_ns;
    if (static int last = -1; last != diag_mode()) {
      last = diag_mode();
      sync_guest_work();
      say_("diag: mode %d", last);
    }
''')
sub('  void park() {\n', '''  static int diag_mode() {
    static int mode = 0;
    static int64_t at = 0;
    if (const int64_t now = now_ns(); now - at > 500000000) {
      at = now;
      int fd = open("/data/data/dev.idroid.panel/files/swaps-ahead", O_RDONLY | O_CLOEXEC);
      char c = '0';
      if (fd >= 0) {
        if (read(fd, &c, 1) != 1) c = '0';
        close(fd);
      }
      mode = c - '0';
    }
    return mode;
  }

  void park() {
''')
open(p, 'w').write(s)
