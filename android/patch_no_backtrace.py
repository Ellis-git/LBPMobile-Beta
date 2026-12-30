from pathlib import Path

root = Path(__file__).resolve().parent.parent

p = root / "src" / "probe.c"
t = p.read_text(encoding="utf-8")
start = "    /* Host call chain (frames with unwind info; guest frames end it). */"
end = "    _exit(128 + sig);"
i, j = t.find(start), t.find(end, t.find(start))
if i < 0 or j < 0 or t.count(start) != 1:
    raise SystemExit("probe.c anchors: %d %d" % (i, j))
new = """#ifndef __ANDROID__
    /* Host call chain (frames with unwind info; guest frames end it). bionic has no
       glibc backtrace(); the RIP and guest offset above still identify a fault. */
    void *frames[32];
    int depth = backtrace(frames, 32);
    for (int i = 2; i < depth; ++i) {
        if (dladdr(frames[i], &where) && where.dli_fname)
            snprintf(line, sizeof(line), "  #%d %s+0x%lx (%s)\\n", i, where.dli_fname,
                     (unsigned long)((uintptr_t)frames[i] - (uintptr_t)where.dli_fbase), where.dli_sname ? where.dli_sname : "?");
        else
            snprintf(line, sizeof(line), "  #%d %p\\n", i, frames[i]);
        ssize_t written_=write(2, line, strlen(line)); (void)written_;
    }
#endif
"""
p.write_text(t[:i] + new + t[j:], encoding="utf-8")

p = root / "gpu" / "CMakeLists.txt"
t = p.read_text(encoding="utf-8")
old = "    # Clang's set-but-unused global warning on the runtime's diagnostic counters.\n    target_compile_options(main PRIVATE -Wno-unused-but-set-global)\n"
if t.count(old) != 1:
    raise SystemExit("CMake anchor: %d" % t.count(old))
p.write_text(t.replace(old, "", 1), encoding="utf-8")
print("guarded glibc backtrace() on Android and removed the unsupported warning flag")
