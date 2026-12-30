p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep("""/* ---- widget construction ---- */""",
"""static void touch_pad_attach(void);
static void touch_pad_detach(void);
/* ---- widget construction ---- */""")

touch_section = r"""/* ---- touch DualShock pad (Controls page's "Touch controller") ----
   Layout after the usual on-screen DualShock overlays (VirtualGamePad-style): left stick +
   d-pad on the left, face-button diamond + right stick on the right, shoulders at the top.
   Buttons are drawn as text pills (or PS symbols), multi-touch tracked per finger, and fed to
   an SDL virtual gamepad (the same desc the runtime's test pads use) so the game reads them
   exactly like a DualShock. */
enum { TBA_CROSS, TBA_CIRCLE, TBA_SQUARE, TBA_TRIANGLE, TBA_L1, TBA_R1, TBA_L2, TBA_R2,
       TBA_L3, TBA_R3, TBA_SHARE, TBA_PS, TBA_OPTIONS, TBA_TOUCHPAD,
       TBA_DUP, TBA_DDOWN, TBA_DLEFT, TBA_DRIGHT, TBA_COUNT };
static const char *TB_LABEL[TBA_COUNT] = {
    "CROSS", "CIRCLE", "SQUARE", "TRIANGLE", "L1", "R1", "L2", "R2",
    "L3", "R3", "SHARE", "PS", "OPTIONS", "TOUCHPAD",
    "UP", "DOWN", "LEFT", "RIGHT",
};
static Rect g_tb_rect[TBA_COUNT];
static const float TB_STICK_C[2][2] = {{200, 820}, {980, 820}};
static const float TB_STICK_R = 78;
static int g_tb_pressed[TBA_COUNT];
static float g_touch_axis[4];
typedef struct { SDL_FingerID id; int action; int stick; } TouchFinger;
static TouchFinger g_tfingers[10];
static int g_tf_count = 0;
static SDL_JoystickID g_touch_vid = 0;
static SDL_Joystick *g_touch_joy = NULL;
static void touch_layout(void) {
    int symbols = !strcmp(g_set.touch_layout, "symbols");
    g_tb_rect[TBA_L1] = (Rect){35, 183, 150, 54};
    g_tb_rect[TBA_L2] = (Rect){35, 273, 150, 54};
    g_tb_rect[TBA_R1] = (Rect){995, 183, 150, 54};
    g_tb_rect[TBA_R2] = (Rect){995, 273, 150, 54};
    g_tb_rect[TBA_SHARE] = (Rect){375, 226, 110, 48};
    g_tb_rect[TBA_PS] = (Rect){550, 210, 80, 80};
    g_tb_rect[TBA_OPTIONS] = (Rect){695, 226, 110, 48};
    g_tb_rect[TBA_TOUCHPAD] = (Rect){440, 305, 300, 110};
    g_tb_rect[TBA_L3] = (Rect){155, 678, 90, 44};
    g_tb_rect[TBA_R3] = (Rect){935, 678, 90, 44};
    g_tb_rect[TBA_DUP] = (Rect){388, 656, 64, 64};
    g_tb_rect[TBA_DDOWN] = (Rect){388, 800, 64, 64};
    g_tb_rect[TBA_DLEFT] = (Rect){316, 728, 64, 64};
    g_tb_rect[TBA_DRIGHT] = (Rect){460, 728, 64, 64};
    if (symbols) {
        g_tb_rect[TBA_TRIANGLE] = (Rect){762, 607, 76, 76};
        g_tb_rect[TBA_CIRCLE] = (Rect){840, 692, 76, 76};
        g_tb_rect[TBA_CROSS] = (Rect){762, 777, 76, 76};
        g_tb_rect[TBA_SQUARE] = (Rect){677, 692, 76, 76};
    } else {
        g_tb_rect[TBA_TRIANGLE] = (Rect){741, 621, 118, 48};
        g_tb_rect[TBA_CIRCLE] = (Rect){826, 706, 118, 48};
        g_tb_rect[TBA_CROSS] = (Rect){741, 791, 118, 48};
        g_tb_rect[TBA_SQUARE] = (Rect){656, 706, 118, 48};
    }
}
static int touch_overlay_hit(float x, float y, int *stick_out) {
    *stick_out = -1;
    touch_layout();
    for (int s = 0; s < 2; s++) {
        float dx = x - TB_STICK_C[s][0], dy = y - TB_STICK_C[s][1];
        if (sqrtf(dx * dx + dy * dy) < TB_STICK_R + 24) {
            *stick_out = s;
            return -2;
        }
    }
    /* PS is a circle; face buttons are circles in symbols layout, pills in text layout */
    int symbols = !strcmp(g_set.touch_layout, "symbols");
    for (int a = 0; a < TBA_COUNT; a++) {
        Rect r = g_tb_rect[a];
        float cx = r.x + r.w / 2, cy = r.y + r.h / 2;
        int is_circle = a == TBA_PS ||
                        (symbols && (a == TBA_CROSS || a == TBA_CIRCLE || a == TBA_SQUARE || a == TBA_TRIANGLE));
        if (is_circle) {
            float dx = x - cx, dy = y - cy;
            float rr = r.w / 2 + 8;
            if (dx * dx + dy * dy < rr * rr) return a;
        } else if (rect_hit(r, x, y)) {
            return a;
        }
    }
    return -1;
}
static void touch_pad_update(void) {
    if (!g_touch_joy) return;
    static const struct { int action; SDL_GamepadButton btn; } map[] = {
        {TBA_CROSS, SDL_GAMEPAD_BUTTON_SOUTH}, {TBA_CIRCLE, SDL_GAMEPAD_BUTTON_EAST},
        {TBA_SQUARE, SDL_GAMEPAD_BUTTON_WEST}, {TBA_TRIANGLE, SDL_GAMEPAD_BUTTON_NORTH},
        {TBA_L1, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER}, {TBA_R1, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
        {TBA_L3, SDL_GAMEPAD_BUTTON_LEFT_STICK}, {TBA_R3, SDL_GAMEPAD_BUTTON_RIGHT_STICK},
        {TBA_SHARE, SDL_GAMEPAD_BUTTON_BACK}, {TBA_PS, SDL_GAMEPAD_BUTTON_GUIDE},
        {TBA_OPTIONS, SDL_GAMEPAD_BUTTON_START}, {TBA_TOUCHPAD, SDL_GAMEPAD_BUTTON_TOUCHPAD},
        {TBA_DUP, SDL_GAMEPAD_BUTTON_DPAD_UP}, {TBA_DDOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN},
        {TBA_DLEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT}, {TBA_DRIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT},
    };
    for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++)
        SDL_SetJoystickVirtualButton(g_touch_joy, map[i].btn, g_tb_pressed[map[i].action] != 0);
    for (int a = 0; a < 4; a++)
        SDL_SetJoystickVirtualAxis(g_touch_joy, a, (Sint16)clampf(g_touch_axis[a] * 32767.0f, -32767, 32767));
    SDL_SetJoystickVirtualAxis(g_touch_joy, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, g_tb_pressed[TBA_L2] ? 32767 : -32768);
    SDL_SetJoystickVirtualAxis(g_touch_joy, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, g_tb_pressed[TBA_R2] ? 32767 : -32768);
    SDL_UpdateJoysticks();
    SDL_UpdateGamepads();
}
static void touch_pad_attach(void) {
    if (g_touch_joy) return;
    SDL_InitSubSystem(SDL_INIT_GAMEPAD);
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    desc.button_mask = (1u << SDL_GAMEPAD_BUTTON_COUNT) - 1;
    desc.axis_mask = (1u << SDL_GAMEPAD_AXIS_COUNT) - 1;
    desc.name = "LBPMobile touch controller";
    desc.vendor_id = 0x1d50;
    desc.product_id = 0x6189;
    g_touch_vid = SDL_AttachVirtualJoystick(&desc);
    g_touch_joy = g_touch_vid ? SDL_OpenJoystick(g_touch_vid) : NULL;
    if (g_touch_joy) {
        touch_pad_update();
        LOGI("touch pad attached (virtual DualShock)");
    } else {
        LOGE("touch pad attach failed: %s", SDL_GetError());
    }
}
static void touch_pad_detach(void) {
    memset(g_tb_pressed, 0, sizeof(g_tb_pressed));
    memset(g_touch_axis, 0, sizeof(g_touch_axis));
    g_tf_count = 0;
    if (g_touch_joy) {
        SDL_CloseJoystick(g_touch_joy);
        g_touch_joy = NULL;
    }
    if (g_touch_vid) {
        SDL_DetachVirtualJoystick(g_touch_vid);
        g_touch_vid = 0;
    }
}
static void touch_recompute_pressed(void) {
    memset(g_tb_pressed, 0, sizeof(g_tb_pressed));
    for (int i = 0; i < g_tf_count; i++)
        if (g_tfingers[i].action >= 0) g_tb_pressed[g_tfingers[i].action] = 1;
}
static void touch_stick_apply(int stick, float x, float y) {
    float dx = (x - TB_STICK_C[stick][0]) / 58.0f;
    float dy = (y - TB_STICK_C[stick][1]) / 58.0f;
    float len = sqrtf(dx * dx + dy * dy);
    if (len > 1.0f) { dx /= len; dy /= len; }
    g_touch_axis[stick * 2] = dx;
    g_touch_axis[stick * 2 + 1] = dy;
}
static void touch_finger_down(SDL_FingerID fid, int action, int stick, float x, float y) {
    if (g_tf_count >= 10) return;
    g_tfingers[g_tf_count].id = fid;
    g_tfingers[g_tf_count].action = action;
    g_tfingers[g_tf_count].stick = stick;
    g_tf_count++;
    if (stick >= 0) touch_stick_apply(stick, x, y);
    else if (action >= 0) log_line("Touch pad: %s pressed", TB_LABEL[action]);
    touch_recompute_pressed();
    touch_pad_update();
}
static int touch_finger_motion(SDL_FingerID fid, float x, float y) {
    for (int i = 0; i < g_tf_count; i++) {
        if (g_tfingers[i].id != fid) continue;
        if (g_tfingers[i].stick >= 0) {
            touch_stick_apply(g_tfingers[i].stick, x, y);
            touch_pad_update();
        }
        return 1;
    }
    return 0;
}
static int touch_finger_up(SDL_FingerID fid) {
    for (int i = 0; i < g_tf_count; i++) {
        if (g_tfingers[i].id != fid) continue;
        int stick = g_tfingers[i].stick;
        memmove(g_tfingers[i], g_tfingers[i + 1], sizeof(g_tfingers[0]) * (g_tf_count - i - 1));
        g_tf_count--;
        if (stick >= 0) {
            int still = 0;
            for (int j = 0; j < g_tf_count; j++) if (g_tfingers[j].stick == stick) still = 1;
            if (!still) {
                g_touch_axis[stick * 2] = 0;
                g_touch_axis[stick * 2 + 1] = 0;
            }
        }
        touch_recompute_pressed();
        touch_pad_update();
        return 1;
    }
    return 0;
}
static void fill_rect_raw(Rect r, Color c) {
    SDL_FRect fr = {r.x, r.y, r.w, r.h};
    draw_set_color(c);
    SDL_RenderFillRect(g_ren, &fr);
}
static void stroke_rect_raw(Rect r, Color c, float lw) {
    fill_rect_raw((Rect){r.x, r.y, r.w, lw}, c);
    fill_rect_d((Rect){r.x, r.y + r.h - lw, r.w, lw}, c);
    fill_rect_d((Rect){r.x, r.y, lw, r.h}, c);
    fill_rect_d((Rect){r.x + r.w - lw, r.y, lw, r.h}, c);
}
static void draw_dot_raw(float cx, float cy, float size, Color c) {
    if (!g_tex_dot) return;
    SDL_SetTextureColorMod(g_tex_dot, (Uint8)c.r, (Uint8)c.g, (Uint8)c.b);
    SDL_SetTextureAlphaMod(g_tex_dot, (Uint8)c.a);
    SDL_FRect fr = {cx - size / 2, cy - size / 2, size, size};
    SDL_RenderTexture(g_ren, g_tex_dot, NULL, &fr);
    SDL_SetTextureColorMod(g_tex_dot, 255, 255, 255);
    SDL_SetTextureAlphaMod(g_tex_dot, 255);
}
static void draw_line_raw(float x1, float y1, float x2, float y2, Color c) {
    float dx = x2 - x1, dy = y2 - y1;
    float len = sqrtf(dx * dx + dy * dy);
    float px = len > 0 ? -dy / len : 0, py = len > 0 ? dx / len : 0;
    draw_set_color(c);
    for (int o = -1; o <= 1; o++)
        SDL_RenderDrawLineF(g_ren, x1 + px * o, y1 + py * o, x2 + px * o, y2 + py * o);
}
static Color tb_fill(int pressed, int alpha255) {
    Color c = pressed ? C_GREEN : RGB(18, 22, 36);
    c.a = (int)(alpha255 * (g_set.touch_opacity / 100.0f));
    return c;
}
static Color tb_edge(int pressed, int alpha255) {
    Color c = pressed ? C_CREAM : C_LIME;
    c.a = (int)(alpha255 * (g_set.touch_opacity / 100.0f));
    return c;
}
static void draw_touch_button(int a) {
    Rect r = g_tb_rect[a];
    float cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    int pressed = g_tb_pressed[a];
    int symbols = !strcmp(g_set.touch_layout, "symbols");
    int is_face = a == TBA_CROSS || a == TBA_CIRCLE || a == TBA_SQUARE || a == TBA_TRIANGLE;
    if (symbols && is_face) {
        draw_dot_raw(cx, cy, r.w, tb_fill(pressed, 235));
        Color line = tb_edge(pressed, 255);
        float u = r.w / 2;
        if (a == TBA_CROSS) {
            draw_line_raw(cx - u * 0.42f, cy - u * 0.42f, cx + u * 0.42f, cy + u * 0.42f, line);
            draw_line_raw(cx + u * 0.42f, cy - u * 0.42f, cx - u * 0.42f, cy + u * 0.42f, line);
        } else if (a == TBA_CIRCLE) {
            draw_dot_raw(cx, cy, u * 1.25f, line);
            draw_dot_raw(cx, cy, u * 0.85f, tb_fill(pressed, 235));
        } else if (a == TBA_SQUARE) {
            stroke_rect_raw((Rect){cx - u * 0.55f, cy - u * 0.55f, u * 1.1f, u * 1.1f}, line, 3);
        } else {
            draw_line_raw(cx, cy - u * 0.6f, cx - u * 0.62f, cy + u * 0.45f, line);
            draw_line_raw(cx - u * 0.62f, cy + u * 0.45f, cx + u * 0.62f, cy + u * 0.45f, line);
            draw_line_raw(cx + u * 0.62f, cy + u * 0.45f, cx, cy - u * 0.6f, line);
        }
        return;
    }
    if (a == TBA_PS) {
        draw_dot_raw(cx, cy, r.w, tb_fill(pressed, 235));
        draw_dot_raw(cx, cy, r.w - 6, tb_edge(pressed, 0));
        float asc, desc;
        font_vmetrics(15, &asc, &desc);
        float tw = measure_text("PS", 15);
        draw_text_tex(cx - tw / 2, cy - (asc + desc) / 2, "PS", 15, W_BOLD, tb_edge(pressed, 255));
        return;
    }
    fill_rect_raw(r, tb_fill(pressed, 205));
    stroke_rect_raw(r, tb_edge(pressed, 220), 2);
    if (symbols && (a == TBA_DUP || a == TBA_DDOWN || a == TBA_DLEFT || a == TBA_DRIGHT)) {
        Color line = tb_edge(pressed, 255);
        float u = r.w / 2;
        float x1 = 0, y1 = 0, x2 = 0, y2 = 0, x3 = 0, y3 = 0;
        if (a == TBA_DUP) { x1 = cx - 14; y1 = cy + 10; x2 = cx + 14; y2 = cy + 10; x3 = cx; y3 = cy - 14; }
        else if (a == TBA_DDOWN) { x1 = cx - 14; y1 = cy - 10; x2 = cx + 14; y2 = cy - 10; x3 = cx; y3 = cy + 14; }
        else if (a == TBA_DLEFT) { x1 = cx + 10; y1 = cy - 14; x2 = cx + 10; y2 = cy + 14; x3 = cx - 14; y3 = cy; }
        else { x1 = cx - 10; y1 = cy - 14; x2 = cx - 10; y2 = cy + 14; x3 = cx + 14; y3 = cy; }
        (void)u;
        draw_line_raw(x1, y1, x3, y3, line);
        draw_line_raw(x3, y3, x2, y2, line);
        draw_line_raw(x2, y2, x1, y1, line);
        return;
    }
    {
        float asc, desc;
        font_vmetrics(14, &asc, &desc);
        float tw = measure_text(TB_LABEL[a], 14);
        draw_text_tex(cx - tw / 2, cy - (asc + desc) / 2, TB_LABEL[a], 14, W_BOLD, tb_edge(pressed, 255));
    }
}
static void draw_touch_overlay(void) {
    if (!g_set.touch_enabled) return;
    touch_layout();
    /* sticks under the buttons */
    for (int s = 0; s < 2; s++) {
        float cx = TB_STICK_C[s][0], cy = TB_STICK_C[s][1];
        draw_dot_raw(cx, cy, TB_STICK_R * 2, tb_edge(0, 150));
        draw_dot_raw(cx, cy, TB_STICK_R * 2 - 10, tb_fill(0, 170));
        float kx = cx + g_touch_axis[s * 2] * 38;
        float ky = cy + g_touch_axis[s * 2 + 1] * 38;
        draw_dot_raw(kx, ky, 78, tb_edge(0, 230));
        draw_dot_raw(kx, ky, 66, tb_fill(0, 220));
    }
    for (int a = 0; a < TBA_COUNT; a++) draw_touch_button(a);
}

/* ---- hit testing, actions, events, main loop ---- */"""
rep("""/* ---- hit testing, actions, events, main loop ---- */""", touch_section)

