#define _GNU_SOURCE
/* Android gives a program neither a command line nor an environment: SDLActivity's
 * getArguments() is empty by default, and the launcher's work (run.py) is to pass the
 * paths of the game, the update and the user directory and to set the LBPPC_* switches.
 * Both come from files in the app's own storage instead, so the same launcher output
 * works here:
 *   lbppc.env   KEY=VALUE per line, set into the environment
 *   lbppc.args  one argument per line, used when main() is called without any
 * '#' starts a comment and blank lines are skipped; an argument gets a line of its own
 * (the game dump's folder contains spaces), which is why they are not joined up.
 * stdout and stderr go to logcat first: bionic's stdout goes nowhere in an app, and every
 * line the runtime prints is what a start-up problem is diagnosed from. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "runtime.h"
#ifdef __ANDROID__
#include <android/log.h>
#include <pthread.h>
#include <unistd.h>
#define LOG_TAG "LBPPC"
/* Read the pipe end of stdout/stderr and write each line to logcat. Detached: the process
 * ends with it still running, which only closes the pipe under it. */
static void *logcat_pump(void *arg) {
    char line[512];
    size_t used = 0;
    for (;;) {
        char part[256];
        const ssize_t got = read((int)(intptr_t)arg, part, sizeof part);
        if (got <= 0) break;
        for (ssize_t i = 0; i < got; ++i) {
            if (part[i] == '\n' || used == sizeof line - 1) {
                line[used] = 0;
                if (used) __android_log_write(ANDROID_LOG_INFO, LOG_TAG, line);
                used = 0;
                if (part[i] != '\n') line[used++] = part[i];
            } else {
                line[used++] = part[i];
            }
        }
    }
    if (used) { line[used] = 0; __android_log_write(ANDROID_LOG_INFO, LOG_TAG, line); }
    return NULL;
}
static void logcat_stdout(void) {
    int fds[2];
    /* Refuse the odd case where the pipe took the descriptors stdout already owns. */
    if (pipe(fds) || fds[0] < 3 || fds[1] < 3) return;
    pthread_attr_t attr;
    pthread_t thread;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&thread, &attr, logcat_pump, (void *)(intptr_t)fds[0])) {
        pthread_attr_destroy(&attr);
        close(fds[0]);
        close(fds[1]);
        return;
    }
    pthread_attr_destroy(&attr);
    if (dup2(fds[1], 1) < 0) close(1);
    if (dup2(fds[1], 2) < 0) close(2);
    close(fds[1]);
}
/* Android app processes are named <package>[:<suffix>]. The launcher and the game run in
 * the same package, so its own cmdline is the reliable way to find this app's files dir;
 * hard-coding one package breaks as soon as the build adds a suffix (for example :game). */
static void own_files_dir(char *out, size_t cap) {
    out[0] = 0;
    FILE *f = fopen("/proc/self/cmdline", "rb");
    if (!f) return;
    char name[256];
    size_t n = fread(name, 1, sizeof name - 1, f);
    fclose(f);
    name[n] = 0;
    char *suffix = strchr(name, ':');
    if (suffix) *suffix = 0;
    if (!*name) return;
    for (char *p = name; *p; ++p) {
        char c = *p;
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '_')) return;
    }
    snprintf(out, cap, "/data/data/%s/files", name);
}
#endif /* __ANDROID__ */

#if defined(__ANDROID__) || defined(__APPLE__)
/* Every line of a file, trimmed, without the comments; the handler takes the line. */
static int each_line(const char *path, int (*take)(char *line, void *ctx), void *ctx) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    int done = 0;
    char buf[4096];
    while (fgets(buf, sizeof buf, f)) {
        size_t len = strlen(buf);
        while (len && (buf[len - 1] == '\n' || buf[len - 1] == '\r' ||
                       buf[len - 1] == ' ' || buf[len - 1] == '\t'))
            buf[--len] = 0;
        char *line = buf;
        while (*line == ' ' || *line == '\t') ++line;
        if (!*line || *line == '#') continue;
        if (take(line, ctx)) ++done;
    }
    fclose(f);
    return done;
}
static int take_env(char *line, void *ctx) {
    (void)ctx;
    char *eq = strchr(line, '=');
    if (!eq) return 0;
    while (eq > line && (eq[-1] == ' ' || eq[-1] == '\t')) --eq;
    if (eq == line) return 0;
    *eq = 0;
    char *value = eq + 1;
    while (*value == ' ' || *value == '\t') ++value;
    setenv(line, value, 1);
    return 1;
}
#define MAX_ARGS 512
static char *args[MAX_ARGS];
static int arg_count;
static int take_arg(char *line, void *ctx) {
    (void)ctx;
    if (arg_count == MAX_ARGS - 1) return 0;
    char *copy = malloc(strlen(line) + 1);
    if (!copy) return 0;
    strcpy(copy, line);
    args[arg_count++] = copy;
    return 1;
}
#endif /* __ANDROID__ || __APPLE__ */

