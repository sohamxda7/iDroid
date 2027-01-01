// SPDX-License-Identifier: GPL-3.0-or-later
// afbc: asks the driver which ways of making a picture leave it compressed in memory (VK_EXT_image_compression_control). Draws nothing.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan.h>

#define OK(x) do { VkResult r_ = (x); if (r_) { printf("%s: %d\n", #x, r_); return 1; } } while (0)

int main(void) {
  VkApplicationInfo app = {VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_3};
  VkInstanceCreateInfo ii = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app};
  VkInstance inst;
  OK(vkCreateInstance(&ii, NULL, &inst));
  uint32_t n = 1;
  VkPhysicalDevice pd;
  VkResult got = vkEnumeratePhysicalDevices(inst, &n, &pd);
  if (got < 0 || !n) return printf("no device\n"), 1;
  VkPhysicalDeviceProperties p;
  vkGetPhysicalDeviceProperties(pd, &p);
  printf("%s driver 0x%x api 0x%x\n", p.deviceName, p.driverVersion, p.apiVersion);
  vkEnumerateDeviceExtensionProperties(pd, NULL, &n, NULL);
  VkExtensionProperties* e = calloc(n, sizeof *e);
  vkEnumerateDeviceExtensionProperties(pd, NULL, &n, e);
  int has = 0, loop = 0;
  for (uint32_t i = 0; i < n; ++i) {
    has |= !strcmp(e[i].extensionName, "VK_EXT_image_compression_control");
    loop |= !strcmp(e[i].extensionName, "VK_EXT_attachment_feedback_loop_layout");
  }
  printf("compression control %d, feedback loop %d\n", has, loop);
  if (!has) return 2;
  const char* ext[2] = {"VK_EXT_image_compression_control", "VK_EXT_attachment_feedback_loop_layout"};
  VkPhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT lf = {
      VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_FEATURES_EXT, .attachmentFeedbackLoopLayout = loop};
  VkPhysicalDeviceImageCompressionControlFeaturesEXT cf = {
      VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_COMPRESSION_CONTROL_FEATURES_EXT, loop ? &lf : NULL, VK_TRUE};
  float one = 1;
  VkDeviceQueueCreateInfo q = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueCount = 1, .pQueuePriorities = &one};
  VkDeviceCreateInfo di = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &cf, .queueCreateInfoCount = 1, .pQueueCreateInfos = &q,
                           .enabledExtensionCount = 1 + loop, .ppEnabledExtensionNames = ext};
  VkDevice dev;
  OK(vkCreateDevice(pd, &di, NULL, &dev));
  PFN_vkGetImageSubresourceLayout2EXT layout2 = (void*)vkGetDeviceProcAddr(dev, "vkGetImageSubresourceLayout2EXT");
  if (!layout2) return printf("no vkGetImageSubresourceLayout2EXT\n"), 1;
  const struct { const char* name; VkFormat f, other; } F[] = {
      {"BGRA8", VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_B8G8R8A8_SRGB}, {"RGBA8", VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_SRGB},
      {"RGB10A2", VK_FORMAT_A2B10G10R10_UNORM_PACK32, VK_FORMAT_A2B10G10R10_UINT_PACK32},
      {"RGBA16F", VK_FORMAT_R16G16B16A16_SFLOAT, VK_FORMAT_R16G16B16A16_UINT}, {"R8", VK_FORMAT_R8_UNORM, VK_FORMAT_R8_UINT}};
  const VkImageUsageFlags base = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
                                 VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  const struct { const char* name; VkImageUsageFlags u; VkImageCreateFlags c; int list; } W[] = {
      {"plain", 0, 0, 0}, {"input", VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT, 0, 0},
      {"loop", VK_IMAGE_USAGE_ATTACHMENT_FEEDBACK_LOOP_BIT_EXT, 0, 0}, {"storage", VK_IMAGE_USAGE_STORAGE_BIT, 0, 0},
      {"mutable+list", 0, VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT, 1}, {"mutable", 0, VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT, 0},
      {"mutable+list+ext+input", VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT, VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT | VK_IMAGE_CREATE_EXTENDED_USAGE_BIT, 1},
      {"mutable+list+loop+input", VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT | VK_IMAGE_USAGE_ATTACHMENT_FEEDBACK_LOOP_BIT_EXT, VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT, 1},
      {"alias", 0, VK_IMAGE_CREATE_ALIAS_BIT, 0}};
  printf("%-24s", "");
  for (unsigned f = 0; f < 5; ++f) printf("%14s", F[f].name);
  puts("   (size in KiB; C compressed, - not, ? cannot be made)");
  for (unsigned w = 0; w < sizeof W / sizeof *W; ++w) {
    if ((W[w].u & VK_IMAGE_USAGE_ATTACHMENT_FEEDBACK_LOOP_BIT_EXT) && !loop) continue;
    printf("%-24s", W[w].name);
    for (unsigned f = 0; f < 5; ++f) {
      VkFormat both[2] = {F[f].f, F[f].other};
      VkImageFormatListCreateInfo list = {VK_STRUCTURE_TYPE_IMAGE_FORMAT_LIST_CREATE_INFO, NULL, 2, both};
      VkImageCreateInfo ci = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, W[w].list ? &list : NULL, W[w].c, VK_IMAGE_TYPE_2D, F[f].f, {780, 1760, 1}, 1, 1,
                              VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_TILING_OPTIMAL, base | W[w].u};
      VkImageFormatProperties ip;
      VkImage im;
      if (vkGetPhysicalDeviceImageFormatProperties(pd, ci.format, ci.imageType, ci.tiling, ci.usage, ci.flags, &ip) || vkCreateImage(dev, &ci, NULL, &im)) {
        printf("%14s", "?");
        continue;
      }
      VkMemoryRequirements mr;
      vkGetImageMemoryRequirements(dev, im, &mr);
      VkImageCompressionPropertiesEXT cp = {VK_STRUCTURE_TYPE_IMAGE_COMPRESSION_PROPERTIES_EXT};
      VkSubresourceLayout2EXT sl = {VK_STRUCTURE_TYPE_SUBRESOURCE_LAYOUT_2_EXT, &cp};
      VkImageSubresource2EXT sr = {VK_STRUCTURE_TYPE_IMAGE_SUBRESOURCE_2_EXT, NULL, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0}};
      layout2(dev, im, &sr, &sl);
      printf("%8llu %s(%x)", (unsigned long long)mr.size / 1024, cp.imageCompressionFlags & VK_IMAGE_COMPRESSION_DISABLED_EXT ? "-" : "C", cp.imageCompressionFlags);
      vkDestroyImage(dev, im, NULL);
    }
    puts("");
  }
  return 0;
}
