p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep("""static const Opt DISCORD_OPTS[] = {""",
"""static const Opt TOUCH_LAYOUT_OPTS[] = {{"Text", "text"}, {"Symbols", "symbols"}};
static const Opt DISCORD_OPTS[] = {""")
rep("""    combo_setup(CB_MENULOOK, PAGE_EXTRAS, "In-game menu look", g_menulook_opts, g_menulook_n);""",
"""    combo_setup(CB_MENULOOK, PAGE_EXTRAS, "In-game menu look", g_menulook_opts, g_menulook_n);
    combo_setup(CB_TOUCH_LAYOUT, PAGE_CONTROLS, "Layout", TOUCH_LAYOUT_OPTS, 2);""")
rep("""        g_combos[CB_MENULOOK].cur = opts_find(g_menulook_opts, g_menulook_n, vbuf);
    }""",
"""        g_combos[CB_MENULOOK].cur = opts_find(g_menulook_opts, g_menulook_n, vbuf);
    }
    g_combos[CB_TOUCH_LAYOUT].cur = opts_find(TOUCH_LAYOUT_OPTS, 2, g_set.touch_layout);""")
rep("""        case CB_MENULOOK:""",
"""        case CB_TOUCH_LAYOUT:
            str_copy(g_set.touch_layout, sizeof(g_set.touch_layout), v);
            ini_set("touch_pad_layout", v);
            break;
        case CB_MENULOOK:""")
rep("""static Rect g_gyro_track;""",
"""static Rect g_gyro_track;
static Rect g_touch_track;
static float g_touch_y = 0, g_btn_panel_top = 0, g_btn_panel_h = 490;""")
rep("""    g_gyro_track = (Rect){right + 160, cy0 + 93, half - 160 - 60, 18};
    g_btn_list_rect = (Rect){PANEL_X + 14, GAME_Y + 210 + 66, PANEL_W - 28, 490 - 104};""",
"""    g_gyro_track = (Rect){right + 160, cy0 + 93, half - 160 - 60, 18};
    /* Touch controller panel between Controllers and Buttons */
    g_touch_y = GAME_Y + 210;
    {
        int itch = inisw_by_key("touch_pad");
        if (itch >= 0) switch_layout_rect(&g_inisw[itch].rect, g_inisw[itch].def->label, PANEL_X + 20, g_touch_y + 44);
    }
    combo_by_id(CB_TOUCH_LAYOUT)->rect = (Rect){right + 130, g_touch_y + 40, half - 130, 28};
    g_touch_track = (Rect){PANEL_X + 170, g_touch_y + 95, 320, 18};
    g_btn_panel_top = g_touch_y + 176 + 12;
    g_btn_panel_h = (GAME_Y + 700) - g_btn_panel_top;
    g_btn_list_rect = (Rect){PANEL_X + 14, g_btn_panel_top + 66, PANEL_W - 28, g_btn_panel_h - 104};""")
rep("""    link_place_right(rs, PANEL_X + PANEL_W - 20, GAME_Y + 210 + 21);""",
"""    link_place_right(rs, PANEL_X + PANEL_W - 20, g_btn_panel_top + 21);""")
rep("""    float by = cy0 + 210;
    blit_d(panel_texture(PANEL_W, 490, "Buttons"), PANEL_X, by, PANEL_W, 490);""",
"""    /* Touch controller panel */
    blit_d(panel_texture(PANEL_W, 176, "Touch controller"), PANEL_X, g_touch_y, PANEL_W, 176);
    {
        int itch = inisw_by_key("touch_pad");
        if (itch >= 0) draw_switch_at(g_inisw[itch].rect, g_inisw[itch].def->label, g_inisw[itch].on, 0);
        float right2 = PANEL_X + 20 + ((PANEL_W - 40) / 2 - 10) + 20;
        dtext(right2, g_touch_y + 45, "Layout", 13, W_MEDIUM, C_TEXT);
        draw_combo(combo_by_id(CB_TOUCH_LAYOUT));
        dtext(PANEL_X + 20, g_touch_y + 96, "Opacity", 13, W_MEDIUM, C_TEXT);
        char obuf[16];
        snprintf(obuf, sizeof(obuf), "%d%%", g_set.touch_opacity);
        draw_linear_slider(g_touch_track, (g_set.touch_opacity - 30) / 70.0f, obuf);
        dpara(PANEL_X + 22, g_touch_y + 140,
              "Shows a DualShock touch pad over the game. Sticks, buttons and the touchpad work together (multi-touch).",
              12, W_REGULAR, C_MUTED, PANEL_W - 44);
    }
    float by = g_btn_panel_top;
    blit_d(panel_texture(PANEL_W, (int)g_btn_panel_h, "Buttons"), PANEL_X, by, PANEL_W, g_btn_panel_h);""")
