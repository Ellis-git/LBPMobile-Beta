p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

# room for glyphs whose bitmap starts left of the pen (e.g. "1")
rep("""    float tw = measure_text(text ? text : "", size);
    float m = outline_col ? (outline_w + 1.0f) : 1.0f;""",
"""    float tw = measure_text(text ? text : "", size);
    float m = outline_col ? (outline_w + 3.0f) : 3.0f;""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
