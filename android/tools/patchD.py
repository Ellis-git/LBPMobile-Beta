p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep("""static void touch_pad_attach(void);
static void touch_pad_detach(void);
static void draw_touch_overlay(void);""",
"""static void touch_pad_attach(void);
static void touch_pad_detach(void);
static void draw_touch_overlay(void);
static void draw_wizard(void);
static void draw_browser(void);
static void layout_wizard(void);""")
rep("""static int g_tab_gotit = -1, g_tab_betajoin = -1;""",
"""static int g_tab_gotit = -1, g_tab_betajoin = -1;
static int g_tab_wiz_browse[3] = {-1, -1, -1};
static int g_tab_wiz_go_setup = -1, g_tab_wiz_go_use = -1, g_tab_wiz_cancel = -1;
static int g_tab_br_select = -1, g_tab_br_cancel = -1;""")
rep("""    trophy_key_load(g_fields[FLD_TROPHY].buf, sizeof(g_fields[FLD_TROPHY].buf));""",
"""    trophy_key_load(g_fields[FLD_TROPHY].buf, sizeof(g_fields[FLD_TROPHY].buf));
    g_fields[FLD_WIZ_GAME].id = FLD_WIZ_GAME; g_fields[FLD_WIZ_GAME].page = PAGE_CUSTOM; g_fields[FLD_WIZ_GAME].maxlen = 500;
    str_copy(g_fields[FLD_WIZ_GAME].buf, sizeof(g_fields[FLD_WIZ_GAME].buf), g_set.game);
    g_fields[FLD_WIZ_UPDATE].id = FLD_WIZ_UPDATE; g_fields[FLD_WIZ_UPDATE].page = PAGE_CUSTOM; g_fields[FLD_WIZ_UPDATE].maxlen = 500;
    str_copy(g_fields[FLD_WIZ_UPDATE].buf, sizeof(g_fields[FLD_WIZ_UPDATE].buf), g_set.update);
    g_fields[FLD_WIZ_DLC].id = FLD_WIZ_DLC; g_fields[FLD_WIZ_DLC].page = PAGE_CUSTOM; g_fields[FLD_WIZ_DLC].maxlen = 500;
    str_copy(g_fields[FLD_WIZ_DLC].buf, sizeof(g_fields[FLD_WIZ_DLC].buf), g_set.dlc);""")
rep("""    g_tab_savetrophy = tab_add("Save", 12, 10, 6, W_BOLD, -2, 0, PAGE_EXTRAS, TA_SAVE_TROPHY, 0, 1, 0);""",
"""    g_tab_savetrophy = tab_add("Save", 12, 10, 6, W_BOLD, -2, 0, PAGE_EXTRAS, TA_SAVE_TROPHY, 0, 1, 0);
    /* setup wizard + folder browser tabs (positioned when they open) */
    g_tab_wiz_browse[0] = tab_add("Browse...", 14, 12, 9, W_BOLD, 3, 0, PAGE_CUSTOM, TA_WIZ_BROWSE, 0, 1, 0);
    g_tab_wiz_browse[1] = tab_add("Browse...", 14, 12, 9, W_BOLD, -3, 0, PAGE_CUSTOM, TA_WIZ_BROWSE, 1, 1, 0);
    g_tab_wiz_browse[2] = tab_add("Browse...", 14, 12, 9, W_BOLD, 2, 0, PAGE_CUSTOM, TA_WIZ_BROWSE, 2, 1, 0);
    g_tab_wiz_go_setup = tab_add("Set up", 16, 12, 9, W_BOLD, 0, 0, PAGE_CUSTOM, TA_WIZ_GO, 0, 1, 0);
    g_tab_wiz_go_use = tab_add("Use these folders", 16, 12, 9, W_BOLD, 0, 0, PAGE_CUSTOM, TA_WIZ_GO, 0, 1, 0);
    g_tab_wiz_cancel = tab_add("Cancel", 15, 12, 9, W_BOLD, 0, 2, PAGE_CUSTOM, TA_WIZ_CANCEL, 0, 1, 0);
    g_tab_br_select = tab_add("Select this folder", 15, 12, 9, W_BOLD, -2, 1, PAGE_CUSTOM, TA_BR_SELECT, 0, 1, 0);
    g_tab_br_cancel = tab_add("Cancel", 15, 12, 9, W_BOLD, 0, 2, PAGE_CUSTOM, TA_BR_CANCEL, 0, 1, 0);""")

