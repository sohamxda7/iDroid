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
