// SPDX-License-Identifier: GPL-3.0-or-later
// The fallback of tile_image_salt.c's reads: is a colour attachment read right as a render pass's
// input attachment, ordered by VK_EXT_rasterization_order_attachment_access, in every order of four
// formats, with and without a shared pipeline cache and with images and pipelines kept or freed?
// Derived from mali_tile_image_repro.c (steelbrain/metal2vulkan issue #105, GPL-3.0-or-later).
#define _GNU_SOURCE
#include <dlfcn.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vulkan/vulkan.h>

// Vertex shader: draws 2 overlapping full-screen triangles (6 vertices).
static const uint32_t spv_vs_tri[] = {
    0x07230203u, 0x00010600u, 0x000d000au, 0x0000002eu, 0x00000000u, 0x00020011u, 0x00000001u, 0x0006000bu,
    0x00000001u, 0x4c534c47u, 0x6474732eu, 0x3035342eu, 0x00000000u, 0x0003000eu, 0x00000000u, 0x00000001u,
    0x0007000fu, 0x00000000u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x0000000au, 0x00000024u, 0x00030003u,
    0x00000002u, 0x000001c2u, 0x000a0004u, 0x475f4c47u, 0x4c474f4fu, 0x70635f45u, 0x74735f70u, 0x5f656c79u,
    0x656e696cu, 0x7269645fu, 0x69746365u, 0x00006576u, 0x00080004u, 0x475f4c47u, 0x4c474f4fu, 0x6e695f45u,
    0x64756c63u, 0x69645f65u, 0x74636572u, 0x00657669u, 0x00040005u, 0x00000004u, 0x6e69616du, 0x00000000u,
    0x00030005u, 0x00000008u, 0x00000069u, 0x00060005u, 0x0000000au, 0x565f6c67u, 0x65747265u, 0x646e4978u,
    0x00007865u, 0x00030005u, 0x00000011u, 0x00736f70u, 0x00060005u, 0x00000022u, 0x505f6c67u, 0x65567265u,
    0x78657472u, 0x00000000u, 0x00060006u, 0x00000022u, 0x00000000u, 0x505f6c67u, 0x7469736fu, 0x006e6f69u,
    0x00070006u, 0x00000022u, 0x00000001u, 0x505f6c67u, 0x746e696fu, 0x657a6953u, 0x00000000u, 0x00070006u,
    0x00000022u, 0x00000002u, 0x435f6c67u, 0x4470696cu, 0x61747369u, 0x0065636eu, 0x00070006u, 0x00000022u,
    0x00000003u, 0x435f6c67u, 0x446c6c75u, 0x61747369u, 0x0065636eu, 0x00030005u, 0x00000024u, 0x00000000u,
    0x00040047u, 0x0000000au, 0x0000000bu, 0x0000002au, 0x00050048u, 0x00000022u, 0x00000000u, 0x0000000bu,
    0x00000000u, 0x00050048u, 0x00000022u, 0x00000001u, 0x0000000bu, 0x00000001u, 0x00050048u, 0x00000022u,
    0x00000002u, 0x0000000bu, 0x00000003u, 0x00050048u, 0x00000022u, 0x00000003u, 0x0000000bu, 0x00000004u,
    0x00030047u, 0x00000022u, 0x00000002u, 0x00020013u, 0x00000002u, 0x00030021u, 0x00000003u, 0x00000002u,
    0x00040015u, 0x00000006u, 0x00000020u, 0x00000001u, 0x00040020u, 0x00000007u, 0x00000007u, 0x00000006u,
    0x00040020u, 0x00000009u, 0x00000001u, 0x00000006u, 0x0004003bu, 0x00000009u, 0x0000000au, 0x00000001u,
    0x0004002bu, 0x00000006u, 0x0000000cu, 0x00000003u, 0x00030016u, 0x0000000eu, 0x00000020u, 0x00040017u,
    0x0000000fu, 0x0000000eu, 0x00000002u, 0x00040020u, 0x00000010u, 0x00000007u, 0x0000000fu, 0x0004002bu,
    0x00000006u, 0x00000013u, 0x00000001u, 0x00020014u, 0x00000014u, 0x0004002bu, 0x0000000eu, 0x00000016u,
    0x40400000u, 0x0004002bu, 0x0000000eu, 0x00000017u, 0xbf800000u, 0x0004002bu, 0x00000006u, 0x0000001au,
    0x00000002u, 0x00040017u, 0x0000001eu, 0x0000000eu, 0x00000004u, 0x00040015u, 0x0000001fu, 0x00000020u,
    0x00000000u, 0x0004002bu, 0x0000001fu, 0x00000020u, 0x00000001u, 0x0004001cu, 0x00000021u, 0x0000000eu,
    0x00000020u, 0x0006001eu, 0x00000022u, 0x0000001eu, 0x0000000eu, 0x00000021u, 0x00000021u, 0x00040020u,
    0x00000023u, 0x00000003u, 0x00000022u, 0x0004003bu, 0x00000023u, 0x00000024u, 0x00000003u, 0x0004002bu,
    0x00000006u, 0x00000025u, 0x00000000u, 0x0004002bu, 0x0000000eu, 0x00000027u, 0x00000000u, 0x0004002bu,
    0x0000000eu, 0x00000028u, 0x3f800000u, 0x00040020u, 0x0000002cu, 0x00000003u, 0x0000001eu, 0x00050036u,
    0x00000002u, 0x00000004u, 0x00000000u, 0x00000003u, 0x000200f8u, 0x00000005u, 0x0004003bu, 0x00000007u,
    0x00000008u, 0x00000007u, 0x0004003bu, 0x00000010u, 0x00000011u, 0x00000007u, 0x0004003du, 0x00000006u,
    0x0000000bu, 0x0000000au, 0x0005008bu, 0x00000006u, 0x0000000du, 0x0000000bu, 0x0000000cu, 0x0003003eu,
    0x00000008u, 0x0000000du, 0x0004003du, 0x00000006u, 0x00000012u, 0x00000008u, 0x000500aau, 0x00000014u,
    0x00000015u, 0x00000012u, 0x00000013u, 0x000600a9u, 0x0000000eu, 0x00000018u, 0x00000015u, 0x00000016u,
    0x00000017u, 0x0004003du, 0x00000006u, 0x00000019u, 0x00000008u, 0x000500aau, 0x00000014u, 0x0000001bu,
    0x00000019u, 0x0000001au, 0x000600a9u, 0x0000000eu, 0x0000001cu, 0x0000001bu, 0x00000016u, 0x00000017u,
    0x00050050u, 0x0000000fu, 0x0000001du, 0x00000018u, 0x0000001cu, 0x0003003eu, 0x00000011u, 0x0000001du,
    0x0004003du, 0x0000000fu, 0x00000026u, 0x00000011u, 0x00050051u, 0x0000000eu, 0x00000029u, 0x00000026u,
    0x00000000u, 0x00050051u, 0x0000000eu, 0x0000002au, 0x00000026u, 0x00000001u, 0x00070050u, 0x0000001eu,
    0x0000002bu, 0x00000029u, 0x0000002au, 0x00000027u, 0x00000028u, 0x00050041u, 0x0000002cu, 0x0000002du,
    0x00000024u, 0x00000025u, 0x0003003eu, 0x0000002du, 0x0000002bu, 0x000100fdu, 0x00010038u,
};