section = r"""/* ---- folder browser + setup wizard (the PC launcher's Browse... and Set up...) ---- */
enum { BR_GAME, BR_WIZ_GAME, BR_WIZ_UPDATE, BR_WIZ_DLC };
#define BR_X 130
#define BR_Y 203
#define BR_W 920
#define BR_H 640
typedef struct { char name[128]; int parent; } BrEntry;
static BrEntry g_br_entries[256];
static int g_br_count = 0;
static float g_br_scroll = 0;
static int g_browser_open = 0, g_browser_target = BR_GAME;
static char g_browser_path[640];
static char g_browser_err[192];
static Rect browser_list_rect(void) { return (Rect){BR_X + 20, BR_Y + 100, BR_W - 40, 440}; }
static int br_cmp(const void *a, const void *b) { return strcmp(((const BrEntry *)a)->name, ((const BrEntry *)b)->name); }
static void browser_navigate(const char *path) {
    str_copy(g_browser_path, sizeof(g_browser_path), path);
    g_br_count = 0;
    g_br_scroll = 0;
    g_browser_err[0] = 0;
    if (strcmp(path, "/")) {
        str_copy(g_br_entries[g_br_count].name, 128, "..");
        g_br_entries[g_br_count].parent = 1;
        g_br_count++;
    }
    DIR *d = opendir(path);
    if (!d) {
        str_copy(g_browser_err, sizeof(g_browser_err), "Can't read that folder.");
        return;
    }
    struct dirent *de;
    BrEntry tmp[256];
    int tn = 0;
    while ((de = readdir(d)) != NULL && tn < 255) {
        if (de->d_name[0] == '.') continue;
        char full[768];
        snprintf(full, sizeof(full), "%s/%s", path, de->d_name);
        struct stat st;
        if (stat(full, &st) != 0 || !S_ISDIR(st.st_mode)) continue;
        str_copy(tmp[tn].name, 128, de->d_name);
        tmp[tn].parent = 0;
        tn++;
    }
    closedir(d);
    qsort(tmp, tn, sizeof(BrEntry), br_cmp);
    for (int i = 0; i < tn && g_br_count < 256; i++) g_br_entries[g_br_count++] = tmp[i];
}
static void browser_open(int target, const char *start) {
    g_browser_target = target;
    char startbuf[640];
    struct stat st;
    if (start && *start && stat(start, &st) == 0 && S_ISDIR(st.st_mode)) {
        /* a chosen game folder itself is a fine place to start browsing */
        str_copy(startbuf, sizeof(startbuf), start);
    } else if (stat("/data/local/tmp/lbppc", &st) == 0) {
        str_copy(startbuf, sizeof(startbuf), "/data/local/tmp/lbppc");
    } else {
        str_copy(startbuf, sizeof(startbuf), "/data/local/tmp");
    }
    browser_navigate(startbuf);
    g_browser_open = 1;
    /* footer tabs, absolute design coords (the browser ignores page scroll) */
    tab_move_right(g_tab_br_select, BR_X + BR_W - 30, BR_Y + BR_H - 40);
    tab_move_right(g_tab_br_cancel, g_tabs[g_tab_br_select].cx - g_tabs[g_tab_br_select].w / 2 - 16, BR_Y + BR_H - 40);
}
static void browser_apply_select(void) {
    const char *cur = g_browser_path;
    char root[640];
    int count = 0;
    const char *dest = NULL;
    char destbuf[640];
    if (g_browser_target == BR_GAME || g_browser_target == BR_WIZ_GAME) {
        if (!find_root_ex(cur, root, sizeof(root), &count)) {
            if (count > 1)
                snprintf(g_browser_err, sizeof(g_browser_err),
                         "This folder holds %d game folders. Choose the game folder itself.", count);
            else
                str_copy(g_browser_err, sizeof(g_browser_err),
                         "No eboot.bin in this folder. Choose the folder it was extracted to (with eboot.bin inside).");
            return;
        }
        dest = root;
    } else if (g_browser_target == BR_WIZ_UPDATE) {
        if (find_root_ex(cur, root, sizeof(root), &count)) {
            dest = root;
        } else {
            char sfo[768];
            snprintf(sfo, sizeof(sfo), "%s/sce_sys/param.sfo", cur);
            if (file_exists2(sfo)) dest = cur;
            else {
                str_copy(g_browser_err, sizeof(g_browser_err),
                         "No eboot.bin in this folder. Choose the folder it was extracted to (with eboot.bin inside).");
                return;
            }
        }
    } else {
        dest = cur;
    }
    str_copy(destbuf, sizeof(destbuf), dest);
    g_browser_open = 0;
    if (g_browser_target == BR_GAME) {
        Field *f = &g_fields[FLD_GAME];
        str_copy(f->buf, sizeof(f->buf), destbuf);
        f->cursor = cp_count2(f->buf);
        pull_fields();
        refresh_game_status(1);
    } else if (g_browser_target == BR_WIZ_GAME) {
        Field *f = &g_fields[FLD_WIZ_GAME];
        str_copy(f->buf, sizeof(f->buf), destbuf);
        f->cursor = cp_count2(f->buf);
    } else if (g_browser_target == BR_WIZ_UPDATE) {
        Field *f = &g_fields[FLD_WIZ_UPDATE];
        str_copy(f->buf, sizeof(f->buf), destbuf);
        f->cursor = cp_count2(f->buf);
    } else {
        Field *f = &g_fields[FLD_WIZ_DLC];
        str_copy(f->buf, sizeof(f->buf), destbuf);
        f->cursor = cp_count2(f->buf);
    }
    log_line("Folder chosen: %s", destbuf);
}
static void draw_browser(void) {
    if (!g_browser_open) return;
    SDL_FRect fr = {0, 0, (float)g_winw / g_scale, (float)g_winh / g_scale};
    draw_set_color((Color){0, 0, 0, 150});
    SDL_RenderFillRect(g_ren, &fr);
    const char *title = g_browser_target == BR_WIZ_UPDATE ? "Choose the update folder"
                        : g_browser_target == BR_WIZ_DLC  ? "Choose the DLC folder"
                                                          : "Choose the game folder";
    SDL_Texture *pt = panel_texture(BR_W, BR_H, title);
    if (pt) {
        SDL_FRect dst = {BR_X, BR_Y, BR_W, BR_H};
        SDL_RenderTexture(g_ren, pt, NULL, &dst);
    }
    {
        char fitted[256];
        fit_text(fitted, sizeof(fitted), g_browser_path, BR_W - 40, 13);
        draw_text_tex(BR_X + 20, BR_Y + 62, fitted, 13, W_MEDIUM, C_MUTED);
    }
    Rect lr = browser_list_rect();
    {
        SDL_FRect fr2 = {lr.x, lr.y, lr.w, lr.h};
        draw_set_color(C_LISTBG);
        SDL_RenderFillRect(g_ren, &fr2);
        SDL_FRect er = {lr.x, lr.y, lr.w, lr.h};
        draw_set_color(C_FIELD_EDGE);
        SDL_RenderRect(g_ren, &er);
    }
    SDL_Rect clip;
    clip.x = (int)lr.x; clip.y = (int)lr.y; clip.w = (int)lr.w; clip.h = (int)lr.h;
    SDL_SetRenderClipRect(g_ren, &clip);
    int first = (int)(g_br_scroll / 36.0f);
    int vis = (int)(lr.h / 36.0f) + 1;
    for (int i = first; i < g_br_count && i < first + vis; i++) {
        float ry = lr.y + i * 36.0f - g_br_scroll;
        char label[160];
        if (g_br_entries[i].parent) str_copy(label, sizeof(label), "..");
        else snprintf(label, sizeof(label), "%s/", g_br_entries[i].name);
        draw_text_tex(lr.x + 14, ry + 11, label, 14, W_MEDIUM, C_TEXT);
    }
    SDL_SetRenderClipRect(g_ren, NULL);
    if (g_br_count * 36.0f > lr.h) {
        float th = lr.h * lr.h / (g_br_count * 36.0f);
        float ty = lr.y + (lr.h - th) * (g_br_scroll / (g_br_count * 36.0f - lr.h > 0 ? g_br_count * 36.0f - lr.h : 1));
        fill_rect_raw((Rect){lr.x + lr.w - 8, lr.y + 2, 5, lr.h - 4}, C_FIELD_EDGE);
        fill_rect_raw((Rect){lr.x + lr.w - 8, ty, 5, th > 10 ? th : 10}, C_LIME);
    }
    {
        const char *foot = g_browser_err[0] ? g_browser_err
                                            : "Tap a folder to open it, then Select this folder to choose it.";
        char fitted[256];
        fit_text(fitted, sizeof(fitted), foot, 520, 12);
        draw_text_tex(BR_X + 20, BR_Y + BR_H - 52, fitted, 12, W_REGULAR,
                      g_browser_err[0] ? C_ERROR : C_MUTED);
    }
    draw_tab_idx(g_tab_br_select, 0, 0);
    draw_tab_idx(g_tab_br_cancel, 0, 0);
}
/* the setup wizard card (PC SetupWizard): game, update and DLC folders, checked as chosen */
static int g_wizard_open = 0;
static float g_wizard_prog = 0;
static SDL_Texture *g_wiz_tex = NULL;
static int g_wiz_built = 0;
static float g_wiz_x, g_wiz_y, g_wiz_w, g_wiz_h, g_wiz_buttons_y, g_wiz_summary_y;
static float g_wiz_field_y[3];
static char g_wiz_last_in[3][512];
static char g_wiz_note[3][288];
static Color g_wiz_note_col[3];
static Color g_wiz_summary_col;
static char g_wiz_summary[288];
static char g_wiz_override[288];
static Color g_wiz_override_col;
static int g_wiz_override_on = 0;
static int g_wiz_state[3];
static void wizard_build(void) {
    const char *intro =
        "LBPPC runs LittleBigPlanet 3 version 1.28 (US CUSA00473, or European CUSA00063). Choose your game and "
        "its 1.28 update: as in shadPS4, the update is read from its own folder and neither folder is changed. "
        "Choose folders you extracted yourself (a .pkg must be extracted first).";
    const char *headings[3] = {"Your game folder", "The 1.28 update folder", "Your DLC (optional)"};
    float tw = measure_text("Set up your game", 26);
    float tasc, tdesc;
    font_vmetrics(26, &tasc, &tdesc);
    float ow = 2.5f, tpad = ow + 2;
    float titleW = tw + 2 * tpad, titleH = tasc + tdesc + 2 * tpad;
    float introH = paragraph_height(intro, 14, 600, 1.35f);
    float hasc, hdesc;
    font_vmetrics(15, &hasc, &hdesc);
    float headingH = hasc + hdesc;
    float y = 44;
    float titleTop = y - 14;
    y += titleH - 14;
    float introTop = y;
    y += introH + 18;
    float headingTop[3];
    for (int i = 0; i < 3; i++) {
        headingTop[i] = y;
        y += 30;
        g_wiz_field_y[i] = y;
        y += 30 + 52;
    }
    float untouchedY = y;
    y += 58;
    g_wiz_summary_y = y;
    float untouchedH = paragraph_height(
        "The update is read from its own folder when you play, as in shadPS4: the same folders keep working there.",
        12, 600, 1.35f);
    (void)untouchedH;
    y += 76;
    g_wiz_buttons_y = y;
    float cardH = y + 40;
    g_wiz_w = 660;
    g_wiz_h = cardH;
    g_wiz_x = (DW - 660) / 2.0f;
    g_wiz_y = (DH - cardH) / 2.0f - 10;
    SDL_Surface *s = surf_new(660, (int)ceilf(cardH), SS);
    if (!s) return;
    felt_fill(s, SS, C_NIGHT, 1800);
    for (int iy = 0; iy < s->h; iy++) {
        float py = (iy + 0.5f) / SS;
        for (int ix = 0; ix < s->w; ix++) {
            float px = (ix + 0.5f) / SS;
            float d = sd_roundbox(px, py, 330, cardH / 2, 330, cardH / 2, 20);
            float cov = clampf(0.5f - 2.0f * d, 0, 1);
            Uint32 *cell = (Uint32 *)s->pixels + iy * (s->pitch / 4) + ix;
            Uint32 p = *cell;
            *cell = (p & 0xFFFFFF00u) | (Uint32)((p & 255) * cov);
        }
    }
    draw_rounded(s, 0, 0, 660, cardH, 20, (Color){0, 0, 0, 0}, C_LIME, 3);
    draw_text(s, 20, 11, "SETUP", 14, W_MEDIUM, C_PANELTITLE, NULL, 0);
    {
        float end = 20 + measure_text("SETUP", 14) + 36;
        for (float x = 20; x < end; x += 12) {
            float dw2 = x + 7 < end ? 7 : end - x;
            if (dw2 > 0.5f) draw_rect_d(s, x, 33, dw2, 2, C_LIME);
        }
    }
    SDL_Surface *ts = surf_new((int)ceilf(titleW), (int)ceilf(titleH), SS);
    if (ts) {
        draw_text(ts, tpad, tpad, "Set up your game", 26, W_BOLD, C_ORANGE, &C_CREAM, ow);
        SDL_Surface *tsh = surface_tinted_shadow(ts, 3 * SS, 170);
        float tcx = 20 + titleW / 2, tcy = titleTop + titleH / 2;
        if (tsh) { surface_blit_rotated(s, tsh, tcx, tcy + 2, 1.5f); SDL_DestroySurface(tsh); }
        surface_blit_rotated(s, ts, tcx, tcy, 1.5f);
        SDL_DestroySurface(ts);
    }
    draw_wrapped_into(s, 30, introTop, intro, 14, W_REGULAR, C_TEXT, 600);
    for (int i = 0; i < 3; i++) {
        float bcx = 30 + 13, bcy = headingTop[i] - 3 + 13;
        draw_circle_d(s, bcx, bcy, 13, C_LIME);
        char nb[8];
        snprintf(nb, sizeof(nb), "%d", i + 1);
        float ntw = measure_text(nb, 15);
        draw_text(s, bcx - ntw / 2, bcy - (hasc + hdesc) / 2 + 1, nb, 15, W_BOLD, C_NIGHT, NULL, 0);
        draw_text(s, 30 + 36, headingTop[i], headings[i], 15, W_SEMIBOLD, C_LIME, NULL, 0);
    }
    draw_text(s, 30, untouchedY, "Your game and update folders are never changed", 13, W_MEDIUM, C_LIME, NULL, 0);
    draw_wrapped_into(s, 32, untouchedY + 26,
                      "The update is read from its own folder when you play, as in shadPS4: the same folders keep working there.",
                      12, W_REGULAR, C_MUTED, 600);
    if (g_wiz_tex) SDL_DestroyTexture(g_wiz_tex);
    g_wiz_tex = SDL_CreateTextureFromSurface(g_ren, s);
    SDL_DestroySurface(s);
    for (int i = 0; i < 3; i++)
        tab_move_right(g_tab_wiz_browse[i], g_wiz_x + 660 - 30, g_wiz_y + g_wiz_field_y[i] + 15);
    int go = g_tab_wiz_go_use >= 0 ? g_tab_wiz_go_use : g_tab_wiz_go_setup;
    tab_move_right(go, g_wiz_x + 660 - 30, g_wiz_y + g_wiz_buttons_y);
    tab_move_right(g_tab_wiz_go_setup, g_wiz_x + 660 - 30, g_wiz_y + g_wiz_buttons_y);
    tab_move_right(g_tab_wiz_go_use, g_wiz_x + 660 - 30, g_wiz_y + g_wiz_buttons_y);
    tab_move_right(g_tab_wiz_cancel, g_tabs[go].cx - g_tabs[go].w / 2 - 16, g_wiz_y + g_wiz_buttons_y);
    g_tabs[g_tab_wiz_cancel].cx = g_tabs[g_tab_wiz_go_setup].cx - g_tabs[g_tab_wiz_go_setup].w / 2 - 16;
    g_wiz_built = 1;
}
static void wizard_open(void) {
    str_copy(g_fields[FLD_WIZ_GAME].buf, sizeof(g_fields[FLD_WIZ_GAME].buf), g_set.game);
    g_fields[FLD_WIZ_GAME].cursor = cp_count2(g_fields[FLD_WIZ_GAME].buf);
    str_copy(g_fields[FLD_WIZ_UPDATE].buf, sizeof(g_fields[FLD_WIZ_UPDATE].buf), g_set.update);
    g_fields[FLD_WIZ_UPDATE].cursor = cp_count2(g_fields[FLD_WIZ_UPDATE].buf);
    str_copy(g_fields[FLD_WIZ_DLC].buf, sizeof(g_fields[FLD_WIZ_DLC].buf), g_set.dlc);
    g_fields[FLD_WIZ_DLC].cursor = cp_count2(g_fields[FLD_WIZ_DLC].buf);
    for (int i = 0; i < 3; i++) g_wiz_last_in[i][0] = 0;
    g_wiz_override_on = 0;
    if (!g_wiz_built) wizard_build();
    g_wizard_open = 1;
    g_wizard_prog = 0;
}
static int wizard_plan_ready(void) {
    return g_wiz_state[0] == FS_OK && (g_wiz_state[1] == FS_OK || g_wiz_state[1] == FS_EMPTY) &&
           g_wiz_state[2] != FS_PROBLEM;
}
static void wizard_go(void) {
    Field *fg = &g_fields[FLD_WIZ_GAME];
    Field *fu = &g_fields[FLD_WIZ_UPDATE];
    /* chosen the wrong way round? (the PC Plan swaps them) */
    {
        char rg[640], ru[640];
        int cg = 0, cu = 0;
        int gfound = find_root_ex(fg->buf, rg, sizeof(rg), &cg);
        int ufound = fu->buf[0] ? find_root_ex(fu->buf, ru, sizeof(ru), &cu) : 0;
        char farc[700];
        int gfull = 0, ufull = 0;
        if (gfound) { snprintf(farc, sizeof(farc), "%s/base_001.farc", rg); gfull = file_exists2(farc); }
        if (ufound) { snprintf(farc, sizeof(farc), "%s/base_001.farc", ru); ufull = file_exists2(farc); }
        if (gfound && !gfull && ufound && ufull) {
            char tmp[512];
            str_copy(tmp, sizeof(tmp), rg);
            str_copy(fg->buf, sizeof(fg->buf), ru);
            str_copy(fu->buf, sizeof(fu->buf), tmp);
            fg->cursor = cp_count2(fg->buf);
            fu->cursor = cp_count2(fu->buf);
            log_line("Setup: game and update folders swapped (chosen the wrong way round)");
        }
    }
    if (!wizard_plan_ready()) {
        str_copy(g_wiz_override, sizeof(g_wiz_override),
                 g_wiz_state[0] != FS_OK ? "Choose a game folder holding eboot.bin first."
                                         : "Fix the folder marked in red above.");
        g_wiz_override_col = C_WARN;
        g_wiz_override_on = 1;
        return;
    }
    {
        char root[640];
        int count = 0;
        if (find_root_ex(fg->buf, root, sizeof(root), &count)) str_copy(g_set.game, sizeof(g_set.game), root);
        else str_copy(g_set.game, sizeof(g_set.game), fg->buf);
        if (fu->buf[0] && find_root_ex(fu->buf, root, sizeof(root), &count))
            str_copy(g_set.update, sizeof(g_set.update), root);
        else
            str_copy(g_set.update, sizeof(g_set.update), fu->buf);
        str_copy(g_set.dlc, sizeof(g_set.dlc), g_fields[FLD_WIZ_DLC].buf);
    }
    g_wizard_open = 0;
    g_wizard_prog = 0;
    {
        Field *mf = &g_fields[FLD_GAME];
        str_copy(mf->buf, sizeof(mf->buf), g_set.game);
        mf->cursor = cp_count2(mf->buf);
    }
    store_settings();
    refresh_game_status(1);
    set_state("Game folder set.", C_GOOD);
    log_line("Setup: game folder set to %s", g_set.game);
}
static void layout_wizard(void) {
    if (!g_wizard_open || !g_wiz_built) return;
    int fids[3] = {FLD_WIZ_GAME, FLD_WIZ_UPDATE, FLD_WIZ_DLC};
    for (int i = 0; i < 3; i++) {
        g_fields[fids[i]].rect = (Rect){g_wiz_x + 30, g_wiz_y + g_wiz_field_y[i], 440, 30};
        if (strcmp(g_fields[fids[i]].buf, g_wiz_last_in[i])) {
            str_copy(g_wiz_last_in[i], sizeof(g_wiz_last_in[i]), g_fields[fids[i]].buf);
            g_wiz_state[i] = folder_status(g_fields[fids[i]].buf, i, g_wiz_note[i], sizeof(g_wiz_note[i]),
                                           &g_wiz_note_col[i]);
            g_wiz_override_on = 0;
        }
    }
    if (g_wiz_override_on) {
        str_copy(g_wiz_summary, sizeof(g_wiz_summary), g_wiz_override);
        g_wiz_summary_col = g_wiz_override_col;
    } else if (g_wiz_state[0] == FS_EMPTY) {
        str_copy(g_wiz_summary, sizeof(g_wiz_summary), "Choose your game folder to begin.");
        g_wiz_summary_col = C_MUTED;
    } else if (g_wiz_state[0] == FS_PROBLEM || g_wiz_state[1] == FS_PROBLEM || g_wiz_state[2] == FS_PROBLEM) {
        str_copy(g_wiz_summary, sizeof(g_wiz_summary), "Fix the folder marked in red above.");
        g_wiz_summary_col = C_WARN;
    } else {
        str_copy(g_wiz_summary, sizeof(g_wiz_summary), "Ready: the update is read over the game when you play.");
        g_wiz_summary_col = C_GOOD;
    }
}
static void draw_wizard(void) {
    if (!g_wizard_open) return;
    float amount = 1.0f - (1.0f - g_wizard_prog) * (1.0f - g_wizard_prog) * (1.0f - g_wizard_prog);
    float rise = 18.0f * (1.0f - amount);
    {
        SDL_FRect fr = {0, 0, (float)g_winw / g_scale, (float)g_winh / g_scale};
        draw_set_color((Color){0, 0, 0, (int)(0.6f * amount * 255)});
        SDL_RenderFillRect(g_ren, &fr);
    }
    if (g_wiz_tex) {
        SDL_FRect dst = {g_wiz_x, g_wiz_y + rise, g_wiz_w, g_wiz_h};
        SDL_RenderTexture(g_ren, g_wiz_tex, NULL, &dst);
    }
    int fids[3] = {FLD_WIZ_GAME, FLD_WIZ_UPDATE, FLD_WIZ_DLC};
    for (int i = 0; i < 3; i++) {
        /* fields sit at absolute coords; the rise is over by the time they are usable */
        draw_field(&g_fields[fids[i]]);
        char fitted[256];
        fit_text(fitted, sizeof(fitted), g_wiz_note[i], 600, 12);
        draw_text_tex(g_wiz_x + 32, g_wiz_y + g_wiz_field_y[i] + 34, fitted, 12, W_REGULAR, g_wiz_note_col[i]);
        draw_tab_idx(g_tab_wiz_browse[i], rise, 0);
    }
    {
        char fitted[256];
        fit_text(fitted, sizeof(fitted), g_wiz_summary, 600, 13);
        draw_text_tex(g_wiz_x + 30, g_wiz_y + g_wiz_summary_y, fitted, 13, W_SEMIBOLD, g_wiz_summary_col);
    }
    draw_tab_idx(wizard_plan_ready() ? g_tab_wiz_go_use : g_tab_wiz_go_setup, rise, 0);
    draw_tab_idx(g_tab_wiz_cancel, rise, 0);
}

/* ---- hit testing, actions, events, main loop ---- */"""
rep("""/* ---- hit testing, actions, events, main loop ---- */""", section)

