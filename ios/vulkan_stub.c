/* Placeholder for libvulkan.a in the iOS prefix.
 *
 * bbgpu never links Vulkan entry points: vk_platform.cpp resolves every call
 * through vkGetInstanceProcAddr (SDL's getProcAddress), and imgui builds with
 * IMGUI_IMPL_VULKAN_NO_PROTOTYPES. find_package(Vulkan) still wants a library
 * file for Vulkan::Vulkan (used only by EXCLUDE_FROM_ALL test targets), so this
 * dummy archive satisfies the configure step; the real runtime on a device is
 * MoltenVK, loaded dynamically.
 */
void bb_ios_vulkan_stub(void) {}
