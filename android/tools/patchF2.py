p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

# --- touch pad: in-game only ---
rep("""static SDL_Joystick *g_touch_joy = NULL;""",
"""static SDL_Joystick *g_touch_joy = NULL;
static int g_touch_in_game = 0; /* set by the game session (lbpmobile_touch_pad_set_in_game) */""")
rep("""static void draw_touch_overlay(void) {
    if (!g_set.touch_enabled) return;""",
"""static void draw_touch_overlay(void) {
    if (!g_set.touch_enabled || !g_touch_in_game) return;""")
rep("""    if (from_finger && g_set.touch_enabled && !g_beta_open) {""",
"""    if (from_finger && g_set.touch_enabled && g_touch_in_game && !g_beta_open) {""")
rep("""    if (fid != 0 && g_set.touch_enabled && touch_finger_motion(fid, x, y - g_scroll)) return;""",
"""    if (fid != 0 && g_set.touch_enabled && g_touch_in_game && touch_finger_motion(fid, x, y - g_scroll)) return;""")
rep("""    if (fid != 0 && g_set.touch_enabled && touch_finger_up(fid)) return;""",
"""    if (fid != 0 && g_set.touch_enabled && g_touch_in_game && touch_finger_up(fid)) return;""")
rep("""    g_tf_count = 0;
    memset(g_tb_pressed, 0, sizeof(g_tb_pressed));
    memset(g_touch_axis, 0, sizeof(g_touch_axis));""",
"""    g_tf_count = 0;
    memset(g_tb_pressed, 0, sizeof(g_tb_pressed));
    memset(g_touch_axis, 0, sizeof(g_touch_axis));
    g_touch_in_game = 0;""")
rep("""int lbpmobile_launcher_main(int argc, char *argv[]) {""",
"""/* The full-game build calls this while the game runs: only then is the touch pad drawn and
   fed touches (attach/detach the virtual DualShock with it). In the launcher it stays hidden. */
void lbpmobile_touch_pad_set_in_game(int on) {
    g_touch_in_game = on;
    if (on) touch_pad_attach();
}
int lbpmobile_launcher_main(int argc, char *argv[]) {""")
# no virtual pad work in the launcher at all
rep("""    if (g_set.touch_enabled) touch_pad_attach();
}""",
"""}""")
rep("""                if (sw->on) touch_pad_attach();
                else touch_pad_detach();""",
"""                if (sw->on && g_touch_in_game) touch_pad_attach();
                else touch_pad_detach();""")

# --- dirty-only rendering (no idle redraws hammering the emulator/host GPU) ---
rep("""static void anim_update(float dt) {""",
"""static int anim_update(float dt) {
    int active = 0;""")
rep("""    if (g_beta_open && g_beta_prog < 1.0f) {
        g_beta_prog += dt / 0.192f;""",
"""    if (g_beta_open && g_beta_prog < 1.0f) {
        active = 1;
        g_beta_prog += dt / 0.192f;""")
rep("""    if (g_wizard_open && g_wizard_prog < 1.0f) {
        g_wizard_prog += dt / 0.192f;""",
"""    if (g_wizard_open && g_wizard_prog < 1.0f) {
        active = 1;
        g_wizard_prog += dt / 0.192f;""")
rep("""        if (fabsf(t->scale_cur - target) < 0.002f) t->scale_cur = target;
    }
}""",
"""        if (fabsf(t->scale_cur - target) < 0.002f) t->scale_cur = target;
        else active = 1;
    }
    return active;
}""")
old_run = """static int run_session(void) {
    g_running = 1;
    g_play_requested = 0;
    Uint64 last = SDL_GetTicks();
    while (g_running) {
        layout_all();
        int handled = 0;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            handle_event(&e);
            handled = 1;
            if (!g_running || g_play_requested) break;
        }
        if (!handled && g_running && !g_play_requested) {
            if (SDL_WaitEventTimeout(&e, 16)) handle_event(&e);
        }
        if (!g_running || g_play_requested) break;
        Uint64 now = SDL_GetTicks();
        float dt = (float)(now - last) / 1000.0f;
        if (dt > 0.1f) dt = 0.1f;
        if (dt < 0) dt = 0;
        last = now;
        anim_update(dt);
        draw_frame(g_ren);
        SDL_RenderPresent(g_ren);
    }
    return g_play_requested;
}"""
new_run = """static int run_session(void) {
    g_running = 1;
    g_play_requested = 0;
    Uint64 last = SDL_GetTicks();
    int first = 1;
    int last_blink = -1;
    while (g_running) {
        layout_all();
        int handled = 0;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            handle_event(&e);
            handled = 1;
            if (!g_running || g_play_requested) break;
        }
        if (!handled && g_running && !g_play_requested) {
            if (SDL_WaitEventTimeout(&e, 16)) {
                handle_event(&e);
                handled = 1;
            }
        }
        if (!g_running || g_play_requested) break;
        Uint64 now = SDL_GetTicks();
        float dt = (float)(now - last) / 1000.0f;
        if (dt > 0.1f) dt = 0.1f;
        if (dt < 0) dt = 0;
        last = now;
        int anim = anim_update(dt);
        int blink = g_focus >= 0 ? (int)((now / 500) % 2) : -1;
        if (first || handled || anim || blink != last_blink) {
            draw_frame(g_ren);
            SDL_RenderPresent(g_ren);
            first = 0;
        }
        last_blink = blink;
    }
    return g_play_requested;
}"""
rep(old_run, new_run)