# browser + wizard hit-testing (raw coords), inserted after the popup branch
rep("""    if (g_popup.open) {""",
"""    if (g_browser_open) {
        int btabs[2] = {g_tab_br_select, g_tab_br_cancel};
        for (int i = 0; i < 2; i++) {
            int ti = btabs[i];
            if (ti >= 0 && rect_hit(tab_hit_rect(ti), x, ry)) {
                Hit h = {H_TAB, ti, 0};
                return h;
            }
        }
        Rect lr = browser_list_rect();
        if (rect_hit(lr, x, ry)) {
            int row = (int)((ry - lr.y + g_br_scroll) / 36.0f);
            if (row >= 0 && row < g_br_count) {
                Hit h = {H_BROWSER_ROW, row, 0};
                return h;
            }
            Hit h = {H_POPUP, -1, 0};
            return h;
        }
        return none;
    }
    if (g_wizard_open) {
        if (g_wizard_prog < 0.9f) return none;
        int wfids[3] = {FLD_WIZ_GAME, FLD_WIZ_UPDATE, FLD_WIZ_DLC};
        for (int i = 0; i < 3; i++)
            if (rect_hit(g_fields[wfids[i]].rect, x, ry)) {
                Hit h = {H_FIELD, wfids[i], 0};
                return h;
            }
        int wtabs[6] = {g_tab_wiz_browse[0], g_tab_wiz_browse[1], g_tab_wiz_browse[2],
                        g_tab_wiz_go_setup, g_tab_wiz_go_use, g_tab_wiz_cancel};
        for (int i = 0; i < 6; i++) {
            int ti = wtabs[i];
            if (ti >= 0 && rect_hit(tab_hit_rect(ti), x, ry)) {
                Hit h = {H_TAB, ti, 0};
                return h;
            }
        }
        return none;
    }
    if (g_popup.open) {""")

