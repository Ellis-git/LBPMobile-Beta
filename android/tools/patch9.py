p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

# finger events carry window pixels just like the mouse: convert both the same way
rep("""        case SDL_EVENT_FINGER_DOWN:
            pointer_down(e->tfinger.x * g_winw, e->tfinger.y * g_winh, 1);
            break;
        case SDL_EVENT_FINGER_UP:
            pointer_up(e->tfinger.x * g_winw, e->tfinger.y * g_winh);
            break;
        case SDL_EVENT_FINGER_MOTION:
            pointer_motion(e->tfinger.x * g_winw, e->tfinger.y * g_winh);
            break;""",
"""        case SDL_EVENT_FINGER_DOWN:
            pointer_down(to_design_x(e->tfinger.x * g_winw), to_design_y(e->tfinger.y * g_winh), 1);
            break;
        case SDL_EVENT_FINGER_UP:
            pointer_up(to_design_x(e->tfinger.x * g_winw), to_design_y(e->tfinger.y * g_winh));
            break;
        case SDL_EVENT_FINGER_MOTION:
            pointer_motion(to_design_x(e->tfinger.x * g_winw), to_design_y(e->tfinger.y * g_winh));
            break;""")
# one touch should be one event stream: stop SDL synthesising mouse events from touches
rep("""    int result = 0;
    int sessions = 0;""",
"""    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    int result = 0;
    int sessions = 0;""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
