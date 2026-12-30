p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep("""#include <dirent.h>""",
"""#include <dirent.h>
#include <fcntl.h>""")
rep("""        log_line("Starting the game (full build)...");
        result = fn(g_game_argc > 0 ? g_game_argc : argc, g_game_argc > 0 ? g_game_argv : argv);""",
"""        log_line("Starting the game (full build)...");
        /* Android discards app stdout/stderr: send the game's output to a log file so a
           failed boot can be read back (files/user/game.log). */
        {
            int saved_out = dup(1), saved_err = dup(2);
            char logpath[640];
            snprintf(logpath, sizeof(logpath), "%s/user/game.log", g_base);
            int logfd = open(logpath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (logfd >= 0) {
                dup2(logfd, 1);
                dup2(logfd, 2);
                if (logfd > 2) close(logfd);
            }
            result = fn(g_game_argc > 0 ? g_game_argc : argc, g_game_argc > 0 ? g_game_argv : argv);
            fflush(NULL);
            if (saved_out >= 0) dup2(saved_out, 1);
            if (saved_err >= 0) dup2(saved_err, 2);
        }""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
