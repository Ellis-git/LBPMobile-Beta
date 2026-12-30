p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

# bigger touch targets on every tab (Play was missable by a few pixels)
rep("""    return (Rect){t->cx - w / 2 - 4, t->cy - h / 2 - 4, w + 8, h + 8};""",
"""    return (Rect){t->cx - w / 2 - 16, t->cy - h / 2 - 12, w + 32, h + 24};""")
# feedback instead of silence when Play can't start
rep("""static void do_play(void) {
    if (!(g_game_ready || g_game_warn)) return;
    pull_fields();
    refresh_game_status(0);
    if (!(g_game_ready || g_game_warn)) return;""",
"""static void do_play(void) {
    if (!(g_game_ready || g_game_warn)) {
        set_state("Choose your game folder first (Browse... or Set up...).", C_WARN);
        log_line("Play pressed but no game folder is ready");
        return;
    }
    pull_fields();
    refresh_game_status(0);
    if (!(g_game_ready || g_game_warn)) {
        set_state("Game folder not found. Use Browse... or Set up... to choose it.", C_WARN);
        log_line("Play pressed but game folder not found: %s", g_set.game);
        return;
    }""")
rep("""        case H_TAB: {
            Tab *t = &g_tabs[h.idx];
            if (!t->enabled) return;""",
"""        case H_TAB: {
            Tab *t = &g_tabs[h.idx];
            if (!t->enabled) {
                if (t->action == TA_PLAY) {
                    set_state("Choose your game folder first (Browse... or Set up...).", C_WARN);
                    log_line("Play pressed but the game folder isn't ready");
                }
                return;
            }""")
# frame signature: motion-only events that change nothing no longer force a redraw
rep("""static int run_session(void) {""",
"""static unsigned frame_signature(void) {
    unsigned h = 2166136261u;
#define FMIX(x) h = (h ^ (unsigned)(x)) * 16777619u
    FMIX(g_page + 2);
    FMIX((int)(g_scroll * 2) + 3);
    FMIX(g_hover_tab + 2);
    FMIX(g_press_tab + 2);
    FMIX(g_focus + 2);
    FMIX(g_popup.open ? 1 : 0);
    FMIX((int)g_popup.scroll);
    FMIX(g_popup.combo_id + 2);
    FMIX(g_beta_open);
    FMIX(g_wizard_open);
    FMIX(g_log_open);
    FMIX(g_capture_row + 2);
    FMIX(g_capture_slot);
    FMIX((int)g_btn_scroll);
    FMIX(g_log_scroll);
    FMIX((int)(g_gyro * 100));
    FMIX(g_set.touch_opacity);
    FMIX(g_set.online);
    for (int i = 0; i < CB_COUNT; i++) FMIX(g_combos[i].cur + 1);
    for (int i = 0; i < N_INI_SW; i++) FMIX(g_inisw[i].on);
    for (int i = 0; i < 7; i++) FMIX(g_set.diag[i]);
    for (int i = 0; i < g_tabs_n; i++) FMIX((int)(g_tabs[i].scale_cur * 100));
    for (const char *p = g_state_text; *p; p++) FMIX((unsigned char)*p);
#undef FMIX
    return h;
}
static int run_session(void) {""")
rep("""        int handled = 0;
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
        }""",
"""        int handled = 0;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            int motion_only = e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_FINGER_MOTION;
            handle_event(&e);
            if (!motion_only) handled = 1;
            if (!g_running || g_play_requested) break;
        }
        if (!handled && g_running && !g_play_requested) {
            if (SDL_WaitEventTimeout(&e, 16)) {
                int motion_only = e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_FINGER_MOTION;
                handle_event(&e);
                if (!motion_only) handled = 1;
            }
        }""")
rep("""    int first = 1;
    int last_blink = -1;""",
"""    int first = 1;
    int last_blink = -1;
    unsigned last_sig = 0;""")
rep("""        int anim = anim_update(dt);
        int blink = g_focus >= 0 ? (int)((now / 500) % 2) : -1;
        if (first || handled || anim || blink != last_blink || g_dirty_force) {
            draw_frame(g_ren);
            SDL_RenderPresent(g_ren);
            first = 0;
            g_dirty_force = 0;
        }""",
"""        int anim = anim_update(dt);
        int blink = g_focus >= 0 ? (int)((now / 500) % 2) : -1;
        unsigned sig = frame_signature();
        if (first || handled || anim || blink != last_blink || g_dirty_force || sig != last_sig) {
            draw_frame(g_ren);
            SDL_RenderPresent(g_ren);
            first = 0;
            g_dirty_force = 0;
            last_sig = sig;
        }""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
