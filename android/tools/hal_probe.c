// Open the Android Vulkan HAL directly and list which core device functions it
// actually provides. Tells whether the driver is really 1.2/1.3 capable or only
// reports the host GPU's version.
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <vulkan/vulkan.h>

typedef struct hw_module_t hw_module_t;
typedef struct hw_device_t hw_device_t;
typedef struct hw_module_methods_t {
    int (*open)(const hw_module_t* module, const char* id, hw_device_t** device);
} hw_module_methods_t;
struct hw_module_t {
    uint32_t tag;
    uint16_t module_api_version;
    uint16_t hal_api_version;
    const char* id;
    const char* name;
    const char* author;
    hw_module_methods_t* methods;
    void* dso;
    uint64_t reserved[32 - 7];
};
struct hw_device_t {
    uint32_t tag;
    uint32_t version;
    hw_module_t* module;
    uint64_t reserved[12];
    int (*close)(hw_device_t* device);
};
typedef struct hwvulkan_device_t {
    hw_device_t common;
    PFN_vkEnumerateInstanceExtensionProperties EnumerateInstanceExtensionProperties;
    PFN_vkCreateInstance CreateInstance;
    PFN_vkGetInstanceProcAddr GetInstanceProcAddr;
} hwvulkan_device_t;

static const char* names12[] = {
    "vkGetSemaphoreCounterValue", "vkWaitSemaphores", "vkSignalSemaphore",
    "vkGetBufferDeviceAddress", "vkCmdDrawIndirectCount",
    "vkCmdDrawIndexedIndirectCount", "vkCreateRenderPass2", "vkCmdBeginRenderPass2",
    "vkCmdEndRenderPass2", "vkCmdNextSubpass2", "vkResetQueryPool",
    "vkGetBufferOpaqueCaptureAddress",
};
static const char* names13[] = {
    "vkCmdBeginRendering", "vkCmdEndRendering", "vkCmdPipelineBarrier2",
    "vkQueueSubmit2", "vkCmdWriteTimestamp2", "vkCmdCopyBuffer2", "vkCmdCopyImage2",
    "vkCmdCopyBufferToImage2", "vkCmdCopyImageToBuffer2", "vkCmdBlitImage2",
    "vkCmdResolveImage2", "vkCmdSetEvent2", "vkCmdResetEvent2", "vkCmdWaitEvents2",
    "vkGetDeviceBufferMemoryRequirements", "vkGetDeviceImageMemoryRequirements",
    "vkCreatePrivateDataSlot", "vkSetPrivateData", "vkGetPrivateData",
};
static const char* names11[] = {
    "vkGetPhysicalDeviceFeatures2", "vkGetPhysicalDeviceProperties2",
    "vkGetPhysicalDeviceMemoryProperties2", "vkGetPhysicalDeviceFormatProperties2",
    "vkBindBufferMemory2", "vkBindImageMemory2", "vkGetDeviceGroupPeerMemoryFeatures",
    "vkGetImageMemoryRequirements2", "vkGetBufferMemoryRequirements2",
};

int main(void) {
    void* hw = dlopen("libhardware.so", RTLD_NOW | RTLD_LOCAL);
    if (!hw) { printf("libhardware dlopen: %s\n", dlerror()); return 1; }
    int (*get_module)(const char*, const hw_module_t**) =
        (int (*)(const char*, const hw_module_t**))dlsym(hw, "hw_get_module");
    const hw_module_t* module = NULL;
    if (!get_module || get_module("vulkan", &module) != 0 || !module) {
        printf("hw_get_module failed\n");
        return 1;
    }
    hw_device_t* dev = NULL;
    if (module->methods->open(module, "vk0", &dev) != 0 || !dev) {
        printf("HAL open failed\n");
        return 1;
    }
    hwvulkan_device_t* vk = (hwvulkan_device_t*)dev;
    printf("HAL opened\n");
    VkApplicationInfo app = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_1};
    VkInstanceCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app};
    VkInstance inst = VK_NULL_HANDLE;
    VkResult r = vk->CreateInstance(&ci, NULL, &inst);
    printf("CreateInstance(1.1): %d\n", r);
    if (r != VK_SUCCESS) return 1;
    PFN_vkGetDeviceProcAddr gdpa =
        (PFN_vkGetDeviceProcAddr)vk->GetInstanceProcAddr(inst, "vkGetDeviceProcAddr");
    printf("HAL GetDeviceProcAddr: %s\n", gdpa ? "present" : "NULL");
    if (!gdpa) return 1;
    PFN_vkEnumeratePhysicalDevices epd =
        (PFN_vkEnumeratePhysicalDevices)vk->GetInstanceProcAddr(inst, "vkEnumeratePhysicalDevices");
    uint32_t n = 0;
    epd(inst, &n, NULL);
    VkPhysicalDevice pd = VK_NULL_HANDLE;
    epd(inst, &n, &pd);
    printf("physical devices: %u\n", n);
    PFN_vkCreateDevice cd =
        (PFN_vkCreateDevice)vk->GetInstanceProcAddr(inst, "vkCreateDevice");
    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                                   .queueFamilyIndex = 0, .queueCount = 1, .pQueuePriorities = &prio};
    VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                              .queueCreateInfoCount = 1, .pQueueCreateInfos = &qci};
    VkDevice d = VK_NULL_HANDLE;
    r = cd(pd, &dci, NULL, &d);
    printf("CreateDevice: %d\n", r);
    if (r != VK_SUCCESS) return 1;
    int p11 = 0, p12 = 0, p13 = 0, n12 = sizeof(names12) / sizeof(*names12),
        n13 = sizeof(names13) / sizeof(*names13), n11 = sizeof(names11) / sizeof(*names11);
    for (int i = 0; i < n11; i++) if (gdpa(d, names11[i])) p11++;
    printf("--- 1.2 functions (the HAL's GetDeviceProcAddr) ---\n");
    for (int i = 0; i < n12; i++) {
        int ok = gdpa(d, names12[i]) != NULL;
        p12 += ok;
        printf("  %-32s %s\n", names12[i], ok ? "present" : "NULL");
    }
    printf("--- 1.3 functions ---\n");
    for (int i = 0; i < n13; i++) {
        int ok = gdpa(d, names13[i]) != NULL;
        p13 += ok;
        printf("  %-32s %s\n", names13[i], ok ? "present" : "NULL");
    }
    printf("SUMMARY: 1.1 %d/%d, 1.2 %d/%d, 1.3 %d/%d\n", p11, n11, p12, n12, p13, n13);
    return 0;
}
