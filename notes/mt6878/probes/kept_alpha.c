// SPDX-License-Identifier: GPL-3.0-or-later
// A premultiplied tint over a cleared target, its blend keeping the target's alpha (alpha factors ZERO and ONE): the same
// draw with alpha in the write mask and without it. Vulkan's result is one and the same. Prints each result beside the right one.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan.h>
static const uint32_t vs[] =
#include "kept_alpha.vert.h"
;
static const uint32_t fs0[] =
#include "kept_alpha0.frag.h"
;
static const uint32_t fs1[] =
#include "kept_alpha1.frag.h"
;
static const uint32_t fs2[] =
#include "kept_alpha2.frag.h"
;
#define CHK(e) do { VkResult r_ = (e); if (r_) { fprintf(stderr, "FAIL %d: %s = %d\n", __LINE__, #e, r_); exit(1); } } while (0)
static uint32_t memory(const VkPhysicalDeviceMemoryProperties* p, uint32_t bits, VkMemoryPropertyFlags want) {
    for (uint32_t i = 0; i < p->memoryTypeCount; i++) if ((bits >> i & 1) && (p->memoryTypes[i].propertyFlags & want) == want) return i;
    exit(1);
}
// kept_alpha [first format, last format, letters]: the formats drawn one after another in this process. What is not freed in between: v view, i image,
// m memory, p pipeline, b buffer (keep: all of them). r: the command pool is reset after each draw, R: and releases its memory. o: render pass objects, not dynamic
// rendering. Also prints how many views had a handle an earlier view of another format had.
int main(int argc, char** argv) {
    const int first = argc > 1 ? atoi(argv[1]) : 0, last = argc > 2 ? atoi(argv[2]) : 3, keep = argc > 3 && !strcmp(argv[3], "keep");
    const char* how = argc > 3 && !keep ? argv[3] : ""; const int objects = !!strchr(how, 'o');
    struct { VkImageView v; int f; } old[64]; int olds = 0, again = 0;
    VkApplicationInfo app = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_3};
    VkInstanceCreateInfo ici = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app};
    VkInstance inst; CHK(vkCreateInstance(&ici, NULL, &inst)); uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd);
    VkPhysicalDeviceProperties prop; vkGetPhysicalDeviceProperties(pd, &prop); printf("%s, driver 0x%x\n", prop.deviceName, prop.driverVersion);
    VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp);
    float pri = 1; VkDeviceQueueCreateInfo qci = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueCount = 1, .pQueuePriorities = &pri};
    VkPhysicalDeviceVulkan13Features v13 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, .dynamicRendering = 1, .synchronization2 = 1};
    VkPhysicalDeviceVulkan12Features v12 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, .pNext = &v13, .shaderFloat16 = 1};
    VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .pNext = &v12, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qci};
    VkDevice d; CHK(vkCreateDevice(pd, &dci, NULL, &d)); VkQueue q; vkGetDeviceQueue(d, 0, 0, &q);
    VkCommandPoolCreateInfo cpi = {.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool pool; CHK(vkCreateCommandPool(d, &cpi, NULL, &pool));
    VkPushConstantRange pcr = {VK_SHADER_STAGE_VERTEX_BIT, 0, 16};
    VkPipelineLayoutCreateInfo pli = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr};
    VkPipelineLayout layout; CHK(vkCreatePipelineLayout(d, &pli, NULL, &layout));
    const struct { const uint32_t* w; size_t size; const char* name; } form[3] = {{fs0, sizeof fs0, "varying"}, {fs1, sizeof fs1, "half"}, {fs2, sizeof fs2, "constant"}};
    const struct { VkFormat f; const char* name; } fmt[4] = {{VK_FORMAT_B8G8R8A8_UNORM, "BGRA8"}, {VK_FORMAT_R8G8B8A8_UNORM, "RGBA8"}, {VK_FORMAT_A2B10G10R10_UNORM_PACK32, "RGB10A2"}, {VK_FORMAT_R16G16B16A16_SFLOAT, "RGBA16F"}};
    const struct { VkBlendFactor s, o; const char* name; } blend[2] = {{VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, "ONE/1-SA"}, {VK_BLEND_FACTOR_SRC_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, "SA/1-SA"}};
    VkShaderModule mv, mf[3]; VkShaderModuleCreateInfo smi = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sizeof vs, .pCode = vs}; CHK(vkCreateShaderModule(d, &smi, NULL, &mv));
    for (int i = 0; i < 3; i++) { smi.codeSize = form[i].size; smi.pCode = form[i].w; CHK(vkCreateShaderModule(d, &smi, NULL, &mf[i])); }
    int bad = 0, all = 0;
    for (int f = first; f <= last; f++) for (int s = 0; s < 3; s++) for (int b = 0; b < 2; b++) for (int mask = 15; mask >= 7; mask -= 8) {
        const uint32_t W = 64, H = 64;
        VkImageCreateInfo ii = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = fmt[f].f, .extent = {W, H, 1}, .mipLevels = 1, .arrayLayers = 1, .samples = 1,
            .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT};
        VkImage img; CHK(vkCreateImage(d, &ii, NULL, &img)); VkMemoryRequirements r; vkGetImageMemoryRequirements(d, img, &r);
        VkMemoryAllocateInfo ai = {.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = r.size, .memoryTypeIndex = memory(&mp, r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)};
        VkDeviceMemory im, bm; CHK(vkAllocateMemory(d, &ai, NULL, &im)); CHK(vkBindImageMemory(d, img, im, 0));
        VkImageViewCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = img, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = fmt[f].f, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
        VkImageView view; CHK(vkCreateImageView(d, &vi, NULL, &view));
        for (int k = olds - 1; k >= 0; k--) if (old[k].v == view) { again += old[k].f != f; break; }
        if (olds < 64) { old[olds].v = view; old[olds++].f = f; }
        VkRenderPass rp = VK_NULL_HANDLE; VkFramebuffer fb = VK_NULL_HANDLE;
        if (objects) {
            VkAttachmentDescription ad = {.format = fmt[f].f, .samples = 1, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE, .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
                .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE, .initialLayout = VK_IMAGE_LAYOUT_GENERAL, .finalLayout = VK_IMAGE_LAYOUT_GENERAL};
            VkAttachmentReference ar = {0, VK_IMAGE_LAYOUT_GENERAL}; VkSubpassDescription sd = {.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ar};
            VkRenderPassCreateInfo rc = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 1, .pAttachments = &ad, .subpassCount = 1, .pSubpasses = &sd}; CHK(vkCreateRenderPass(d, &rc, NULL, &rp));
            VkFramebufferCreateInfo fc = {.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = rp, .attachmentCount = 1, .pAttachments = &view, .width = W, .height = H, .layers = 1}; CHK(vkCreateFramebuffer(d, &fc, NULL, &fb));
        }
        VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = W * H * 8, .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT}; VkBuffer buf; CHK(vkCreateBuffer(d, &bi, NULL, &buf));
        vkGetBufferMemoryRequirements(d, buf, &r); ai.allocationSize = r.size; ai.memoryTypeIndex = memory(&mp, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        CHK(vkAllocateMemory(d, &ai, NULL, &bm)); CHK(vkBindBufferMemory(d, buf, bm, 0));
        VkPipelineShaderStageCreateInfo st[2] = {{.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = mv, .pName = "main"},
            {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = mf[s], .pName = "main"}};
        VkPipelineVertexInputStateCreateInfo vin = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
        VkViewport vp = {0, 0, W, H, 0, 1}; VkRect2D sc = {{0, 0}, {W, H}};
        VkPipelineViewportStateCreateInfo vps = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &vp, .scissorCount = 1, .pScissors = &sc};
        VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .lineWidth = 1};
        VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = 1};
        VkPipelineColorBlendAttachmentState at = {VK_TRUE, blend[b].s, blend[b].o, VK_BLEND_OP_ADD, VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_ADD, (VkColorComponentFlags)mask};
        VkPipelineColorBlendStateCreateInfo cb = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &at};
        VkPipelineRenderingCreateInfo pr = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO, .colorAttachmentCount = 1, .pColorAttachmentFormats = &fmt[f].f};
        VkGraphicsPipelineCreateInfo gi = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = objects ? NULL : &pr, .renderPass = rp, .stageCount = 2, .pStages = st, .pVertexInputState = &vin, .pInputAssemblyState = &ia,
            .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms, .pColorBlendState = &cb, .layout = layout};
        VkPipeline pipe; CHK(vkCreateGraphicsPipelines(d, VK_NULL_HANDLE, 1, &gi, NULL, &pipe));
        VkCommandBufferAllocateInfo ca = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = pool, .commandBufferCount = 1}; VkCommandBuffer c; CHK(vkAllocateCommandBuffers(d, &ca, &c));
        VkCommandBufferBeginInfo be = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; vkBeginCommandBuffer(c, &be);
        VkImageMemoryBarrier2 m = {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, .srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT, .dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            .dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT, .newLayout = VK_IMAGE_LAYOUT_GENERAL, .image = img, .subresourceRange = vi.subresourceRange};
        VkDependencyInfo dep = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &m}; vkCmdPipelineBarrier2(c, &dep);
        VkRenderingAttachmentInfo ra = {.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = view, .imageLayout = VK_IMAGE_LAYOUT_GENERAL, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue.color.float32 = {0.8f, 0.6f, 0.4f, 1.0f}};
        VkRenderingInfo ri = {.sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = {{0, 0}, {W, H}}, .layerCount = 1, .colorAttachmentCount = 1, .pColorAttachments = &ra};
        VkRenderPassBeginInfo rb = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = rp, .framebuffer = fb, .renderArea = {{0, 0}, {W, H}}, .clearValueCount = 1, .pClearValues = &ra.clearValue};
        if (objects) vkCmdBeginRenderPass(c, &rb, VK_SUBPASS_CONTENTS_INLINE); else vkCmdBeginRendering(c, &ri);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
        const float tint[4] = {0.5f, 0.5f, 0.5f, 0.5f}; vkCmdPushConstants(c, layout, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, tint); vkCmdDraw(c, 3, 1, 0, 0);
        if (objects) vkCmdEndRenderPass(c); else vkCmdEndRendering(c);
        m.oldLayout = VK_IMAGE_LAYOUT_GENERAL; vkCmdPipelineBarrier2(c, &dep);
        VkBufferImageCopy cp = {.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .imageExtent = {W, H, 1}}; vkCmdCopyImageToBuffer(c, img, VK_IMAGE_LAYOUT_GENERAL, buf, 1, &cp); CHK(vkEndCommandBuffer(c));
        VkSubmitInfo su = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &c}; CHK(vkQueueSubmit(q, 1, &su, VK_NULL_HANDLE)); CHK(vkQueueWaitIdle(q));
        void* p; CHK(vkMapMemory(d, bm, 0, VK_WHOLE_SIZE, 0, &p)); float g[4]; const uint32_t px = W * 20 + 20;
        if (f < 2) { const uint8_t* u = (uint8_t*)p + px * 4; for (int k = 0; k < 4; k++) g[k] = u[f == 0 && k < 3 ? 2 - k : k] / 255.f; }
        else if (f == 2) { const uint32_t u = ((uint32_t*)p)[px]; for (int k = 0; k < 3; k++) g[k] = (u >> 10 * k & 1023) / 1023.f; g[3] = (u >> 30) / 3.f; }
        else { const __fp16* u = (__fp16*)p + px * 4; for (int k = 0; k < 4; k++) g[k] = u[k]; }
        const float src = b == 0 ? 0.5f : 0.25f, want[4] = {src + 0.4f, src + 0.3f, src + 0.2f, 1.0f}; int wrong = 0;
        for (int k = 0; k < 4; k++) wrong |= !(fabsf(g[k] - want[k]) < 0.01f);
        all++; bad += wrong;
        printf("%-8s %-8s %-8s mask %s: %.3f %.3f %.3f %.3f %s\n", fmt[f].name, form[s].name, blend[b].name, mask == 15 ? "RGBA" : "RGB ", g[0], g[1], g[2], g[3], wrong ? "WRONG" : "ok");
        vkUnmapMemory(d, bm); if (keep) continue;
        if (objects) { vkDestroyFramebuffer(d, fb, NULL); vkDestroyRenderPass(d, rp, NULL); }
        if (!strchr(how, 'p')) vkDestroyPipeline(d, pipe, NULL);
        if (!strchr(how, 'v')) vkDestroyImageView(d, view, NULL);
        if (!strchr(how, 'i')) vkDestroyImage(d, img, NULL);
        if (!strchr(how, 'm')) vkFreeMemory(d, im, NULL);
        if (!strchr(how, 'b')) { vkDestroyBuffer(d, buf, NULL); vkFreeMemory(d, bm, NULL); }
        if (strchr(how, 'r') || strchr(how, 'R')) CHK(vkResetCommandPool(d, pool, strchr(how, 'R') ? VK_COMMAND_POOL_RESET_RELEASE_RESOURCES_BIT : 0));
    }
    printf("%d of %d wrong, %d views with the handle of an earlier one of another format (%s)\n", bad, all, again, argc > 3 ? argv[3] : "all freed");
    return 0;
}
