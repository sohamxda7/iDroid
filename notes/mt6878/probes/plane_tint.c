// SPDX-License-Identifier: GPL-3.0-or-later
// A pass of two RGBA16F targets, the second never stored: one draw puts a premultiplied tint into the second, the next reads it
// back as an input attachment, takes the alpha off the colour and puts it on again, and blends it over the first. Prints what
// the first target holds beside what it should. Forms and modes: plane_tint.frag.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <vulkan/vulkan.h>
static const uint32_t vs[] =
#include "kept_alpha.vert.h"
;
#define FS(m, f) static const uint32_t fs##m##f[] =
FS(0, 0)
#include "plane_tint00.h"
;
FS(0, 1)
#include "plane_tint01.h"
;
FS(0, 2)
#include "plane_tint02.h"
;
FS(0, 3)
#include "plane_tint03.h"
;
FS(1, 0)
#include "plane_tint10.h"
;
FS(1, 1)
#include "plane_tint11.h"
;
FS(1, 2)
#include "plane_tint12.h"
;
FS(1, 3)
#include "plane_tint13.h"
;
#define CHK(e) do { VkResult r_ = (e); if (r_) { fprintf(stderr, "FAIL %d: %s = %d\n", __LINE__, #e, r_); exit(1); } } while (0)
static uint32_t memory(const VkPhysicalDeviceMemoryProperties* p, uint32_t bits, VkMemoryPropertyFlags want) {
    for (int pass = 0; pass < 2; pass++, want = 0)
        for (uint32_t i = 0; i < p->memoryTypeCount; i++) if ((bits >> i & 1) && (p->memoryTypes[i].propertyFlags & want) == want) return i;
    exit(1);
}
int main(void) {
    VkApplicationInfo app = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_3};
    VkInstanceCreateInfo ici = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app};
    VkInstance inst; CHK(vkCreateInstance(&ici, NULL, &inst)); uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd);
    VkPhysicalDeviceProperties prop; vkGetPhysicalDeviceProperties(pd, &prop); printf("%s, driver 0x%x\n", prop.deviceName, prop.driverVersion);
    VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp);
    float pri = 1; VkDeviceQueueCreateInfo qci = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueCount = 1, .pQueuePriorities = &pri};
    VkPhysicalDeviceVulkan13Features v13 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, .synchronization2 = 1};
    VkPhysicalDeviceVulkan12Features v12 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, .pNext = &v13, .shaderFloat16 = 1};
    VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .pNext = &v12, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qci};
    VkDevice d; CHK(vkCreateDevice(pd, &dci, NULL, &d)); VkQueue q; vkGetDeviceQueue(d, 0, 0, &q);
    VkCommandPoolCreateInfo cpi = {.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool pool; CHK(vkCreateCommandPool(d, &cpi, NULL, &pool));
    const uint32_t W = 64, H = 64; const VkFormat F = VK_FORMAT_R16G16B16A16_SFLOAT; const VkImageLayout G = VK_IMAGE_LAYOUT_GENERAL;
    VkImage img[2]; VkImageView view[2]; VkMemoryRequirements r; VkMemoryAllocateInfo ai = {.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; VkDeviceMemory mem;
    for (int i = 0; i < 2; i++) {
        VkImageCreateInfo ii = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = F, .extent = {W, H, 1}, .mipLevels = 1, .arrayLayers = 1, .samples = 1,
            .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | (i ? VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT : VK_IMAGE_USAGE_TRANSFER_SRC_BIT)};
        CHK(vkCreateImage(d, &ii, NULL, &img[i])); vkGetImageMemoryRequirements(d, img[i], &r); ai.allocationSize = r.size;
        ai.memoryTypeIndex = memory(&mp, r.memoryTypeBits, i ? VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        CHK(vkAllocateMemory(d, &ai, NULL, &mem)); CHK(vkBindImageMemory(d, img[i], mem, 0));
        VkImageViewCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = img[i], .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = F, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
        CHK(vkCreateImageView(d, &vi, NULL, &view[i]));
    }
    VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = W * H * 8, .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT}; VkBuffer buf; CHK(vkCreateBuffer(d, &bi, NULL, &buf));
    vkGetBufferMemoryRequirements(d, buf, &r); ai.allocationSize = r.size; ai.memoryTypeIndex = memory(&mp, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    CHK(vkAllocateMemory(d, &ai, NULL, &mem)); CHK(vkBindBufferMemory(d, buf, mem, 0)); void* p; CHK(vkMapMemory(d, mem, 0, VK_WHOLE_SIZE, 0, &p));
    VkAttachmentDescription ad[2] = {{.format = F, .samples = 1, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE, .finalLayout = G}, {.format = F, .samples = 1, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE, .finalLayout = G}};
    VkAttachmentReference cr[2] = {{0, G}, {1, G}}, ir[2] = {{VK_ATTACHMENT_UNUSED, G}, {1, G}};
    VkSubpassDescription sd = {.inputAttachmentCount = 2, .pInputAttachments = ir, .colorAttachmentCount = 2, .pColorAttachments = cr};
    VkSubpassDependency dep[2] = {{0, 0, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_INPUT_ATTACHMENT_READ_BIT, VK_DEPENDENCY_BY_REGION_BIT},
        {0, VK_SUBPASS_EXTERNAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, 0}};
    VkRenderPassCreateInfo ri = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 2, .pAttachments = ad, .subpassCount = 1, .pSubpasses = &sd, .dependencyCount = 2, .pDependencies = dep};
    VkRenderPass rp; CHK(vkCreateRenderPass(d, &ri, NULL, &rp));
    VkFramebufferCreateInfo fi = {.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = rp, .attachmentCount = 2, .pAttachments = view, .width = W, .height = H, .layers = 1}; VkFramebuffer fb; CHK(vkCreateFramebuffer(d, &fi, NULL, &fb));
    VkDescriptorSetLayoutBinding b = {.descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT};
    VkDescriptorSetLayoutCreateInfo sli = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &b}; VkDescriptorSetLayout sl; CHK(vkCreateDescriptorSetLayout(d, &sli, NULL, &sl));
    VkDescriptorPoolSize ps = {VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1}; VkDescriptorPoolCreateInfo pi = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &ps};
    VkDescriptorPool dp; CHK(vkCreateDescriptorPool(d, &pi, NULL, &dp)); VkDescriptorSetAllocateInfo si = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &sl};
    VkDescriptorSet set; CHK(vkAllocateDescriptorSets(d, &si, &set)); VkDescriptorImageInfo di = {VK_NULL_HANDLE, view[1], G};
    VkWriteDescriptorSet wd = {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = set, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, .pImageInfo = &di}; vkUpdateDescriptorSets(d, 1, &wd, 0, NULL);
    VkPushConstantRange pcr[2] = {{VK_SHADER_STAGE_VERTEX_BIT, 0, 16}, {VK_SHADER_STAGE_FRAGMENT_BIT, 16, 16}};
    VkPipelineLayoutCreateInfo pli = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &sl, .pushConstantRangeCount = 2, .pPushConstantRanges = pcr}; VkPipelineLayout layout; CHK(vkCreatePipelineLayout(d, &pli, NULL, &layout));
    const struct { const uint32_t* w; size_t size; } fs[2][4] = {{{fs00, sizeof fs00}, {fs01, sizeof fs01}, {fs02, sizeof fs02}, {fs03, sizeof fs03}}, {{fs10, sizeof fs10}, {fs11, sizeof fs11}, {fs12, sizeof fs12}, {fs13, sizeof fs13}}};
    const char* const name[4] = {"", "as read", "off and on, floats", "off and on, halves"};
    VkPipeline pipe[2][4];
    for (int m = 0; m < 2; m++) for (int f = 0; f < 4; f++) {
        VkShaderModule mod[2]; VkShaderModuleCreateInfo smi = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sizeof vs, .pCode = vs}; CHK(vkCreateShaderModule(d, &smi, NULL, &mod[0]));
        smi.codeSize = fs[m][f].size; smi.pCode = fs[m][f].w; CHK(vkCreateShaderModule(d, &smi, NULL, &mod[1]));
        VkPipelineShaderStageCreateInfo st[2] = {{.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = mod[0], .pName = "main"}, {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = mod[1], .pName = "main"}};
        VkPipelineVertexInputStateCreateInfo vin = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
        VkViewport vp = {0, 0, W, H, 0, 1}; VkRect2D sc = {{0, 0}, {W, H}}; VkPipelineViewportStateCreateInfo vps = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &vp, .scissorCount = 1, .pScissors = &sc};
        VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .lineWidth = 1};
        VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = 1};
        VkPipelineColorBlendAttachmentState at[2] = {{VK_TRUE, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_OP_ADD, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_OP_ADD, f ? 15 : 0}, {.colorWriteMask = 15}};
        VkPipelineColorBlendStateCreateInfo cb = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 2, .pAttachments = at};
        VkGraphicsPipelineCreateInfo gi = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = st, .pVertexInputState = &vin, .pInputAssemblyState = &ia, .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms, .pColorBlendState = &cb, .layout = layout, .renderPass = rp};
        CHK(vkCreateGraphicsPipelines(d, VK_NULL_HANDLE, 1, &gi, NULL, &pipe[m][f]));
    }
    const float tints[4][4] = {{0.5f, 0.5f, 0.5f, 0.5f}, {0.97f, 0.97f, 0.97f, 0.97f}, {0.2f, 0.1f, 0.05f, 0.4f}, {1, 1, 1, 1}}; int bad = 0, all = 0;
    for (int m = 0; m < 2; m++) for (int f = 1; f < 4; f++) for (int t = 0; t < 4; t++) {
        VkCommandBufferAllocateInfo ca = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = pool, .commandBufferCount = 1}; VkCommandBuffer c; CHK(vkAllocateCommandBuffers(d, &ca, &c));
        VkCommandBufferBeginInfo be = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; vkBeginCommandBuffer(c, &be);
        VkClearValue clear[2] = {{.color.float32 = {0.8f, 0.6f, 0.4f, 1}}, {.color.float32 = {0, 0, 0, 0}}};
        VkRenderPassBeginInfo rb = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = rp, .framebuffer = fb, .renderArea = {{0, 0}, {W, H}}, .clearValueCount = 2, .pClearValues = clear};
        vkCmdBeginRenderPass(c, &rb, VK_SUBPASS_CONTENTS_INLINE); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &set, 0, NULL);
        vkCmdPushConstants(c, layout, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, tints[t]); vkCmdPushConstants(c, layout, VK_SHADER_STAGE_FRAGMENT_BIT, 16, 16, tints[t]);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe[m][0]); vkCmdDraw(c, 3, 1, 0, 0);
        VkMemoryBarrier mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, .dstAccessMask = VK_ACCESS_INPUT_ATTACHMENT_READ_BIT};
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_DEPENDENCY_BY_REGION_BIT, 1, &mb, 0, NULL, 0, NULL);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe[m][f]); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRenderPass(c);
        VkBufferImageCopy cp = {.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .imageExtent = {W, H, 1}}; vkCmdCopyImageToBuffer(c, img[0], G, buf, 1, &cp);
        VkMemoryBarrier hb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT};
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &hb, 0, NULL, 0, NULL); CHK(vkEndCommandBuffer(c));
        VkSubmitInfo su = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &c}; CHK(vkQueueSubmit(q, 1, &su, VK_NULL_HANDLE)); CHK(vkQueueWaitIdle(q));
        const __fp16* u = (const __fp16*)p + (W * 20 + 20) * 4; const float dst[4] = {0.8f, 0.6f, 0.4f, 1}; int wrong = 0; float want[4];
        for (int k = 0; k < 4; k++) { want[k] = tints[t][k] + dst[k] * (1 - tints[t][3]); wrong |= !(fabsf(u[k] - want[k]) < 0.01f); }
        all++; bad += wrong;
        printf("%-10s %-20s tint %.2f %.2f %.2f %.2f: %.3f %.3f %.3f %.3f, right %.3f %.3f %.3f %.3f %s\n", m ? "iOS modes" : "no modes", name[f], tints[t][0], tints[t][1], tints[t][2], tints[t][3],
               (float)u[0], (float)u[1], (float)u[2], (float)u[3], want[0], want[1], want[2], want[3], wrong ? "WRONG" : "ok");
    }
    printf("%d of %d wrong\n", bad, all);
    return 0;
}
