p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\probe.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep("""    void *frames[32];
    int depth = backtrace(frames, 32);""",
"""#if !defined(__ANDROID__) || __ANDROID_API__ >= 33
    void *frames[32];
    int depth = backtrace(frames, 32);
#else
    void *frames[32];
    int depth = 0; /* bionic only declares backtrace() from API 33 */
#endif""")
rep("""    mallopt(M_ARENA_MAX,1);
    mallopt(M_MMAP_THRESHOLD,32*1024*1024);""",
"""#ifndef __ANDROID__ /* glibc mallopt knobs; bionic has neither constant */
    mallopt(M_ARENA_MAX,1);
    mallopt(M_MMAP_THRESHOLD,32*1024*1024);
#endif""")
rep("""        runtime_content_scan_dlc(app0);
""", "")
rep("""        Lbp3GpuConfig gpu={title,serial,user_dir ? user_dir : "user",(uint32_t)sdk,attributes,1920,1080};""",
"""        BbGpuConfig gpu={title,serial,user_dir ? user_dir : "user",(uint32_t)sdk,attributes,1920,1080};""")
rep("""        if (lbp3gpu_init(&gpu)) fail("GPU initialization failed");""",
"""        if (bbgpu_init(&gpu)) fail("GPU initialization failed");
        { /* the menu's Trophies/Players pages read the runtime through these (lbp3gpu.h) */
            Lbp3RuntimeServices services={runtime_trophy_count,runtime_trophy_get,runtime_pad_player,runtime_file_user_dir};
            lbp3gpu_set_runtime(&services);
        }""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
