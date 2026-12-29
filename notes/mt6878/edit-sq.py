# SPDX-License-Identifier: GPL-3.0-or-later
def sub(p,pairs):
    s=open(p,encoding='utf-8',newline='').read().replace('\r\n','\n')
    for a,b in pairs:
        assert s.count(a)==1,(p,s.count(a),a[:70]); s=s.replace(a,b)
    open(p,'w',encoding='utf-8',newline='').write(s)
sub('kernel/iokit.cpp',[
('''uint64_t g_swap_enqueued = 0;
uint64_t g_swap_done = 0;
''','''// The number of the queue's last swap (one dropped from its end gives its own back), and of
// the last one done.
uint64_t g_swap_enqueued = 0;
uint64_t g_swap_done = 0;
'''),
('''      g_swaps.pop_back();
    }
    g_display_hidden.store(false, std::memory_order_release);
''','''      g_swaps.pop_back();
    }
    g_swap_enqueued -= dropped.size();
    g_display_hidden.store(false, std::memory_order_release);
'''),
('''      g_swaps.pop_back();
    }
  }
  const uint64_t seq = ++g_swap_enqueued;
''','''      g_swaps.pop_back();
    }
    g_swap_enqueued -= dropped.size();
  }
  const uint64_t seq = ++g_swap_enqueued;
'''),
])
sub('docs/contracts/gpu.md',[
('''the glass (`kShown`). `SwapEnd` returns with at most `kSwapsPending` swaps, its own among
  them, still without the host's reply (or after a second), so a host slower than the guest's
  refresh is not given ever more stale pictures to show.
''','''the glass (`kShown`). Once the host has shown a picture, `SwapEnd` of a swap with events
  returns with at most `kSwapsPending` swaps, its own among them, still without the host's
  reply (or after a second), so a host slower than the guest's refresh is not given ever more
  stale pictures to show.
'''),
])
sub('tests/host/iokittest.cpp',[
('''        // A display that shows its pictures but takes longer for each than the compositor
        // draws them (300 ms here): SwapEnd returns with kSwapsPending swaps unshown, no more.
        const auto case_m_hook = g_present_hidden_hook;
        g_present_hidden_hook = [](uint32_t surface, bool* copied, bool* hidden, bool) -> bool {
          if (surface == 0) return false;
          std::this_thread::sleep_for(std::chrono::milliseconds(300));
          if (copied) *copied = true;
          if (hidden) *hidden = false;
          return true;
        };
        int64_t slow_ms[3] = {};
        check_child("enqueue swap 185 on a slow display", send_ms(185, 610, &slow_ms[0]) == 0);
        check_child("enqueue swap 186 behind it", send_ms(186, 611, &slow_ms[1]) == 0);
        check_child("enqueue swap 187 behind both", send_ms(187, 612, &slow_ms[2]) == 0);
        check_child("SwapEnd returned at once with one swap before it, or none",
                    slow_ms[0] < 150 && slow_ms[1] < 150);
        check_child("SwapEnd waited with two swaps before it", slow_ms[2] >= 150);
        check_child("every swap of the slow display was shown and released",
                    wait_sig(610) && wait_sig(611) && wait_sig(612));
        g_present_hidden_hook = case_m_hook;
''','''        // A display that shows its pictures but takes longer for each than the compositor draws
        // them: here each waits until it is let go. SwapEnd returns with kSwapsPending swaps
        // unshown, no more, and long before the second it waits at most.
        static std::vector<uint32_t> g_slow_shown;
        static size_t g_slow_allowed = 0;
        const auto case_m_hook = g_present_hidden_hook;
        g_present_hidden_hook = [](uint32_t surface, bool* copied, bool* hidden, bool) -> bool {
          if (surface == 0) return false;
          std::unique_lock<std::mutex> lock(g_swap_test_lock);
          g_swap_test_cv.wait_for(lock, std::chrono::seconds(4),
                                  [] { return g_slow_shown.size() < g_slow_allowed; });
          g_slow_shown.push_back(surface);
          if (copied) *copied = true;
          if (hidden) *hidden = false;
          return true;
        };
        auto slow_shown = [] {
          std::lock_guard<std::mutex> lock(g_swap_test_lock);
          return g_slow_shown.size();
        };
        auto slow_allow = [](size_t pictures) {
          {
            std::lock_guard<std::mutex> lock(g_swap_test_lock);
            g_slow_allowed = pictures;
          }
          g_swap_test_cv.notify_all();
        };
        // SwapEnd with two swaps before it, the first of which is let go 100 ms later.
        auto send_third = [&](uint32_t surf, uint64_t sig, size_t pictures, int64_t* elapsed_ms) {
          std::thread host([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            slow_allow(pictures);
          });
          const int rc = send_ms(surf, sig, elapsed_ms);
          host.join();
          return rc;
        };
        int64_t slow_ms[3] = {};
        check_child("enqueue swap 185 on a slow display", send_ms(185, 610, &slow_ms[0]) == 0);
        check_child("enqueue swap 186 behind it", send_ms(186, 611, &slow_ms[1]) == 0);
        check_child("SwapEnd returned at once with one swap before it, or none",
                    slow_ms[0] < 900 && slow_ms[1] < 900 && slow_shown() == 0);
        check_child("enqueue swap 187 behind both", send_third(187, 612, 1, &slow_ms[2]) == 0);
        check_child("SwapEnd waited for the first of two swaps before it, and no longer",
                    slow_ms[2] >= 90 && slow_ms[2] < 900 && slow_shown() == 1);
        slow_allow(3);
        check_child("every swap of the slow display was released",
                    wait_sig(610) && wait_sig(611) && wait_sig(612));

        // An eventless swap that another replaced is none that waits: behind 188 and 190,
        // SwapEnd of 191 returns once 188 is shown.
        check_child("enqueue swap 188 on the slow display", send_ms(188, 613, &slow_ms[0]) == 0);
        check_child("enqueue eventless swap 189", sendFrame(189, 189) == 0);
        check_child("enqueue eventless swap 190 in its place", sendFrame(190, 190) == 0);
        check_child("enqueue swap 191 behind both", send_third(191, 614, 4, &slow_ms[1]) == 0);
        check_child("SwapEnd did not count the replaced swap",
                    slow_ms[1] >= 90 && slow_ms[1] < 900 && slow_shown() == 4);
        slow_allow(6);
        check_child("the swaps around the replaced one were released", wait_sig(613) && wait_sig(614));
        {
          std::lock_guard<std::mutex> lock(g_swap_test_lock);
          check_child("the slow display showed every swap but the replaced one, in order",
                      g_slow_shown == std::vector<uint32_t>({185, 186, 187, 188, 190, 191}));
        }
        g_present_hidden_hook = case_m_hook;
'''),
])