# activate: browser rows + new tab actions; rewire Browse/Set up
rep("""                case TA_BROWSE:
                    pull_fields();
                    refresh_game_status(0);
                    set_state("Game folder is fixed at /data/local/tmp/lbppc/game on Android.", C_MUTED);
                    log_line("Browse: fixed game folder on Android");
                    break;
                case TA_SETUP:
                    if (g_game_ready) set_state("Already set up: the 1.28 update is read over the game.", C_GOOD);
                    else set_state("Game data not found at /data/local/tmp/lbppc/game.", C_WARN);
                    break;""",
"""                case TA_BROWSE:
                    browser_open(BR_GAME, g_fields[FLD_GAME].buf);
                    break;
                case TA_SETUP:
                    wizard_open();
                    break;
                case TA_WIZ_BROWSE: {
                    int targets[3] = {FLD_WIZ_GAME, FLD_WIZ_UPDATE, FLD_WIZ_DLC};
                    int bt[3] = {BR_WIZ_GAME, BR_WIZ_UPDATE, BR_WIZ_DLC};
                    browser_open(bt[t->arg], g_fields[targets[t->arg]].buf);
                    break;
                }
                case TA_WIZ_GO: wizard_go(); break;
                case TA_WIZ_CANCEL:
                    g_wizard_open = 0;
                    g_wizard_prog = 0;
                    break;
                case TA_BR_SELECT: browser_apply_select(); break;
                case TA_BR_CANCEL: g_browser_open = 0; break;""")
