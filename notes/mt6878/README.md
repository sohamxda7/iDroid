# iDroid on MediaTek MT6878 (Infinix X6870): ledger

Fork-only working notes; never part of an upstream pull request. Goal: an even 60 fps that holds for a
long session on this phone, with fixes that help other MediaTek phones.

**Phone:** 4x Cortex-A55 2.0 GHz + 4x Cortex-A78 2.5 GHz, no PAuth, JSCVT, FCMA or RCpc; Mali-G615 MC2, Arm driver
`v1.r44p1-01eac0` (`0x0b001000`); 8 GB RAM; 1080x2436, up to 120 Hz.
**Baseline:** upstream's beta APK of `4849c2e9` (0.13.0-92), re-signed with a personal key.

## Rules

- Measure first, one change at a time, both arms in the same APK where a switch allows it.
- A run on a hot phone, at the wrong refresh rate or without focus is *invalid*, not "no change".
- A gain counts only outside the spread of the same build run against itself.
- Whoever writes a change does not judge it. Record dead ends too.

In the scripts, `$LAB` is the working folder beside the checkout (builds, logs, the tools' copies); set it before use.

## Hypotheses

| # | Hypothesis | Base | Test | Result | Verdict |
| --- | --- | --- | --- | --- | --- |
| 1 | r44p1 faults in `vkCreateComputePipelines` when the chained creation feedback has no stage entry | `4849c2e9` | `probes/compute_feedback.c`, 5 rounds, with and without a cache | count 0: SIGSEGV 10/10. No struct: right 10/10. Count 1: right 10/10. In iOS: 527 refused creates before, 0 after | **Fixed** (still needed on `cbbd0319`, moved there), branch `gpu-compute-stage-feedback`; #5753, **merged** 2026-12-30 as `6fd99407` |
| 2 | r44p1 returns wrong pixels for `VK_EXT_shader_tile_image` colour reads, as r49p1 does | `4849c2e9` | `probes/mali_tile_image_repro.c`, one run of 3 cases | Kept objects, no cache: right. Shared cache: wrong. Freed objects, no cache: wrong. In iOS: black blocks before, none after | **Retired**: metal2vulkan #150, in upstream since `356c5014` (#5674), turns the reads off on every Arm driver. Before that: fixed, branch `gpu-mali-r44p1-tile-image`; the GPU cost is still to measure |
| 3 | PAuth traps in Safari's JIT memory cost over 2% of a core | `4849c2e9` | `probes/trapcost.c` gives the floor of one trap | A55: 3.8 us. A78: 1.0 us | Open: needs trap counts from Safari |
| 4 | First use of a compute shader stalls frames | | After 1 | | Open |
| 5 | Severe memory pressure kills several services in one pass and fps drops with it | | Baseline, jetsam lines | | Open |
| 6 | ADPF reports get the frame threads' clock capped | `4849c2e9` | `probes/hint_cap.c`, `probes/clamp.c` during page changes, hints on and off | MediaTek's HAL holds a thread that met its target at uclamp.max 89 of 1024 and leaves it there 1.2 to 2.0 s after the last report. In Settings the busy main thread ran at 0.9 to 1.4 GHz; with `--no-frame-hint` at 2.5 GHz | **Confirmed**; fix on `frame-hint-idle-limit` (parks the session when frames stop), see 6 in detail |
| 7 | `libcorecrypto` traps cost a noticeable share of CPU | | Trap counts | | Open; ask the maintainer first |
| 8 | `SwapEnd` never waits, so stale frames queue up where a picture takes longer than a refresh | `cbbd0319` | `lagq.sh`, `homeq.sh`: limits 0, 1, 2 in turns within a boot; `abq.py`, `pair.py` | Two: 38 ms less behind iOS (95%: 29 to 48), fps +4.0 (-0.3 to 8.4). One: 46 ms, +7.6 (2.4 to 12.8) | **Fixed** with 2: fork branch `swap-queue-limit`; #5750, **merged** 2026-12-30 as `66d971a5` |
| 9 | The GPU library keeps its idle memory pool, and an 8 GB phone swaps for it | `cbbd0319` | `memarm.sh`: the same steps without and with upstream's open #5634 | 1331 MB held at rest without it, 814 with it; swapped in 864 MB a run, 86 with it | Theirs to land: report numbers, no patch of ours |
| 10 | Page tables (559 MB on the phone, 427 of them iDroid's 137 processes) can be cut | `cbbd0319` | `smaps`, `VmPTE` | Median 3.0 MB a process: iOS's shared cache is about 5 GB, touched all over | **Dead end** |
| 11 | True Tone turns the screen orange on a phone without a colour sensor | `cbbd0319` | `tint.sh`: a white spot beside the light sensor | 4 to 5 lux: white in 40 of 40 samples. Orange seen in runs without a reading beside them; the sensor often says 0, and then the light sent to iOS has no colour | **Cause found**, see 13: at 0 lux the light sent has no colour, and the matrix turns warm. No fix written |
| 12 | The 0.55 s before a page opens is spent on instruction-TLB misses | `e0f0716f` | `blocks.py`, `probes/codehuge.c`, a prototype | The thread is at 100% of an A78 at full clock, in iOS's own code | **Dead end** here: the kernel takes `MADV_COLLAPSE` but has no free 2 MB blocks (`codehuge` as the app, 2026-12-31: `ENOMEM` in 10 of 10, with 1.5 GB free) |
| 13 | A change of the room's light makes iOS redraw a still screen at full rate for seconds | `cbbd0319` | `spells.py`, `busylux.py` over old logs; `light.sh`: light sent to iOS on a still page | Old logs: 76 of 465 s at rest were spent drawing at 60 a second or more, 6 to 7 ms of GPU a frame | **Confirmed**: any clear change starts 5 to 8 s of about 100 frames a second; a steady light, 1 a second. No fix written |
| 14 | A black bar covers the top 303 rows of any scrolled list | `cbbd0319`, `e0f0716f` | `bar.sh`, `topbar.py`: the same scroll on six builds | Bar in every scrolled picture since upstream's library update (#5674), with and without fix 1; none with the GPU files of `4849c2e9` | **Fixed upstream** by #5842 (`211b33bc`), whose cause is not the one suspected here; see 14, solved |
| 15 | The host tells the power service only the last step of a frame, so the compositor is throttled and Home settles at 30 fps | `666fa2a1` | `tour2.sh` with `scenes/home.txt`, `swapcpu.py`, `motion.py`, four modes in one boot (`diag-both.py`) | Still 30 fps with the compositor's CPU time reported, and with the fast cores at 1.5 to 1.9 GHz; the compositor uses a sixth of a core. Pictures taken after a swipe differ only in the page dots turning into Search, which iOS animates at 30 a second. The page itself moves and settles at 60 | **Refuted**: nothing to fix. "Missed" in `tour.py` counts such animations; use `motion.py` |
| 16 | Settings, Apps shows nothing for over 2 s after the tap | `666fa2a1` | `tour.sh` with `scenes/settings.txt` | No frame within 2 s in 16 of 17 tries, one frame in the other, whatever the hint does; the app's main thread is idle meanwhile | Open: something else is waited for |
| 17 | Page changes in Settings miss 20 to 50% of refreshes, mostly because iOS gives its frame late | `666fa2a1` | `motion.py` over `p15-settings` | Scrolls: iOS late for 3 to 9% of refreshes. Page changes: 14 to 50%, and a few to 20 points more on the way to the screen | Open: the next one to look into |
| 18 | Maps runs at about 28 frames a second while it is dragged | `666fa2a1` | `play.sh`, `heavy2` | 19 to 41 in single arms, the fast cores at 2.0 to 2.5 GHz, 5 W; some 280 draws a pass | Open: next. From the host's log of `heavy2`: 15.3 ms of the GPU's time for each of Maps' frames and roughly 7 for the compositor's, over a refresh (16.7) together; yet the GPU was busy only 56% of the time, so something on the CPU is waited for too. The GPU's clock was not recorded |
| 19 | The service holds the host's own threads down too, and late pictures in the App Library come from the host | `666fa2a1` | `scroll.sh` in Settings with the host's hint and with `--no-frame-hint`; `hoststep.py` | Refreshes missed in flings: 6.4 and 3.7% with the hint (warm), 8.9 and 4.7% without | **Dead end for scrolls**: the host's hint makes no difference there. The late pictures in the App Library do come from the host's side: see 21 |
| 20 | The GPU's clock follows too late, so the first pictures of a movement are lost | `666fa2a1` | `pair.sh` with `hook-fixed.sh`: normal against Android's fixed performance mode, three rounds each, the GPU's clock traced | No difference beyond the spread in any of eight scenes. The mode held the GPU's clock only in its last round; sample by sample the misses do not follow the clock either (App Library: 7% at 895 MHz, 29% at 775, 14% at 329) | **Dead end** as far as this shows |
| 21 | iOS's blurred screens ask for more of the GPU than a refresh has | `666fa2a1` | `passes.py` with `M2V_TRACE_PASSES=1`, `gpubusy.py`, `scenes/library.txt` | App Library scroll, 37 frames of one round: 15.4 ms of GPU time a frame (median), 26.9 at 90%, 31.0 at most, in 3.3 command buffers; a refresh is 16.7 | **Confirmed** for the App Library: this is what loses its pictures. See "21 in detail" |
| 22 | The pacer forgets its extra refresh between movements, so each scroll loses pictures again until it has learned | `666fa2a1` | `pacelog.sh` (ikernel's `--log frames`), `pacedepth.py` | It keeps the one extra refresh, the most at 60 Hz, for nearly every picture of every scene. In the App Library's scroll a picture is ready 13 to 18 ms after it was sent when all is well and 25 to 44 ms in the bad stretches, past both refreshes | **Dead end.** What is late is the GPU's work |
| 23 | iOS's pictures lose the GPU's compression (AFBC) by the way they are made, so each blur moves more memory than it has to | `666fa2a1` | `probes/afbc.c`, `diag-images.py` | The driver (r44p1) compresses a 780x1760 picture of every format tried, as input attachment, with a list of view formats or without; with the storage usage never. Its feedback loop extension is absent. Of the pictures of 128x128 or more made in one boot and one round of `heavyui.txt`, the storage usage is on 150 (16.6 of some 230 Mpx not memoryless, 7%), 103 more are linear (28 Mpx, one and two channels of 8 bits); the rest are made as the driver compresses them | **Dead end**: too few to explain row 21. The areas are of pictures made, not of how often each is drawn |
| 24 | The full-screen blur could use a lighter format than RGBA16Float in GPU mode | `666fa2a1` | Not tried | The blur is 4.8 of a frame's 15.4 ms (median) and works in RGBA16Float, 8 bytes a pixel, though the picture it goes into is BGRA8 | Open: what makes iOS choose the format, and whether the look stays the same |

### 6 in detail: how to lift the limit (2026-12-31, v0.15.1 = `666fa2a1`)

Upstream's Auto mode now runs iOS at 60 Hz here, which doubles the target (12.5 ms), so MediaTek's service limits the
threads far more than it did at 120 Hz: Accessibility opened after 795 to 1068 ms, against 553 to 576 on the older build
at 120 Hz and 545 to 555 with `--no-frame-hint`. The hint helps while things move, so it stays; only the limit left over
at a pause has to go. `probes/release.c` tried every call the API has, on 20 threads (floor/limit of 1024):

| Call at the pause | Floor/limit after it |
| --- | --- |
| Nothing; `setThreads` with the same threads; workload increase, spike or reset; target changed and back | 48/89, as before |
| One report of 1.5, 2, 3, 4 targets | 302/417, 409/491, 614/663, 819/819 for about 2 s |
| A new session in place of the old | 0/1024, but see below |
| `setThreads` to one idle thread, one short report, 5 ms or more, `setThreads` back ("parking") | **0/1024** at once |

- **Dead end: a new session at each pause.** The service dropped iDroid's 31-thread session after about 18 pauses
  (`renewloop.sh`), and nothing brought the hint back until iOS was restarted. 60 renewals in a program of its own did
  not show it (`renew_many.c`, `renew_pair.c`, `renew_threads.c`). The Settings tour `tour-s1` is invalid because of it.
- **Dead end: one report of four targets.** Pages opened as fast as with parking, but the floor cost power: 2994 and
  3539 mW against 2527 and 2712 while scrolling with pauses.
- **Parking needs the wait**, because the report is oneway: with none, 26 of 60 rounds left threads limited; with 5 ms,
  0 of 60, and both sessions still worked at the end (`park.c`). The host waits 20 ms, on a timer.

Parking on the phone, off and on in turns within one boot (`l15a` is the report of four targets, `p15` is parking):

| First frame after the tap, median | Off | Parking | Off (`l15a`) | Four targets |
| --- | --- | --- | --- | --- |
| General | 1215 ms (3) | 572 ms (4) | 1174 ms (4) | 525 ms (4) |
| Accessibility | 910 ms (3) | 533 ms (4) | 975 ms (4) | 504 ms (4) |
| Battery | 648 ms (3) | 557 ms (4) | 722 ms (4) | 532 ms (4) |

General: 1006 to 1296 ms off, 564 to 686 with parking. Accessibility: 827 to 1221 off, 521 to 730 with parking.
Scrolls, going back and the other scenes show no clear change. The last "off" arm of `p15` was cut: iDroid lost the focus.
Power (`power.sh`, on battery, arms 0 1 1 0 0 1 1 0): 2930 mW off and 2908 on while scrolling with pauses, 1290 and
1232 on a still page. Not measured: 120 Hz, other phones, long sessions.

**A fresh reviewer on parking (`cd7fa47a`, fork branch `frame-hint-idle-limit`):** no deadlock, lost timer or session left
parked. Corrected since: a frame while parked lost its boost; nothing checked that parking worked; "costs power" and "the
next tap comes in that time" had no data behind them. The raw output behind "26 of 60" and "about 18 pauses" was not kept.

**Dead end: a longer report for a frame that comes late** (`diag-late.py`, `c15-back`, with parking in both arms). Longest
standstill on the way back: Accessibility 341 to 291 ms, General 283 to 408, Battery 308 to 216. Mostly one or two frames
are late, and the report comes after them.

**A smaller fix than parking: the apps' threads leave the session** (`diag-out.py`, `d15-pages`, one boot, two samples each,
modes in the order 0 1 2 3 3 2 1 0). 0 is upstream, 1 parking, 2 iOS's session with the compositor's thread alone, 3 both:

| Median | 0 | 1 | 2 | 3 |
| --- | --- | --- | --- | --- |
| Accessibility opens after | 1028 ms | 547 ms (1 of 2) | 541 ms | 564 ms |
| General opens after | 1119 ms | 657 ms | 525 ms | 551 ms |
| Battery opens after | 910 ms | 599 ms | 522 ms | 506 ms |
| Busy time of the app's thread under a limit | 51 to 93% | 20 to 78% | 0 to 5% | 0 to 1% |
| Refreshes missed, three scrolls | 2.6, 4.8, 9.5% | 1.2, 4.8, 7.1% | 0, 2.4, 3.6% | 0, 3.6, 2.4% |

Parking only lifts what is left at a pause; the thread is also held down while frames come. Leaving the apps out does both,
needs no timer, and parking on top adds nothing that shows. Going back is mixed: 53, 20, 57% missed, against 32, 43, 30%.

- **What it gives up:** upstream put the apps' threads under the hint in #2618, measured on a Pixel 9 (first frame of a
  scroll after 121 ms, not 142), and #3871 counts their work for games. So they may leave only where the service is seen
  holding one down, and Home swipes and a heavy app have to be measured without them.

**The change that is proposed: no session of iOS's threads at all once the service holds one down** (`2eb2c3aa`, fork branch
`frame-hint-limited-apps`). A reviewer who had not seen the conclusions asked for that arm. `diag-apps.py`, `n15`, one boot,
four samples each, modes 0 2 3 3 2 0 0 2 3 3 2 0. 0 is upstream, 2 the compositor's thread alone, 3 no session of iOS's:

