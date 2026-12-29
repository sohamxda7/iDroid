# SPDX-License-Identifier: GPL-3.0-or-later
# edit-sq3.py: the queue limit after its own review: the hidden test shows that the callers waited; comments that were no longer true
def sub(p, pairs):
    s = open(p, encoding='utf-8', newline='').read()
    crlf = '\r\n' in s; s = s.replace('\r\n', '\n')
    for a, b in pairs:
        assert s.count(a) == 1, (p, s.count(a), a[:70]); s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', newline='\r\n' if crlf else '\n').write(s)
sub('kernel/iokit.cpp', [
('''// the process that swaps does, in the swaps' order, so SwapEnd returns at once while the
// display keeps up (it waits while more than kSwapsPending are unshown, and paces to
// show_swaps's hidden cadence while the Android app explicitly has no visible display
// surface); the events are the GPU's (kernel/gpu.h), a port of theirs a kernel object.
''', '''// the process that swaps does, in the swaps' order, so SwapEnd returns at once while the
// display keeps up (that of a swap with events waits while more than kSwapsPending are unshown,
// and every one paces to show_swaps's hidden cadence while the Android app explicitly has no
// visible display surface); the events are the GPU's (kernel/gpu.h), a port of theirs a kernel
// object.
'''),
('// monotonic queue sequence for hidden SwapEnd pacing\n', '// monotonic queue sequence for SwapEnd\'s waits\n'),
])
sub('docs/contracts/gpu.md', [('the glass (`kShown`). Once the host has shown a picture, `SwapEnd` of a swap with events\n',
     'the glass (`kShown`). While the picture on the screen is the host\'s, `SwapEnd` of a swap with events\n')])
sub('tests/host/iokittest.cpp', [
("        // After Case M's copied swap 181, g_front_on_host is true and shown is empty,\n", "        // After the slow display's copied swap 191, g_front_on_host is true and shown is empty,\n"),
('''              std::this_thread::sleep_for(std::chrono::milliseconds(5));
            return holds_of(surf_id) == holds;
          };
          std::vector<std::thread> callers;
          callers.emplace_back([&] { sendFrame(192, 192); });
''', '''              std::this_thread::sleep_for(std::chrono::milliseconds(5));
            // (SwapEnd holds the surface just before it queues the swap.)
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            return holds_of(surf_id) == holds;
          };
          std::atomic<int> returned{0};
          std::vector<std::thread> callers;
          auto call = [&](uint32_t swap_id, uint32_t surf_id) {
            callers.emplace_back([&returned, &sendFrame, swap_id, surf_id] {
              sendFrame(swap_id, surf_id);
              returned.fetch_add(1);
            });
          };
          call(192, 192);
'''),
('          callers.emplace_back([&] { sendFrame(193, 193); });\n', '          call(193, 193);\n'),
('          callers.emplace_back([&] { sendFrame(194, kInvalidLayoutSurf); });\n', '          call(194, kInvalidLayoutSurf);\n'),
('          callers.emplace_back([&] { sendFrame(195, 195); });\n', '          call(195, 195);\n'),
('''          const auto t0 = std::chrono::steady_clock::now();
          g_case_n_release_sleep.store(true);
''', '''          check_child("no SwapEnd returned before a picture was let go", returned.load() == 0);
          const auto t0 = std::chrono::steady_clock::now();
          g_case_n_release_sleep.store(true);
'''),
])