rep("""        case H_BETA_CHECK: g_beta_dont = !g_beta_dont; break;""",
"""        case H_BROWSER_ROW: {
            if (h.idx >= 0 && h.idx < g_br_count) {
                char next[640];
                if (g_br_entries[h.idx].parent) {
                    str_copy(next, sizeof(next), g_browser_path);
                    char *slash = strrchr(next, '/');
                    if (slash && slash != next) *slash = 0;
                    else str_copy(next, sizeof(next), "/");
                } else {
                    snprintf(next, sizeof(next), "%s/%s", g_browser_path, g_br_entries[h.idx].name);
                }
                browser_navigate(next);
            }
            break;
        }
        case H_BETA_CHECK: g_beta_dont = !g_beta_dont; break;""")

# hit kind for browser rows
rep("H_LOG_CLOSE, H_LOG_AREA };", "H_LOG_CLOSE, H_LOG_AREA, H_BROWSER_ROW };")

# escape/back: browser, then wizard, before the log
rep("""        else if (g_beta_open) beta_close();
        else if (g_log_open) { g_log_open = 0; write_log_file(); }""",
"""        else if (g_beta_open) beta_close();
        else if (g_browser_open) g_browser_open = 0;
        else if (g_wizard_open) { g_wizard_open = 0; g_wizard_prog = 0; }
        else if (g_log_open) { g_log_open = 0; write_log_file(); }""")