# --- file explorer: tap a folder to open it, tap a game folder to choose it (one tap) ---
rep("""    g_tab_br_select = tab_add("Select this folder", 15, 12, 9, W_BOLD, -2, 1, PAGE_CUSTOM, TA_BR_SELECT, 0, 1, 0);""",
"""    g_tab_br_select = tab_add("Use this folder", 15, 12, 9, W_BOLD, -2, 1, PAGE_CUSTOM, TA_BR_SELECT, 0, 1, 0);""")
rep("""    if (start && *start && stat(start, &st) == 0 && S_ISDIR(st.st_mode)) {
        /* a chosen game folder itself is a fine place to start browsing */
        str_copy(startbuf, sizeof(startbuf), start);
    } else if""",
"""    if (start && *start && stat(start, &st) == 0 && S_ISDIR(st.st_mode)) {
        str_copy(startbuf, sizeof(startbuf), start);
        /* for a game folder, start one level up so the folder itself is one tap away */
        if (target == BR_GAME || target == BR_WIZ_GAME) {
            char *slash = strrchr(startbuf, '/');
            if (slash && slash != startbuf) *slash = 0;
        }
    } else if""")
rep("""    /* footer tabs, absolute design coords (the browser ignores page scroll) */
    tab_move_right(g_tab_br_select, BR_X + BR_W - 30, BR_Y + BR_H - 40);
    tab_move_right(g_tab_br_cancel, g_tabs[g_tab_br_select].cx - g_tabs[g_tab_br_select].w / 2 - 16, BR_Y + BR_H - 40);""",
"""    /* "Use this folder" sits in the header (chooses the folder being viewed); Cancel in the footer */
    tab_move_right(g_tab_br_select, BR_X + BR_W - 30, BR_Y + 72);
    tab_move_right(g_tab_br_cancel, BR_X + BR_W - 30, BR_Y + BR_H - 40);""")
rep("""        const char *foot = g_browser_err[0] ? g_browser_err
                                            : "Tap a folder to open it, then Select this folder to choose it.";""",
"""        const char *foot = g_browser_err[0] ? g_browser_err
                                            : "Tap a folder to open it. Tap a game folder to choose it.";""")
rep("""    draw_tab_idx(g_tab_br_select, 0, 0);
    draw_tab_idx(g_tab_br_cancel, 0, 0);""",
"""    g_tabs[g_tab_br_select].enabled = g_browser_target == BR_WIZ_DLC || is_root_dir(g_browser_path);
    draw_tab_idx(g_tab_br_select, 0, 0);
    draw_tab_idx(g_tab_br_cancel, 0, 0);""")
rep("""                } else {
                    snprintf(next, sizeof(next), "%s/%s", g_browser_path, g_br_entries[h.idx].name);
                }
                browser_navigate(next);""",
"""                } else {
                    snprintf(next, sizeof(next), "%s/%s", g_browser_path, g_br_entries[h.idx].name);
                    /* one tap on a game/update folder chooses it outright */
                    if ((g_browser_target == BR_GAME || g_browser_target == BR_WIZ_GAME ||
                         g_browser_target == BR_WIZ_UPDATE) &&
                        is_root_dir(next)) {
                        browser_navigate(next);
                        browser_apply_select();
                        break;
                    }
                }
                browser_navigate(next);""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
