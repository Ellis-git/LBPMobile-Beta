// Query the HAL for the critical 1.2/1.3 entry points through both
// vkGetDeviceProcAddr and vkGetInstanceProcAddr, and print the device apiVersion.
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

int main(void) {
    void* hw = dlopen("libhardware.so", RTLD_NOW | RTLD_LOCAL);
    int (*get_module)(const char*, const hw_module_t**) =
        (int (*)(const char*, const hw_module_t**))dlsym(hw, "hw_get_module");
    const hw_module_t* module = NULL;
    if (!get_module || get_module("vulkan", &module) != 0 || !module) { printf("hw_get_module failed\n"); return 1; }
    hw_device_t* dev = NULL;
    if (module->methods->open(module, "vk0", &dev) != 0 || !dev) { printf("HAL open failed\n"); return 1; }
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
    VkPhysicalDeviceProperties props;
    ((PFN_vkGetPhysicalDeviceProperties)gipa(inst, "vkGetPhysicalDeviceProperties"))(pd, &props);
    printf("physical device apiVersion: %u.%u.%u\n", VK_API_VERSION_MAJOR(props.apiVersion),
           VK_API_VERSION_MINOR(props.apiVersion), VK_API_VERSION_PATCH(props.apiVersion));
    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                                   .queueFamilyIndex = 0, .queueCount = 1, .pQueuePriorities = &prio};
    VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                              .queueCreateInfoCount = 1, .pQueueCreateInfos = &qci};
    VkDevice d = VK_NULL_HANDLE;
    if (((PFN_vkCreateDevice)gipa(inst, "vkCreateDevice"))(pd, &dci, NULL, &d) != VK_SUCCESS) {
        printf("CreateDevice failed\n");
        return 1;
    }
    const char* names[] = {
        "vkGetSemaphoreCounterValue", "vkWaitSemaphores", "vkSignalSemaphore",
        "vkCmdBeginRendering", "vkCmdEndRendering", "vkCmdCopyBuffer2",
        "vkGetDeviceImageMemoryRequirements",
    };
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); i++) {
        printf("  %-36s gdpa=%s gipa=%s\n", names[i],
               gdpa(d, names[i]) ? "present" : "NULL",
               gipa(inst, names[i]) ? "present" : "NULL");
    }
    return 0;
}