# browser list drag + wheel
rep("""    if (g_popup.open) g_drag_kind = rect_hit(g_popup.rect, x, y) ? 3 : 0;""",
"""    if (g_popup.open) g_drag_kind = rect_hit(g_popup.rect, x, y) ? 3 : 0;
    else if (g_browser_open) g_drag_kind = rect_hit(browser_list_rect(), x, y - g_scroll) ? 7 : 0;""")
rep("""    if (g_drag_kind == 2) {""",
"""    if (g_drag_kind == 7 && g_browser_open) {
        float mx = g_br_count * 36.0f - browser_list_rect().h;
        if (mx < 0) mx = 0;
        g_br_scroll = clampf(g_down_btnscroll - dy, 0, mx);
    } else if (g_drag_kind == 2) {""")
rep("""    if (g_popup.open && rect_hit(g_popup.rect, g_ptr_x, g_ptr_y)) {""",
"""    if (g_browser_open && rect_hit(browser_list_rect(), g_ptr_x, g_ptr_y - g_scroll)) {
        float mx = g_br_count * 36.0f - browser_list_rect().h;
        if (mx < 0) mx = 0;
        g_br_scroll = clampf(g_br_scroll - steps * 36, 0, mx);
    } else if (g_popup.open && rect_hit(g_popup.rect, g_ptr_x, g_ptr_y)) {""")