static const uint32_t spv_fs_input[] = {
#include "input_attachment.spv.inc"
};

#define CHK(e) do { VkResult _r = (e); if (_r != VK_SUCCESS) { fprintf(stderr, "FAIL %d: %s -> %d\n", __LINE__, #e, _r); exit(1); } } while (0)

static float f16(uint16_t h) {
    uint32_t s = ((uint32_t)(h & 0x8000u)) << 16, e = (h >> 10) & 0x1fu, m = h & 0x3ffu, f;
    if (e == 0) { if (!m) f = s; else { while (!(m & 0x400u)) { m <<= 1; e--; } e++; m &= ~0x400u; f = s | ((e + 112) << 23) | (m << 13); } }
    else if (e == 31) f = s | 0x7f800000u | (m << 13);
    else f = s | ((e + 112) << 23) | (m << 13);
    float o; memcpy(&o, &f, 4); return o;
}

static uint32_t find_mem(const VkPhysicalDeviceMemoryProperties* mp, uint32_t bits, VkMemoryPropertyFlags want) {
    for (uint32_t i = 0; i < mp->memoryTypeCount; i++)
        if ((bits & (1u << i)) && (mp->memoryTypes[i].propertyFlags & want) == want) return i;
    exit(1);
}

// Returns a bit for each format read wrong.
static int run_case(const int* order, int useCache, int freeImg, int freePipe) {
    void* lib = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
    PFN_vkGetInstanceProcAddr gipa = (PFN_vkGetInstanceProcAddr)dlsym(lib, "vkGetInstanceProcAddr");
    VkApplicationInfo app = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_3 };
    VkInstanceCreateInfo ici = { .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app };
    VkInstance inst; CHK(((PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance"))(&ici, NULL, &inst));
    uint32_t n = 1; VkPhysicalDevice pd; CHK(((PFN_vkEnumeratePhysicalDevices)gipa(inst, "vkEnumeratePhysicalDevices"))(inst, &n, &pd));
    VkPhysicalDeviceMemoryProperties mp; ((PFN_vkGetPhysicalDeviceMemoryProperties)gipa(inst, "vkGetPhysicalDeviceMemoryProperties"))(pd, &mp);
    const char* exts[1] = { "VK_EXT_rasterization_order_attachment_access" };
    VkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT fT = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RASTERIZATION_ORDER_ATTACHMENT_ACCESS_FEATURES_EXT, .rasterizationOrderColorAttachmentAccess = 1 };
    VkPhysicalDeviceVulkan13Features f13 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, .pNext = &fT, .synchronization2 = 1, .dynamicRendering = 1 };
    float pr = 1.0f; VkDeviceQueueCreateInfo qci = { .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueCount = 1, .pQueuePriorities = &pr };
    VkDeviceCreateInfo dci = { .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .pNext = &f13, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qci, .enabledExtensionCount = 1, .ppEnabledExtensionNames = exts };
    VkDevice dev; CHK(((PFN_vkCreateDevice)gipa(inst, "vkCreateDevice"))(pd, &dci, NULL, &dev));
    VkQueue q; ((PFN_vkGetDeviceQueue)gipa(inst, "vkGetDeviceQueue"))(dev, 0, 0, &q);
    PFN_vkGetDeviceProcAddr gdpa = (PFN_vkGetDeviceProcAddr)gipa(inst, "vkGetDeviceProcAddr");
    #define D(x) PFN_##x p_##x = (PFN_##x)gdpa(dev, #x)
    D(vkCreateImage); D(vkDestroyImage); D(vkGetImageMemoryRequirements); D(vkBindImageMemory);
    D(vkCreateImageView); D(vkDestroyImageView); D(vkCreateBuffer); D(vkDestroyBuffer);
    D(vkGetBufferMemoryRequirements); D(vkBindBufferMemory); D(vkAllocateMemory); D(vkFreeMemory);
    D(vkMapMemory); D(vkUnmapMemory); D(vkCreateShaderModule); D(vkDestroyShaderModule);
    D(vkCreatePipelineLayout); D(vkDestroyPipelineLayout); D(vkCreatePipelineCache); D(vkDestroyPipelineCache);
    D(vkCreateGraphicsPipelines); D(vkDestroyPipeline); D(vkCreateCommandPool); D(vkDestroyCommandPool);
    D(vkAllocateCommandBuffers); D(vkBeginCommandBuffer); D(vkEndCommandBuffer);
    D(vkQueueSubmit2); D(vkQueueWaitIdle); D(vkCmdPipelineBarrier2);
    D(vkCmdBindPipeline);
    D(vkCmdSetViewport); D(vkCmdSetScissor); D(vkCmdDraw); D(vkCmdCopyImageToBuffer);
    D(vkDestroyDevice); D(vkCreateRenderPass); D(vkCreateFramebuffer); D(vkCmdBeginRenderPass); D(vkCmdEndRenderPass);
    D(vkCreateDescriptorSetLayout); D(vkCreateDescriptorPool); D(vkAllocateDescriptorSets); D(vkUpdateDescriptorSets);
    D(vkCmdBindDescriptorSets); D(vkDestroyFramebuffer);
    PFN_vkDestroyInstance p_vkDestroyInstance = (PFN_vkDestroyInstance)gipa(inst, "vkDestroyInstance");

    VkPipelineCache cache = VK_NULL_HANDLE;
    if (useCache) {
        VkPipelineCacheCreateInfo pcci = { .sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO };
        CHK(p_vkCreatePipelineCache(dev, &pcci, NULL, &cache));
    }
    VkShaderModuleCreateInfo smv = { .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sizeof(spv_vs_tri), .pCode = spv_vs_tri };
    VkShaderModule mvs; CHK(p_vkCreateShaderModule(dev, &smv, NULL, &mvs));
    VkDescriptorSetLayoutBinding dslb = { .descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT };
    VkDescriptorSetLayoutCreateInfo dslci = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &dslb };
    VkDescriptorSetLayout dsl; CHK(p_vkCreateDescriptorSetLayout(dev, &dslci, NULL, &dsl));
    VkDescriptorPoolSize dps = { VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 4 };
    VkDescriptorPoolCreateInfo dpci = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 4, .poolSizeCount = 1, .pPoolSizes = &dps };
    VkDescriptorPool dpool; CHK(p_vkCreateDescriptorPool(dev, &dpci, NULL, &dpool));
    VkPipelineLayoutCreateInfo plci = { .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &dsl };
    VkPipelineLayout pl; CHK(p_vkCreatePipelineLayout(dev, &plci, NULL, &pl));
    VkCommandPoolCreateInfo cpci = { .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    VkCommandPool cp; CHK(p_vkCreateCommandPool(dev, &cpci, NULL, &cp));
    VkCommandBufferAllocateInfo cbai = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = cp, .commandBufferCount = 1 };

    struct { VkFormat fmt; uint32_t bpp; } all[4] = {
        { VK_FORMAT_B8G8R8A8_UNORM, 4 },
        { VK_FORMAT_R8_UNORM, 1 },
        { VK_FORMAT_R32_SFLOAT, 4 },
        { VK_FORMAT_R16G16B16A16_SFLOAT, 8 },
    };
    const uint32_t W = 64, H = 64;
    int wrong = 0;
    for (int i = 0; i < 4; i++) {
        const int f = order[i];
        VkAttachmentDescription ad = { .format = all[f].fmt, .samples = 1, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE, .initialLayout = VK_IMAGE_LAYOUT_GENERAL, .finalLayout = VK_IMAGE_LAYOUT_GENERAL };
        VkAttachmentReference ar = { 0, VK_IMAGE_LAYOUT_GENERAL };
        VkSubpassDescription sd = { .flags = VK_SUBPASS_DESCRIPTION_RASTERIZATION_ORDER_ATTACHMENT_COLOR_ACCESS_BIT_EXT, .inputAttachmentCount = 1, .pInputAttachments = &ar, .colorAttachmentCount = 1, .pColorAttachments = &ar };
        VkRenderPassCreateInfo rpci = { .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 1, .pAttachments = &ad, .subpassCount = 1, .pSubpasses = &sd };
        VkRenderPass rp; CHK(p_vkCreateRenderPass(dev, &rpci, NULL, &rp));
        VkShaderModuleCreateInfo smf = { .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sizeof(spv_fs_input), .pCode = spv_fs_input };
        VkShaderModule mfs; CHK(p_vkCreateShaderModule(dev, &smf, NULL, &mfs));
        VkPipelineShaderStageCreateInfo st[2] = {
            { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = mvs, .pName = "main" },
            { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = mfs, .pName = "main" },
        };
        VkPipelineVertexInputStateCreateInfo vi = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
        VkPipelineInputAssemblyStateCreateInfo ia = { .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
        VkPipelineViewportStateCreateInfo vp = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1 };
        VkPipelineRasterizationStateCreateInfo rs = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .lineWidth = 1.0f };
        VkPipelineMultisampleStateCreateInfo ms = { .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = 1 };
        VkPipelineColorBlendAttachmentState ba = { .colorWriteMask = 0xF };
        VkPipelineColorBlendStateCreateInfo cb = { .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .flags = VK_PIPELINE_COLOR_BLEND_STATE_CREATE_RASTERIZATION_ORDER_ATTACHMENT_ACCESS_BIT_EXT, .attachmentCount = 1, .pAttachments = &ba };
        VkDynamicState ds[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
        VkPipelineDynamicStateCreateInfo dyn = { .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 2, .pDynamicStates = ds };
        VkGraphicsPipelineCreateInfo gpci = {
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .renderPass = rp, .stageCount = 2, .pStages = st,
            .pVertexInputState = &vi, .pInputAssemblyState = &ia, .pViewportState = &vp, .pRasterizationState = &rs,
            .pMultisampleState = &ms, .pColorBlendState = &cb, .pDynamicState = &dyn, .layout = pl,
        };
        VkPipeline pipe; CHK(p_vkCreateGraphicsPipelines(dev, cache, 1, &gpci, NULL, &pipe));

        VkImageCreateInfo imci = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = all[f].fmt,
            .extent = { W, H, 1 }, .mipLevels = 1, .arrayLayers = 1, .samples = 1, .tiling = VK_IMAGE_TILING_OPTIMAL,
            .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
        };
        VkImage img; CHK(p_vkCreateImage(dev, &imci, NULL, &img));
        VkMemoryRequirements req; p_vkGetImageMemoryRequirements(dev, img, &req);
        VkMemoryAllocateInfo mai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = req.size, .memoryTypeIndex = find_mem(&mp, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) };
        VkDeviceMemory mem; CHK(p_vkAllocateMemory(dev, &mai, NULL, &mem)); CHK(p_vkBindImageMemory(dev, img, mem, 0));
        VkImageViewCreateInfo ivci = { .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = img, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = all[f].fmt, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } };
        VkImageView view; CHK(p_vkCreateImageView(dev, &ivci, NULL, &view));
        VkFramebufferCreateInfo fbci = { .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = rp, .attachmentCount = 1, .pAttachments = &view, .width = W, .height = H, .layers = 1 };
        VkFramebuffer fb; CHK(p_vkCreateFramebuffer(dev, &fbci, NULL, &fb));
        VkDescriptorSetAllocateInfo dsai = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dpool, .descriptorSetCount = 1, .pSetLayouts = &dsl };
        VkDescriptorSet set; CHK(p_vkAllocateDescriptorSets(dev, &dsai, &set));
        VkDescriptorImageInfo dii = { VK_NULL_HANDLE, view, VK_IMAGE_LAYOUT_GENERAL };
        VkWriteDescriptorSet wds = { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = set, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, .pImageInfo = &dii };
        p_vkUpdateDescriptorSets(dev, 1, &wds, 0, NULL);

        VkBufferCreateInfo bci = { .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = (VkDeviceSize)W * H * all[f].bpp, .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT };
        VkBuffer buf; CHK(p_vkCreateBuffer(dev, &bci, NULL, &buf)); p_vkGetBufferMemoryRequirements(dev, buf, &req);
        VkMemoryAllocateInfo bmai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = req.size, .memoryTypeIndex = find_mem(&mp, req.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) };
        VkDeviceMemory bmem; CHK(p_vkAllocateMemory(dev, &bmai, NULL, &bmem)); CHK(p_vkBindBufferMemory(dev, buf, bmem, 0));

        VkCommandBuffer cmd; CHK(p_vkAllocateCommandBuffers(dev, &cbai, &cmd));
        VkCommandBufferBeginInfo bi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; CHK(p_vkBeginCommandBuffer(cmd, &bi));
        VkImageMemoryBarrier2 b0 = { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, .dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_GENERAL, .image = img, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } };
        VkDependencyInfo d0 = { .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &b0 };
        p_vkCmdPipelineBarrier2(cmd, &d0);
        VkClearValue clear = {0};
        VkRenderPassBeginInfo ri = { .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = rp, .framebuffer = fb, .renderArea = { {0, 0}, {W, H} }, .clearValueCount = 1, .pClearValues = &clear };
        p_vkCmdBeginRenderPass(cmd, &ri, VK_SUBPASS_CONTENTS_INLINE);
        p_vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &set, 0, NULL);
        VkViewport vpv = { 0, 0, (float)W, (float)H, 0, 1 }; VkRect2D scv = { {0, 0}, {W, H} };
        p_vkCmdSetViewport(cmd, 0, 1, &vpv); p_vkCmdSetScissor(cmd, 0, 1, &scv);
        p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
        p_vkCmdDraw(cmd, 6, 1, 0, 0);
        p_vkCmdEndRenderPass(cmd);
        VkImageMemoryBarrier2 b1 = { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, .srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, .dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT, .dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT, .oldLayout = VK_IMAGE_LAYOUT_GENERAL, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, .image = img, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } };
        VkDependencyInfo d1 = { .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &b1 };
        p_vkCmdPipelineBarrier2(cmd, &d1);
        VkBufferImageCopy reg = { .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, .imageExtent = { W, H, 1 } };
        p_vkCmdCopyImageToBuffer(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buf, 1, &reg);
        CHK(p_vkEndCommandBuffer(cmd));
        VkCommandBufferSubmitInfo cbsi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO, .commandBuffer = cmd };
        VkSubmitInfo2 si = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2, .commandBufferInfoCount = 1, .pCommandBufferInfos = &cbsi };
        CHK(p_vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); CHK(p_vkQueueWaitIdle(q));

        void* p = NULL; CHK(p_vkMapMemory(dev, bmem, 0, (VkDeviceSize)W * H * all[f].bpp, 0, &p));
        const float want[4] = {0.15f, 0.3f, 0.6f, 0.15f};
        for (uint32_t px = 0; px < W * H; px += 97) {
            float got[4] = {want[0], want[1], want[2], want[3]};
            const uint8_t* u = (const uint8_t*)p + px * all[f].bpp;
            if (f == 0) { got[0] = u[2] / 255.f; got[1] = u[1] / 255.f; got[2] = u[0] / 255.f; got[3] = u[3] / 255.f; }
            if (f == 1) got[0] = u[0] / 255.f;
            if (f == 2) memcpy(got, u, 4);
            if (f == 3) for (int k = 0; k < 4; k++) got[k] = f16(((const uint16_t*)u)[k]);
            for (int k = 0; k < 4; k++) if (!(fabsf(got[k] - want[k]) < 0.02f)) wrong |= 1 << f;
        }
        p_vkUnmapMemory(dev, bmem);
        p_vkDestroyBuffer(dev, buf, NULL); p_vkFreeMemory(dev, bmem, NULL);
        p_vkDestroyShaderModule(dev, mfs, NULL);
        if (freeImg) { p_vkDestroyFramebuffer(dev, fb, NULL); p_vkDestroyImageView(dev, view, NULL); p_vkDestroyImage(dev, img, NULL); p_vkFreeMemory(dev, mem, NULL); }
        if (freePipe) { p_vkDestroyPipeline(dev, pipe, NULL); }
    }
    p_vkDestroyCommandPool(dev, cp, NULL);
    p_vkDestroyPipelineLayout(dev, pl, NULL);
    p_vkDestroyShaderModule(dev, mvs, NULL);
    if (cache) p_vkDestroyPipelineCache(dev, cache, NULL);
    p_vkDestroyDevice(dev, NULL);
    p_vkDestroyInstance(inst, NULL);
    return wrong;
}

