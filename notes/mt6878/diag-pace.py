# SPDX-License-Identifier: GPL-3.0-or-later
"""diag-pace.py TREE: local test only. files/swaps-ahead (the MODES of tour.sh) sets how kernel/frame_pace.h steps back down. 0 or anything else: as upstream;
1: one extra refresh always where the rate allows one (the upper bound); 2: a gap of four refreshes lets it step down only after sixteen frames with room, as elsewhere"""
import os, sys
p = os.path.join(sys.argv[1], 'kernel/frame_pace.h'); s = open(p, encoding='utf-8').read()
def r(a, b):
    global s
    assert s.count(a) == 1, (s.count(a), a[:70]); s = s.replace(a, b)
r('#include <cstdint>\n', '#include <cstdint>\n#include <fcntl.h>\n#include <unistd.h>\n')
r('''    if (!period || !asked || !lead) return 0;
''', '''    if (!period || !asked || !lead) return 0;
    if (given > looked_ + 200000000ull) {
      const int fd = open("/data/data/dev.idroid.panel/files/swaps-ahead", O_RDONLY | O_CLOEXEC);
      char c = '0';
      if (fd >= 0) { if (read(fd, &c, 1) != 1) c = '0'; close(fd); }
      test_mode() = c;
      looked_ = given;
    }
''')
r('if (later_ && spare_ >= 4 &&', "if (later_ && spare_ >= (test_mode() == '2' ? 16u : 4u) &&")
r('''    given_ = given;
    pending_''', '''    if (test_mode() == '1' && most(period)) later_ = std::max(later_, 1u);
    given_ = given;
    pending_''')
r(' private:\n  void clear_votes', ' private:\n  static char& test_mode() { static char m = \'0\'; return m; }\n  uint64_t looked_ = 0;\n  void clear_votes')
open(p, 'w', encoding='utf-8', newline='\n').write(s)
