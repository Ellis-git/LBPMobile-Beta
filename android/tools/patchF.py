p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

# the touch pad is in-game UI: it never draws or takes touches in the launcher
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
# exported for the game session: the pad shows only while a game runs on this window
rep("""int lbpmobile_launcher_main(int argc, char *argv[]) {""",
"""/* The full-game build calls this while the game runs: only then is the touch pad drawn and
   fed touches (attach/detach the virtual DualShock with it). In the launcher it stays hidden. */
void lbpmobile_touch_pad_set_in_game(int on) {
    g_touch_in_game = on;
    if (on) touch_pad_attach();
}
int lbpmobile_launcher_main(int argc, char *argv[]) {""")

# dirty-only rendering: redraw only on events, running animations, or the field caret blink
rep("""static void anim_update(float dt) {""",
"""static int anim_update(float dt) {
    int active = 0;""")
rep("""    if (g_beta_open && g_beta_prog < 1.0f) {
        g_beta_prog += dt / 0.192f;
        if (g_beta_prog > 1.0f) g_beta_prog = 1.0f;
    }""",
"""    if (g_beta_open && g_beta_prog < 1.0f) {
        active = 1;
        g_beta_prog += dt / 0.192f;
        if (g_beta_prog > 1.0f) g_beta_prog = 1.0f;
    }""")
rep("""    if (g_wizard_open && g_wizard_prog < 1.0f) {
        g_wizard_prog += dt / 0.192f;
        if (g_wizard_prog > 1.0f) g_wizard_prog = 1.0f;
    }""",
"""    if (g_wizard_open && g_wizard_prog < 1.0f) {
        active = 1;
        g_wizard_prog += dt / 0.192f;
        if (g_wizard_prog > 1.0f) g_wizard_prog = 1.0f;
    }""")
rep("""        if (fabsf(t->scale_cur - target) < 0.002f) t->scale_cur = target;""",
"""        if (fabsf(t->scale_cur - target) < 0.002f) t->scale_cur = target;
        else active = 1;""")
rep("""static SDL_Texture *make_closebtn_texture(void) {""",
"""    return active;
}
static SDL_Texture *make_closebtn_texture(void) {""")
# the tab loop's closing brace now needs the function's own close before the return: handled by the
# brace layout above (anim_update's body ends right before make_closebtn_texture) -- nothing to add.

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
open(p, 'w', encoding='utf-8').write(s)
print('ok')
