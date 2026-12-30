p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

# log the beta tab geometry once at build time
rep("""    float cw2 = measure_text("Don't show this again", 13);""",
"""    LOGI("beta card x=%.1f y=%.1f h=%.1f buttonsY=%.1f gotit cx=%.1f cy=%.1f w=%.1f h=%.1f texw=%.1f texh=%.1f",
         g_beta_x, g_beta_y, g_beta_h, g_beta_buttons_y,
         g_tabs[g_tab_gotit].cx, g_tabs[g_tab_gotit].cy, g_tabs[g_tab_gotit].w, g_tabs[g_tab_gotit].h,
         g_tabs[g_tab_gotit].tex[0].tw, g_tabs[g_tab_gotit].tex[0].th);
    float cw2 = measure_text("Don't show this again", 13);""")
# dedupe SDL's synthesised mouse stream against the finger stream (same touch, twice)
rep("""static void pointer_down(float x, float y, int button) {""",
"""static Uint32 g_last_finger_ms = 0;
static float g_last_finger_x = 0, g_last_finger_y = 0;
static void pointer_down_src(float x, float y, int button, int from_finger) {
    Uint32 now = SDL_GetTicks();
    if (from_finger) {
        g_last_finger_ms = now;
        g_last_finger_x = x;
        g_last_finger_y = y;
    } else if (now - g_last_finger_ms < 120 && fabsf(x - g_last_finger_x) < 4 && fabsf(y - g_last_finger_y) < 4) {
        return; /* the same touch, also delivered as a mouse event */
    }""")
rep("""static void pointer_up(float x, float y) {""",
"""static void pointer_down(float x, float y, int button) { pointer_down_src(x, y, button, 0); }
static void pointer_up(float x, float y) {""")
s = s.replace('pointer_down(e->tfinger.x * g_winw, e->tfinger.y * g_winh, 1);',
              'pointer_down_src(to_design_x(e->tfinger.x * g_winw), to_design_y(e->tfinger.y * g_winh), 1, 1);')
# the finger conversions from the previous patch are already applied; fix the up/motion calls to use src variant for down only
open(p, 'w', encoding='utf-8').write(s)
print('ok')