#ifdef __ANDROID__
void android_args_bootstrap(int *argc, char ***argv) {
    logcat_stdout();
    const char *override = getenv("LBPPC_ARGS_DIR");
    char own_dir[512];
    own_files_dir(own_dir, sizeof own_dir);
    /* The running app's own storage first; the hard-coded names remain as fallbacks for
     * older installs and for manual `run-as` setups. */
    const char *const dirs[] = {override,
                                own_dir[0] ? own_dir : NULL,
                                "/data/data/com.lbpmobile.lbp3/files",
                                "/sdcard/Android/data/com.lbpmobile.lbp3/files",
                                "/data/data/com.lbppc.game/files",
                                "/sdcard/Android/data/com.lbppc.game/files",
                                "/data/local/tmp", NULL};
    char env_file[512] = "", args_file[512] = "";
    /* LBPPC_ARGS_DIR is usually unset, so dirs[0] is NULL; iterate by count and skip
     * NULL entries instead of stopping at the first one. */
    const int dir_count = (int)(sizeof dirs / sizeof dirs[0]) - 1;
    for (int i = 0; i < dir_count; ++i) {
        const char *dir = dirs[i];
        if (!dir || !*dir) continue;
        char path[512];
        snprintf(path, sizeof path, "%s/lbppc.env", dir);
        if (!env_file[0] && access(path, R_OK) == 0) snprintf(env_file, sizeof env_file, "%s", path);
        snprintf(path, sizeof path, "%s/lbppc.args", dir);
        if (!args_file[0] && access(path, R_OK) == 0) snprintf(args_file, sizeof args_file, "%s", path);
    }
    if (env_file[0]) each_line(env_file, take_env, NULL);
    if (args_file[0] && argc && argv && *argc < 2) {
        each_line(args_file, take_arg, NULL);
        if (arg_count) {
            char **fresh = calloc((size_t)arg_count + 2, sizeof *fresh);
            if (fresh) {
                fresh[0] = (*argc > 0 && *argv && (*argv)[0]) ? (*argv)[0] : (char *)"lbppc";
                for (int i = 0; i < arg_count; ++i) fresh[i + 1] = args[i];
                *argv = fresh;
                *argc = arg_count + 1;
            }
        }
    }
    printf("Start: environment from %s, %d argument(s) from %s\n",
           env_file[0] ? env_file : "(no file)", (argc && *argc > 0) ? *argc - 1 : 0,
           args_file[0] ? args_file : "(no file)");
}
#elif defined(__APPLE__)
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

/* iOS has no Android "files dir", but the same idea: the app sandbox's Documents
 * directory (visible in the Files app) is where the launcher or a file manager puts
 * lbppc.env, lbppc.args and the game dump. LBPPC_BASE overrides it. */
const char *lbppc_base_dir(void) {
    static char base[512];
    if (base[0]) return base;
    const char *env = getenv("LBPPC_BASE");
    const char *home = getenv("HOME");
    if (env && env[0])
        snprintf(base, sizeof base, "%s", env);
    else if (home && home[0])
        snprintf(base, sizeof base, "%s/Documents", home);
    else
        snprintf(base, sizeof base, ".");
    return base;
}

/* Darwin's stdout goes nowhere in a sandboxed app either (no console, no logcat), and
 * every line the runtime prints is what a start-up problem is diagnosed from: it goes
 * to user/game.log, the file Android's game activity opens. */
static void ios_log_file(void) {
    char dir[560], path[600];
    snprintf(dir, sizeof dir, "%s/user", lbppc_base_dir());
    mkdir(dir, 0700);
    snprintf(path, sizeof path, "%s/game.log", dir);
    int log = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (log >= 0) {
        dup2(log, STDOUT_FILENO);
        dup2(log, STDERR_FILENO);
        if (log > STDERR_FILENO) close(log);
    }
}

void android_args_bootstrap(int *argc, char ***argv) {
    ios_log_file();
    const char *override = getenv("LBPPC_ARGS_DIR");
    const char *home = getenv("HOME");
    char docs[512];
    snprintf(docs, sizeof docs, "%s/Documents", home ? home : "");
    /* LBPPC_ARGS_DIR first (a manual setup), then the app's own storage. */
    const char *const dirs[] = {override, lbppc_base_dir(), docs, home, NULL};
    char env_file[512] = "", args_file[512] = "";
    /* Iterated by count: entries can be NULL (an unset override) and are skipped. */
    const int dir_count = (int)(sizeof dirs / sizeof dirs[0]) - 1;
    for (int i = 0; i < dir_count; ++i) {
        const char *dir = dirs[i];
        if (!dir || !*dir) continue;
        char path[512];
        snprintf(path, sizeof path, "%s/lbppc.env", dir);
        if (!env_file[0] && access(path, R_OK) == 0) snprintf(env_file, sizeof env_file, "%s", path);
        snprintf(path, sizeof path, "%s/lbppc.args", dir);
        if (!args_file[0] && access(path, R_OK) == 0) snprintf(args_file, sizeof args_file, "%s", path);
    }
    if (env_file[0]) each_line(env_file, take_env, NULL);
    if (args_file[0] && argc && argv && *argc < 2) {
        each_line(args_file, take_arg, NULL);
        if (arg_count) {
            char **fresh = calloc((size_t)arg_count + 2, sizeof *fresh);
            if (fresh) {
                fresh[0] = (*argc > 0 && *argv && (*argv)[0]) ? (*argv)[0] : (char *)"lbppc";
                for (int i = 0; i < arg_count; ++i) fresh[i + 1] = args[i];
                *argv = fresh;
                *argc = arg_count + 1;
            }
        }
    }
    printf("Start: environment from %s, %d argument(s) from %s\n",
           env_file[0] ? env_file : "(no file)", (argc && *argc > 0) ? *argc - 1 : 0,
           args_file[0] ? args_file : "(no file)");
}
#else
typedef int runtime_android_args_is_not_an_empty_file;
#endif