# g_down_btnscroll doubles as the browser/mark scroll start value (set already, but set it for kind 7 too)
rep("""    g_down_btnscroll = g_btn_scroll;""",
"""    g_down_btnscroll = g_browser_open ? g_br_scroll : g_btn_scroll;""")

# draw order + layout hookup
rep("""    draw_touch_overlay();
    draw_popup();""",
"""    draw_touch_overlay();
    draw_popup();
    draw_wizard();
    draw_browser();""")
rep("""    layout_bar();
    layout_log_overlay();
}""",
"""    layout_bar();
    layout_log_overlay();
    layout_wizard();
}""")
# wizard opening animation advances with the beta card's
rep("""    if (g_beta_open && g_beta_prog < 1.0f) {
        g_beta_prog += dt / 0.192f;
        if (g_beta_prog > 1.0f) g_beta_prog = 1.0f;
    }""",
"""    if (g_beta_open && g_beta_prog < 1.0f) {
        g_beta_prog += dt / 0.192f;
        if (g_beta_prog > 1.0f) g_beta_prog = 1.0f;
    }
    if (g_wizard_open && g_wizard_prog < 1.0f) {
        g_wizard_prog += dt / 0.192f;
        if (g_wizard_prog > 1.0f) g_wizard_prog = 1.0f;
    }""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
