# SPDX-License-Identifier: GPL-3.0-or-later
"""diag-out.py TREE: local test only. files/swaps-ahead (the MODES of tour.sh, lagq.sh, power.sh) 0: as upstream; 1: the limits left after the last
frame are lifted; 2: the guest's session has the compositor's thread alone, no app's; 3: both. Read again every half second."""
import os, sys
p = os.path.join(sys.argv[1], 'gpu/host/frame_hint.hpp'); s = open(p).read()
def sub(a, b):
    global s
    assert s.count(a) == 1, a; s = s.replace(a, b)
sub('    if (left > 0) return left;\n    const bool limited', '    if (left > 0) return left;\n    if (!(diag_mode() & 1)) { idle_check_due_ = false; return 0; }\n    const bool limited')
sub('    prune_guests();\n    std::vector<int32_t> ranked = ranked_guests();\n    if (ranked == guest_asked_) return;\n', '    prune_guests();\n    std::vector<int32_t> ranked = ranked_guests();\n    if (diag_mode() & 2) ranked.resize(std::min<size_t>(ranked.size(), 1));\n    if (ranked == guest_asked_) return;\n')
sub('    if (guests_changed_ || guests_at_ < 0', '''    if (static int last = -1; last != diag_mode()) {
      last = diag_mode();
      guests_changed_ = true;
      say_("diag: mode %d", last);
    }
    if (guests_changed_ || guests_at_ < 0''')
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
