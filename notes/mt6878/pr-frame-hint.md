# Draft: gpu/host: end iOS's hint session where the service slows its threads

Not posted. It needs the owner's yes on the final text, after the open points at the end.

## What and why

On MediaTek phones the power service holds the threads of a hint session down while frames finish early: it lowers their `uclamp.max`, to as low as 89 of 1024, and leaves it there for 1.2 to 2 s after the last report. Since #2618 iOS's own threads are in such a session. So when a tap opens a page, the app works the page out on a slow CPU, and nothing moves for up to a second.

The host now looks at those threads when it reads them anyway, at most every two seconds. Once one is found under half of 1024 at reads two seconds apart, it closes iOS's session and asks for no other. The log says so once.

- No device is named. A service that holds none of iOS's threads down keeps both sessions, so what #2618, #3623 and #3871 gained elsewhere stays. By its source, the Pixels' service leaves `uclamp.max` at 1024 for such a session.
- The host's own session stays. I did not compare it.
- **It goes against #4069 and #5971 on MediaTek,** which kept iOS's threads in that session. They made it work there; this is about what it then does.
- **Not a longer report instead:** a report equal to the target still left a limit of 294, and four targets put a floor under every thread. Keeping only the compositor's thread in the session did as well on Settings' pages, no better on Home, and it was still held down.
- After the session is closed, a cold launch no longer sends the workload notice of #5192 to the host's session. That call had no effect on the limits here.

## Testing

Infinix X6870 (MediaTek MT6878, Mali-G615 MC2, driver r44p1), Android 16, iOS 27.2.1 at 60 Hz (Auto), on `666fa2a1`. One boot, both ways in turns, by a switch in a test build; four taps or swipes each, medians.

| | main | this PR |
| --- | --- | --- |
| Settings, Accessibility: first movement after the tap | 960 ms (718 to 1019) | 582 ms (489 to 650) |
| Settings, General | 1001 ms (525 to 1200) | 548 ms (543 to 570) |
| Settings, Battery | 782 ms (700 to 833) | 501 ms (469 to 563) |
| App's thread held down, of its busy time, on these three | 75 to 94% | 0% |
| App Library, scrolling: refreshes missed | 22.4% | 8.0% |
| Today View: refreshes missed | 28.3% | 14.7% |
| Going back from the three pages: refreshes missed | 41.8, 28.3, 27.8% | 35.1, 36.9, 38.7% |

- Going back to a list is no better: the longest pause is shorter, but as many refreshes are missed or more.
- Maps, dragged and zoomed by hand, four spells of 9 s each: 27.6 and 28.8 frames a second. Single spells ran from 19 to 41, so this shows no difference and cannot rule a small one out.
- These are pages opened before. Right after iOS has started they open slowly either way (up to 1.2 s with this change).
- `framehinttest` has new cases: which threads count, the two seconds, that the session is closed once and not asked for again, and that the host's goes on. Each fails with its part of the change taken out.

Not tested: 120 Hz, a game at a steady rate, a long session, other phones, services other than MediaTek's.

## AI assistance

Claude Code, Claude Opus 5.6

🤖 Generated with [Claude Code](https://claude.com/claude-code)

## Before it is posted

1. CI green on the fork for `d64776e5`: `ci/frame-hint-limited-apps` (Test, hygiene), `ci/frame-hint-apk` (APK, with a test-only commit that takes upstream's version tags). `guest-build` needs a Mac, which the fork does not always get.
2. The final build against upstream's, once warm, and power with iOS's session closed: so far that is measured only with the test switch.
3. A game at a steady rate, if there is one on the phone.
4. Search upstream again for the same subject, and rebase.