rep("""        dtext_mid(PANEL_X + 20, by + 490 - 22, fitted, 12, W_REGULAR, g_st_buttons.col);""",
"""        dtext_mid(PANEL_X + 20, by + g_btn_panel_h - 22, fitted, 12, W_REGULAR, g_st_buttons.col);""")
rep("""    panel_texture(PANEL_W, 490, "Buttons");""",
"""    panel_texture(PANEL_W, 176, "Touch controller");
    panel_texture(PANEL_W, 302, "Buttons");""")
# linear slider helper + opacity drag, next to the gyro slider
rep("""static void draw_gyro(void) {""",
"""static void draw_linear_slider(Rect track, float pos, const char *value_text) {
    float x = track.x, cy = track.y + track.h / 2, w = track.w;
    float kx = x + clampf(pos, 0, 1) * w;
    fill_rect_d((Rect){x, cy - 4, w, 8}, C_FIELD_EDGE);
    fill_rect_d((Rect){x, cy - 4, kx - x > 0 ? kx - x : 0, 8}, C_LIME);
    draw_dot(kx, cy, 24, C_LIME);
    draw_dot(kx, cy, 17, RGB(255, 255, 255));
    dtext_mid(x + w + 18, cy, value_text, 13, W_SEMIBOLD, C_TEXT);
}
static void touch_opacity_drag_to(float x) {
    float pos = (x - g_touch_track.x) / (g_touch_track.w > 0 ? g_touch_track.w : 1);
    pos = clampf(pos, 0, 1);
    g_set.touch_opacity = 30 + (int)roundf(pos * 70);
}
static void draw_gyro(void) {""")
# hit testing: touch opacity track is slider aux 1
rep("""        Rect track = {g_gyro_track.x - 4, g_gyro_track.y - 4, g_gyro_track.w + 8, g_gyro_track.h + 8};
        if (rect_hit(track, x, y)) {
            Hit h = {H_SLIDER, -1, 0};
            return h;
        }""",
"""        Rect track = {g_gyro_track.x - 4, g_gyro_track.y - 4, g_gyro_track.w + 8, g_gyro_track.h + 8};
        if (rect_hit(track, x, y)) {
            Hit h = {H_SLIDER, -1, 0};
            return h;
        }
        Rect otrack = {g_touch_track.x - 4, g_touch_track.y - 4, g_touch_track.w + 8, g_touch_track.h + 8};
        if (rect_hit(otrack, x, y)) {
            Hit h = {H_SLIDER, -1, 1};
            return h;
        }""")
rep("""    if (h.kind == H_SLIDER) {
        g_drag_kind = 5;
        gyro_drag_to(x);
        return;
    }""",
"""    if (h.kind == H_SLIDER) {
        if (h.aux == 1) {
            g_drag_kind = 6;
            touch_opacity_drag_to(x);
        } else {
            g_drag_kind = 5;
            gyro_drag_to(x);
        }
        return;
    }""")
rep("""    if (g_drag_kind == 5) {
        gyro_drag_to(x);
        return;
    }""",
"""    if (g_drag_kind == 5) {
        gyro_drag_to(x);
        return;
    }
    if (g_drag_kind == 6) {
        touch_opacity_drag_to(x);
        return;
    }""")
rep("""        log_line("Setting gyro_sensitivity = %s", buf);
    } else {""",
"""        log_line("Setting gyro_sensitivity = %s", buf);
    } else if (g_drag_kind == 6) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%d", g_set.touch_opacity);
        ini_set("touch_pad_opacity", buf);
        set_status(&g_st_pads, "Saved.", C_GOOD);
        log_line("Setting touch_pad_opacity = %s", buf);
    } else {""")
# toggling the touch controller attaches/detaches its virtual pad
rep("""            sw->on = !sw->on;
            ini_set(key, sw->on ? "1" : "0");""",
"""            sw->on = !sw->on;
            ini_set(key, sw->on ? "1" : "0");
            if (!strcmp(key, "touch_pad")) {
                g_set.touch_enabled = sw->on;
                if (sw->on) touch_pad_attach();
                else touch_pad_detach();
            }""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
