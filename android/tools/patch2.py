p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
old = """    if (rebuild_banner) {
        if (g_tex_banner) SDL_DestroyTexture(g_tex_banner);
        g_tex_banner = make_banner_texture(g_set.game);
        read_sfo_title(g_set.game, (char *)g_game_title == g_game_title ? NULL : NULL, 0);
        static char titlebuf[128];
        read_sfo_title(g_set.game, titlebuf, sizeof(titlebuf));
        /* g_game_title points at a static literal; point it at the buffer instead */
        extern const char *lbpc_game_title_ptr;
        (void)lbpc_game_title_ptr;
        g_game_title = titlebuf;
    }"""
new = """    if (rebuild_banner) {
        if (g_tex_banner) SDL_DestroyTexture(g_tex_banner);
        g_tex_banner = make_banner_texture(g_set.game);
        static char titlebuf[128];
        read_sfo_title(g_set.game, titlebuf, sizeof(titlebuf));
        g_game_title = titlebuf;
    }"""
assert old in s
s = s.replace(old, new)
old2 = """/* the PC list names them with their accents; Fredoka carries them, so they are stored properly below */"""
repl = {
    '"Francais"': '"Fran\\u00e7ais"',
    '"Espanol (Espana)"': '"Espa\\u00f1ol (Espa\\u00f1a)"',
    '"Espanol (Latinoamerica)"': '"Espa\\u00f1ol (Latinoam\\u00e9rica)"',
    '"Portugues (Portugal)"': '"Portugu\\u00eas (Portugal)"',
    '"Portugues (Brasil)"': '"Portugu\\u00eas (Brasil)"',
}
for a, b in repl.items():
    assert a in s, a
    s = s.replace(a, b)
open(p, 'w', encoding='utf-8').write(s)
print('ok')
