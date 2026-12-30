// HAL -> ICD adapter for Vulkan.
//
// Modern Vulkan loaders expect a driver to export the ICD interface
// (vk_icdNegotiateLoaderICDInterfaceVersion / vk_icdGetInstanceProcAddr).
// Android's Vulkan driver is a HAL module (hwvulkan_device_t behind
// hw_get_module), so this adapter exposes the ICD interface and forwards
// everything to the HAL. It lets a full Vulkan loader run in places where the
// platform's loader is older than the driver (the API-31 emulator caps the
// instance at Vulkan 1.1 although gfxstream supports 1.3).
#include <dlfcn.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <vulkan/vulkan.h>

// ---- Android HAL ABI (hardware/libhardware include/hardware/hardware.h) ----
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
// hwvulkan.h: the Vulkan HAL device (fields as initialized by AOSP's stubhal.cpp).
typedef struct hwvulkan_device_t {
    hw_device_t common;
    PFN_vkEnumerateInstanceExtensionProperties EnumerateInstanceExtensionProperties;
    PFN_vkCreateInstance CreateInstance;
    PFN_vkGetInstanceProcAddr GetInstanceProcAddr;
} hwvulkan_device_t;

#define HWVULKAN_HARDWARE_MODULE_ID "vulkan"
#define HWVULKAN_DEVICE_0 "vk0"

static hwvulkan_device_t* g_device;
static pthread_once_t g_once = PTHREAD_ONCE_INIT;

static void load_device(void) {
    void* lib = dlopen("libhardware.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        fprintf(stderr, "hal adapter: libhardware: %s\n", dlerror());
        return;
    }
    int (*get_module)(const char*, const hw_module_t**) =
        (int (*)(const char*, const hw_module_t**))dlsym(lib, "hw_get_module");
    if (!get_module) {
        fprintf(stderr, "hal adapter: no hw_get_module\n");
        return;
    }
    const hw_module_t* module = NULL;
    int err = get_module(HWVULKAN_HARDWARE_MODULE_ID, &module);
    if (err != 0 || !module) {
        fprintf(stderr, "hal adapter: hw_get_module failed: %d\n", err);
        return;
    }
    hw_device_t* dev = NULL;
    err = module->methods->open(module, HWVULKAN_DEVICE_0, &dev);
    if (err != 0 || !dev) {
        fprintf(stderr, "hal adapter: HAL open failed: %d\n", err);
        return;
    }
    g_device = (hwvulkan_device_t*)dev;
    fprintf(stderr, "hal adapter: Vulkan HAL open\n");
}

static hwvulkan_device_t* Device(void) {
    pthread_once(&g_once, load_device);
    return g_device;
}

VKAPI_ATTR VkResult VKAPI_CALL vk_icdNegotiateLoaderICDInterfaceVersion(uint32_t* pSupportedVersion) {
    // Interface 5: full Vulkan support from the loader's point of view. The
    // physical-device function lookup below returns NULL (HAL handles devices).
    if (*pSupportedVersion > 5) *pSupportedVersion = 5;
    return VK_SUCCESS;
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vk_icdGetPhysicalDeviceProcAddr(VkInstance instance, const char* pName) {
    (void)instance;
    (void)pName;
    return NULL;
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vk_icdGetInstanceProcAddr(VkInstance instance, const char* pName) {
    hwvulkan_device_t* dev = Device();
    if (!dev) return NULL;
    if (strcmp(pName, "vkGetInstanceProcAddr") == 0) {
        return (PFN_vkVoidFunction)vk_icdGetInstanceProcAddr;
    }
    if (strcmp(pName, "vkCreateInstance") == 0) {
        return (PFN_vkVoidFunction)dev->CreateInstance;
    }
    if (strcmp(pName, "vkEnumerateInstanceExtensionProperties") == 0) {
        return (PFN_vkVoidFunction)dev->EnumerateInstanceExtensionProperties;
    }
    return dev->GetInstanceProcAddr(instance, pName);
}