# modal hit-testing uses scroll-free (raw) design coordinates
rep("""static Hit widget_at(float x, float y) {
    Hit none = {H_NONE, -1, 0};
    if (g_beta_open) {
        if (g_beta_prog < 0.9f) return none;
        if (rect_hit(g_beta_check_rect, x, y + g_scroll * 0)) {
            /* the check rect is stored without page scroll; beta drawing ignores scroll */
        }
        if (x >= g_beta_check_rect.x && x <= g_beta_check_rect.x + g_beta_check_rect.w &&
            y >= g_beta_check_rect.y && y <= g_beta_check_rect.y + g_beta_check_rect.h) {
            Hit h = {H_BETA_CHECK, -1, 0};
            return h;
        }""",
"""static Hit widget_at(float x, float y) {
    Hit none = {H_NONE, -1, 0};
    float ry = y - g_scroll; /* modals are drawn without page scroll */
    if (g_beta_open) {
        if (g_beta_prog < 0.9f) return none;
        if (x >= g_beta_check_rect.x && x <= g_beta_check_rect.x + g_beta_check_rect.w &&
            ry >= g_beta_check_rect.y && ry <= g_beta_check_rect.y + g_beta_check_rect.h) {
            Hit h = {H_BETA_CHECK, -1, 0};
            return h;
        }""")
