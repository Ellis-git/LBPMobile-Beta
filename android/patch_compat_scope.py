from pathlib import Path
p = Path(__file__).resolve().parent.parent / "gpu" / "CMakeLists.txt"
t = p.read_text(encoding="utf-8")

old = '''if (ANDROID)
    # NDK libc++ has no jthread/stop_token/atomic_ref: force the project's
    # polyfill plus the atomic_ref shim into every C++ translation unit.
    add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:-include ${CMAKE_CURRENT_SOURCE_DIR}/shim/bb_android_compat.h>")
endif()
'''
if t.count(old) != 1:
    raise SystemExit("global anchor: %d" % t.count(old))
t = t.replace(old, "", 1)

anchor = '''elseif (ANDROID)
    # Boost discovery can cache the host's Win32 header directory;'''
new = '''elseif (ANDROID)
    # NDK libc++ has no jthread/stop_token/atomic_ref: force the project's
    # polyfill into C++20/23 targets only (FSR's C++17 sources do not use them).
    foreach(bb_target bbgpu bbnet sirit)
        if(TARGET ${bb_target})
            target_compile_options(${bb_target} PRIVATE
                "$<$<COMPILE_LANGUAGE:CXX>:SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/shim/bb_android_compat.h>")
        endif()
    endforeach()
    # Boost discovery can cache the host's Win32 header directory;'''
if t.count(anchor) != 1:
    raise SystemExit("branch anchor: %d" % t.count(anchor))
p.write_text(t.replace(anchor, new, 1), encoding="utf-8")
print("compat header scoped to C++20/23 targets")