| Median (range) | 0 | 2 | 3 |
| --- | --- | --- | --- |
| Accessibility opens after | 960 ms (718 to 1019) | 523 ms | 582 ms (489 to 650) |
| General opens after | 1001 ms (525 to 1200) | 556 ms | 548 ms (543 to 570) |
| Battery opens after | 782 ms (700 to 833) | 564 ms | 501 ms (469 to 563) |
| App Library scrolls, refreshes missed | 22.4% | 16.5% | 8.0% |
| To the App Library, missed | 44.9% | 43.4% | 36.1% |
| Today View, missed | 28.3% | 20.0% | 14.7% |
| Going back, three pages, missed | 41.8, 28.3, 27.8% | 31.0, 35.1, 31.5% | 35.1, 36.9, 38.7% |

- **The same in `a15c`** (modes 0 and 2, four each): 775 to 1251 ms against 453 to 587, 1012 to 1170 against 547 to 564, 669
  to 1165 against 525 to 563. No overlap on any page.
- **Going back is no better:** the longest standstill is shorter, but as many refreshes are missed or more.
- **Limits on Home** (`a15-home`): SpringBoard's main thread was held down for 69% of its busy time in mode 0, 0% in mode 2;
  the compositor's thread for about 70% in both.
- **Power** (`power.sh`, scrolls with pauses, on battery, eight arms each over two boots, modes 0 and 2): medians 2.89 and
  2.88 W. Mode 3 only in Maps.
