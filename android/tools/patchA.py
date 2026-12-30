p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

# --- zoom: a little bigger than fit-all, scrollable (width never overflows) ---
rep("""    g_scale = fit > 0 ? fit : 1.0f;
    g_ox = (g_winw - DW * g_scale) / 2.0f;
    g_oy = aspect >= (float)DW / DH * 0.8f ? (g_winh - DH * g_scale) / 2.0f : 0.0f;""",
"""    float zoomed = fit * 1.25f;
    float maxw = g_winw / (float)DW;
    if (zoomed > maxw) zoomed = maxw;
    g_scale = zoomed > 0 ? zoomed : 1.0f;
    g_ox = (g_winw - DW * g_scale) / 2.0f;
    /* zoomed past fit-all: top-aligned, the page scrolls; otherwise centred */
    g_oy = (fit > 0 && g_scale > fit + 0.001f) ? 0.0f
           : (aspect >= (float)DW / DH * 0.8f ? (g_winh - DH * g_scale) / 2.0f : 0.0f);""")

# --- settings: update, dlc, touch pad ---
rep("""    int online, vsync, beta_seen;
    int diag[7];
    char save_file[48];
} LSet;""",
"""    int online, vsync, beta_seen;
    int diag[7];
    char save_file[48];
    char update[512], dlc[512];
    int touch_enabled;
    char touch_layout[12];
    int touch_opacity;
} LSet;""")
rep("""    str_copy(g_set.save_file, sizeof(g_set.save_file), "Main");""",
"""    str_copy(g_set.save_file, sizeof(g_set.save_file), "Main");
    g_set.touch_enabled = 1;
    str_copy(g_set.touch_layout, sizeof(g_set.touch_layout), "text");
    g_set.touch_opacity = 80;""")
rep("""        if (json_get_str(json, "save_file", tmp, sizeof(tmp)) && tmp[0]) str_copy(g_set.save_file, sizeof(g_set.save_file), tmp);""",
"""        if (json_get_str(json, "save_file", tmp, sizeof(tmp)) && tmp[0]) str_copy(g_set.save_file, sizeof(g_set.save_file), tmp);
        if (json_get_str(json, "update", tmp, sizeof(tmp))) str_copy(g_set.update, sizeof(g_set.update), tmp);
        if (json_get_str(json, "dlc", tmp, sizeof(tmp))) str_copy(g_set.dlc, sizeof(g_set.dlc), tmp);""")
rep("""    const char *dig = ini_get("discord_in_game", NULL);
    if (dig) str_copy(g_set.discord, sizeof(g_set.discord), !strcmp(dig, "1") ? "game" : g_set.discord);
}""",
"""    const char *dig = ini_get("discord_in_game", NULL);
    if (dig) str_copy(g_set.discord, sizeof(g_set.discord), !strcmp(dig, "1") ? "game" : g_set.discord);
    /* the Android touch controller (lbppc.ini, written when changed) */
    g_set.touch_enabled = strcmp(ini_get("touch_pad", "1"), "1") == 0;
    {
        const char *tl = ini_get("touch_pad_layout", "text");
        str_copy(g_set.touch_layout, sizeof(g_set.touch_layout),
                 !strcmp(tl, "symbols") ? "symbols" : "text");
        int op = atoi(ini_get("touch_pad_opacity", "80"));
        g_set.touch_opacity = op < 30 ? 30 : op > 100 ? 100 : op;
    }
}""")
rep("""    char eg[640], er[32], en[64], ep[192], es[80], ed[32], esf[64];
    json_escape(eg, sizeof(eg), g_set.game);""",
"""    char eg[640], er[32], en[64], ep[192], es[80], ed[32], esf[64], eu[640], edlc[640];
    json_escape(eg, sizeof(eg), g_set.game);
    json_escape(eu, sizeof(eu), g_set.update);
    json_escape(edlc, sizeof(edlc), g_set.dlc);""")
rep("""             "  \\"game\\": \\"%s\\",\\n"
             "  \\"update\\": \\"\\",\\n\"""",
"""             "  \\"game\\": \\"%s\\",\\n"
             "  \\"update\\": \\"%s\\",\\n\"""")
