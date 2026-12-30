p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep("    float zoomed = fit * 1.25f;", "    float zoomed = fit * 1.18f;")
rep("""    draw_browser();
    draw_log_overlay();""",
"""    draw_browser();
    if (g_maxscroll > 0.5f) {
        float vis_h = g_visible_design_h();
        float track_h = DH - 160;
        float thumb_h = track_h * vis_h / DH;
        float ty = 80 + (track_h - thumb_h) * (g_scroll / g_maxscroll);
        SDL_FRect tr = {DW - 14, 80, 6, track_h};
        draw_set_color(C_FIELD_EDGE);
        SDL_RenderFillRect(g_ren, &tr);
        SDL_FRect th = {DW - 14, ty, 6, thumb_h};
        draw_set_color(C_LIME);
        SDL_RenderFillRect(g_ren, &th);
    }
    draw_log_overlay();""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
