p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
old = """static void draw_wizard(void);
static void draw_browser(void);
static void layout_wizard(void);"""
new = """static void draw_wizard(void);
static void draw_browser(void);
static void layout_wizard(void);
static int cp_count2(const char *s);"""
assert old in s
s = s.replace(old, new, 1)
open(p, 'w', encoding='utf-8').write(s)
print('ok')
