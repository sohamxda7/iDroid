# #6297: gpu/host: end iOS's hint session where the service slows its threads

Posted and updated 2027-01-01, with the owner's yes. The text as it stands:

## What and why

On an MT6878 phone, MediaTek's power service holds the threads of a hint session down while frames finish early: it lowers their `uclamp.max`, to as low as 89 of 1024, and leaves it there for 1.2 to 2 s after the last report. iOS's own threads have been in such a session since #2618. So when a tap opens a page, the app works that page out on a slow CPU, and nothing moves for up to a second or more.

The host now looks at those threads when it reads them anyway, at most every two seconds. Once the same thread is found under half of 1024 at reads two seconds apart, it closes iOS's session, asks for no other, and says so once in the log.

- No device is named. A service that holds none of iOS's threads down keeps both sessions, and with them what #2618 and #3871 gained.
- **It goes the other way from #4069 and #5971 on such a phone.** They made iOS's session work on MediaTek; this is about what the service then does with it.
- The host's own session stays. I did not compare it.
- **Why not keep part of it:** with the compositor's thread alone in the session, Settings' pages opened as fast, but that thread was still held down, and Home was no better than without the session. A report of the full target still left a limit of 294, and one of four targets puts a floor under every thread.
- After the session is closed, a cold launch no longer sends #5192's workload notice to the host's session. That notice had no effect on the limits here.
- #6285 (open) picks which app keeps the last place in a full session. This does not touch that, and the two merge without a conflict. I have not run them together.

## Testing

Infinix X6870 (MediaTek MT6878, Mali-G615 MC2, driver r44p1), Android 16, iOS 27.2.1 at 60 Hz (Auto).

**This PR against `main` (`666fa2a1`)**, on its previous version (see below), the v0.15.1 app with only the GPU host replaced. Four boots in the order main, PR, PR, main; after two warm-up rounds, three rounds of the same scripted taps in each, so six taps per cell. Medians, with the range in brackets:

| | main | this PR |
| --- | --- | --- |
| Settings, Accessibility: first movement after the tap | 934 ms (673 to 1366) | 611 ms (581 to 753) |
| Settings, General | 1135 ms (764 to 1566; one of six showed nothing in 1.5 s) | 585 ms (564 to 625) |
| Settings, Battery | 804 ms (602 to 947) | 536 ms (511 to 563) |
| the app's main thread held down, of its busy time, on these three | 81 to 94% | 0% |
| going back from the three: longest pause | 349, 333, 366 ms | 241, 241, 208 ms |
| battery power, scrolling with pauses (six spells of 10 s) | 2.96 W (2.53 to 3.19) | 2.65 W (2.55 to 3.46) |

- Scrolls in Settings show no clear change, and I claim no saving in power from spells this uneven. The phone was warm in all four boots (41 to 42 °C at the start of each).
- **Home,** from an earlier version of this change with a switch for the session, both ways in turns within one boot, four swipes each: refreshes missed while the App Library scrolls 22.4% with the session and 8.0% without, Today View 28.3% and 14.7%. No swipe got clearly worse.
- **Maps,** same build, dragged and zoomed by hand, four spells of 9 s each: 27.6 and 28.8 frames a second. Single spells ran from 19 to 41, so this shows no difference and cannot rule a small one out.
- **Since those runs** the two reads have to find the same thread, not just any (the automated review's point). Replaying the limits recorded in four of the runs, both versions act at the same moment, because this service holds all of a session's threads alike. This version on the phone, one boot: it closed the session by itself, and the three pages began to move after 526, 578 and 573 ms (medians of three taps each, 524 to 735 over all nine).
- `framehinttest` has new cases: which threads count, the two seconds, two threads held down in turn, that the session is closed once and not asked for again, and that the host's goes on. With each of those parts taken out, a check fails. It passes on the phone (287 checks), and so does `gpuperftest`. The check that reads a limit the thread gives itself is skipped there, because an app may not set one; the runs above show the reader at work.
- The Test workflow passes in my fork, guest tests included, and so does the APK workflow (there with one extra commit that fetches the version tags).

Not tested: 120 Hz with this version, a game at a steady rate, a long session, other phones, and services other than MediaTek's.

## AI assistance

Claude Code, Claude Opus 5.6

🤖 Generated with [Claude Code](https://claude.com/claude-code)
