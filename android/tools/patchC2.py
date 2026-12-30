p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep("""static void touch_pad_attach(void);
static void touch_pad_detach(void);""",
"""static void touch_pad_attach(void);
static void touch_pad_detach(void);
static void draw_touch_overlay(void);""")
rep("memmove(g_tfingers[i], g_tfingers[i + 1], sizeof(g_tfingers[0]) * (g_tf_count - i - 1));",
    "memmove(&g_tfingers[i], &g_tfingers[i + 1], sizeof(g_tfingers[0]) * (g_tf_count - i - 1));")
rep("SDL_RenderDrawLineF(g_ren, x1 + px * o, y1 + py * o, x2 + px * o, y2 + py * o);",
    "SDL_RenderLine(g_ren, x1 + px * o, y1 + py * o, x2 + px * o, y2 + py * o);")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
