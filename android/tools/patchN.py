p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\gpu\shadps4\common\path_util.cpp'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

# Lazy user-paths init: running this at dlopen time crashes on Android, where HOME is
# unset and the env-based user dir is only set by the launcher once it runs.
rep("""static auto UserPaths = [] {""",
"""static auto& UserPaths() {
    static auto paths = [] {""")
rep("""        const char* xdg_data_home = getenv("XDG_DATA_HOME");
        if (xdg_data_home != nullptr && strlen(xdg_data_home) > 0) {
            user_dir = std::filesystem::path(xdg_data_home) / "shadPS4";
        } else {
            user_dir = std::filesystem::path(getenv("HOME")) / ".local" / "share" / "shadPS4";
        }""",
"""        const char* xdg_data_home = getenv("XDG_DATA_HOME");
        const char* home_dir = getenv("HOME");
        if (xdg_data_home != nullptr && strlen(xdg_data_home) > 0) {
            user_dir = std::filesystem::path(xdg_data_home) / "shadPS4";
        } else if (home_dir != nullptr && strlen(home_dir) > 0) {
            user_dir = std::filesystem::path(home_dir) / ".local" / "share" / "shadPS4";
        }
        /* else: keep the portable folder (Android without HOME) */""")
rep("""    const auto create_path = [&](PathType shad_path, const fs::path& new_path) {
        std::filesystem::create_directory(new_path);
        paths.insert_or_assign(shad_path, new_path);
    };""",
"""    const auto create_path = [&](PathType shad_path, const fs::path& new_path) {
        try {
            std::filesystem::create_directory(new_path);
        } catch (...) {
            /* a read-only location must not kill the process during init */
        }
        paths.insert_or_assign(shad_path, new_path);
    };""")
rep("""    return paths;
}();""",
"""        return paths;
    }();
    return paths;
}""")
rep("""    return UserPaths.at(shad_path);""",
"""    return UserPaths().at(shad_path);""")
rep("""    UserPaths.insert_or_assign(shad_path, new_path);""",
"""    UserPaths().insert_or_assign(shad_path, new_path);""")
open(p, 'w', encoding='utf-8').write(s)

p2 = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
t = open(p2, encoding='utf-8').read()
def rep2(old, new):
    global t
    assert old in t, old[:90]
    t = t.replace(old, new, 1)

rep2("""#define SS 2 /* supersample: art is drawn at twice the size and scaled down, as the theme does */""",
"""#define SS 1 /* art at design size (the PC theme draws at 2x; on Android that cost too much startup time) */""")
rep2("""        SDL_setenv_unsafe("BB_GPU_USER_DIR", ub, 0);""",
"""        SDL_setenv_unsafe("BB_GPU_USER_DIR", ub, 0);
        SDL_setenv_unsafe("LBP3_GPU_USER_DIR", ub, 0);""")
rep2("""    log_line("LBPMobile launcher starting");""",
"""    /* the GPU layer reads its user dir lazily now, but have it ready from the start */
    setenv("LBP3_GPU_USER_DIR", "/data/data/com.lbpmobile.lbp3/files/user", 1);
    setenv("BB_GPU_USER_DIR", "/data/data/com.lbpmobile.lbp3/files/user", 1);
    if (!getenv("HOME")) setenv("HOME", "/data/data/com.lbpmobile.lbp3/files", 1);
    log_line("LBPMobile launcher starting");""")
open(p2, 'w', encoding='utf-8').write(t)
print('ok')