- **A heavy app, Maps, used by hand** (`play.sh`, `heavy2`, four arms of 9 s each): 27.6, 28.3 and 28.8 frames a second in
  modes 0, 2 and 3, single arms 19 to 41. No difference to see, and no loss.
- **No thread stays slow:** of 1918 threads none kept a limit outside a session.
- **The final build on the phone:** it closed the session by itself and Settings was never held down. Right after iOS had started
  pages still opened in 795 to 1225 ms, then in 855, 646 and 547, then 571 (`final-pages`, `final2-pages`, both cut short).
- **Two reviews** of the code: the second could not refute it. `mut.sh`: each part taken out makes a test fail.
- **Not measured:** 120 Hz, a game, other phones, a long session, power with no session of iOS's outside Maps.
- **Duplicates, 2026-12-31 23:55:** none. #6285 (opened 23:14, open) touches the same function for another reason, which app
  keeps the last place in a full session. The check was moved up a line, so both merge without a conflict; the two together
  were not tested. Issues it may help, all without proof: #4119, #3672, #2451, #4802.
- **The final build against upstream's** (`finalrun.sh`, `f16`, 2027-01-01, boots M P P M, six taps each): Accessibility 934 ms (673 to
  1366) against 611 (581 to 753), General 1135 (764 to 1566, one of six without a frame) against 585 (564 to 625), Battery 804 (602 to
  947) against 536 (511 to 563). Held down 81 to 94% against 0%. Longest pause going back 349, 333, 366 ms against 241, 241, 208.
  Scrolls the same. Power 2.96 W against 2.65, six uneven spells: no saving claimed. **Too warm by the rule above:** 41.4, 41.7, 41.8 and
  42.4 °C at the start of the four boots. Kept, because both builds had the same heat and Android reported no throttling; the PR says so.
