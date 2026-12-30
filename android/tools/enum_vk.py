import ctypes, sys
vk = ctypes.CDLL(r"C:\Users\pc\AppData\Local\Android\Sdk\emulator\lib64\vulkan\vulkan-1.dll")
vk.vkGetPhysicalDeviceProperties.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
vk.vkEnumerateDeviceExtensionProperties.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_uint32), ctypes.c_void_p]
print("loader loaded", flush=True)
ver = ctypes.c_uint32(0)
r = vk.vkEnumerateInstanceVersion(ctypes.byref(ver))
print("instance version", r, hex(ver.value), flush=True)

class AppInfo(ctypes.Structure):
    _fields_ = [("sType", ctypes.c_int), ("pNext", ctypes.c_void_p), ("pAppName", ctypes.c_char_p),
                ("appVersion", ctypes.c_uint32), ("pEngineName", ctypes.c_char_p),
                ("engineVersion", ctypes.c_uint32), ("apiVersion", ctypes.c_uint32)]

class CreateInfo(ctypes.Structure):
    _fields_ = [("sType", ctypes.c_int), ("pNext", ctypes.c_void_p), ("flags", ctypes.c_uint32),
                ("pAppInfo", ctypes.POINTER(AppInfo)), ("enabledLayerCount", ctypes.c_uint32),
                ("ppEnabledLayerNames", ctypes.c_void_p), ("enabledExtCount", ctypes.c_uint32),
                ("ppEnabledExtNames", ctypes.c_void_p)]

app = AppInfo(1, None, b"enumtest", 1, b"none", 1, ver.value)
ci = CreateInfo(1, None, 0, ctypes.pointer(app), 0, None, 0, None)
inst = ctypes.c_void_p(0)
print("creating instance...", flush=True)
r = vk.vkCreateInstance(ctypes.byref(ci), None, ctypes.byref(inst))
print("create instance result", r, "inst", inst, flush=True)

cnt = ctypes.c_uint32(0)
print("enumerating devices (count)...", flush=True)
r = vk.vkEnumeratePhysicalDevices(inst, ctypes.byref(cnt), None)
print("count result", r, "count", cnt.value, flush=True)
devs = (ctypes.c_void_p * 8)()
r = vk.vkEnumeratePhysicalDevices(inst, ctypes.byref(cnt), devs)
print("enum result", r, flush=True)

class Props(ctypes.Structure):
    _fields_ = [("apiVersion", ctypes.c_uint32), ("driverVersion", ctypes.c_uint32),
                ("vendorID", ctypes.c_uint16), ("deviceID", ctypes.c_uint16),
                ("deviceType", ctypes.c_int), ("name", ctypes.c_char * 256),
                ("pipelineCacheUUID", ctypes.c_ubyte * 16),
                ("limits", ctypes.c_ubyte * 4096), ("sparseProps", ctypes.c_ubyte * 32)]

for i in range(min(cnt.value, 8)):
    p = Props()
    print("props for device", i, hex(devs[i]), flush=True)
    vk.vkGetPhysicalDeviceProperties(ctypes.c_void_p(devs[i]), ctypes.byref(p))
    print(i, p.name.decode(), "api", hex(p.apiVersion), "type", p.deviceType, flush=True)
    ecnt = ctypes.c_uint32(0)
    r = vk.vkEnumerateDeviceExtensionProperties(ctypes.c_void_p(devs[i]), None, ctypes.byref(ecnt), None)
    print(i, "ext count result", r, ecnt.value, flush=True)
print("DONE props", flush=True)

# Features2 chain test: Features2 -> Vulkan13Features (sType 53)
import ctypes as C
Feat = C.c_ubyte * 256
f2 = Feat()
v13 = Feat()
C.cast(f2, C.POINTER(C.c_int))[0] = 47
C.cast(v13, C.POINTER(C.c_int))[0] = 53
C.cast(f2, C.POINTER(C.c_void_p))[1] = C.addressof(v13)
vk.vkGetPhysicalDeviceFeatures2.argtypes = [C.c_void_p, C.c_void_p]
print("calling vkGetPhysicalDeviceFeatures2 (Vulkan13 chain)...", flush=True)
r = vk.vkGetPhysicalDeviceFeatures2(C.c_void_p(devs[0]), C.addressof(f2))
print("features2 result", r, flush=True)
print("v13 first dwords:", [hex(x) for x in C.cast(v13, C.POINTER(C.c_uint32) * 8)[0][:8]], flush=True)
print("ALL DONE", flush=True)
