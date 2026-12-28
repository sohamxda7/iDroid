// SPDX-License-Identifier: GPL-3.0-or-later
// Does the device's Vulkan driver survive vkCreateComputePipelines with a
// VkPipelineCreationFeedbackCreateInfo of no stage feedback (a stage count of 0, which
// VUID-VkComputePipelineCreateInfo-pipelineStageCreationFeedbackCount-06566 allows)?
//
// Every case runs in a child process, so a fault in the driver ends that case alone. A pipeline
// that is made is also dispatched and its results checked.
#define _GNU_SOURCE
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vulkan/vulkan.h>

static const uint32_t kKernel[] = {
#include "compute_feedback.spv.inc"
};

#define CHK(e)                                              \
  do {                                                      \
    VkResult r_ = (e);                                      \
    if (r_ != VK_SUCCESS) {                                 \
      printf("  line %d: %s -> %d\n", __LINE__, #e, r_);    \
      fflush(stdout);                                       \
      _exit(2);                                             \
    }                                                       \
  } while (0)

enum Feedback { kNone, kWholeOnly, kOneStage, kFeedbacks };
static const char* const kNames[] = {"no feedback struct", "stage count 0 (iDroid)", "stage count 1"};

static void make_device(VkInstance* inst, VkPhysicalDevice* pd, VkDevice* dev) {
  VkApplicationInfo app = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_3};
  VkInstanceCreateInfo ici = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app};
  CHK(vkCreateInstance(&ici, NULL, inst));
  uint32_t n = 1;
  VkResult r = vkEnumeratePhysicalDevices(*inst, &n, pd);
  if (r != VK_SUCCESS && r != VK_INCOMPLETE) CHK(r);
  float prio = 1;
  VkDeviceQueueCreateInfo q = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueCount = 1, .pQueuePriorities = &prio};
  VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1, .pQueueCreateInfos = &q};
  CHK(vkCreateDevice(*pd, &dci, NULL, dev));
}

static void run_case(enum Feedback feedback, int with_cache) {
  VkInstance inst;
  VkPhysicalDevice pd;
  VkDevice dev;
  make_device(&inst, &pd, &dev);
  VkShaderModuleCreateInfo smi = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sizeof kKernel, .pCode = kKernel};
  VkShaderModule module;
  CHK(vkCreateShaderModule(dev, &smi, NULL, &module));
  VkDescriptorSetLayoutBinding bind = {.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT};
  VkDescriptorSetLayoutCreateInfo sli = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &bind};
  VkDescriptorSetLayout set_layout;
  CHK(vkCreateDescriptorSetLayout(dev, &sli, NULL, &set_layout));
  VkPipelineLayoutCreateInfo pli = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &set_layout};
  VkPipelineLayout layout;
  CHK(vkCreatePipelineLayout(dev, &pli, NULL, &layout));
  VkPipelineCache cache = VK_NULL_HANDLE;
  if (with_cache) {
    VkPipelineCacheCreateInfo pci = {.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};
    CHK(vkCreatePipelineCache(dev, &pci, NULL, &cache));
  }

  VkPipelineCreationFeedback whole = {0}, stage = {0};
  VkPipelineCreationFeedbackCreateInfo chained = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_CREATION_FEEDBACK_CREATE_INFO,
      .pPipelineCreationFeedback = &whole,
      .pipelineStageCreationFeedbackCount = feedback == kOneStage,
      .pPipelineStageCreationFeedbacks = feedback == kOneStage ? &stage : NULL,
  };
  VkComputePipelineCreateInfo info = {
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .pNext = feedback == kNone ? NULL : &chained,
      .stage = {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = module, .pName = "main"},
      .layout = layout,
  };
  VkPipeline pipeline;
  CHK(vkCreateComputePipelines(dev, cache, 1, &info, NULL, &pipeline));

  VkBufferCreateInfo bci = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = 256, .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT};
  VkBuffer buffer;
  CHK(vkCreateBuffer(dev, &bci, NULL, &buffer));
  VkMemoryRequirements req;
  vkGetBufferMemoryRequirements(dev, buffer, &req);
  VkPhysicalDeviceMemoryProperties mp;
  vkGetPhysicalDeviceMemoryProperties(pd, &mp);
  const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
  uint32_t type = 0;
  while (type < mp.memoryTypeCount && !((req.memoryTypeBits >> type & 1) && (mp.memoryTypes[type].propertyFlags & want) == want)) ++type;
  VkMemoryAllocateInfo mai = {.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = req.size, .memoryTypeIndex = type};
  VkDeviceMemory memory;
  CHK(vkAllocateMemory(dev, &mai, NULL, &memory));
  CHK(vkBindBufferMemory(dev, buffer, memory, 0));
  uint32_t* v;
  CHK(vkMapMemory(dev, memory, 0, VK_WHOLE_SIZE, 0, (void**)&v));
  memset(v, 0, 256);
  VkDescriptorPoolSize size = {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1};
  VkDescriptorPoolCreateInfo dpi = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &size};
  VkDescriptorPool pool;
  CHK(vkCreateDescriptorPool(dev, &dpi, NULL, &pool));
  VkDescriptorSetAllocateInfo dai = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = pool, .descriptorSetCount = 1, .pSetLayouts = &set_layout};
  VkDescriptorSet set;
  CHK(vkAllocateDescriptorSets(dev, &dai, &set));
  VkDescriptorBufferInfo dbi = {buffer, 0, VK_WHOLE_SIZE};
  VkWriteDescriptorSet write = {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = set, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &dbi};
  vkUpdateDescriptorSets(dev, 1, &write, 0, NULL);
  VkCommandPoolCreateInfo cpi = {.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
  VkCommandPool commands;
  CHK(vkCreateCommandPool(dev, &cpi, NULL, &commands));
  VkCommandBufferAllocateInfo cai = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = commands, .commandBufferCount = 1};
  VkCommandBuffer cmd;
  CHK(vkAllocateCommandBuffers(dev, &cai, &cmd));
  VkCommandBufferBeginInfo begin = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  CHK(vkBeginCommandBuffer(cmd, &begin));
  vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
  vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0, 1, &set, 0, NULL);
  vkCmdDispatch(cmd, 8, 1, 1);
  VkMemoryBarrier host = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT};
  vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &host, 0, NULL, 0, NULL);
  CHK(vkEndCommandBuffer(cmd));
  VkQueue queue;
  vkGetDeviceQueue(dev, 0, 0, &queue);
  VkSubmitInfo submit = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cmd};
  CHK(vkQueueSubmit(queue, 1, &submit, VK_NULL_HANDLE));
  CHK(vkQueueWaitIdle(queue));
  int wrong = 0;
  for (uint32_t i = 0; i < 64; ++i) wrong += v[i] != i * 3 + 7;
  _exit(wrong ? 3 : 0);
}

