// SPDX-License-Identifier: GPL-3.0-or-later
// Minimal standalone Vulkan 1.3 reproducer for two silent data-corruption bugs
// in ARM Mali proprietary driver v1.r49p1 (0x0c401000) VK_EXT_shader_tile_image
// when compiling/running OpColorAttachmentReadEXT across multiple color formats:
//
//   1. Shared VkPipelineCache format-keying bug:
//      Reusing the same OpColorAttachmentReadEXT SPIR-V across BGRA8 -> R8 -> R32F -> RGBA16F
//      with a shared VkPipelineCache silently returns the wrong format's tile-read binary
//      (even when every prior image and pipeline stays alive).
//
//   2. Destroyed pipeline + image reuse bug (even with VK_NULL_HANDLE pipeline cache):
//      Destroying the prior format's VkPipeline AND VkImage/VkDeviceMemory before creating the
//      next format's objects silently corrupts OpColorAttachmentReadEXT output
//      (R32F = 2.00 instead of 3.00; RGBA16F = (3,6,3,6) instead of (3,6,9,12)).
//
// Build (Android NDK r29):
//   aarch64-linux-android33-clang -O2 -Wall -Wextra mali_tile_image_repro.c -o mali_tile_image_repro -ldl
// Run on device:
//   adb push mali_tile_image_repro /data/local/tmp/ && adb shell /data/local/tmp/mali_tile_image_repro
#define _GNU_SOURCE
#include <dlfcn.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

// Fragment shader (SPIR-V 1.6, SPV_EXT_shader_tile_image):
//   out0 = OpColorAttachmentReadEXT(att0) * 2.0 + vec4(1.0, 2.0, 3.0, 4.0)
// After clear(0) + 2 overlapping full-screen triangles:
//   tri 1 -> (1, 2, 3, 4); tri 2 -> (3, 6, 9, 12).
static const uint32_t spv_fs_tile_read[] = {
    0x07230203u, 0x00010600u, 0x00000000u, 0x00000016u, 0x00000000u, 0x00020011u, 0x00000001u, 0x00020011u,
    0x00001046u, 0x0008000au, 0x5f565053u, 0x5f545845u, 0x64616873u, 0x745f7265u, 0x5f656c69u, 0x67616d69u,
    0x00000065u, 0x0003000eu, 0x00000000u, 0x00000001u, 0x0007000fu, 0x00000004u, 0x00000001u, 0x6e69616du,
    0x00000000u, 0x00000007u, 0x0000000au, 0x00030010u, 0x00000001u, 0x00000007u, 0x00040047u, 0x00000007u,
    0x0000001eu, 0x00000000u, 0x00040047u, 0x0000000au, 0x0000001eu, 0x00000000u, 0x00020013u, 0x00000002u,
    0x00030021u, 0x00000003u, 0x00000002u, 0x00030016u, 0x00000004u, 0x00000020u, 0x00040017u, 0x00000005u,
    0x00000004u, 0x00000004u, 0x00040020u, 0x00000006u, 0x00000003u, 0x00000005u, 0x0004003bu, 0x00000006u,
    0x00000007u, 0x00000003u, 0x00090019u, 0x00000008u, 0x00000004u, 0x0000104du, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000002u, 0x00000000u, 0x00040020u, 0x00000009u, 0x0000104cu, 0x00000008u, 0x0004003bu,
    0x00000009u, 0x0000000au, 0x0000104cu, 0x0004002bu, 0x00000004u, 0x0000000bu, 0x3f800000u, 0x0004002bu,
    0x00000004u, 0x0000000cu, 0x40000000u, 0x0004002bu, 0x00000004u, 0x0000000du, 0x40400000u, 0x0004002bu,
    0x00000004u, 0x0000000eu, 0x40800000u, 0x0007002cu, 0x00000005u, 0x0000000fu, 0x0000000cu, 0x0000000cu,
    0x0000000cu, 0x0000000cu, 0x0007002cu, 0x00000005u, 0x00000010u, 0x0000000bu, 0x0000000cu, 0x0000000du,
    0x0000000eu, 0x00050036u, 0x00000002u, 0x00000001u, 0x00000000u, 0x00000003u, 0x000200f8u, 0x00000011u,
    0x0004003du, 0x00000008u, 0x00000012u, 0x0000000au, 0x00041040u, 0x00000005u, 0x00000013u, 0x00000012u,
    0x00050085u, 0x00000005u, 0x00000014u, 0x00000013u, 0x0000000fu, 0x00050081u, 0x00000005u, 0x00000015u,
    0x00000014u, 0x00000010u, 0x0003003eu, 0x00000007u, 0x00000015u, 0x000100fdu, 0x00010038u,
};

#define CHK(e) do { VkResult _r = (e); if (_r != VK_SUCCESS) { fprintf(stderr, "FAIL %d: %s -> %d\n", __LINE__, #e, _r); exit(1); } } while (0)
typedef struct { VkStructureType sType; void* pNext; VkBool32 color, depth, stencil; } TileImageFeatures;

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

