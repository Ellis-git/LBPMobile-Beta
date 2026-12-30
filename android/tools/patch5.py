p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

rep('#define STBI_ONLY_PNG\n#include "launcher/stb_image.h"',
    '#define STBI_ONLY_PNG\n#define STBI_NO_STDIO\n#include "launcher/stb_image.h"')
rep('static void str_copy(char *dst, size_t cap, const char *src) {',
    'static char *read_whole_file(const char *path, size_t *out_len);\nstatic void str_copy(char *dst, size_t cap, const char *src) {')
rep('unsigned char *img = stbi_load(path, &iw, &ih, &nch, 4);',
    'size_t piclen = 0;\n    char *picdata = read_whole_file(path, &piclen);\n    unsigned char *img = picdata ? stbi_load_from_memory((unsigned char *)picdata, (int)piclen, &iw, &ih, &nch, 4) : NULL;')
rep('        stbi_image_free(img);\n    } else {',
    '        stbi_image_free(img);\n        free(picdata);\n    } else {\n        free(picdata);')
rep("""static float font_scale(int size) {
    int upem = g_font.unitsPerEm;
    return upem > 0 ? (float)(size * SS) / (float)upem : 0.0f;
}""",
"""static int font_upem(void) {
    static int cached = 0;
    if (cached) return cached;
    const unsigned char *d = g_font.data;
    int base = g_font.fontstart;
    int upem = 2048;
    if (d) {
        int num = (d[base + 4] << 8) | d[base + 5];
        for (int i = 0; i < num; i++) {
            const unsigned char *e = d + base + 12 + i * 16;
            if (!memcmp(e, "head", 4)) {
                unsigned off = ((unsigned)e[8] << 24) | ((unsigned)e[9] << 16) | ((unsigned)e[10] << 8) | e[11];
                upem = (d[base + off + 18] << 8) | d[base + off + 19];
                break;
            }
        }
    }
    cached = upem > 0 ? upem : 2048;
    return cached;
}
static float font_scale(int size) {
    int upem = font_upem();
    return upem > 0 ? (float)(size * SS) / (float)upem : 0.0f;
}""")
open(p, 'w', encoding='utf-8').write(s)
print('ok')