rep("""            if (ti >= 0 && rect_hit(tab_hit_rect(ti), x, y)) {""",
"""            if (ti >= 0 && rect_hit(tab_hit_rect(ti), x, ry)) {""")
# log overlay branch uses raw coords too
rep("""    if (g_log_open) {
        if (rect_hit(g_log_close_rect, x, y)) {""",
"""    if (g_log_open) {
        if (rect_hit(g_log_close_rect, x, ry)) {""")
rep("""        if (rect_hit(ta, x, y)) {
            Hit h = {H_LOG_AREA, -1, 0};
            return h;
        }
        if (!rect_hit(panel, x, y)) {""",
"""        if (rect_hit(ta, x, ry)) {
            Hit h = {H_LOG_AREA, -1, 0};
            return h;
        }
        if (!rect_hit(panel, x, ry)) {""")

# finger-aware pointer handlers
rep("""static void pointer_down_src(float x, float y, int button, int from_finger) {
    Uint32 now = SDL_GetTicks();
    (void)from_finger;
    if (now - g_last_finger_ms < 120 && fabsf(x - g_last_finger_x) < 4 && fabsf(y - g_last_finger_y) < 4) {
        return; /* the same touch, delivered twice (finger + synthesised mouse) */
    }
    g_last_finger_ms = now;
    g_last_finger_x = x;
    g_last_finger_y = y;""",
"""static void pointer_down_src(float x, float y, int button, int from_finger, SDL_FingerID fid) {
    (void)button;
    if (from_finger && g_set.touch_enabled && !g_beta_open) {
        float ry = y - g_scroll;
        int stick = -1;
        int act = touch_overlay_hit(x, ry, &stick);
        if (act >= 0 || stick >= 0) {
            touch_finger_down(fid, act, stick, x, ry);
            return;
        }
    }""")