- **`tour.py` leaves pauses over 250 ms out of "missed",** which flatters the build that pauses longer. Judge going back by the longest pause.
- **Proposed 2027-01-01 as #6297** (`2eb2c3aa`), Test and APK green on the fork, guest tests included. Its text: `pr-frame-hint.md`.
- **The automated review of #6297 passed it,** with one minor point, which is right: `held_down_since_` is one time for all threads, so two
  different threads, each held down at one read only, close the session too. No difference on this phone, whose service gives every
  thread of a session the same limit. The owner first left it to the maintainer, then asked for the fix: `737558c1` on fork branch
  `ci/frame-hint-limited-apps`, one low read per thread, dropped when the thread recovers or leaves. Replaying the limits recorded in
  `f16`, `n15` and `a15-home` (three threads), both versions act at the same moment: the limits are the same on all three in 92 to 99%
  of the samples. A fresh review found nothing. On the phone (`t17`, one boot, 39.5 °C at
  the start): it closed the session by itself, 287 and 317 checks pass, pages after 526, 578 and 573 ms (three taps each, 524 to 735).
  Test and APK green on the fork. **#6297 has `737558c1` since 2027-01-01, 00:55,** with the new text (`pr-frame-hint.md`).
- **Second automated review of #6297 (`737558c1`): passed again,** the first point resolved, one new minor one: a thread's id that is
  reused within two seconds by another thread of iOS's, also held down, takes over the old time. True, but it needs both at once, and a
  service that holds the new thread down too would close the session two seconds later anyway. Not changed. If it is asked for: forget
  the time where `add_guest()` sees a new name for an id, leave renamed ids out before the check, and test a changed name.
- **State on 2027-01-01:** all 8 checks that ran on #6297 pass, GitHub shows no conflict, the review label is `pass`. The owner agreed to
  leave the reused id as it is. Open: the maintainer's decision. Next: row 18, Maps at about 28 fps.
- **Runs cut by a banner:** `a15-pages`, `a15b-pages` (one opening of 1339 ms in mode 2, at a load of 30 and with Android
  reporting low memory). `heavy1` recorded a still screen. `tour.sh` now waits for a banner to go and carries on.

- **Invalid: `d15-mix`.** Its scenes went Home and then tapped where Settings' icons had been. See the rules below.

### 2 in detail: two separate faults, and a dead end

The driver reports `shaderTileImageCoherentReadAccelerated` = 1, so iDroid uses these reads here. Every order of BGRA8,
R8, R32F and RGBA16F was run (24), reading each back (`probes/tile_image_salt.c`):

| Trigger | Same shader for every format | Shader made different for each format |
| --- | --- | --- |
| Neither | 0 of 24 wrong | 0 of 24 wrong |
| A shared `VkPipelineCache` | 24 of 24 wrong | 0 of 24 wrong |
| Images freed between formats, no cache | 24 of 24 wrong | **24 of 24 wrong** |
| Pipelines freed, no cache | 0 of 24 wrong | 0 of 24 wrong |

- **Dead end:** a shader that differs per format avoids the cache's fault alone. iDroid frees images all the time, so
  the reads cannot be kept on this driver that way.
- **The fallback is right:** the same reads as input attachments of a render pass, ordered by
  `VK_EXT_rasterization_order_attachment_access` (which this driver has), gave 0 wrong of 24 in all 8 cases
  (`probes/input_attachment.c`). What it costs in GPU time is not measured yet.

## iOS on the phone, 2026-12-29

Firmware iOS 27.2.1, iDroid `4849c2e9`. Arms: the re-signed official build (first boot, new Data volume);
**A1**, fix 1 alone; **A12**, fixes 1 and 2. A1 and A12 are the official APK with only the GPU host's three
files replaced. Pictures: 1 at rest and 9 while Settings' main list scrolls, 1 after (`look.sh`, `dots.py`).

| | Official | A1 | A12 |
| --- | --- | --- | --- |
| Compute creates ended by signal 11 | 527 in the first 12 min | 0 | 0 |
| Pictures with black blocks at the cards' corners | 8 of 9 moving (the other showed another screen), 0 of 1 at rest | 6 of 11 | 0 of 11, twice |
| Bluetooth, Battery, Camera, SOS symbols in Settings | blank | not looked at | drawn, after the icon cache was redrawn |
| Weather widget's text, second dock icon | garbled, Safari's icon for Messages | not looked at | right, once redrawn |

- **iOS keeps what a broken GPU drew.** 216 of 259 saved icons dated from the first boot, so the blank ones
  stayed blank on A12 until `com.apple.IconsCache` was moved away. iDroid's "Rebuild app icons" does the same
  but draws on the CPU; here the GPU drew them. Users of an affected phone need that step after an update.
