# SPDX-License-Identifier: GPL-3.0-or-later
"""diag-renew.py TREE: local test only. files/swaps-ahead (lagq.sh's MODES) picks at each pause what the host does about the limit:
0 nothing; 1 new sessions after 250 ms; 2 the same after 120 ms; 3 setThreads with the same threads; 4 one report of 16 targets"""
import os, sys
T = sys.argv[1]
def sub(f, a, b):
    p = os.path.join(T, f); s = open(p).read(); assert s.count(a) == 1, (f, s.count(a), a[:50]); open(p, 'w').write(s.replace(a, b))
H = 'gpu/host/frame_hint.hpp'
sub(H, '  int64_t renew_idle() {\n    std::lock_guard<std::mutex> hold(lock_);\n', '''  static int diag_mode() {
    int fd = open("/data/data/dev.idroid.panel/files/swaps-ahead", O_RDONLY | O_CLOEXEC); char c = '1';
    if (fd >= 0) { if (read(fd, &c, 1) != 1) c = '1'; close(fd); }
    return c >= '0' && c <= '4' ? c - '0' : 1;
  }
  int64_t renew_idle() {
    std::lock_guard<std::mutex> hold(lock_);
    const int mode = diag_mode();
    const int64_t kIdleGapNs = mode == 2 ? 120000000 : FrameHint::kIdleGapNs;
''')
sub(H, '    if (renewal_useless_) return 0;\n', '''    if (mode == 0) return 0;
    if (mode >= 3) {
      const int64_t t = seams_.now();
      const int was = std::min(lowest_limit(tids_), lowest_limit(guest_tids_));
      int rc = 0;
      if (mode == 3) {
        if (session_) rc |= seams_.set_threads(session_, tids_.data(), tids_.size());
        if (guest_session_) rc |= seams_.set_threads(guest_session_, guest_tids_.data(), guest_tids_.size());
      } else {
        if (session_) rc |= seams_.report(session_, target_ns_ * 16);
        if (guest_session_) rc |= seams_.report(guest_session_, target_ns_ * 16);
      }
      say_("diag: mode %d, lowest limit %d, rc %d, %lld us", mode, was, rc, static_cast<long long>((seams_.now() - t) / 1000));
      return 0;
    }
    if (renewal_useless_) return 0;
''')
sub('gpu/host/gpu-host.cpp', '      arm_idle(FrameHint::kIdleGapNs);', '      arm_idle(FrameHint::diag_mode() == 2 ? 120000000 : FrameHint::kIdleGapNs);')
