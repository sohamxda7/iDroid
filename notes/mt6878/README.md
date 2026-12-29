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

## Hypotheses

| # | Hypothesis | Base | Test | Result | Verdict |
| --- | --- | --- | --- | --- | --- |
| 1 | r44p1 faults in `vkCreateComputePipelines` when the chained creation feedback has no stage entry | `4849c2e9` | `probes/compute_feedback.c`, 5 rounds, with and without a cache | count 0: SIGSEGV 10/10. No struct: right 10/10. Count 1: right 10/10. In iOS: 527 refused creates before, 0 after | **Fixed** (still needed on `cbbd0319`, moved there), branch `gpu-compute-stage-feedback` |
| 2 | r44p1 returns wrong pixels for `VK_EXT_shader_tile_image` colour reads, as r49p1 does | `4849c2e9` | `probes/mali_tile_image_repro.c`, one run of 3 cases | Kept objects, no cache: right. Shared cache: wrong. Freed objects, no cache: wrong. In iOS: black blocks before, none after | **Retired**: metal2vulkan #150, in upstream since `356c5014` (#5674), turns the reads off on every Arm driver. Before that: fixed, branch `gpu-mali-r44p1-tile-image`; the GPU cost is still to measure |
| 3 | PAuth traps in Safari's JIT memory cost over 2% of a core | `4849c2e9` | `probes/trapcost.c` gives the floor of one trap | A55: 3.8 us. A78: 1.0 us | Open: needs trap counts from Safari |
| 4 | First use of a compute shader stalls frames | | After 1 | | Open |
| 5 | Severe memory pressure kills several services in one pass and fps drops with it | | Baseline, jetsam lines | | Open |
| 6 | ADPF reports get the frame threads' clock capped | `4849c2e9` | `probes/hint_cap.c`, `probes/clamp.c` during page changes, hints on and off | MediaTek's HAL holds a thread that met its target at uclamp.max 89 of 1024 and leaves it there 1.2 to 2.0 s after the last report. In Settings the busy main thread ran at 0.9 to 1.4 GHz; with `--no-frame-hint` at 2.5 GHz | **Confirmed**; fix on `adpf-idle-limit`, comparison running |
| 7 | `libcorecrypto` traps cost a noticeable share of CPU | | Trap counts | | Open; ask the maintainer first |
| 8 | `SwapEnd` never waits, so stale frames queue up where a picture takes longer than a refresh | `cbbd0319` | `lagq.sh`, `homeq.sh`: limits 0, 1, 2 in turns within a boot; `abq.py`, `pair.py` | Two: 38 ms less behind iOS (95%: 29 to 48), fps +4.0 (-0.3 to 8.4). One: 46 ms, +7.6 (2.4 to 12.8) | **Fixed** with 2: fork branch `swap-queue-limit`, not upstream yet |
| 9 | The GPU library keeps its idle memory pool, and an 8 GB phone swaps for it | `cbbd0319` | `memarm.sh`: the same steps without and with upstream's open #5634 | 1331 MB held at rest without it, 814 with it; swapped in 864 MB a run, 86 with it | Theirs to land: report numbers, no patch of ours |
| 10 | Page tables (559 MB on the phone, 427 of them iDroid's 137 processes) can be cut | `cbbd0319` | `smaps`, `VmPTE` | Median 3.0 MB a process: iOS's shared cache is about 5 GB, touched all over | **Dead end** |
| 11 | True Tone turns the screen orange on a phone without a colour sensor | `cbbd0319` | `tint.sh`: a white spot beside the light sensor | 4 to 5 lux: white in 40 of 40 samples. Orange seen in runs without a reading beside them; the sensor often says 0, and then the light sent to iOS has no colour | Open: not yet seen at 0 lux |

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

**Next, in this order:** repeat 9 in the other order; what iOS does in the 0.5 s before a page opens and the 0.2 s before
it goes back; glass that shows what is behind it without blur (Settings' Search bar); 11 at 0 lux; the full test suites.

### 6, continued

Reviewed too: a renewal that does not help is now the last one, and a launch boost's session is left alone. **Still open:**
whether it earns its place. Runs differ too much (held down 47% and 6% before; 0, 0, 2, 5, 0, 12, 0% after), and no
gain in fps is shown. Not to be proposed on these numbers.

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

## Prior work, to credit

- 1 and 2: `zyqu666/iDroid-vienna` found both on this driver. The reproducer of 2 is from steelbrain/metal2vulkan
  issue #105 (GPL-3.0-or-later), unchanged; #150 there disables these reads on every Arm driver.
- 3, 4, 5: `Fiki-io/iDroid-MT6878` (GPL-3.0), the same chip.
- Reports of 1's crash: #5124 (MT6878), #5084, #4616 and #4630 (MT6897).