- **Invalid runs, not counted:** A12-1, A12-2 and A12-3 showed other screens than Settings' main list.
- **Open: Screen Time's icon** was still blank on A12 after the redraw, though the first boot had drawn it.
- **Open: pauses.** On A12, warm, opening Accessibility from Settings and going back (`nav.sh`): 27 to 45 fps in
  the transition, longest gap 58 to 424 ms, on the sixth repeat too, so not only first-use compiles. One run,
  no noise floor, no comparison with the official build yet.
- **Open: services killed.** the first 9 minutes of the first boot logged 387 kills, 338 of them at memory level 20.

### 6 in detail: the limit that outlives the animation

`probes/hint_cap.c`, run as the app: 1.5 s of 120 Hz frames of 2 ms against a 6.25 ms target, then one action.

| Action when frames stop | uclamp.max of the thread afterwards |
| --- | --- |
| None | 89, until the HAL drops it 1.2 to 2.0 s later |
| One report of the target | 294 |
| One report of twice the target (what iDroid sends for the first frame after a pause) | 491 |
| `notifyWorkloadReset`, `notifyWorkloadIncrease` (API 36) | 89: no effect |
| Close the session, or replace it with a new one | 1024 within 6 ms (8 of 8, `probes/renew.c`) |

Making a session takes 6 to 9 ms, closing one 0.4 ms, `sched_getattr` 3 us (allowed to apps in Android 13, 14, 16
and main; 15 not looked at). A kernel without CONFIG_UCLAMP_TASK answers a limit of 0, which must not be read as one.

**What the lag is not:** ikernel's own code is 2% of Settings' main thread (`simpleperf`, 16390 samples); the rest is
iOS's. Swapping makes single pauses worse, but the pauses also come with next to none of it.

### 8 in detail: the swap queue

iOS makes a frame every 10 ms or so in a transition; this phone's GPU host needs 10 to 40 ms for each. Up to 24 swaps
queued, all shown, the last 200 to 300 ms late: smooth for a moment, then lagging. Median ms behind iOS (fps):

| | no limit | 1 | 2 |
| --- | --- | --- | --- |
| open a page of Settings | 75 (45.6) | 9 (51.3) | 19 (48.9) |
| leave it | 103 (50.5) | 11 (63.5) | 18 (57.0) |
| open Settings | 104 (37.7) | 32 (47.2) | 42 (43.5) |
| close it | 43 (46.1) | 24 (50.4) | 42 (47.7) |

- **Why 2:** 1 and 2 cannot be told apart in fps here, and 1 would hold back a phone that needs more than a refresh
  a picture but has two under way. Ask upstream to measure 1 on such a phone.
- **60 Hz** (`--refresh 60`, one boot, limits 0 and 1): 50 fps back, 39 to 40 open, 10 to 27 ms behind. No better than
  120 Hz with a limit. #5412 proposes 60 Hz as the default and has no measurements yet.
- **Reviewed** by a fresh reviewer: no deadlock found. Its points on wording, the contract document and test margins are in.

**#5750, 2026-12-29:** all of upstream's checks pass, Docker included. The automated review passed all three stages. Its points,
none acted on yet:

- **Minor, and right:** a replaced eventless swap keeps its number, so `g_swap_done + kSwapsPending >= seq` counts it as waiting.
  Two eventless swaps and then an evented one behind a slow picture hold `SwapEnd` a picture longer than needed. A fix has to count
  what is really queued, with a test of that mix, and a new measurement.
- `docs/contracts/gpu.md` should say that the limit is for swaps with events, once the host has shown a first picture.
- The new test should check which surfaces were shown, and that the third call returns after the first picture and not after the second
  it waits at most.

### 9 in detail: the GPU library's idle memory

What started it: in `RH-3`, on the Home Screen, the phone swapped 4.7 GB out and 3.6 GB in with 970,000 major faults, and
iOS showed next to no frames for about a minute, while services and Android apps were being killed. The library's pool had
grown from 576 to 1856 MB over that afternoon's runs, and 19 idle frees had been passed over.

`memarm.sh`, fixes 1, 6 and 8 in both, one boot each: three Home Screen runs of about 90 s, then 30 s of rest.

| | without | with #5634 |
| --- | --- | --- |
| GPU host's memory during the runs | 1190 to 1529 MB | 778 to 1266 MB |
| at rest, 30 s | 1331 MB, none given back | 814 MB |
| Memory available at rest | 1616 MB | 1980 MB |
| Swapped in, each run | 1181, 867, 864 MB | 587, 74, 86 MB |
| Major faults, each run | 316,000, 229,000, 231,000 | 157,000, 20,000, 24,000 |
| Private memory made again after a free | 0 or 1 | 20 |

- Frame rates on the Home Screen did not tell the two apart. Settings had 42.6 fps with it (one run) against 47.8 and
  49.9 without: to be repeated before saying that it costs nothing.
- **Limits:** one boot each, in this order, and the first arm had been in use for longer. Repeat in the other order.
- #5715 (the maintainer's) tightens the same pool, but only up to 6.5 GiB of RAM: this phone has 7.3 and is left out.

Second round, other way round (with it first): at rest 810 MB with it, 1329 without; available 2057 and 1526 MB; swapped
in per run 842, 82, 188 MB with it, 454, 854, 417 without. Settings' frame rate is the same in both (back 60.9 and 70.1
against 58.9 and 68.4; open 51.1 and 52.3 against 51.5 and 55.9), so the single 42.6 of the first round was a bad run.

### 12 in detail: the pause before a page opens

About 0.55 s from the tap to the first move when a page of Settings opens; going back, 0.11 s to the first move and
0.23 s without one before the slide. The queue limit does not change either. What the time goes to (`ustime.py`,
`pausehz.py`, `blocks.py`):

- Settings' main thread, 85% of it in iOS's own code and not in ikernel. After the first 100 ms it runs at 100% of an A78
  at its full 2500 MHz, so **there is no clock left to gain**. In those first 100 ms the big cores are at 0.5 to 1.0 GHz.
