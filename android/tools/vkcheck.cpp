// Report the Vulkan 1.3 entry points this process can actually get, with C API only.
#include <dlfcn.h>
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstring>

static void show(PFN_vkGetDeviceProcAddr gdpa, VkDevice dev, const char* name) {
    std::printf("  %-28s %s\n", name, gdpa(dev, name) ? "present" : "NULL");
}

int main() {
    void* lib = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) { std::printf("dlopen failed: %s\n", dlerror()); return 1; }
    auto gipa = reinterpret_cast<PFN_vkGetInstanceProcAddr>(dlsym(lib, "vkGetInstanceProcAddr"));
    if (!gipa) { std::printf("no vkGetInstanceProcAddr\n"); return 1; }
    auto eiv = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(gipa(nullptr, "vkEnumerateInstanceVersion"));
    uint32_t api = VK_API_VERSION_1_0;
    if (eiv) eiv(&api);
    std::printf("loader %u.%u\n", VK_API_VERSION_MAJOR(api), VK_API_VERSION_MINOR(api));

    auto create_instance = reinterpret_cast<PFN_vkCreateInstance>(gipa(nullptr, "vkCreateInstance"));
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance inst = VK_NULL_HANDLE;
    VkResult r = create_instance(&ici, nullptr, &inst);
    std::printf("createInstance(1.3)=%d\n", int(r));
    if (r != VK_SUCCESS) return 1;

    auto epd = reinterpret_cast<PFN_vkEnumeratePhysicalDevices>(gipa(inst, "vkEnumeratePhysicalDevices"));
    uint32_t n = 0;
    epd(inst, &n, nullptr);
    VkPhysicalDevice devs[8]{};
    if (n > 8) n = 8;
    epd(inst, &n, devs);
    std::printf("devices=%u\n", n);
    if (!n) return 1;

    auto ep = reinterpret_cast<PFN_vkGetPhysicalDeviceProperties>(gipa(inst, "vkGetPhysicalDeviceProperties"));
    auto gqfp = reinterpret_cast<PFN_vkGetPhysicalDeviceQueueFamilyProperties>(gipa(inst, "vkGetPhysicalDeviceQueueFamilyProperties"));
    auto cd = reinterpret_cast<PFN_vkCreateDevice>(gipa(inst, "vkCreateDevice"));
    auto gdpa = reinterpret_cast<PFN_vkGetDeviceProcAddr>(gipa(inst, "vkGetDeviceProcAddr"));
    for (uint32_t i = 0; i < n; ++i) {
        VkPhysicalDeviceProperties p{};
        ep(devs[i], &p);
        std::printf("[%u] %s api=%u.%u\n", i, p.deviceName, VK_API_VERSION_MAJOR(p.apiVersion), VK_API_VERSION_MINOR(p.apiVersion));
        uint32_t qn = 0;
        gqfp(devs[i], &qn, nullptr);
        VkQueueFamilyProperties props[16]{};
        if (qn > 16) qn = 16;
        gqfp(devs[i], &qn, props);
        uint32_t fam = UINT32_MAX;
        for (uint32_t q = 0; q < qn; ++q) if (props[q].queueFlags & VK_QUEUE_GRAPHICS_BIT) { fam = q; break; }
        if (fam == UINT32_MAX) continue;
        float prio = 1.0f;
        VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qci.queueFamilyIndex = fam;
        qci.queueCount = 1;
        qci.pQueuePriorities = &prio;
        VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        dci.queueCreateInfoCount = 1;
        dci.pQueueCreateInfos = &qci;
        VkDevice dev = VK_NULL_HANDLE;
        VkResult dr = cd(devs[i], &dci, nullptr, &dev);
        std::printf("createDevice=%d\n", int(dr));
        if (dr != VK_SUCCESS) continue;
        show(gdpa, dev, "vkGetSemaphoreCounterValue");
        show(gdpa, dev, "vkWaitSemaphores");
        show(gdpa, dev, "vkSignalSemaphore");
        show(gdpa, dev, "vkGetBufferDeviceAddress");
        show(gdpa, dev, "vkCmdBeginRendering");
        show(gdpa, dev, "vkCmdEndRendering");
        show(gdpa, dev, "vkCmdPipelineBarrier2");
        show(gdpa, dev, "vkQueueSubmit2");
        show(gdpa, dev, "vkCmdCopyBuffer2");
        show(gdpa, dev, "vkCmdDrawIndirectCount");
        show(gdpa, dev, "vkResetQueryPool");
    }
    return 0;
}