rep("""             "  \\"save_file\\": \\"%s\\",\\n\"""",
"""             "  \\"save_file\\": \\"%s\\",\\n"
             "  \\"dlc\\": \\"%s\\",\\n\"""")
rep("""             eg, g_set.language, er, g_set.frame_gen, g_set.frame_rate,""",
"""             eg, eu, g_set.language, er, g_set.frame_gen, g_set.frame_rate,""")
rep("""             !strcmp(g_set.discord, "launcher") ? "true" : "false", esf, es,""",
"""             !strcmp(g_set.discord, "launcher") ? "true" : "false", esf, edlc, es,""")

# --- new field / combo / action ids ---
rep("enum { FLD_GAME, FLD_NAME, FLD_PASS, FLD_FRIEND, FLD_TROPHY, FLD_COUNT };",
    "enum { FLD_GAME, FLD_NAME, FLD_PASS, FLD_FRIEND, FLD_TROPHY, FLD_WIZ_GAME, FLD_WIZ_UPDATE, FLD_WIZ_DLC, FLD_COUNT };")
rep("""enum { CB_RES, CB_DISPLAY, CB_FRAMERATE, CB_FRAMEGEN, CB_VSYNC, CB_UPSCALING, CB_UPSCALE_DETAIL,
       CB_LANGUAGE, CB_SAVEFILE, CB_DISCORD, CB_MENULOOK, CB_COUNT };""",
"""enum { CB_RES, CB_DISPLAY, CB_FRAMERATE, CB_FRAMEGEN, CB_VSYNC, CB_UPSCALING, CB_UPSCALE_DETAIL,
       CB_LANGUAGE, CB_SAVEFILE, CB_DISCORD, CB_MENULOOK, CB_TOUCH_LAYOUT, CB_COUNT };""")
rep("""       TA_OPEN_LOGFILE, TA_RENAME_SAVE };""",
"""       TA_OPEN_LOGFILE, TA_RENAME_SAVE, TA_WIZ_GO, TA_WIZ_CANCEL, TA_WIZ_BROWSE,
       TA_BR_SELECT, TA_BR_CANCEL };""")
rep("""    {"local_coop", "Local co-op", 1, PAGE_CONTROLS, 0},""",
"""    {"local_coop", "Local co-op", 1, PAGE_CONTROLS, 0},
    {"touch_pad", "Touch controller", 1, PAGE_CONTROLS, 0},""")

