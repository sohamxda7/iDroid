## What and why

Arm's Mali driver v1.r44p1 crashes inside `vkCreateComputePipelines` when the chained `VkPipelineCreationFeedbackCreateInfo` has a stage count of 0. The runtime has passed exactly that for every kernel since it began to read its creations' feedback. The guard around the driver turns the crash into a refused pipeline, so on this driver no Metal compute kernel runs.

The two compute creates that chain feedback now go through one helper, which gives the feedback a place for its one stage. Vulkan allows a count of 0 or of the number of stages (VUID 06566), so this is valid on every driver, and none is named. What the runtime reads from the feedback is the same as before.

Logs attached to #5124 (MT6878), #5084 and #4616 (both MT6897) have the same crash, #4630 (MT6897) reports `compute_average_luma` failing there, and a comment in #4340 (a Mali-G615 tablet) names the same crash. I have none of those devices, so I cannot say this is all they need. `zyqu666/iDroid-vienna` found the fault on this driver first; the code here is written independently.

## Testing

Infinix X6870 (MediaTek MT6878, Mali-G615 MC2, driver `v1.r44p1-01eac0`), Android 16, iOS 27.2.1.

| | before | after |
| --- | --- | --- |
| a small program that makes and runs one compute pipeline, 10 tries, with and without a pipeline cache | 10 crashes | 10 right results |
| metal2vulkan's `every_device_makes_an_evicted_variant_again` on the phone, 5 tries | 5 driver crashes | 5 passes |
| iOS: compute pipelines the driver crashed on | 527 in the first 12 minutes (`4849c2e9`) | 0 in two boots (`e0f0716f`) |

- With no feedback chained at all, the small program also works 10 of 10, so the stage count is the cause.
- metal2vulkan-runtime's 497 tests that need no device pass on the phone, before and after.
- reims-vgpu's own tests on the phone: 40 of 3,786 fail there, and the same 40 fail without this change.
- The Test and GPU patches workflows pass in my fork, and so does the APK build (with this repository's version tags fetched, which a fork lacks).

Icons iOS drew and saved while its kernels were refused stay as they are until "Rebuild app icons".

Not tested: other versions of the driver, other GPUs, and most of metal2vulkan's device tests, which need `llvm-as` and the validation layers. I claim no change in frame rate: kernels that now run also give the GPU more to do.

## AI assistance

Claude Code, Claude Opus 5.6

🤖 Generated with [Claude Code](https://claude.com/claude-code)