rep("""static void pointer_down(float x, float y, int button) { pointer_down_src(x, y, button, 0); }""",
"""static void pointer_down(float x, float y, int button) { pointer_down_src(x, y, button, 0, 0); }""")
rep("""static void pointer_motion(float x, float y) {
    g_ptr_x = x;
    g_ptr_y = y;""",
"""static void pointer_motion_src(float x, float y, SDL_FingerID fid) {
    if (fid != 0 && g_set.touch_enabled && touch_finger_motion(fid, x, y - g_scroll)) return;
    g_ptr_x = x;
    g_ptr_y = y;""")
rep("""static void pointer_up(float x, float y) {
    g_ptr_x = x;
    g_ptr_y = y;""",
"""static void pointer_motion(float x, float y) { pointer_motion_src(x, y, 0); }
static void pointer_up_src(float x, float y, SDL_FingerID fid) {
    if (fid != 0 && g_set.touch_enabled && touch_finger_up(fid)) return;
    g_ptr_x = x;
    g_ptr_y = y;""")
rep("""static void handle_key(SDL_Event *e) {""",
"""static void pointer_up(float x, float y) { pointer_up_src(x, y, 0); }
static void handle_key(SDL_Event *e) {""")
# event dispatch: finger ids through, synthesised mouse events ignored
rep("""        case SDL_EVENT_FINGER_DOWN:
            pointer_down_src(to_design_x(e->tfinger.x * g_winw), to_design_y(e->tfinger.y * g_winh), 1, 1);
            break;
        case SDL_EVENT_FINGER_UP:
            pointer_up(to_design_x(e->tfinger.x * g_winw), to_design_y(e->tfinger.y * g_winh));
            break;
        case SDL_EVENT_FINGER_MOTION:
            pointer_motion(to_design_x(e->tfinger.x * g_winw), to_design_y(e->tfinger.y * g_winh));
            break;""",
"""        case SDL_EVENT_FINGER_DOWN:
            pointer_down_src(to_design_x(e->tfinger.x * g_winw), to_design_y(e->tfinger.y * g_winh), 1, 1, e->tfinger.fingerID);
            break;
        case SDL_EVENT_FINGER_UP:
            pointer_up_src(to_design_x(e->tfinger.x * g_winw), to_design_y(e->tfinger.y * g_winh), e->tfinger.fingerID);
            break;
        case SDL_EVENT_FINGER_MOTION:
            pointer_motion_src(to_design_x(e->tfinger.x * g_winw), to_design_y(e->tfinger.y * g_winh), e->tfinger.fingerID);
            break;""")