- **A boost at the touch is parked.** It could win 50 ms at most, MediaTek's HAL ignored `notifyWorkloadIncrease` in the
  probe, and upstream closed five of these for lack of evidence (#4751, #3510, #289, #3625, #3245).
- 56% of that thread's time is in ikernel's copies of shared-cache code (`memfd:ikernel-tsd`, #3605). The code is spread
  thinly: over 1,774 pages of 4 KB, where an A78's second-level TLB has 1,024 entries, yet 12 blocks of 2 MB hold 84%.
  Hypothesis: 2 MB pages for those blocks save the TLB misses. A probe (`probes/codehuge.c`) and a prototype that is not
  for upstream (`--huge-code N`) are to decide it.

### 13 in detail: drawing on a still screen

Seen by chance in `N5b-s2`: two spells of 8 s with 80 to 120 frames a second and 60 to 70% of the GPU's time, while the
pictures before and after are the same still page of Settings. In runs with a steady light iOS draws at most about one frame a
second at rest; every run whose light changed, and both at 0 lux, had spells. Written down before the test:

- **Expected if light is the cause:** on a still page, sending another light (`light.sh`) starts a spell within a second
  or two; the same light sent on does not. The panel link then shows which fade it is: the colour matrix, the brightness, or neither.
- **Wrong if** spells start with a steady light, or a clear change of light starts none.
- **At 0 lux** the app sends a light with no colour (XYZ 0, 0, 0). If that is behind 11, the matrix moves away from
  daylight's while 0 is sent, and comes back afterwards.

**Result** (`light-1`, `light-2`):

| Light sent to iOS on a still page | Drawing | What reaches the display |
| --- | --- | --- |
| None, or a steady 20 lux | 1 frame a second | nothing |
| 20 to 60 lux | about 100 a second for 5.5 s | matrix unchanged; the brightness changes at the end |
| 60 to 20 lux | about 100 a second for 7 s and more | the same |
| 0.05 lux in daylight's colour | a long spell | matrix unchanged |
| 0 lux (XYZ 0, 0, 0) | a long spell | matrix turns warm: blue 1.004 to 0.900 in 14 s, and back afterwards |

So the spells are iOS's auto-brightness fade, which iDroid does not put on the screen by default, and 0 lux is the orange
of 11. Two separate ideas, neither written: never send a light without colour; and send no further lights where nothing iOS
does with them can reach the screen. To check first: the same test with iOS's Auto-Brightness off.

### New base, 2026-12-29 15:00

All three branches moved to `e0f0716f` without a change to their code. #5715 and #5732, the two merges since, are for PanVK
and phones up to 6.5 GiB. On the PC, as upstream's CI does it: ikernel and the GPU library build, 134 host tests build,
the patch series applies and saves back the same, the hygiene check passes. 187 Python host tests: 1 failure, ThreadSanitizer refusing WSL's
address layout (`unexpected memory mapping`); it passes under `setarch -R`.

**On the phone:** 134 of 134 host tests pass. The queue limit again (8), same app, only `ikernel` differing, 12 pages each
way a run, one boot without and two with it:

| | without (`Q0a-1`, `Q0a-2`) | with (`N6-s1`, `N6b-1`, `N6b-2`) |
| --- | --- | --- |
| back, ms behind iOS (p90) | 89 (148), 114 (185) | 18 (40), 20 (41), 16 (41) |
| open, ms behind iOS (p90) | 99 (181), 95 (196) | 15 (41), 18 (42), 15 (43) |
| back, fps | 55.8, 54.4 | 58.2, 63.6, 58.6 |
| open, fps | 47.7, 42.9 | 49.9, 49.9, 52.9 |

**The compute fix (1) again**, `suite7.sh`, `m2vrun7.sh`, `m2vdevrun7.sh`, each with and without it:

- 0 refused creates in all five runs (three boots). `every_device_makes_an_evicted_variant_again`, which makes kernels on the real GPU: the
  driver faults 5 of 5 without it, 5 of 5 pass with it.
- metal2vulkan-runtime's 497 tests without a device: all pass, both ways. They need the source tree beside them.
- Its device tests (`--cfg m2v_gpu`), the 253 about kernels: 205 cannot run on the phone, for want of `llvm-as` or the validation
  layers, so they say nothing. Of the other 48, 47 pass without the fix and 48 with it.
- reims-vgpu's 3,786 tests: 41 failed. Run again one at a time, 40 fail both ways and one passes both ways. The ones looked at
  want a compiler, the sources or rights the shell user lacks.

**In the fork's CI** (branches `ci/...`, same commits): upstream's Test workflow passes for both, guest tests included. The APK
workflow stops in any fork without version tags; with a test-only commit that fetches upstream's, it passes for both.
Never push `v*` tags to the fork for this: they start its release job.

### 6, continued

Reviewed too: a renewal that does not help is now the last one, and a launch boost's session is left alone. **Still open:**
whether it earns its place. Runs differ too much (held down 47% and 6% before; 0, 0, 2, 5, 0, 12, 0% after), and no
gain in fps is shown. Not to be proposed on these numbers.

### 14 in detail: the black bar over a scrolled list

Reported by the user at 18:40 on 2026-12-29. Settings' main list, scrolled; one boot a build, 5 scrolled pictures each, 1 unscrolled.
Rows 0 to 229 are darkened to 3%, rows 230 to 279 to 48%, both flat. iOS means a light tint there: 253 instead of 243.

| Build | Scrolled pictures with the bar |
| --- | --- |
| `N8-count` (`e0f0716f` native parts, our three fixes) | 5 of 5, twice |
| `NF8-nocompute` (the same without fix 1) | 5 of 5; 228 compute creates faulted, 0 with the fix |
| `N4-fixes` (`cbbd0319`) | 5 of 5 |
| `G2-oldbundle` (`N8` with the Metal bundle of `4849c2e9`) | 5 of 5 |
| `G1-oldgpu` (`N8` with bundle, host and library of `4849c2e9`) | **0 of 5** |

- So it is in the host's library, and came between `4849c2e9` and `cbbd0319`: #5223, #5674 or #5689. Only #5674 moved the library, by 1,809
  commits of metal2vulkan. No older run of ours scrolled a list on it, which is why it was not seen before.
- Not the user's settings: no accessibility preference is set, and the file is older than the last clean pictures.
- `--trace-draws`: only a scrolled frame has a pass into an RGBA16Float target of 586x152 (`variable_blur_frag_lph`, then two
  untextured `fixed_frag_lph_cph`), laid over the top 303 rows afterwards. The factors above are what two tints leave when their
  alpha is right and their colour is black. That is a reading of the numbers, not yet shown.
- Next: hide `VK_EXT_rasterization_order_attachment_access`, then the feedback loop (`barq.sh`); trace the clean build; compare the shaders of both.
- The phone reached 42 C after seven boots in 40 minutes, and the runs were stopped.

### Where to go on (end of 2026-12-29)

- Both pull requests are open and mergeable: `swap-queue-limit` at `6cf329d1` (one commit; the fork's Test workflow passes) and `gpu-compute-stage-feedback`
  at `c5cf6d2f`. Upstream's own checks were still running on both at the end of the day. The review of the final `6cf329d1` had not come yet.
- First on the phone: `next.sh probe views pools two one` (the bar), then `next.sh tests lag back` (the queue limit, and the clean build put back). Ask first.
- A zero-lux draft is on the fork's branch `als-dark-colour`, not tried on the phone.

### 14, solved (2026-12-31)

Upstream's #5842: the pictures of the layout GENERAL that a blend reads sit in the tail of descriptor set 1, which the map of used slots did not cover. A driver
without `nullDescriptor` (this one) then read slot 0, so black. Reported on this same chip in #5808, and confirmed there on 0.14.1 with Arm's driver. Our leading
idea below (a freed view's handle) was **wrong** for the bar. The driver's fault with freed images is real in `kept_alpha`, but nothing in iOS is known to meet it.

### 14, continued: what the evening of 2026-12-29 ruled out

| Run (`barq.sh`, `barfull.sh`) | Scrolled pictures with the bar |
| --- | --- |
| `G3-nobar`: `N8` with the GPU files of `4849c2e9` and our two GPU fixes, traced | 0 of 7 |
| `N8`, `VK_EXT_rasterization_order_attachment_access` hidden | 5 of 5, **not proven hidden**: the log has no device line |
| `N8`, the feedback loop hidden | 5 of 5, the same; the feedback loop is off on this driver anyway |
| `N9-newgpu`: `N8` with the GPU library of upstream `7a0ccd32` and our compute fix | 5 of 5 |

- The steps drawn are the same in the clean and the broken build, so the new library carries one of them out differently.
- Refuted with `probes/kept_alpha` and `probes/plane_tint`: a blend that keeps the alpha made without alpha in the write mask, and
  this driver's half-float arithmetic (0 of 24 wrong).
- Refuted with `dualsrc.sh`: #5791 (Arm's compiler and a second blend source beside several targets). None of the 854 shaders saved
  here has a second source.
- Next, prepared as `next.sh`: `T10-tint` (`tint-host.py`, `mask-lib.py`; local, never to be proposed) logs the tints' vertex data and blend, then leaves out
  one kind of draw a boot. The kind without which the bar is gone is the one drawn wrong.

**A fault of the driver found on the way (r44p1):** once an image is freed and one of another format is made, dynamic rendering treats the new
one as the old format. `kept_alpha`: each format alone 0 of 12 wrong, all formats with nothing freed 0 of 48, with frees 36 of 48. Open:
which object it hangs on, whether render pass objects have it, whether the probe is valid under the validation layers, and whether iDroid's library meets it.

**Leading idea, not shown yet:** the two are one. The library notes that Arm's driver keeps something in the command pool for every distinct
dynamic rendering, and that r54p3 tells image views apart by a number no later view gets (`record.rs`, `RENDERINGS_MAX`). If r44p1 goes by the view's handle,
a new view at a freed one's handle is drawn as the old one's format, until the pool's memory is released, which the library does every 64 renderings.
The bar's 586x152 target is made only while a list is scrolled. `next.sh` tests it:

| Part | What it shows |
| --- | --- |
| `probe` | `kept_alpha` with one kind of object kept at a time, the pool reset or released, and render pass objects in place of dynamic rendering |
| `views` | the bar with no view ever destroyed (`diag-shim.py`): gone if the idea is right |
| `pools` | the bar with a pool's memory released at every reset: gone too if the pool is where it is kept |
| `two`, `one`, `blur` | the bar with one kind of draw left out, should the idea be wrong |

Every arm also logs how many views came at a handle an earlier view of another format had.

### The review point of the queue limit (8)

A queued eventless swap that a newer one replaces was still counted as waiting. Fixed, with a gated test that fails without it (737 ok, 1 failed)
and passes with it (738, three times). On the phone, one boot each, two runs, ms behind iOS: back 19 and 17 before, 21 and 19 after; open 16 and
18 before, 18 and 18 after. The fork's Test workflow passes on `849be99e`. 

The next review found a second point, ours: a replaced swap gave its number back, so on a hidden display two callers could wait for numbers of which only one came,
and the other waited out its two seconds. Numbers only go up again, and what waits is counted in the queue itself (`0e43a969`). The new hidden-display
check passes 3 of 3 under qemu and fails with the kernel file of `849be99e` (29 checks unrelated to swaps fail under qemu either way). The 134 host tests
passed on the phone on `849be99e`; to be repeated, with the timings, on the final `6cf329d1` (`next.sh tests lag`).

The compute fix was rebased twice over upstream's additions to the same list (now `c5cf6d2f`, 116 patches, round trip clean, `resync.sh`).
Upstream's phone display is now Auto by default: 2x and 60 Hz on a phone of this class. Everything above was measured at 120 Hz, so measure again with it.

### 13, continued: light during use

One run each in one boot (`lightuse.sh`), cut short: with the light changing every 2.5 s, back 18 ms and open 17 ms behind, as with a steady light (18, 17), but
backboardd took 298 ms of the GPU a second instead of 187. For 0 lux a floor of 0.01 is drafted (`als-dark-colour`, local), not yet tried on the phone.

### Rules for touching the phone

It is somebody's phone. On 2026-12-29 at 11:51:36 a message banner slid over iDroid's Back button, a scripted
`input tap` opened it, and eight more taps landed in that app. Nothing was sent. Since then:

- `probes/UidTap.java` gives the touches: Android's dispatcher refuses them unless a window of iDroid's is on top
  (checked with another app's user id: refused). Never `input tap`.
- `lag.sh` ends as INVALID when a touch is refused or iDroid is not in front; `arm.sh` does not take the screen back.
- `arm.sh` goes on only once Settings runs. Before that, runs that typed into Spotlight or opened Wallet passed as data.

`probes/iostap.c` sends touches to iOS alone, through ikernel's panel link. One connection a tap lost 3 taps of 4: the
sender has to stay connected and say when each touch happened ('IDTM'), as the app does. Then 6 of 6, at the same
frame rate as Android's touches (33 and 35 fps).

**Invalid:** the first series of 2026-12-29 (11:40 to 11:53), for the reasons above, and `check-1` (85 fps), whose
screen was already moving when it was tapped.

On 2026-12-31 a tour with a swipe to Home between its taps (`d15-mix`) opened Weather twice, which asked for the location
and showed a map. Nothing was answered; iOS was restarted and the pictures deleted. `UidTap` cannot help there, as iDroid
was in front all along. Since then `tour.sh` and `tour2.sh` refuse a scene file that has both a tap and a way Home, and
start each mode only where `onlist.sh` finds the top of Settings' main list on the screen.

The same evening a video app's banner covered the Back button in `a15-pages`: Android refused the touch and the tour ended
as INVALID, as meant.

### 19 to 21 in detail: iOS's own screens (2027-01-01, v0.15.1 with the hint change)

Phone at 34 to 38 °C. "Missed" is the share of refreshes without a new picture while something moves.

- **Settings' main list scrolls at 56 to 58 pictures a second once warm.** The first run after a start is worse: 9.9% missed, 454 ms to the first picture.
- **Home's pages do too, once warm** (`rhythm.py`): 20 to 24 pictures in a row without a gap. An earlier version of this section said they miss 27%. That was a
  mistake of `motion.py`: after the page has come to rest iOS goes on at a steady 30 a second, and it took those for lost pictures. Its shares for the page changes of
  Settings (row 17) may hold the same mistake and are to be looked at again with `rhythm.py`.
- **The App Library's scroll loses 4 to 11 of some 45 pictures**, with iOS handing one over at every refresh. They are lost after iOS, by late GPU work (row 22).
- **Control Center's opening is uneven on both sides**: iOS's own frames come late for the first 15 to 20, and more are lost after that.
- **The first visit to a screen is the worst**: up to 1.3 s pass without a new picture.
- **A pause that is iOS's own work:** the fling back to the top of the App Library pulls its search open; 222 to 244 ms of the 266 to 333 ms pause are SpringBoard's
  main thread at work, and the keyboard's processes start beside it. Control Center's first picture after 724 ms: 442 ms of work and 188 ms asleep in the
  kernel, which fits pages read back from swap but is not shown to be that.
- **Memory is tight meanwhile:** `kswapd0` ran for most of several slow steps. Half of the swap is in use.
- **Host's step from posted to drawn:** 4 to 11 ms median, 15 to 59 ms in the slow ones. Its threads run for a part of that only.
- **Method:** a run that was cut short left Control Center open, and the next began there. `tour2.sh` now checks for Home's first page before each part
  (`athome.sh`) and ends a run that is elsewhere. Those checks have stopped one warm-up so far.

**21 in detail: one App Library frame on the GPU.** The steps of a typical large command buffer, in order (ms; it is traced, so a little slower than usual):

| Step | Size | ms |
| --- | --- | --- |
| clear and draw the wallpaper | 780x1760 BGRA8 | 0.9 |
| copy it for the blur | 800x1792 RGBA16Float | 0.9 to 1.1 |
| reduce it by 4 | 200x444 RGBA16Float | 1.5 to 2.7 |
| blur, small | 202x446 RGBA16Float | 0.3 |
| blur and enlarge | 800x1792 RGBA16Float | 1.1 to 1.5 |
| draw it back | 780x1760 BGRA8 | 1.1 |
| the glass panels' own small blurs | four passes | 1.3 |
| glass, icons and labels | 780x1760 BGRA8, and a memoryless RGBA16Float | 3.2 to 3.6 |

The small 200x444 step is dear because it reads the whole 832x1792 picture. Nothing here is iDroid's own doing: the blurs run as render passes since #2559, and the
glass passes are trimmed since #2496. #3262 keeps QuartzCore's layers and images out of 16-bit formats, for CPU rendering only; its description does not speak of blurs.
#3858 (closed: the gain was not shown) had a switch for Reduce Transparency among others, which iOS's own Settings offer as well.

**Prior work on waking the GPU at a touch**, all upstream and closed for want of measurements, not on principle: #289 (brief low-priority GPU work at touch-down),
#4751 (a boost at touch-down), #3510 (the same with reported work durations). Row 20 gives no reason to take it up again here.

## Search for duplicates, 2026-12-29 16:35

Before the two PRs: every upstream issue and PR (4,991: 243 PRs open, 1,913 merged, 761 closed unmerged), all their comments and
reviews (21,661 texts), 700 discussions, the 30 branches, and the diffs of 304 of the 305 open and unmerged PRs in the same files
(#4123's is too large for GitHub to show). `dupes-text.py`, `dupes-code.py`.

- **1:** nobody names the feedback's stage count, upstream or in metal2vulkan. #4340 (a Mali-G615 tablet) is one more report of the crash.
- **8:** nobody limits the queue. Nearest: #1554 (a fork's release, closed by its author) dropped late frames once queued; #5439
  waits only while the display is hidden; #5636 (open) limits Metal command buffers, another queue.

## Prior work, to credit

- 1 and 2: `zyqu666/iDroid-vienna` found both on this driver. The reproducer of 2 is from steelbrain/metal2vulkan
  issue #105 (GPL-3.0-or-later), unchanged; #150 there disables these reads on every Arm driver.
- 3, 4, 5: `Fiki-io/iDroid-MT6878` (GPL-3.0), the same chip.
- Reports of 1's crash: #5124 (MT6878), #5084, #4616 and #4630 (MT6897).