# --- folder helpers (game_setup.py's find_root / Folder, in C) ---
rep("""/* ---- trophy key (keys.json TrophyKeySet.ReleaseTrophyKey) ---- */""",
"""/* ---- game/update folder checks (scripts/game_setup.py) ---- */
static int sfo_get_key(const char *sfo_path, const char *want_key, char *out, size_t cap) {
    out[0] = 0;
    size_t n = 0;
    char *data = read_whole_file(sfo_path, &n);
    if (!data || n < 20 || memcmp(data, "\\0PSF", 4)) { free(data); return 0; }
    unsigned key_table = (unsigned)data[8] | data[9] << 8 | data[10] << 16 | (unsigned)data[11] << 24;
    unsigned data_table = (unsigned)data[12] | data[13] << 8 | data[14] << 16 | (unsigned)data[15] << 24;
    unsigned count = (unsigned)data[16] | data[17] << 8 | data[18] << 16 | (unsigned)data[19] << 24;
    int found = 0;
    for (unsigned i = 0; i < count; i++) {
        unsigned off = 20 + i * 16;
        if (off + 16 > n) break;
        unsigned koff = data[off] | data[off + 1] << 8;
        unsigned fmt = (unsigned)data[off + 4] | data[off + 5] << 8 | data[off + 6] << 16 | (unsigned)data[off + 7] << 24;
        unsigned len = (unsigned)data[off + 8] | data[off + 9] << 8 | data[off + 10] << 16 | (unsigned)data[off + 11] << 24;
        unsigned doff = (unsigned)data[off + 12] | data[off + 13] << 8 | data[off + 14] << 16 | (unsigned)data[off + 15] << 24;
        if (key_table + koff >= n) continue;
        const char *key = data + key_table + koff;
        if (strcmp(key, want_key)) continue;
        if (fmt == 0x0404 && len == 4 && data_table + doff + 4 <= n) {
            unsigned v = (unsigned)data[data_table + doff] | data[data_table + doff + 1] << 8 |
                         data[data_table + doff + 2] << 16 | (unsigned)data[data_table + doff + 3] << 24;
            snprintf(out, cap, "%u", v);
        } else if (data_table + doff + len <= n) {
            size_t m = len < cap - 1 ? len : cap - 1;
            memcpy(out, data + data_table + doff, m);
            out[m] = 0;
            while (m > 0 && out[m - 1] == 0) out[--m] = 0;
        }
        found = 1;
        break;
    }
    free(data);
    return found;
}
static int is_root_dir(const char *dir) {
    char p[768];
    snprintf(p, sizeof(p), "%s/eboot.bin", dir);
    if (file_exists2(p)) return 1;
    snprintf(p, sizeof(p), "%s/sce_sys/param.sfo", dir);
    return file_exists2(p);
}
static int str_ieq(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == *b;
}
static int cmp_str(const void *a, const void *b) { return strcmp((const char *)a, (const char *)b); }
/* the folder holding eboot.bin (or sce_sys/param.sfo): itself, or exactly one such folder
   one/two levels down; *count_out says how many were found (PC find_root/candidates) */
static int find_root_ex(const char *chosen, char *out, size_t cap, int *count_out) {
    *count_out = 0;
    if (!chosen || !*chosen) return 0;
    struct stat st;
    if (stat(chosen, &st) != 0 || !S_ISDIR(st.st_mode)) return 0;
    if (is_root_dir(chosen)) {
        str_copy(out, cap, chosen);
        *count_out = 1;
        return 1;
    }
    char found[4][640];
    int nfound = 0;
    char names[64][128];
    int nn = 0;
    DIR *d = opendir(chosen);
    if (d) {
        struct dirent *de;
        while ((de = readdir(d)) != NULL && nn < 64) {
            if (de->d_name[0] == '.') continue;
            str_copy(names[nn++], 128, de->d_name);
        }
        closedir(d);
    }
    qsort(names, nn, 128, cmp_str);
    for (int i = 0; i < nn; i++) {
        if (str_ieq(names[i], "sc0")) continue;
        char child[640];
        snprintf(child, sizeof(child), "%s/%s", chosen, names[i]);
        struct stat cst;
        if (stat(child, &cst) != 0 || !S_ISDIR(cst.st_mode)) continue;
        if (is_root_dir(child)) {
            if (nfound < 4) str_copy(found[nfound], 640, child);
            nfound++;
            continue;
        }
        DIR *d2 = opendir(child);
        if (!d2) continue;
        char gnames[32][128];
        int gn = 0;
        struct dirent *ge;
        while ((ge = readdir(d2)) != NULL && gn < 32) {
            if (ge->d_name[0] == '.') continue;
            str_copy(gnames[gn++], 128, ge->d_name);
        }
        closedir(d2);
        qsort(gnames, gn, 128, cmp_str);
        for (int j = 0; j < gn; j++) {
            if (str_ieq(gnames[j], "sc0")) continue;
            char grand[704];
            snprintf(grand, sizeof(grand), "%s/%s", child, gnames[j]);
            struct stat gst;
            if (stat(grand, &gst) != 0 || !S_ISDIR(gst.st_mode)) continue;
            if (is_root_dir(grand)) {
                if (nfound < 4) str_copy(found[nfound], 640, grand);
                nfound++;
            }
        }
    }
    *count_out = nfound;
    if (nfound == 1) {
        str_copy(out, cap, found[0]);
        return 1;
    }
    return 0;
}
enum { FS_EMPTY, FS_OK, FS_PROBLEM };
static FolderState folder_status(const char *chosen, int what, char *out, size_t cap, Color *col_out) {
    /* what: 0 game, 1 update, 2 dlc */
    if (!chosen || !*chosen) {
        str_copy(out, cap, what == 0 ? "Not chosen yet."
                                     : what == 1 ? "Not needed if your game is already version 1.28."
                                                 : "Optional. Choose an extracted DLC, or a folder holding several.");
        *col_out = C_MUTED;
        return FS_EMPTY;
    }
    struct stat st;
    if (stat(chosen, &st) != 0 || !S_ISDIR(st.st_mode)) {
        str_copy(out, cap, "That folder doesn't exist.");
        *col_out = C_ERROR;
        return FS_PROBLEM;
    }
    if (what == 2) {
        str_copy(out, cap, "Folder found.");
        *col_out = C_GOOD;
        return FS_OK;
    }
    char root[640];
    int count = 0;
    if (!find_root_ex(chosen, root, sizeof(root), &count)) {
        if (count > 1)
            snprintf(out, cap, "This folder holds %d game folders. Choose the %s itself.", count,
                     what == 0 ? "game folder" : "update folder");
        else
            str_copy(out, cap, "No eboot.bin in this folder. Choose the folder it was extracted to (with eboot.bin inside).");
        *col_out = C_ERROR;
        return FS_PROBLEM;
    }
    /* title id + version from param.sfo (sce_sys, then Sc0 in/beside the root) */
    char sfo[768];
    const char *tries[6];
    char buf1[768], buf2[768], buf3[768], buf4[768];
    snprintf(buf1, sizeof(buf1), "%s/sce_sys/param.sfo", root);
    snprintf(buf2, sizeof(buf2), "%s/Sc0/param.sfo", root);
    snprintf(buf3, sizeof(buf3), "%s/sc0/param.sfo", root);
    {
        char parent[640];
        str_copy(parent, sizeof(parent), root);
        char *slash = strrchr(parent, '/');
        if (slash) *slash = 0;
        snprintf(buf4, sizeof(buf4), "%s/Sc0/param.sfo", parent);
    }
    tries[0] = buf1; tries[1] = buf2; tries[2] = buf3; tries[3] = buf4; tries[4] = NULL;
    char title_id[32] = "", app_ver[32] = "";
    sfo[0] = 0;
    for (int i = 0; tries[i]; i++) {
        if (file_exists2(tries[i])) { str_copy(sfo, sizeof(sfo), tries[i]); break; }
    }
    if (sfo[0]) {
        sfo_get_key(sfo, "TITLE_ID", title_id, sizeof(title_id));
        sfo_get_key(sfo, "APP_VER", app_ver, sizeof(app_ver));
    }
    char eb[768];
    snprintf(eb, sizeof(eb), "%s/eboot.bin", root);
    int has_eb = file_exists2(eb);
    char farc[768];
    snprintf(farc, sizeof(farc), "%s/base_001.farc", root);
    int full = file_exists2(farc);
    if (!title_id[0]) {
        str_copy(out, cap, "No param.sfo found (sce_sys or Sc0). The extraction looks incomplete.");
        *col_out = C_ERROR;
        return FS_PROBLEM;
    }
    if (strcmp(title_id, "CUSA00473") && strcmp(title_id, "CUSA00063")) {
        snprintf(out, cap, "This isn't LittleBigPlanet 3 (%s). LBPPC needs CUSA00473 / CUSA00063.", title_id);
        *col_out = C_ERROR;
        return FS_PROBLEM;
    }
    if (what == 0 && !has_eb) {
        str_copy(out, cap, "No eboot.bin in this folder. Choose the folder it was extracted to (with eboot.bin inside).");
        *col_out = C_ERROR;
        return FS_PROBLEM;
    }
    if (what == 0 && !full) {
        str_copy(out, cap, "That's the update, not the game (it has no base_001.farc). Choose the base game folder first, then the update.");
        *col_out = C_ERROR;
        return FS_PROBLEM;
    }
    const char *v = app_ver;
    while (*v == '0') v++;
    if (!*v) v = "1.28";
    snprintf(out, cap, "%s, version %s", full ? "LittleBigPlanet 3 game" : "LittleBigPlanet 3 update", v);
    *col_out = C_GOOD;
    return FS_OK;
}
/* ---- trophy key (keys.json TrophyKeySet.ReleaseTrophyKey) ---- */""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
