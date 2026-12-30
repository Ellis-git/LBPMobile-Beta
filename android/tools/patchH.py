p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

# --- replace the whole custom browser panel with the system file picker (SDL dialog) ---
start_marker = "/* ---- folder browser + setup wizard (the PC launcher's Browse... and Set up...) ---- */"
end_marker = "/* the setup wizard card (PC SetupWizard): game, update and DLC folders, checked as chosen */"
i = s.index(start_marker)
j = s.index(end_marker)
new_section = r"""/* ---- folder choice: the system file picker (SDL_ShowOpenFileDialog) ----
   Browse... on PC is the OS folder dialog; on Android that is DocumentsUI via SDL's file
   dialog. It picks a file, so the folder is the picked file's folder (pick eboot.bin in your
   game folder); the content URI is converted back to a filesystem path for local volumes. */
enum { BR_GAME, BR_WIZ_GAME, BR_WIZ_UPDATE, BR_WIZ_DLC };
static int g_wizard_open = 0;
static char g_wiz_override[288];
static Color g_wiz_override_col;
static int g_wiz_override_on = 0;
static int g_dirty_force = 0;
static int url_decode_into(char *out, size_t cap, const char *in) {
    size_t n = 0;
    for (const char *p = in; *p && n + 1 < cap; p++) {
        if (*p == '%' && isxdigit((unsigned char)p[1]) && isxdigit((unsigned char)p[2])) {
            char hex[3] = {p[1], p[2], 0};
            out[n++] = (char)strtol(hex, NULL, 16);
            p += 2;
        } else {
            out[n++] = *p;
        }
    }
    out[n] = 0;
    return (int)n;
}
static int content_uri_to_path(const char *uri, char *out, size_t cap) {
    if (strncmp(uri, "content://", 10) != 0) {
        str_copy(out, cap, uri);
        return 1;
    }
    const char *doc = NULL;
    const char *mark = strstr(uri, "/document/");
    if (mark) doc = mark + 10;
    else {
        mark = strstr(uri, "/tree/");
        if (mark) doc = mark + 6;
    }
    if (!doc) return 0;
    char decoded[768];
    if (url_decode_into(decoded, sizeof(decoded), doc) <= 0) return 0;
    char *colon = strchr(decoded, ':');
    if (!colon) return 0;
    *colon = 0;
    const char *rest = colon + 1;
    char base[160];
    if (!strcmp(decoded, "primary")) str_copy(base, sizeof(base), "/storage/emulated/0");
    else if (!strcmp(decoded, "home")) str_copy(base, sizeof(base), "/storage/emulated/0");
    else snprintf(base, sizeof(base), "/storage/%s", decoded);
    if (!*rest) snprintf(out, cap, "%s", base);
    else snprintf(out, cap, "%s/%s", base, rest);
    return 1;
}
static int find_root_up(const char *path, char *out, size_t cap, int *count_out) {
    char cur[640];
    str_copy(cur, sizeof(cur), path);
    for (;;) {
        if (find_root_ex(cur, out, cap, count_out)) return 1;
        if (*count_out > 1) return 0;
        char *slash = strrchr(cur, '/');
        if (!slash || slash == cur) return 0;
        *slash = 0;
    }
}
static void browser_apply_path(const char *cur, int target) {
    char root[640];
    int count = 0;
    const char *dest = NULL;
    char err[256];
    err[0] = 0;
    if (target == BR_GAME || target == BR_WIZ_GAME) {
        if (find_root_up(cur, root, sizeof(root), &count)) dest = root;
        else if (count > 1)
            snprintf(err, sizeof(err), "This folder holds %d game folders. Choose the game folder itself.", count);
        else
            str_copy(err, sizeof(err), "No eboot.bin found there. Pick a file in your game folder (eboot.bin).");
    } else if (target == BR_WIZ_UPDATE) {
        if (find_root_up(cur, root, sizeof(root), &count)) dest = root;
        else {
            char sfo[768];
            snprintf(sfo, sizeof(sfo), "%s/sce_sys/param.sfo", cur);
            if (file_exists2(sfo)) dest = cur;
            else str_copy(err, sizeof(err), "No eboot.bin found there. Pick a file in your update folder (eboot.bin).");
        }
    } else {
        dest = cur;
    }
    if (!dest) {
        if (target >= BR_WIZ_GAME && g_wizard_open) {
            str_copy(g_wiz_override, sizeof(g_wiz_override), err);
            g_wiz_override_col = C_WARN;
            g_wiz_override_on = 1;
        } else {
            set_state(err, C_WARN);
        }
        log_line("Folder dialog: %s (%s)", err, cur);
        return;
    }
    char destbuf[640];
    str_copy(destbuf, sizeof(destbuf), dest);
    Field *f = NULL;
    if (target == BR_GAME) f = &g_fields[FLD_GAME];
    else if (target == BR_WIZ_GAME) f = &g_fields[FLD_WIZ_GAME];
    else if (target == BR_WIZ_UPDATE) f = &g_fields[FLD_WIZ_UPDATE];
    else f = &g_fields[FLD_WIZ_DLC];
    str_copy(f->buf, sizeof(f->buf), destbuf);
    f->cursor = cp_count2(f->buf);
    if (target == BR_GAME) {
        pull_fields();
        refresh_game_status(1);
    }
    log_line("Folder chosen: %s", destbuf);
}
static void SDLCALL folder_dialog_callback(void *userdata, const char *const *filelist, int filter) {
    (void)filter;
    int target = (int)(intptr_t)userdata;
    g_dirty_force = 1;
    if (!filelist || !filelist[0]) return; /* cancelled */
    char path[768];
    if (!content_uri_to_path(filelist[0], path, sizeof(path))) {
        const char *msg = "That location can't be used as a folder.";
        if (g_wizard_open) {
            str_copy(g_wiz_override, sizeof(g_wiz_override), msg);
            g_wiz_override_col = C_WARN;
            g_wiz_override_on = 1;
        } else {
            set_state(msg, C_WARN);
        }
        log_line("Folder dialog: unusable location %s", filelist[0]);
        return;
    }
    char folder[640];
    str_copy(folder, sizeof(folder), path);
    char *slash = strrchr(folder, '/');
    if (slash && slash != folder) *slash = 0;
    browser_apply_path(folder, target);
}
static void browser_open(int target, const char *start) {
    char def[640];
    struct stat st;
    if (start && *start && stat(start, &st) == 0 && S_ISDIR(st.st_mode)) str_copy(def, sizeof(def), start);
    else if (stat("/storage/emulated/0", &st) == 0) str_copy(def, sizeof(def), "/storage/emulated/0");
    else str_copy(def, sizeof(def), "/data/local/tmp");
    SDL_ShowOpenFileDialog(folder_dialog_callback, (void *)(intptr_t)target, g_win, NULL, 0, def, false);
    log_line("Folder dialog opened (target %d)", target);
}

"""
s = s[:i] + new_section + s[j:]

