## What and why

`SwapEnd` puts a swap in `show_swaps`'s queue and returns, however many are already waiting. The compositor's two surfaces do not limit that queue, because only the GPU's work waits for them. Where the GPU host needs longer than a refresh for a picture, every animation fills the queue, each stale frame is still shown in turn, and the screen falls further behind until the animation ends. On a Mali-G615 MC2 at 120 Hz it reached 24 swaps, the last shown 200 to 300 ms late: smooth for a moment, then lagging.

`SwapEnd` now returns once at most two swaps, its own among them, are still without the host's reply, or after one second. Core Animation then draws its next frame for the time it is, and skips the ones the display has no time for.

- #5439 made `SwapEnd` wait while the display is hidden. That path is unchanged; this is for a visible display.
- A queued eventless swap that a newer one replaces does not count as waiting (the review's first point). What waits is counted directly, and swap numbers are never used twice, so on a hidden display a replaced swap's caller returns with the swap that replaced it (its second point).
- Nothing more is dropped or reordered than before, and every release event is still signalled. Blank and eventless swaps, and displays without a GPU host, are left as they were.
- No device is named. While the display keeps up, there are never more than two waiting, and nothing changes.
- **Two, not one:** one was 8 ms less late here over everything measured (95% interval 5 to 11), but would hold back a phone that takes longer than a refresh for a picture and keeps up by having two under way. I had none to measure.

## Testing

Infinix X6870 (MediaTek MT6878, Mali-G615 MC2, driver r44p1), Android 16, panel at 120 Hz, iOS 27.2.1. Opening Accessibility in Settings and going back, 12 of each per run. "Behind" is the median time from iOS's swap to the finished picture.

On `e0f0716f`, one boot without and two with, only `ikernel` differing:

| | main | this PR |
| --- | --- | --- |
| going back, behind | 89, 114 ms | 18, 20, 16 ms |
| opening, behind | 99, 95 ms | 15, 18, 15 ms |
| going back, frames a second | 55.8, 54.4 | 58.2, 63.6, 58.6 |
| opening, frames a second | 47.7, 42.9 | 49.9, 49.9, 52.9 |

On an older base (`cbbd0319`), limits switched in turns within each of two boots, median behind:

| | none | 1 | 2 |
| --- | --- | --- | --- |
| open a page / go back (19 to 20 each) | 75 / 103 ms | 9 / 11 ms | 19 / 18 ms |
| open Settings / close it (5 each) | 104 / 43 ms | 32 / 24 ms | 42 / 42 ms |

- The wait before a page starts to move (about 0.55 s) is iOS's own work and does not change.
- `iokittest` has a new case: a display that shows each picture only when let go. The first two swaps return at once, the third as soon as the first is shown. With an eventless swap replaced in between, the replaced one is not counted; that check fails without this part of the change. The pictures shown and their order are checked too.
- A second new case, on a hidden display: one eventless swap replaces two that wait, and all their callers return with it. It fails on this PR's previous version, where one caller waited out its two seconds.
- The tables were measured before the replaced swaps were left out of the count. With that, two runs each on one boot: 21 and 19 ms going back, 18 and 18 ms opening, against 19 and 17, 16 and 18 without. No difference beyond the spread.
- The Test workflow passes in my fork on this version, host, guest and ABI tests included. All 134 host tests passed on the phone on the previous version, before the count was changed; that run and the timings have not been repeated on the phone since.

Both arms on `e0f0716f` also carry two local GPU host changes that are not in this PR (compute pipelines on this driver, and an end to idle hint sessions). `ikernel` was exactly this branch's at the time.

Not tested: other phones, other GPUs, a device whose GPU always keeps up, an external display, the emulator.

## AI assistance

Claude Code, Claude Opus 5.6

🤖 Generated with [Claude Code](https://claude.com/claude-code)
