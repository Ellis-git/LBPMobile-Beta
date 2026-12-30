// Probe the Android Vulkan HAL for its extension list and the promoted-extension
// (KHR/EXT) aliases of Vulkan 1.2/1.3 functionality.
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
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

static const char* alias_names[] = {
    // 1.2 promoted
    "vkGetSemaphoreCounterValueKHR", "vkWaitSemaphoresKHR", "vkSignalSemaphoreKHR",
    "vkGetBufferDeviceAddressKHR", "vkCmdDrawIndirectCountKHR",
    "vkCmdDrawIndexedIndirectCountKHR", "vkCreateRenderPass2KHR", "vkCmdBeginRenderPass2KHR",
    "vkCmdEndRenderPass2KHR", "vkCmdNextSubpass2KHR", "vkResetQueryPoolEXT",
    "vkGetBufferOpaqueCaptureAddressKHR",
    // 1.3 promoted
    "vkCmdBeginRenderingKHR", "vkCmdEndRenderingKHR", "vkCmdPipelineBarrier2KHR",
    "vkQueueSubmit2KHR", "vkCmdWriteTimestamp2KHR", "vkCmdCopyBuffer2KHR", "vkCmdCopyImage2KHR",
    "vkCmdCopyBufferToImage2KHR", "vkCmdCopyImageToBuffer2KHR", "vkCmdBlitImage2KHR",
    "vkCmdResolveImage2KHR", "vkCmdSetEvent2KHR", "vkCmdResetEvent2KHR", "vkCmdWaitEvents2KHR",
    "vkGetDeviceBufferMemoryRequirementsKHR", "vkGetDeviceImageMemoryRequirementsKHR",
    "vkCreatePrivateDataSlotEXT", "vkSetPrivateDataEXT", "vkGetPrivateDataEXT",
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
    VkApplicationInfo app = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_1};
    VkInstanceCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app};
    VkInstance inst = VK_NULL_HANDLE;
    if (vk->CreateInstance(&ci, NULL, &inst) != VK_SUCCESS) { printf("CreateInstance failed\n"); return 1; }
    PFN_vkGetInstanceProcAddr gipa = vk->GetInstanceProcAddr;
    PFN_vkGetDeviceProcAddr gdpa = (PFN_vkGetDeviceProcAddr)gipa(inst, "vkGetDeviceProcAddr");
    PFN_vkEnumeratePhysicalDevices epd = (PFN_vkEnumeratePhysicalDevices)gipa(inst, "vkEnumeratePhysicalDevices");
    uint32_t n = 0;
    epd(inst, &n, NULL);
    VkPhysicalDevice pd = VK_NULL_HANDLE;
    epd(inst, &n, &pd);
    PFN_vkEnumerateDeviceExtensionProperties edep =
        (PFN_vkEnumerateDeviceExtensionProperties)gipa(inst, "vkEnumerateDeviceExtensionProperties");
    uint32_t en = 0;
    edep(pd, NULL, &en, NULL);
    printf("device extensions: %u\n", en);
    VkExtensionProperties* exts = calloc(en, sizeof(*exts));
    edep(pd, NULL, &en, exts);
    for (uint32_t i = 0; i < en; i++) printf("  %s\n", exts[i].extensionName);
    // enable every extension the driver lists
    const char** names = calloc(en, sizeof(char*));
    for (uint32_t i = 0; i < en; i++) names[i] = exts[i].extensionName;
    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                                   .queueFamilyIndex = 0, .queueCount = 1, .pQueuePriorities = &prio};
    VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                              .queueCreateInfoCount = 1, .pQueueCreateInfos = &qci,
                              .enabledExtensionCount = en, .ppEnabledExtensionNames = names};
    VkDevice d = VK_NULL_HANDLE;
    VkResult r = ((PFN_vkCreateDevice)gipa(inst, "vkCreateDevice"))(pd, &dci, NULL, &d);
    printf("CreateDevice(all extensions): %d\n", r);
    if (r != VK_SUCCESS) return 1;
    printf("--- alias entry points after enabling all extensions ---\n");
    int present = 0;
    for (size_t i = 0; i < sizeof(alias_names) / sizeof(*alias_names); i++) {
        int ok = gdpa(d, alias_names[i]) != NULL;
        present += ok;
        printf("  %-36s %s\n", alias_names[i], ok ? "present" : "NULL");
    }
    printf("SUMMARY: %d/%zu aliases present\n", present, sizeof(alias_names) / sizeof(*alias_names));
    return 0;
}
