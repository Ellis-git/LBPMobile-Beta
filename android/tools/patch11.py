p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep('g_win = SDL_CreateWindow("LBPMobile", 1280, 720, SDL_WINDOW_RESIZABLE);',
    'g_win = SDL_CreateWindow("LBPMobile", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_FULLSCREEN);')
rep("""    Uint32 now = SDL_GetTicks();
    if (from_finger) {
        g_last_finger_ms = now;
        g_last_finger_x = x;
        g_last_finger_y = y;
    } else if (now - g_last_finger_ms < 120 && fabsf(x - g_last_finger_x) < 4 && fabsf(y - g_last_finger_y) < 4) {
        return; /* the same touch, also delivered as a mouse event */
    }""",
"""    Uint32 now = SDL_GetTicks();
    (void)from_finger;
    if (now - g_last_finger_ms < 120 && fabsf(x - g_last_finger_x) < 4 && fabsf(y - g_last_finger_y) < 4) {
        return; /* the same touch, delivered twice (finger + synthesised mouse) */
    }
    g_last_finger_ms = now;
    g_last_finger_x = x;
    g_last_finger_y = y;""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