# wizard globals are now declared above; drop the duplicates in the wizard section
rep("""static int g_wizard_open = 0;
static float g_wizard_prog = 0;""",
"""static float g_wizard_prog = 0;""")
rep("""static char g_wiz_override[288];
static Color g_wiz_override_col;
static int g_wiz_override_on = 0;
static int g_wiz_state[3];""",
"""static int g_wiz_state[3];""")
rep("""static void draw_browser(void);
""", "")
rep("""static int g_tab_br_select = -1, g_tab_br_cancel = -1;
""", "")
rep("""    g_tab_br_select = tab_add("Use this folder", 15, 12, 9, W_BOLD, -2, 1, PAGE_CUSTOM, TA_BR_SELECT, 0, 1, 0);
    g_tab_br_cancel = tab_add("Cancel", 15, 12, 9, W_BOLD, 0, 2, PAGE_CUSTOM, TA_BR_CANCEL, 0, 1, 0);
""", "")
# draw_frame: no custom browser panel any more
rep("""    draw_browser();
""", "")
# widget_at: drop the browser branch (slice to the wizard branch)
bi = s.index("    if (g_browser_open) {")
wi = s.index("    if (g_wizard_open) {")
s = s[:bi] + s[wi:]
# activate: drop the browser tab actions and the row case
rep("""                case TA_BR_SELECT: browser_apply_select(); break;
                case TA_BR_CANCEL: g_browser_open = 0; break;
""", "")
ri = s.index("        case H_BROWSER_ROW: {")
rj = s.index("        case H_BETA_CHECK:")
s = s[:ri] + s[rj:]
# escape chain, drag, wheel: no browser any more
rep("""        else if (g_browser_open) g_browser_open = 0;
""", "")
rep("""    else if (g_browser_open) g_drag_kind = rect_hit(browser_list_rect(), x, y - g_scroll) ? 7 : 0;
""", "")
rep("""    if (g_drag_kind == 7 && g_browser_open) {
        float mx = g_br_count * 36.0f - browser_list_rect().h;
        if (mx < 0) mx = 0;
        g_br_scroll = clampf(g_down_btnscroll - dy, 0, mx);
    } else if (g_drag_kind == 2) {""",
"""    if (g_drag_kind == 2) {""")
rep("""    if (g_browser_open && rect_hit(browser_list_rect(), g_ptr_x, g_ptr_y - g_scroll)) {
        float mx = g_br_count * 36.0f - browser_list_rect().h;
        if (mx < 0) mx = 0;
        g_br_scroll = clampf(g_br_scroll - steps * 36, 0, mx);
    } else if (g_popup.open && rect_hit(g_popup.rect, g_ptr_x, g_ptr_y)) {""",
"""    if (g_popup.open && rect_hit(g_popup.rect, g_ptr_x, g_ptr_y)) {""")
rep("""    g_down_btnscroll = g_browser_open ? g_br_scroll : g_btn_scroll;""",
"""    g_down_btnscroll = g_btn_scroll;""")
# redraw after a dialog result even if no ordinary event fired
rep("""        if (first || handled || anim || blink != last_blink) {""",
"""        if (first || handled || anim || blink != last_blink || g_dirty_force) {""")
rep("""            first = 0;
        }""",
"""            first = 0;
            g_dirty_force = 0;
        }""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
