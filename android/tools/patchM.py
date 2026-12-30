p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep("""    if (json) entries[ne++] = (typeof(entries[0])){"launcher.json", json, strlen(json), NULL};""",
"""    if (json) { entries[ne].arc = "launcher.json"; entries[ne].data = json; entries[ne].len = strlen(json); entries[ne].path = NULL; ne++; }""")
rep("""    if (ini) entries[ne++] = (typeof(entries[0])){"lbppc.ini", ini, strlen(ini), NULL};""",
"""    if (ini) { entries[ne].arc = "lbppc.ini"; entries[ne].data = ini; entries[ne].len = strlen(ini); entries[ne].path = NULL; ne++; }""")
rep("""    if (inp) entries[ne++] = (typeof(entries[0])){"input.ini", inp, strlen(inp), NULL};""",
"""    if (inp) { entries[ne].arc = "input.ini"; entries[ne].data = inp; entries[ne].len = strlen(inp); entries[ne].path = NULL; ne++; }""")
rep("""    if (logtext) entries[ne++] = (typeof(entries[0])){"log.txt", logtext, loglen, NULL};""",
"""    if (logtext) { entries[ne].arc = "log.txt"; entries[ne].data = logtext; entries[ne].len = loglen; entries[ne].path = NULL; ne++; }""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