int main(void) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  VkInstance inst;
  VkPhysicalDevice pd;
  VkDevice dev;
  if (fork() == 0) {  // (the driver is loaded only in children)
    make_device(&inst, &pd, &dev);
    VkPhysicalDeviceShaderTileImagePropertiesEXT tile = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_TILE_IMAGE_PROPERTIES_EXT};
    VkPhysicalDeviceDriverProperties driver = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES, .pNext = &tile};
    VkPhysicalDeviceProperties2 props = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, .pNext = &driver};
    vkGetPhysicalDeviceProperties2(pd, &props);
    printf("%s, driver %s, version 0x%08x\n", props.properties.deviceName, driver.driverInfo, props.properties.driverVersion);
    printf("tile image: coherentReadAccelerated %u, sampleFromPixelRate %u, fromHelper %u\n", tile.shaderTileImageCoherentReadAccelerated,
           tile.shaderTileImageReadSampleFromPixelRateInvocation, tile.shaderTileImageReadFromHelperInvocation);
    _exit(0);
  }
  wait(NULL);
  const int rounds = 5;
  for (int cache = 0; cache < 2; ++cache) {
    for (int f = 0; f < kFeedbacks; ++f) {
      int ok = 0, crashed = 0, other = 0, sig = 0;
      for (int i = 0; i < rounds; ++i) {
        const pid_t pid = fork();
        if (pid == 0) {
          for (int s = 1; s < 32; ++s) signal(s, SIG_DFL);  // (no crash dump for each)
          run_case((enum Feedback)f, cache);
        }
        int status;
        waitpid(pid, &status, 0);
        if (WIFSIGNALED(status)) ++crashed, sig = WTERMSIG(status);
        else if (WEXITSTATUS(status) == 0) ++ok;
        else ++other;
      }
      printf("%-24s %-9s right %d/%d, crashed %d (signal %d), other failure %d\n", kNames[f], cache ? "cache" : "no cache", ok, rounds, crashed, sig, other);
    }
  }
  return 0;
}
