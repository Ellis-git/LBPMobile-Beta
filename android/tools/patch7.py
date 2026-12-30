p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep("""    char word[160];
    int wi = 0;""",
"""    char word[160];
    word[0] = 0;
    int wi = 0;""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