rep("""        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            pointer_down(to_design_x(e->button.x), to_design_y(e->button.y), e->button.button);
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (e->button.button == 1) pointer_up(to_design_x(e->button.x), to_design_y(e->button.y));
            break;
        case SDL_EVENT_MOUSE_MOTION:
            pointer_motion(to_design_x(e->motion.x), to_design_y(e->motion.y));
            break;""",
"""        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (e->button.which == SDL_TOUCH_MOUSEID) break; /* the same touch again: finger events own it */
            pointer_down(to_design_x(e->button.x), to_design_y(e->button.y), e->button.button);
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (e->button.which == SDL_TOUCH_MOUSEID) break;
            if (e->button.button == 1) pointer_up(to_design_x(e->button.x), to_design_y(e->button.y));
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if (e->motion.which == SDL_TOUCH_MOUSEID) break;
            pointer_motion(to_design_x(e->motion.x), to_design_y(e->motion.y));
            break;""")
# draw the pad above the launcher, under the modals; attach on session start, detach on end
rep("""    draw_titlebar_part();
    draw_popup();""",
"""    draw_titlebar_part();
    draw_touch_overlay();
    draw_popup();""")
rep("""    if (g_tab_play >= 0) g_tabs[g_tab_play].enabled = g_game_ready || g_game_warn;
}""",
"""    if (g_tab_play >= 0) g_tabs[g_tab_play].enabled = g_game_ready || g_game_warn;
    if (g_set.touch_enabled) touch_pad_attach();
}""")
rep("""        if (g_widgets_ready) store_settings();
        SDL_DestroyRenderer(g_ren);""",
"""        if (g_widgets_ready) store_settings();
        touch_pad_detach();
        SDL_DestroyRenderer(g_ren);""")
rep("""    g_widgets_ready = 0;
    g_scroll = 0;""",
"""    g_widgets_ready = 0;
    g_scroll = 0;
    g_tf_count = 0;
    memset(g_tb_pressed, 0, sizeof(g_tb_pressed));
    memset(g_touch_axis, 0, sizeof(g_touch_axis));""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
