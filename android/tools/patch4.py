p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new, cnt=1):
    global s
    assert s.count(old) >= cnt, old[:80]
    s = s.replace(old, new)

rep('#define STB_IMAGE_IMPLEMENTATION\n#include "launcher/stb_image.h"',
    '#define STB_IMAGE_IMPLEMENTATION\n#define STBI_ONLY_PNG\n#include "launcher/stb_image.h"')
# stb_truetype 1.26 API differences
rep("""static float font_scale(int size) {
    int upem = stbtt_GetUnitsPerEm(&g_font);
    return upem > 0 ? (float)(size * SS) / (float)upem : 0.0f;
}""",
"""static float font_scale(int size) {
    int upem = g_font.unitsPerEm;
    return upem > 0 ? (float)(size * SS) / (float)upem : 0.0f;
}
static float glyph_advance(int prev, int g, float sc) {
    int adv = 0, lsb = 0;
    stbtt_GetGlyphHMetrics(&g_font, g, &adv, &lsb);
    int kern = prev ? stbtt_GetGlyphKernAdvance(&g_font, prev, g) : 0;
    return (adv + kern) * sc;
}""")
s = s.replace('w += stbtt_GetAdvanceWidth(&g_font, prev, g, sc) / SS;',
              'w += glyph_advance(prev, g, sc) / SS;')
s = s.replace('pen_x += stbtt_GetAdvanceWidth(&g_font, prev, g, sc);',
              'pen_x += glyph_advance(prev, g, sc);')
rep('unsigned char *bmp = stbtt_GetGlyphBitmap(&g_font, g, sc, &gw, &gh, &gx, &gy);',
    'unsigned char *bmp = stbtt_GetGlyphBitmap(&g_font, sc, sc, g, &gw, &gh, &gx, &gy);')
s = s.replace('SDLK_KP_SLASH', 'SDLK_KP_DIVIDE')
s = s.replace('memset(g_popup, 0, sizeof(g_popup));', 'memset(&g_popup, 0, sizeof(g_popup));')
s = s.replace('const IniSwDef *d = INI_SW_DEFS[i];', 'const IniSwDef *d = &INI_SW_DEFS[i];')
# pointer position globals are used by the popup draw before their Part7 definition
rep('static float g_trophy_status_x = 0, g_trophy_status_w = 0;',
    'static float g_trophy_status_x = 0, g_trophy_status_w = 0;\nstatic float g_ptr_x = 0, g_ptr_y = 0;')
rep('static float g_ptr_x = 0, g_ptr_y = 0;\nstatic float g_down_x = 0, g_down_y = 0;',
    'static float g_down_x = 0, g_down_y = 0;')
open(p, 'w', encoding='utf-8').write(s)
print('ok')
