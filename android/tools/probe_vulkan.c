// Probe a Vulkan loader: reports the instance version and enumerates devices.
// Usage: LD_LIBRARY_PATH=<dir with libvulkan.so> VK_DRIVER_FILES=/vendor/lib64/hw/vulkan.ranchu.so ./probe_vulkan
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan.h>

int main(void) {
    const char *icd = getenv("PROBE_ICD");
    if (icd && icd[0]) {
        // Talk to the ICD directly, the way a loader does.
        void *il = dlopen(icd, RTLD_NOW | RTLD_LOCAL);
        if (!il) { printf("ICD dlopen failed: %s\n", dlerror()); return 1; }
        PFN_vkGetInstanceProcAddr igipa =
            (PFN_vkGetInstanceProcAddr)dlsym(il, "vk_icdGetInstanceProcAddr");
        if (!igipa) igipa = (PFN_vkGetInstanceProcAddr)dlsym(il, "vkGetInstanceProcAddr");
        if (!igipa) { printf("ICD has no vk_icdGetInstanceProcAddr\n"); return 1; }
        PFN_vkEnumerateInstanceVersion ieiv =
            (PFN_vkEnumerateInstanceVersion)igipa(NULL, "vkEnumerateInstanceVersion");
        uint32_t iver = VK_API_VERSION_1_0;
        if (ieiv) ieiv(&iver);
        printf("ICD instance version: %u.%u.%u\n", VK_API_VERSION_MAJOR(iver),
               VK_API_VERSION_MINOR(iver), VK_API_VERSION_PATCH(iver));
        PFN_vkEnumerateInstanceExtensionProperties ieep =
            (PFN_vkEnumerateInstanceExtensionProperties)igipa(NULL, "vkEnumerateInstanceExtensionProperties");
        uint32_t en = 0;
        ieep(NULL, &en, NULL);
        VkExtensionProperties exts[64];
        if (en > 64) en = 64;
        ieep(NULL, &en, exts);
        for (uint32_t i = 0; i < en; i++) printf("  ext: %s\n", exts[i].extensionName);
        PFN_vkCreateInstance icreate = (PFN_vkCreateInstance)igipa(NULL, "vkCreateInstance");
        VkApplicationInfo iapp = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_3};
        VkInstanceCreateInfo ici = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &iapp};
        VkInstance iinst = VK_NULL_HANDLE;
        VkResult ir = icreate(&ici, NULL, &iinst);
        printf("ICD createInstance(1.3, no ext): %d\n", ir);
        return 0;
    }
    void *lib = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) { printf("dlopen failed: %s\n", dlerror()); return 1; }
    PFN_vkGetInstanceProcAddr gipa = (PFN_vkGetInstanceProcAddr)dlsym(lib, "vkGetInstanceProcAddr");
    if (!gipa) { printf("no vkGetInstanceProcAddr\n"); return 1; }
    PFN_vkEnumerateInstanceVersion eiv = (PFN_vkEnumerateInstanceVersion)gipa(NULL, "vkEnumerateInstanceVersion");
    uint32_t ver = VK_API_VERSION_1_0;
    if (eiv) { eiv(&ver); }
    printf("instance version: %u.%u.%u\n", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver), VK_API_VERSION_PATCH(ver));
    PFN_vkCreateInstance create = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");
    uint32_t request = ver < VK_API_VERSION_1_3 ? ver : VK_API_VERSION_1_3;
    const char *api_env = getenv("PROBE_API");
    if (api_env && api_env[0]) {
        unsigned maj = 1, min = (unsigned)atoi(api_env);
        request = VK_MAKE_API_VERSION(0, maj, min, 0);
    }
    printf("requesting api %u.%u\n", VK_API_VERSION_MAJOR(request), VK_API_VERSION_MINOR(request));
    VkApplicationInfo app = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = request};
    const char *drv = getenv("VK_DRIVER_FILES");
    printf("VK_DRIVER_FILES=%s\n", drv ? drv : "(unset)");
    VkInstanceCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app};
    VkInstance inst = VK_NULL_HANDLE;
    VkResult r = create(&ci, NULL, &inst);
    printf("createInstance: %d\n", r);
    if (r != VK_SUCCESS) return 1;
    PFN_vkEnumeratePhysicalDevices epd = (PFN_vkEnumeratePhysicalDevices)gipa(inst, "vkEnumeratePhysicalDevices");
    uint32_t n = 0;
    epd(inst, &n, NULL);
    printf("physical devices: %u\n", n);
    VkPhysicalDevice devs[8];
    if (n > 8) n = 8;
    epd(inst, &n, devs);
    PFN_vkGetPhysicalDeviceProperties gpp = (PFN_vkGetPhysicalDeviceProperties)gipa(inst, "vkGetPhysicalDeviceProperties");
    for (uint32_t i = 0; i < n; i++) {
        VkPhysicalDeviceProperties p;
        gpp(devs[i], &p);
        printf("  [%u] %s api=%u.%u.%u\n", i, p.deviceName, VK_API_VERSION_MAJOR(p.apiVersion),
               VK_API_VERSION_MINOR(p.apiVersion), VK_API_VERSION_PATCH(p.apiVersion));
    }
    if (n == 0) return 0;
    PFN_vkCreateDevice cd = (PFN_vkCreateDevice)gipa(inst, "vkCreateDevice");
    PFN_vkGetDeviceProcAddr gdpa =
        (PFN_vkGetDeviceProcAddr)gipa(inst, "vkGetDeviceProcAddr");
    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                                   .queueFamilyIndex = 0,
                                   .queueCount = 1,
                                   .pQueuePriorities = &prio};
    VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                              .queueCreateInfoCount = 1,
                              .pQueueCreateInfos = &qci};
    VkDevice vdev = VK_NULL_HANDLE;
    VkResult dr = cd(devs[0], &dci, NULL, &vdev);
    printf("createDevice: %d\n", dr);
    if (dr != VK_SUCCESS) return 0;
    const char *names[] = {
        "vkGetSemaphoreCounterValue", "vkWaitSemaphores", "vkSignalSemaphore",
        "vkGetBufferDeviceAddress", "vkCmdBeginRendering", "vkCmdEndRendering",
        "vkCmdPipelineBarrier2", "vkQueueSubmit2", "vkCmdCopyBuffer2",
        "vkCmdDrawIndirectCount", "vkResetQueryPool",
    };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        printf("  %-28s %s\n", names[i], gdpa(vdev, names[i]) ? "present" : "NULL");
    }
    return 0;
}
