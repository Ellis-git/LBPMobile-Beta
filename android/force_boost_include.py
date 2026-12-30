from pathlib import Path

root = Path(__file__).resolve().parent.parent
old = " -isystem C:/msys64/clang64/include"
new = ""

# Generated ninja files in our own out/android build tree: drop the stale Win32
# include path that CMake cached from the first Boost discovery.
p = root / "out" / "android" / "gpu" / "build.ninja"
t = p.read_text(encoding="utf-8")
print("build.ninja occurrences:", t.count(old))
p.write_text(t.replace(old, new), encoding="utf-8")

# Make reconfiguration produce the same thing: the Android build must never
# inherit the host compiler's Win32 headers from Boost discovery.
p = root / "gpu" / "CMakeLists.txt"
t = p.read_text(encoding="utf-8")
anchor = "elseif (ANDROID)\n    # lbppc (Android): SDLActivity dlopens"
fix = """elseif (ANDROID)
    # Boost discovery can cache the host's Win32 header directory; the Android
    # build must only see the portable Boost headers in CMAKE_PREFIX_PATH.
    foreach(boost_target Boost::headers Boost::boost)
        if(TARGET ${boost_target})
            set_property(TARGET ${boost_target} PROPERTY INTERFACE_INCLUDE_DIRECTORIES
                "${CMAKE_PREFIX_PATH}/include")
        endif()
    endforeach()
    # lbppc (Android): SDLActivity dlopens"""
if t.count(anchor) != 1:
    raise SystemExit("CMake anchor: %d" % t.count(anchor))
p.write_text(t.replace(anchor, fix, 1), encoding="utf-8")
print("CMakeLists patched")