int main(void) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    printf("orders of 4 formats with a wrong pixel, of 24 (by format: BGRA8 R8 R32F RGBA16F)\n");
        for (int mode = 0; mode < 8; mode++) {
            const int cache = mode & 1, image = mode >> 1 & 1, pipe = mode >> 2;
            fflush(stdout);
            const pid_t pid = fork();
            if (pid == 0) {
                int bad = 0, by[4] = {0};
                for (int n = 0; n < 256; n++) {
                    const int o[4] = {n & 3, n >> 2 & 3, n >> 4 & 3, n >> 6 & 3};
                    if ((1 << o[0] | 1 << o[1] | 1 << o[2] | 1 << o[3]) != 15) continue;
                    const int w = run_case(o, cache, image, pipe);
                    bad += w != 0;
                    for (int f = 0; f < 4; f++) by[f] += w >> f & 1;
                }
                printf("%-9s %-12s %-14s wrong %2d  (%d %d %d %d)\n", cache ? "cache" : "no cache",
                       image ? "image freed" : "image kept", pipe ? "pipeline freed" : "pipeline kept", bad, by[0], by[1], by[2], by[3]);
                _exit(0);
            }
            int st;
            waitpid(pid, &st, 0);
            if (!WIFEXITED(st) || WEXITSTATUS(st)) printf("mode %d ended with status 0x%x\n", mode, st);
        }
    return 0;
}
