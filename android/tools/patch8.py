p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep("""    Hit h = widget_at(x, y);
    g_press = h;
    g_press_tab = h.kind == H_TAB ? h.idx : -1;""",
"""    Hit h = widget_at(x, y);
    g_press = h;
    g_press_tab = h.kind == H_TAB ? h.idx : -1;
    LOGI("tap down design=%.1f,%.1f win=%dx%d scale=%.3f ox=%.1f oy=%.1f hit kind=%d idx=%d", x, y, g_winw, g_winh, g_scale, g_ox, g_oy, h.kind, h.idx);""")
rep("""    } else if (!g_dragging) {
        Hit up = widget_at(x, y);
        if (hits_equal(g_press, up)) activate(up);
        else if (g_press.kind == H_POPUP_OUT && up.kind == H_POPUP_OUT) popup_close();
    }""",
"""    } else {
        Hit up = widget_at(x, y);
        float dist = sqrtf((x - g_down_x) * (x - g_down_x) + (y - g_down_y) * (y - g_down_y));
        int scrolled = g_dragging && g_drag_kind != 5 && dist > 24.0f;
        LOGI("tap up design=%.1f,%.1f hit kind=%d idx=%d press kind=%d idx=%d dragging=%d dist=%.1f", x, y, up.kind, up.idx, g_press.kind, g_press.idx, g_dragging, dist);
        if (!scrolled && hits_equal(g_press, up)) activate(up);
        else if (!scrolled && g_press.kind == H_POPUP_OUT && up.kind == H_POPUP_OUT) popup_close();
    }""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
