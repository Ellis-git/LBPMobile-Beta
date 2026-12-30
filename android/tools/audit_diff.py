import difflib, os

ROOT = r"C:\Users\pc\Desktop\LBPMobile-androidfiles"
UP = os.path.join(ROOT, "android", "tools", "upstream")

pairs = [
    ("src/probe.c", os.path.join(ROOT, "android", "tools", "probe_upstream.c")),
    ("src/runtime_lowalloc.c", None),
    ("src/runtime_thread.c", None),
    ("src/runtime.h", None),
    ("gpu/shadps4/video_core/renderer_vulkan/vk_instance.cpp", None),
    ("gpu/shadps4/video_core/renderer_vulkan/vk_platform.h", None),
    ("gpu/shadps4/video_core/renderer_vulkan/vk_platform.cpp", None),
    ("gpu/shadps4/video_core/renderer_vulkan/vk_scheduler.cpp", None),
    ("gpu/shadps4/video_core/renderer_vulkan/vk_semaphore.cpp", None),
    ("gpu/shadps4/video_core/renderer_vulkan/vk_resource_pool.cpp", None),
    ("gpu/shadps4/video_core/renderer_vulkan/vk_swapchain.cpp", None),
    ("gpu/shadps4/video_core/renderer_vulkan/vk_presenter.cpp", None),
    ("gpu/shim/window.cpp", None),
    ("gpu/shadps4/common/path_util.cpp", None),
]

for rel, up_path in pairs:
    cur = os.path.join(ROOT, rel)
    if up_path is None:
        up_path = os.path.join(UP, os.path.basename(rel))
    a = open(up_path, encoding="utf-8", errors="ignore").read().splitlines()
    b = open(cur, encoding="utf-8", errors="ignore").read().splitlines()
    sm = difflib.SequenceMatcher(a=a, b=b, autojunk=False)
    ops = [o for o in sm.get_opcodes() if o[0] != "equal"]
    adds = sum(o[4] - o[3] for o in ops)
    dels = sum(o[2] - o[1] for o in ops)
    print(f"== {rel}: upstream {len(a)} lines, ours {len(b)} lines, hunks {len(ops)}, +{adds}/-{dels}")
    for tag, i1, i2, j1, j2 in ops[:14]:
        print(f"   {tag} up@{i1+1}..{i2} ours@{j1+1}..{j2}")
        for ln in a[i1:i2][:3]:
            print(f"     - {ln.strip()[:150]}")
        for ln in b[j1:j2][:3]:
            print(f"     + {ln.strip()[:150]}")
    if len(ops) > 14:
        print(f"   ... {len(ops)-14} more hunks")
