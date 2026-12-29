# SPDX-License-Identifier: GPL-3.0-or-later
# edit-sq2.py: the queue limit counts the swaps that wait, and their numbers only go up again (the review's second point)
def sub(p, pairs):
    s = open(p, encoding='utf-8', newline='').read()
    for a, b in pairs:
        assert s.count(a) == 1, (p, s.count(a), a[:70]); s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', newline='').write(s)
sub('kernel/iokit.cpp', [
('''// The number of the queue's last swap (one dropped from its end gives its own back), and of
// the last one done.
uint64_t g_swap_enqueued = 0;
uint64_t g_swap_done = 0;
''', '''uint64_t g_swap_enqueued = 0;
uint64_t g_swap_taken = 0;  // the last one show_swaps took from the queue
uint64_t g_swap_done = 0;

// How many swaps up to `seq` are not done (g_swaps_lock held): the one show_swaps has taken, and
// those in the queue. One that a newer swap replaced there is neither.
size_t swaps_pending(uint64_t seq) {
  return (g_swap_taken > g_swap_done) +
         std::count_if(g_swaps.begin(), g_swaps.end(), [&](const Swap& s) { return s.seq && s.seq <= seq; });
}
'''),
('''      swap = std::move(g_swaps.front());
      g_swaps.pop_front();
''', '''      swap = std::move(g_swaps.front());
      g_swaps.pop_front();
      if (swap.seq) g_swap_taken = swap.seq;
'''),
('''      g_swaps.pop_back();
    }
    g_swap_enqueued -= dropped.size();
    g_display_hidden.store(false, std::memory_order_release);
''', '''      g_swaps.pop_back();
    }
    g_display_hidden.store(false, std::memory_order_release);
'''),
('''    g_swap_enqueued = 0;
    g_swap_done = 0;
''', '''    g_swap_enqueued = 0;
    g_swap_taken = 0;
    g_swap_done = 0;
'''),
('''      g_swaps.pop_back();
    }
    g_swap_enqueued -= dropped.size();
  }
''', '''      g_swaps.pop_back();
    }
  }
'''),
('''                             [&] { return g_swap_done + kSwapsPending >= seq; });
''', '''                             [&] { return swaps_pending(seq) <= kSwapsPending; });
'''),
('constexpr uint64_t kSwapsPending = 2;', 'constexpr size_t kSwapsPending = 2;'),
])
sub('tests/host/iokittest.cpp', [
('''        // SwapEnd with two swaps before it, the first of which is let go 100 ms later.
        auto send_third = [&](uint32_t surf, uint64_t sig, size_t pictures, int64_t* elapsed_ms) {
          std::thread host([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            slow_allow(pictures);
          });
          const int rc = send_ms(surf, sig, elapsed_ms);
          host.join();
          return rc;
        };
''', '''        // SwapEnd with two swaps before it, the first of which is let go 100 ms later: whether it
        // returned only then, and not for the second it waits at most.
        auto third_waited = [&](uint32_t surf, uint64_t sig, size_t pictures) {
          std::atomic<bool> let_go{false};
          std::thread host([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            let_go.store(true);
            slow_allow(pictures);
          });
          int64_t elapsed_ms = 0;
          const bool sent = send_ms(surf, sig, &elapsed_ms) == 0;
          const bool waited = let_go.load();
          host.join();
          return sent && waited && elapsed_ms < 900;
        };
'''),
('        int64_t slow_ms[3] = {};\n', '        int64_t slow_ms[2] = {};\n'),
('''        check_child("enqueue swap 187 behind both", send_third(187, 612, 1, &slow_ms[2]) == 0);
        check_child("SwapEnd waited for the first of two swaps before it, and no longer",
                    slow_ms[2] >= 90 && slow_ms[2] < 900 && slow_shown() == 1);
''', '''        check_child("SwapEnd of 187 waited for the first of two swaps before it, and no longer",
                    third_waited(187, 612, 1) && slow_shown() == 1);
'''),
('''        check_child("enqueue swap 191 behind both", send_third(191, 614, 4, &slow_ms[1]) == 0);
        check_child("SwapEnd did not count the replaced swap",
                    slow_ms[1] >= 90 && slow_ms[1] < 900 && slow_shown() == 4);
''', '''        check_child("SwapEnd of 191 did not count the replaced swap",
                    third_waited(191, 614, 4) && slow_shown() == 4);
'''),
('''          g_case_n_exited_sleep.store(true);
          return false;
        };
        std::thread blanker([&] {
''', '''          g_case_n_exited_sleep.store(true);
          return false;
        };

        // One eventless swap replaces two that wait on the hidden display, the second of them
        // with a picture that cannot be shown. Both their SwapEnds return with it, and not after
        // the two seconds they wait at most.
        {
          auto held = [&](uint32_t surf_id, int holds) {
            for (int i = 0; i < 400 && holds_of(surf_id) != holds; ++i)
              std::this_thread::sleep_for(std::chrono::milliseconds(5));
            return holds_of(surf_id) == holds;
          };
          std::vector<std::thread> callers;
          callers.emplace_back([&] { sendFrame(192, 192); });
          for (int i = 0; i < 400 && !g_case_n_entered_sleep.load(); ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
          callers.emplace_back([&] { sendFrame(193, 193); });
          check_child("hidden swap 193 waits behind 192", held(193, 1));
          callers.emplace_back([&] { sendFrame(194, kInvalidLayoutSurf); });
          check_child("hidden swap 194 waits behind 193", held(kInvalidLayoutSurf, 1));
          callers.emplace_back([&] { sendFrame(195, 195); });
          check_child("hidden swap 195 replaced both", held(193, 0) && held(kInvalidLayoutSurf, 0));
          const auto t0 = std::chrono::steady_clock::now();
          g_case_n_release_sleep.store(true);
          for (std::thread& caller : callers) caller.join();
          check_child("every SwapEnd returned with the swap that replaced its own",
                      std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(1000));
        }
        g_case_n_entered_sleep.store(false);
        g_case_n_release_sleep.store(false);
        g_case_n_exited_sleep.store(false);
        std::thread blanker([&] {
'''),
])
