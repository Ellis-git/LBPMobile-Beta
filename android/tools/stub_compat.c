// Stubs for UI-side symbols the API-36 Vulkan driver references but that this
// old system's libraries don't provide. They are irrelevant to GPU capability.
#include <stdint.h>

uint32_t AHardwareBuffer_getDataSpace(void* buffer) {
    (void)buffer;
    return 0;
}
