import re
p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\probe.c'
s = open(p, encoding='utf-8').read()
assert s.count('int main(int argc, char **argv) {') == 1
s = s.replace('int main(int argc, char **argv) {', 'int lbppc_game_main(int argc, char **argv) {', 1)
assert 'dladdr((void *)main,&self_info)' in s
s = s.replace('dladdr((void *)main,&self_info)', 'dladdr((void *)lbppc_game_main,&self_info)', 1)
old = '#include "gpu/lbp3gpu.h"'
assert old in s
s = s.replace(old, old + """
#if defined(__ANDROID__)
/* Android: the launcher menu (runtime_launcher_menu.c) owns SDL_main; the game entry above
   is lbppc_game_main, called by the launcher's Play button once its window is down. */
int lbpmobile_launcher_main(int argc, char *argv[]);
int SDL_main(int argc, char *argv[]) { return lbpmobile_launcher_main(argc, argv); }
#endif""", 1)
s = s.rstrip() + """
#ifndef __ANDROID__
int main(int argc, char **argv) { return lbppc_game_main(argc, argv); }
#endif
"""
open(p, 'w', encoding='utf-8').write(s)

p2 = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
t = open(p2, encoding='utf-8').read()
def rep(old, new):
    global t
    assert old in t, old[:90]
    t = t.replace(old, new, 1)

rep("""static int g_play_requested = 0;""",
"""static int g_play_requested = 0;
static char *g_game_argv[12];
static int g_game_argc = 0;""")
rep("""    SDL_setenv_unsafe("TMPDIR", "/data/local/tmp", 0);""",
"""    SDL_setenv_unsafe("TMPDIR", "/data/local/tmp", 0);
    SDL_setenv_unsafe("HOME", g_base, 0);
    {
        char ub[640];
        snprintf(ub, sizeof(ub), "%s/user", g_base);
        SDL_setenv_unsafe("BB_GPU_USER_DIR", ub, 0);
    }
    SDL_setenv_unsafe("LBPPC_SPU_PRX_BASE", "0x16c0000", 0);
    SDL_setenv_unsafe("LBPPC_ICON", "/data/local/tmp/lbppc/logo-128.rgba", 0);
    SDL_setenv_unsafe("LBPPC_FILE_EDITS", "/data/local/tmp/lbppc/out/file_edits.bin", 0);""")
rep("""    typedef int (*GameMainFn)(int, char **);
    GameMainFn fn = (GameMainFn)dlsym(RTLD_DEFAULT, "lbppc_game_main");
    if (fn) {
        set_state("Starting...", C_WARN);
        g_play_requested = 1;""",
"""    typedef int (*GameMainFn)(int, char **);
    GameMainFn fn = (GameMainFn)dlsym(RTLD_DEFAULT, "lbppc_game_main");
    if (fn) {
        /* the prepared boot image pushed with the dump (android/files/lbppc.args) */
        static char boot_path[640], content_path[640], user_path[640];
        snprintf(boot_path, sizeof(boot_path), "/data/local/tmp/lbppc/out/boot-linked.bin");
        snprintf(content_path, sizeof(content_path), "/data/local/tmp/lbppc/out/content.bin");
        snprintf(user_path, sizeof(user_path), "%s/user", g_base);
        g_game_argv[0] = (char *)"lbppc";
        g_game_argv[1] = boot_path;
        g_game_argv[2] = (char *)"--content-profile";
        g_game_argv[3] = content_path;
        g_game_argv[4] = (char *)"--app0";
        g_game_argv[5] = g_set.game;
        g_game_argv[6] = (char *)"--user";
        g_game_argv[7] = user_path;
        g_game_argv[8] = (char *)"--timeout";
        g_game_argv[9] = (char *)"0";
        g_game_argv[10] = NULL;
        g_game_argc = 10;
        set_state("Starting...", C_WARN);
        log_line("Play: starting the game (%s)", g_set.game);
        g_play_requested = 1;""")
rep("""        result = fn(argc, argv);""",
"""        result = fn(g_game_argc > 0 ? g_game_argc : argc, g_game_argc > 0 ? g_game_argv : argv);""")
open(p2, 'w', encoding='utf-8').write(t)
print('ok')
