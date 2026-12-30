from pathlib import Path

root = Path(__file__).resolve().parent.parent

# Drop the private jthread shim from bbnet: the project-wide polyfill now
# supplies these types for every Android translation unit.
p = root / "gpu" / "bbnet" / "include" / "core" / "libraries" / "kernel" / "threads.h"
t = p.read_text(encoding="utf-8")
t = t.replace('#ifdef __ANDROID__\n#include "bbnet/android_thread_compat.h"\n#endif\n', "")
p.write_text(t, encoding="utf-8")

p = root / "gpu" / "CMakeLists.txt"
t = p.read_text(encoding="utf-8")
anchor = "add_compile_options(-fno-omit-frame-pointer)\n"
addition = """add_compile_options(-fno-omit-frame-pointer)
if (ANDROID)
    # NDK libc++ has no jthread/stop_token/atomic_ref: force the project's
    # polyfill plus the atomic_ref shim into every C++ translation unit.
    add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:-include ${CMAKE_CURRENT_SOURCE_DIR}/shim/bb_android_compat.h>")
endif()
"""
if t.count(anchor) != 1:
    raise SystemExit("CMake anchor: %d" % t.count(anchor))
p.write_text(t.replace(anchor, addition, 1), encoding="utf-8")
print("force-included Android C++ compat header")
