p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep("enum { FS_EMPTY, FS_OK, FS_PROBLEM };",
    "typedef enum { FS_EMPTY, FS_OK, FS_PROBLEM } FolderState;")
rep("/* ---- game/update folder checks (scripts/game_setup.py) ---- */",
    "static int file_exists2(const char *path);\n/* ---- game/update folder checks (scripts/game_setup.py) ---- */")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