static void run_case(const char* name, int useCache, int freeImg, int freePipe) {
    void* lib = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
    PFN_vkGetInstanceProcAddr gipa = (PFN_vkGetInstanceProcAddr)dlsym(lib, "vkGetInstanceProcAddr");
    VkApplicationInfo app = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_3 };
    VkInstanceCreateInfo ici = { .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app };
    VkInstance inst; CHK(((PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance"))(&ici, NULL, &inst));
    uint32_t n = 1; VkPhysicalDevice pd; CHK(((PFN_vkEnumeratePhysicalDevices)gipa(inst, "vkEnumeratePhysicalDevices"))(inst, &n, &pd));
    VkPhysicalDeviceMemoryProperties mp; ((PFN_vkGetPhysicalDeviceMemoryProperties)gipa(inst, "vkGetPhysicalDeviceMemoryProperties"))(pd, &mp);
    const char* exts[1] = { "VK_EXT_shader_tile_image" };
    TileImageFeatures fT = { (VkStructureType)1000395000, NULL, VK_TRUE, VK_FALSE, VK_FALSE };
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
    D(vkCmdBeginRendering); D(vkCmdEndRendering); D(vkCmdBindPipeline);
    D(vkCmdSetViewport); D(vkCmdSetScissor); D(vkCmdDraw); D(vkCmdCopyImageToBuffer);
    D(vkDestroyDevice);
    PFN_vkDestroyInstance p_vkDestroyInstance = (PFN_vkDestroyInstance)gipa(inst, "vkDestroyInstance");

    VkPipelineCache cache = VK_NULL_HANDLE;
    if (useCache) {
        VkPipelineCacheCreateInfo pcci = { .sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO };
        CHK(p_vkCreatePipelineCache(dev, &pcci, NULL, &cache));
    }
    VkShaderModuleCreateInfo smv = { .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sizeof(spv_vs_tri), .pCode = spv_vs_tri };
    VkShaderModule mvs; CHK(p_vkCreateShaderModule(dev, &smv, NULL, &mvs));
    VkPipelineLayoutCreateInfo plci = { .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    VkPipelineLayout pl; CHK(p_vkCreatePipelineLayout(dev, &plci, NULL, &pl));
    VkCommandPoolCreateInfo cpci = { .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    VkCommandPool cp; CHK(p_vkCreateCommandPool(dev, &cpci, NULL, &cp));
    VkCommandBufferAllocateInfo cbai = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = cp, .commandBufferCount = 1 };

    struct { VkFormat fmt; uint32_t bpp; } seq[4] = {
        { VK_FORMAT_B8G8R8A8_UNORM, 4 },
        { VK_FORMAT_R8_UNORM, 1 },
        { VK_FORMAT_R32_SFLOAT, 4 },
        { VK_FORMAT_R16G16B16A16_SFLOAT, 8 },
    };
    const uint32_t W = 64, H = 64;
    float got_r32 = -1.0f, got_rgba[4] = { -1, -1, -1, -1 };
    for (int i = 0; i < 4; i++) {
        VkShaderModuleCreateInfo smf = { .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sizeof(spv_fs_tile_read), .pCode = spv_fs_tile_read };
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
        VkPipelineColorBlendStateCreateInfo cb = { .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &ba };
        VkDynamicState ds[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
        VkPipelineDynamicStateCreateInfo dyn = { .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 2, .pDynamicStates = ds };
        VkPipelineRenderingCreateInfo pdr = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO, .colorAttachmentCount = 1, .pColorAttachmentFormats = &seq[i].fmt };
        VkGraphicsPipelineCreateInfo gpci = {
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = &pdr, .stageCount = 2, .pStages = st,
            .pVertexInputState = &vi, .pInputAssemblyState = &ia, .pViewportState = &vp, .pRasterizationState = &rs,
            .pMultisampleState = &ms, .pColorBlendState = &cb, .pDynamicState = &dyn, .layout = pl,
        };
        VkPipeline pipe; CHK(p_vkCreateGraphicsPipelines(dev, cache, 1, &gpci, NULL, &pipe));

        VkImageCreateInfo imci = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = seq[i].fmt,
            .extent = { W, H, 1 }, .mipLevels = 1, .arrayLayers = 1, .samples = 1, .tiling = VK_IMAGE_TILING_OPTIMAL,
            .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
        };
        VkImage img; CHK(p_vkCreateImage(dev, &imci, NULL, &img));
        VkMemoryRequirements req; p_vkGetImageMemoryRequirements(dev, img, &req);
        VkMemoryAllocateInfo mai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = req.size, .memoryTypeIndex = find_mem(&mp, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) };
        VkDeviceMemory mem; CHK(p_vkAllocateMemory(dev, &mai, NULL, &mem)); CHK(p_vkBindImageMemory(dev, img, mem, 0));
        VkImageViewCreateInfo ivci = { .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = img, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = seq[i].fmt, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } };
        VkImageView view; CHK(p_vkCreateImageView(dev, &ivci, NULL, &view));

        VkBufferCreateInfo bci = { .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = (VkDeviceSize)W * H * seq[i].bpp, .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT };
        VkBuffer buf; CHK(p_vkCreateBuffer(dev, &bci, NULL, &buf)); p_vkGetBufferMemoryRequirements(dev, buf, &req);
        VkMemoryAllocateInfo bmai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = req.size, .memoryTypeIndex = find_mem(&mp, req.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) };
        VkDeviceMemory bmem; CHK(p_vkAllocateMemory(dev, &bmai, NULL, &bmem)); CHK(p_vkBindBufferMemory(dev, buf, bmem, 0));

        VkCommandBuffer cmd; CHK(p_vkAllocateCommandBuffers(dev, &cbai, &cmd));
        VkCommandBufferBeginInfo bi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; CHK(p_vkBeginCommandBuffer(cmd, &bi));
        VkImageMemoryBarrier2 b0 = { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, .dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .image = img, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } };
        VkDependencyInfo d0 = { .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &b0 };
        p_vkCmdPipelineBarrier2(cmd, &d0);
        VkRenderingAttachmentInfo att = { .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = view, .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE };
        VkRenderingInfo ri = { .sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = { {0, 0}, {W, H} }, .layerCount = 1, .colorAttachmentCount = 1, .pColorAttachments = &att };
        p_vkCmdBeginRendering(cmd, &ri);
        VkViewport vpv = { 0, 0, (float)W, (float)H, 0, 1 }; VkRect2D scv = { {0, 0}, {W, H} };
        p_vkCmdSetViewport(cmd, 0, 1, &vpv); p_vkCmdSetScissor(cmd, 0, 1, &scv);
        p_vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
        p_vkCmdDraw(cmd, 6, 1, 0, 0);
        p_vkCmdEndRendering(cmd);
        VkImageMemoryBarrier2 b1 = { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, .srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, .dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT, .dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT, .oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, .image = img, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 } };
        VkDependencyInfo d1 = { .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &b1 };
        p_vkCmdPipelineBarrier2(cmd, &d1);
        VkBufferImageCopy reg = { .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, .imageExtent = { W, H, 1 } };
        p_vkCmdCopyImageToBuffer(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buf, 1, &reg);
        CHK(p_vkEndCommandBuffer(cmd));
        VkCommandBufferSubmitInfo cbsi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO, .commandBuffer = cmd };
        VkSubmitInfo2 si = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2, .commandBufferInfoCount = 1, .pCommandBufferInfos = &cbsi };
        CHK(p_vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); CHK(p_vkQueueWaitIdle(q));

        void* p = NULL; CHK(p_vkMapMemory(dev, bmem, 0, (VkDeviceSize)W * H * seq[i].bpp, 0, &p));
        if (i == 2) got_r32 = ((const float*)p)[0];
        if (i == 3) { const uint16_t* h = (const uint16_t*)p; for (int k = 0; k < 4; k++) got_rgba[k] = f16(h[k]); }
        p_vkUnmapMemory(dev, bmem);
        p_vkDestroyBuffer(dev, buf, NULL); p_vkFreeMemory(dev, bmem, NULL);
        p_vkDestroyShaderModule(dev, mfs, NULL);
        if (freeImg) { p_vkDestroyImageView(dev, view, NULL); p_vkDestroyImage(dev, img, NULL); p_vkFreeMemory(dev, mem, NULL); }
        if (freePipe) { p_vkDestroyPipeline(dev, pipe, NULL); }
    }
    int ok = (fabsf(got_r32 - 3.0f) < 0.01f && fabsf(got_rgba[0] - 3.0f) < 0.05f &&
              fabsf(got_rgba[1] - 6.0f) < 0.05f && fabsf(got_rgba[2] - 9.0f) < 0.05f &&
              fabsf(got_rgba[3] - 12.0f) < 0.05f);
    printf("%-42s -> R32F=%.2f (want 3.00), RGBA16F=(%.2f,%.2f,%.2f,%.2f) (want 3,6,9,12) [%s]\n",
           name, got_r32, got_rgba[0], got_rgba[1], got_rgba[2], got_rgba[3], ok ? "PASS" : "CORRUPT");
    p_vkDestroyCommandPool(dev, cp, NULL);
    p_vkDestroyPipelineLayout(dev, pl, NULL);
    p_vkDestroyShaderModule(dev, mvs, NULL);
    if (cache) p_vkDestroyPipelineCache(dev, cache, NULL);
    p_vkDestroyDevice(dev, NULL);
    p_vkDestroyInstance(inst, NULL);
}

int main(void) {
    run_case("Control (noCache, keepImg, keepPipe)", 0, 0, 0);
    run_case("Bug 1   (sharedCache, keepImg, keepPipe)", 1, 0, 0);
    run_case("Bug 2   (noCache, freeImg, freePipe)", 0, 1, 1);
    return 0;
}
