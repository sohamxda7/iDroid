# SPDX-License-Identifier: GPL-3.0-or-later
# diag-shim.py vulkan_shim.c: a diagnostic, never for upstream. The shim says which image view handles the driver gives out again
# with another format, and tests what hangs on them: IDROID_DIAG_KEEP_VIEWS=1 destroys no view, IDROID_DIAG_RELEASE_POOLS=1
# has every reset of a command pool release its memory. Loaded where IDROID_VULKAN_HIDE_EXTENSIONS is set (to any name).
import sys
p = sys.argv[1]; s = open(p, encoding='utf-8').read()
a = '''__attribute__((visibility("default"))) PFN_vkVoidFunction VKAPI_CALL
vkGetInstanceProcAddr('''
b = '''static PFN_vkGetDeviceProcAddr diag_target;
static PFN_vkCreateImageView diag_create_view;
static PFN_vkDestroyImageView diag_destroy_view;
static PFN_vkResetCommandPool diag_reset_pool;
static pthread_mutex_t diag_lock = PTHREAD_MUTEX_INITIALIZER;
enum { DIAG_SLOTS = 1 << 16 };
static struct { VkImageView view; VkFormat format; } diag_seen[DIAG_SLOTS];
static unsigned diag_created, diag_again, diag_other;

static VkResult VKAPI_CALL diag_vkCreateImageView(VkDevice d, const VkImageViewCreateInfo* info,
                                                  const VkAllocationCallbacks* alloc, VkImageView* out) {
    VkResult r = diag_create_view(d, info, alloc, out);
    if (r != VK_SUCCESS) return r;
    pthread_mutex_lock(&diag_lock);
    unsigned at = (unsigned)(((uint64_t)*out * 0x9e3779b97f4a7c15ull) >> 48), step = 0;
    while (step < 64 && diag_seen[at].view && diag_seen[at].view != *out) at = (at + 1) % DIAG_SLOTS, step++;
    if (diag_seen[at].view == *out) {
        diag_again++;
        if (diag_seen[at].format != info->format && ++diag_other <= 40)
            fprintf(stderr, "diag: view %llx again: format %d, was %d\\n", (unsigned long long)*out, info->format,
                    diag_seen[at].format);
    }
    diag_seen[at].view = *out;
    diag_seen[at].format = info->format;
    if (++diag_created % 500 == 0)
        fprintf(stderr, "diag: %u views made, %u with a handle seen before, %u of those with another format\\n",
                diag_created, diag_again, diag_other);
    pthread_mutex_unlock(&diag_lock);
    return r;
}

static void VKAPI_CALL diag_vkDestroyImageView(VkDevice d, VkImageView view, const VkAllocationCallbacks* alloc) {
    static int keep = -1;
    if (keep < 0) fprintf(stderr, "diag: views are %s\\n", (keep = getenv("IDROID_DIAG_KEEP_VIEWS") != NULL) ? "kept" : "destroyed");
    if (!keep) diag_destroy_view(d, view, alloc);
}

static VkResult VKAPI_CALL diag_vkResetCommandPool(VkDevice d, VkCommandPool pool, VkCommandPoolResetFlags flags) {
    static int release = -1;
    if (release < 0) fprintf(stderr, "diag: pools are %s\\n", (release = getenv("IDROID_DIAG_RELEASE_POOLS") != NULL) ? "released" : "as they were");
    return diag_reset_pool(d, pool, release ? VK_COMMAND_POOL_RESET_RELEASE_RESOURCES_BIT : flags);
}

static PFN_vkVoidFunction VKAPI_CALL diag_vkGetDeviceProcAddr(VkDevice d, const char* name) {
    PFN_vkVoidFunction fn = diag_target(d, name);
    if (!fn || !name) return fn;
    if (!strcmp(name, "vkCreateImageView")) return diag_create_view = (PFN_vkCreateImageView)fn, (PFN_vkVoidFunction)diag_vkCreateImageView;
    if (!strcmp(name, "vkDestroyImageView")) return diag_destroy_view = (PFN_vkDestroyImageView)fn, (PFN_vkVoidFunction)diag_vkDestroyImageView;
    if (!strcmp(name, "vkResetCommandPool")) return diag_reset_pool = (PFN_vkResetCommandPool)fn, (PFN_vkVoidFunction)diag_vkResetCommandPool;
    return fn;
}

''' + a
assert s.count(a) == 1; s = s.replace(a, b)
a = '''    if (hidden_extension_count > 0 && fn && name &&
'''
b = '''    if (fn && name && strcmp(name, "vkGetDeviceProcAddr") == 0) {
        diag_target = (PFN_vkGetDeviceProcAddr)fn;
        return (PFN_vkVoidFunction)diag_vkGetDeviceProcAddr;
    }
''' + a
assert s.count(a) == 1; s = s.replace(a, b)
open(p, 'w', encoding='utf-8', newline='\n').write(s)
