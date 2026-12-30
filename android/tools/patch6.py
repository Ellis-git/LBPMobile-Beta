p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

# wrap_lines: clear the word buffer after each word (strncat appends at strlen)
rep("""                wi = 0;
            }""",
"""                wi = 0;
                word[0] = 0;
            }""")
# SFO title: trademark becomes a space (draw_banner), not nothing
rep("""                if (c == 0xE2 && (unsigned char)tmp[k + 1] == 0x84 && ((unsigned char)tmp[k + 2] == 0xA2 || (unsigned char)tmp[k + 2] == 0xAE)) { k += 2; continue; }""",
"""                if (c == 0xE2 && (unsigned char)tmp[k + 1] == 0x84 && ((unsigned char)tmp[k + 2] == 0xA2 || (unsigned char)tmp[k + 2] == 0xAE)) {
                    k += 2;
                    if (!last_space && ci < 120) clean[ci++] = ' ';
                    last_space = 1;
                    continue;
                }""")
# portrait width-fit mode: top-align instead of centring a small window in a tall screen
rep("""    g_scale = fit > 0 ? fit : 1.0f;
    g_ox = (g_winw - DW * g_scale) / 2.0f;
    g_oy = (g_winh - DH * g_scale) / 2.0f;""",
"""    g_scale = fit > 0 ? fit : 1.0f;
    g_ox = (g_winw - DW * g_scale) / 2.0f;
    g_oy = aspect >= (float)DW / DH * 0.8f ? (g_winh - DH * g_scale) / 2.0f : 0.0f;""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
