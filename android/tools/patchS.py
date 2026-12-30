import shutil
shutil.copy(r'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\tools\probe_upstream.c',
            r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\probe.c')

p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\probe.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep('\nint main(int argc, char **argv) {', '\nint lbppc_game_main(int argc, char **argv) {')
rep('#include "gpu/lbp3gpu.h" /* lbp3gpu_set_runtime (merge M-R7) */',
"""#include "gpu/lbp3gpu.h" /* lbp3gpu_set_runtime (merge M-R7) */
#if defined(__ANDROID__)
/* Android: the launcher menu (runtime_launcher_menu.c) owns SDL_main; the game entry below
   is lbppc_game_main, called by the launcher's Play button once its window is down. */
int lbpmobile_launcher_main(int argc, char *argv[]);
int SDL_main(int argc, char *argv[]) { return lbpmobile_launcher_main(argc, argv); }
#endif""")
rep("""    mallopt(M_ARENA_MAX,1);
    mallopt(M_MMAP_THRESHOLD,32*1024*1024);""",
"""#ifndef __ANDROID__ /* glibc mallopt knobs; bionic has neither constant */
    mallopt(M_ARENA_MAX,1);
    mallopt(M_MMAP_THRESHOLD,32*1024*1024);
#endif""")
rep("""    void *frames[32];
    int depth = backtrace(frames, 32);""",
"""#if !defined(__ANDROID__) || __ANDROID_API__ >= 33
    void *frames[32];
    int depth = backtrace(frames, 32);
#else
    void *frames[32];
    int depth = 0; /* bionic only declares backtrace() from API 33 */
#endif""")
s = s.rstrip() + """
#ifndef __ANDROID__
int main(int argc, char **argv) { return lbppc_game_main(argc, argv); }
#endif
"""
open(p, 'w', encoding='utf-8').write(s)

p2 = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\gpu\shadps4\video_core\renderer_vulkan\vk_instance.cpp'
t = open(p2, encoding='utf-8').read()
old = "    // bbport: low latency (BB_LOW_LATENCY=on or boost): NVIDIA Reflex, else AMD Anti-Lag 2."
assert old in t
t = t.replace(old, """#ifdef __ANDROID__
    // The emulator's gfxstream host aborts unmarshalling the shader-clock feature struct
    // on API 31 guests; subgroup clock is optional for the renderer, so leave it off there.
    shader_clock = false;
#endif
""" + old, 1)
open(p2, 'w', encoding='utf-8').write(t)
print('ok')
