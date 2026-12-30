/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Legacy LBPMobile launcher menu for Android. The Qt activity owns the launcher entry point.
   The in-game touch controller below still uses this file.
   The PC launcher (launcher/lbppc_launcher.py + lbppc_theme.py)
   drawn natively in C with SDL3 (no Java/Kotlin UI). Same window (1180x1046), same night-felt look,
   lime panels, hand-cut tabs, page tabs (Game/Controls/Extras/Debug), the same setting lists and
   lbppc.ini/launcher.json files. PC-only pieces are adapted: no DLSS/Reflex/windowed modes or file
   picker on Android; the game folder is the fixed /data/local/tmp/lbppc/game. Play saves the settings
   and, in the full game build, calls lbppc_game_main (looked up by symbol) once the launcher window
   is down; the probe build has no such symbol and Play just saves.
   Compiled into every runtime build through the runtime*.c glob; the body is Android-only, other
   platforms get a stub so PC builds and tests stay untouched. */
#include "../gpu/shim/lbpmobile_touch_pad.h"
#if !defined(__ANDROID__) && !defined(__APPLE__)
void lbpmobile_touch_pad_set_in_game(int on) { (void)on; }
int lbpmobile_touch_pad_enabled(void) { return 0; }
int lbpmobile_touch_pad_handle_touch(int phase, int64_t finger_id, float x, float y, int width, int height) {
    (void)phase; (void)finger_id; (void)x; (void)y; (void)width; (void)height;
    return 0;
}
void lbpmobile_touch_pad_get_layout(struct LbpmobileTouchRect buttons[TBA_COUNT],
                                    struct LbpmobileTouchStick sticks[3], int *symbols, int *opacity) {
    (void)buttons; (void)sticks; (void)symbols; (void)opacity;
}
void lbpmobile_touch_pad_get_state(int pressed[TBA_COUNT], float axes[4]) {
    (void)pressed; (void)axes;
}
const char *lbpmobile_touch_pad_asset_dir(void) { return ""; }
int lbpmobile_launcher_main(int argc, char *argv[]) { (void)argc; (void)argv; return 0; }
#elif defined(__APPLE__)
/* iOS: the touch pad is the portable implementation in runtime_touch_pad.c (it reads
   lbppc.ini itself, no launcher g_set around it); the launcher is not built here, so
   Play keeps only this stub entry. */
int lbpmobile_launcher_main(int argc, char *argv[]) { (void)argc; (void)argv; return 0; }
#else

#define _GNU_SOURCE 1
#define _DEFAULT_SOURCE 1
#define _POSIX_C_SOURCE 200809L
#include <SDL3/SDL.h>
#include <stdarg.h>
#include <android/log.h>
#include <jni.h>
#include <ctype.h>
#include <dirent.h>
#include <fcntl.h>
#include <errno.h>
#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "launcher_view.h"
#include "../gpu/bbgpu.h"
#include "runtime_signin.h" /* lbppc.com sign-in (browser flow) behind the Sign in tab */

/* static, like runtime_jpeg_codec.c: libbbgpu.a's lbp3_png.cpp has its own stb_image
   implementation, so the menu's copy must not be visible to the linker. */
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "launcher/stb_image.h"
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "launcher/imstb_truetype.h"
#include "launcher/launcher_assets.h"

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "LBPMobile", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "LBPMobile", __VA_ARGS__)

/* gpu/shim/bbgpu.cpp: does this process's Vulkan driver provide the 1.2/1.3 entry points
   the renderer needs (timeline semaphores, dynamic rendering, synchronization2)? */
int bbgpu_vulkan_ready(void);

/* ---- theme (launcher/lbppc_theme.py) ---- */
typedef struct { int r, g, b, a; } Color;
#define RGB(r, g, b) ((Color){(r), (g), (b), 255})
static const Color C_NIGHT = {22, 26, 42, 255};
static const Color C_PANEL = {14, 18, 30, 210};
static const Color C_FIELD = {36, 42, 62, 255};
static const Color C_FIELD_EDGE = {78, 90, 120, 255};
static const Color C_LIME = {160, 210, 70, 255};
static const Color C_BLUE = {33, 99, 196, 255};
static const Color C_GREEN = {135, 177, 42, 255};
static const Color C_GREY = {96, 104, 124, 255};
static const Color C_RED = {214, 72, 62, 255};
static const Color C_ORANGE = {242, 140, 40, 255};
static const Color C_CREAM = {255, 252, 245, 255};
static const Color C_TEXT = {240, 240, 232, 255};
static const Color C_MUTED = {170, 178, 196, 255};
static const Color C_GOOD = {156, 204, 101, 255};
static const Color C_ERROR = {255, 123, 107, 255};
static const Color C_WARN = {242, 163, 58, 255};
static const Color C_BLURPLE = {88, 101, 242, 255};
static const Color C_LINK = {200, 225, 150, 255};
static const Color C_FOOTER = {108, 118, 144, 255};
static const Color C_LISTBG = {15, 19, 32, 255};
static const Color C_TITLEFELT = {14, 17, 30, 255};
static const Color C_PANELTITLE = {250, 248, 236, 255};

/* ---- window layout (launcher/lbppc_launcher.py) ---- */
#define DW 1180
#define DH 1046
#define TITLE_H 52
#define BANNER_H 176
#define PANEL_X 28
#define PANEL_W 804
#define SIDE_X 852
#define SIDE_W 300
#define GAME_Y 240
#define GRAPHICS_Y 358
#define ONLINE_Y 738
#define BAR_Y 954
#define VERSION_STR "0.2.0"
#define SS 1 /* art at design size (the PC theme draws at 2x; on Android that cost too much startup time) */

static SDL_Window *g_win = NULL;
static SDL_Renderer *g_ren = NULL;
static float g_scale = 1.0f, g_ox = 0, g_oy = 0, g_scroll = 0, g_maxscroll = 0;
static int g_winw = 0, g_winh = 0;
static stbtt_fontinfo g_font;
static int g_font_ok = 0;
static unsigned char *g_logo = NULL;
static int g_logo_w = 0, g_logo_h = 0;

#define DY(y) ((y) - g_scroll)

/* ---- small utilities ---- */
static Uint32 g_rng = 0x9E3779B9u;
static Uint32 rng_next(void) {
    Uint32 x = g_rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    g_rng = x;
    return x;
}
static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

static int utf8_next(const char **pp) {
    const unsigned char *p = (const unsigned char *)*pp;
    if (!*p) return 0;
    int cp, n;
    if (p[0] < 0x80) { cp = p[0]; n = 1; }
    else if ((p[0] & 0xE0) == 0xC0) { cp = p[0] & 0x1F; n = 2; }
    else if ((p[0] & 0xF0) == 0xE0) { cp = p[0] & 0x0F; n = 3; }
    else { cp = p[0] & 0x07; n = 4; }
    for (int i = 1; i < n; i++) {
        if ((p[i] & 0xC0) != 0x80) { n = 1; break; }
        cp = (cp << 6) | (p[i] & 0x3F);
    }
    *pp += n;
    return cp;
}
static void utf8_append(char *dst, size_t cap, int cp) {
    size_t len = strlen(dst);
    if (len >= cap - 1) return;
    if (cp < 0x80) { dst[len] = (char)cp; dst[len + 1] = 0; }
    else if (cp < 0x800) {
        if (len + 2 >= cap) return;
        dst[len] = (char)(0xC0 | (cp >> 6)); dst[len + 1] = (char)(0x80 | (cp & 63)); dst[len + 2] = 0;
    } else if (cp < 0x10000) {
        if (len + 3 >= cap) return;
        dst[len] = (char)(0xE0 | (cp >> 12)); dst[len + 1] = (char)(0x80 | ((cp >> 6) & 63));
        dst[len + 2] = (char)(0x80 | (cp & 63)); dst[len + 3] = 0;
    } else {
        if (len + 4 >= cap) return;
        dst[len] = (char)(0xF0 | (cp >> 18)); dst[len + 1] = (char)(0x80 | ((cp >> 12) & 63));
        dst[len + 2] = (char)(0x80 | ((cp >> 6) & 63)); dst[len + 3] = (char)(0x80 | (cp & 63)); dst[len + 4] = 0;
    }
}
static int utf8_prev_cp(const char *s, int pos) {
    if (pos <= 0) return 0;
    int i = pos - 1;
    while (i > 0 && (s[i] & 0xC0) == 0x80) i--;
    return i;
}
static char *read_whole_file(const char *path, size_t *out_len);
static void str_copy(char *dst, size_t cap, const char *src) {
    if (!src) src = "";
    snprintf(dst, cap, "%s", src);
}

/* ---- surface pixel helpers (RGBA8888 Uint32: R<<24|G<<16|B<<8|A) ---- */
static Uint32 pk(Color c) {
    return ((Uint32)(c.r & 255) << 24) | ((Uint32)(c.g & 255) << 16) | ((Uint32)(c.b & 255) << 8) | (Uint32)(c.a & 255);
}
static void blend_px(SDL_Surface *s, int x, int y, int r, int g, int b, float a) {
    if (a <= 0.0f || x < 0 || y < 0 || x >= s->w || y >= s->h) return;
    if (a > 1.0f) a = 1.0f;
    Uint32 *px = (Uint32 *)s->pixels + y * (s->pitch / 4) + x;
    Uint32 d = *px;
    float da = (d & 255) / 255.0f;
    float oa = a + da * (1.0f - a);
    if (oa <= 0.0f) { *px = 0; return; }
    float dr = ((d >> 24) & 255) / 255.0f, dg = ((d >> 16) & 255) / 255.0f, db = ((d >> 8) & 255) / 255.0f;
    float sr = r / 255.0f, sg = g / 255.0f, sb = b / 255.0f;
    float orr = (sr * a + dr * da * (1.0f - a)) / oa;
    float og = (sg * a + dg * da * (1.0f - a)) / oa;
    float ob = (sb * a + db * da * (1.0f - a)) / oa;
    *px = ((Uint32)(orr * 255 + 0.5f) << 24) | ((Uint32)(og * 255 + 0.5f) << 16) |
          ((Uint32)(ob * 255 + 0.5f) << 8) | (Uint32)(oa * 255 + 0.5f);
}
static void blend_px_c(SDL_Surface *s, int x, int y, Color c, float cov) {
    blend_px(s, x, y, c.r, c.g, c.b, (c.a / 255.0f) * cov);
}
static SDL_Surface *surf_new(int w_design, int h_design, int ss) {
    SDL_Surface *s = SDL_CreateSurface(w_design * ss, h_design * ss, SDL_PIXELFORMAT_RGBA8888);
    if (s) memset(s->pixels, 0, (size_t)s->pitch * s->h);
    return s;
}
static float sd_roundbox(float px, float py, float cx, float cy, float hx, float hy, float r) {
    float qx = fabsf(px - cx) - (hx - r);
    float qy = fabsf(py - cy) - (hy - r);
    float ax = qx > 0 ? qx : 0.0f, ay = qy > 0 ? qy : 0.0f;
    float m = qx > qy ? qx : qy;
    if (m > 0) m = 0;
    return sqrtf(ax * ax + ay * ay) + m - r;
}
/* rounded rectangle in design coords on a SS=2 surface */
static void draw_rounded(SDL_Surface *s, float x, float y, float w, float h, float rad,
                         Color fill, Color border, float bw) {
    float cx = x + w / 2, cy = y + h / 2, hx = w / 2, hy = h / 2;
    int x0 = (int)((x - bw - 1) * SS), x1 = (int)((x + w + bw + 1) * SS);
    int y0 = (int)((y - bw - 1) * SS), y1 = (int)((y + h + bw + 1) * SS);
    Uint32 fill_px = pk(fill);
    float inner_x0 = x + bw + 1.5f, inner_x1 = x + w - bw - 1.5f;
    float inner_y0 = y + bw + 1.5f, inner_y1 = y + h - bw - 1.5f;
    float corner_x = rad + bw + 2.0f, corner_y = rad + bw + 2.0f;
    for (int iy = y0; iy <= y1; iy++) {
        float py = (iy + 0.5f) / SS;
        for (int ix = x0; ix <= x1; ix++) {
            float px = (ix + 0.5f) / SS;
            int corner = (px < x + corner_x || px > x + w - corner_x) &&
                         (py < y + corner_y || py > y + h - corner_y);
            int edge_band = px < inner_x0 || px > inner_x1 || py < inner_y0 || py > inner_y1;
            if (!corner && !edge_band) {
                if (fill.a == 255) ((Uint32 *)s->pixels)[iy * (s->pitch / 4) + ix] = fill_px;
                else if (fill.a) blend_px_c(s, ix, iy, fill, 1.0f);
                continue;
            }
            float d = sd_roundbox(px, py, cx, cy, hx, hy, rad);
            float cov = clampf(0.5f - 2.0f * d, 0.0f, 1.0f);
            if (cov <= 0.0f) continue;
            if (fill.a) blend_px_c(s, ix, iy, fill, cov);
            if (bw > 0 && border.a) {
                float di = sd_roundbox(px, py, cx, cy, hx - bw, hy - bw, rad > bw ? rad - bw : 0.1f);
                float cin = clampf(0.5f - 2.0f * di, 0.0f, 1.0f);
                blend_px_c(s, ix, iy, border, cov - cin);
            }
        }
    }
}
static void draw_rect_d(SDL_Surface *s, float x, float y, float w, float h, Color c) {
    int x0 = (int)(x * SS), y0 = (int)(y * SS), x1 = (int)((x + w) * SS), y1 = (int)((y + h) * SS);
    for (int iy = y0; iy < y1; iy++)
        for (int ix = x0; ix < x1; ix++)
            blend_px_c(s, ix, iy, c, 1.0f);
}
static float dist_seg(float px, float py, float x1, float y1, float x2, float y2) {
    float dx = x2 - x1, dy = y2 - y1;
    float l2 = dx * dx + dy * dy;
    float t = l2 > 0 ? ((px - x1) * dx + (py - y1) * dy) / l2 : 0.0f;
    t = clampf(t, 0, 1);
    float ex = px - (x1 + dx * t), ey = py - (y1 + dy * t);
    return sqrtf(ex * ex + ey * ey);
}
static void draw_thick_line(SDL_Surface *s, float x1, float y1, float x2, float y2, float w, Color c) {
    float mnx = (x1 < x2 ? x1 : x2) - w, mxx = (x1 > x2 ? x1 : x2) + w;
    float mny = (y1 < y2 ? y1 : y2) - w, mxy = (y1 > y2 ? y1 : y2) + w;
    int ix0 = (int)(mnx * SS), ix1 = (int)(mxx * SS), iy0 = (int)(mny * SS), iy1 = (int)(mxy * SS);
    for (int iy = iy0; iy <= iy1; iy++) {
        float py = (iy + 0.5f) / SS;
        for (int ix = ix0; ix <= ix1; ix++) {
            float px = (ix + 0.5f) / SS;
            float d = dist_seg(px, py, x1, y1, x2, y2);
            float cov = clampf(0.5f - 2.0f * (d - w / 2), 0.0f, 1.0f);
            if (cov > 0) blend_px_c(s, ix, iy, c, cov);
        }
    }
}
static void draw_circle_d(SDL_Surface *s, float cx, float cy, float r, Color c) {
    int x0 = (int)((cx - r - 1) * SS), x1 = (int)((cx + r + 1) * SS);
    int y0 = (int)((cy - r - 1) * SS), y1 = (int)((cy + r + 1) * SS);
    for (int iy = y0; iy <= y1; iy++) {
        float py = (iy + 0.5f) / SS;
        for (int ix = x0; ix <= x1; ix++) {
            float px = (ix + 0.5f) / SS;
            float d = sqrtf((px - cx) * (px - cx) + (py - cy) * (py - cy));
            float cov = clampf(0.5f - 2.0f * (d - r), 0.0f, 1.0f);
            if (cov > 0) blend_px_c(s, ix, iy, c, cov);
        }
    }
}
/* scanline polygon fill into an alpha mask at surface resolution (points in design coords) */
static void poly_mask(const float *pts, int n, int ss, int mw, int mh, unsigned char *mask) {
    memset(mask, 0, (size_t)mw * mh);
    float xs[256];
    for (int iy = 0; iy < mh; iy++) {
        float py = (iy + 0.5f) / ss;
        int cnt = 0;
        for (int i = 0, j = n - 1; i < n; j = i++) {
            float xi = pts[i * 2], yi = pts[i * 2 + 1], xj = pts[j * 2], yj = pts[j * 2 + 1];
            if ((yi <= py && yj > py) || (yj <= py && yi > py)) {
                if (cnt < 255) xs[cnt++] = xi + (py - yi) / (yj - yi) * (xj - xi);
            }
        }
        for (int a = 0; a + 1 < cnt; a += 2) {
            for (int b = a + 1; b < cnt; b++) if (xs[b] < xs[a]) { float t = xs[a]; xs[a] = xs[b]; xs[b] = t; }
            int x0 = (int)(xs[a] * ss), x1 = (int)(xs[a + 1] * ss);
            if (x0 < 0) x0 = 0;
            if (x1 >= mw) x1 = mw - 1;
            for (int ix = x0; ix <= x1; ix++) mask[iy * mw + ix] = 255;
        }
    }
}
static void box_blur(unsigned char *m, int w, int h, int radius) {
    if (radius < 1) radius = 1;
    unsigned char *tmp = malloc((size_t)w * h);
    if (!tmp) return;
    for (int pass = 0; pass < 2; pass++) {
        for (int y = 0; y < h; y++) {
            unsigned char *row = m + y * w;
            unsigned char *orow = tmp + y * w;
            int sum = 0, lo = 0, hi = 0;
            for (int k = 0; k <= radius && k < w; k++) { sum += row[k]; hi = k; }
            for (int x = 0; x < w; x++) {
                orow[x] = (unsigned char)(sum / (hi - lo + 1));
                int nlo = x - radius + 1; if (nlo < 0) nlo = 0;
                int nhi = x + radius + 1; if (nhi >= w) nhi = w - 1;
                while (lo < nlo) { sum -= row[lo]; lo++; }
                while (hi < nhi) { hi++; sum += row[hi]; }
            }
        }
        for (int x = 0; x < w; x++) {
            int sum = 0, lo = 0, hi = 0;
            for (int k = 0; k <= radius && k < h; k++) { sum += tmp[k * w + x]; hi = k; }
            for (int y = 0; y < h; y++) {
                m[y * w + x] = (unsigned char)(sum / (hi - lo + 1));
                int nlo = y - radius + 1; if (nlo < 0) nlo = 0;
                int nhi = y + radius + 1; if (nhi >= h) nhi = h - 1;
                while (lo < nlo) { sum -= tmp[lo * w + x]; lo++; }
                while (hi < nhi) { hi++; sum += tmp[hi * w + x]; }
            }
        }
    }
    free(tmp);
}
/* the hand-cut tab shape (theme.handcut_mask): puffed rounded rect, seeded by the label */
static unsigned fnv_hash(const char *s) {
    unsigned h = 2166136261u;
    for (; *s; s++) { h ^= (unsigned char)*s; h *= 16777619u; }
    return h;
}
static Uint32 g_tab_rng;
static Uint32 tab_rand(void) {
    Uint32 x = g_tab_rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    g_tab_rng = x;
    return x;
}
static float tab_randf(void) { return (tab_rand() >> 8) / 16777216.0f; }
/* mask of the tab shape for a w x h (design) box; mask is at SS resolution with `pad` design margin */
static unsigned char *handcut_mask(float w, float h, const char *seed, float corner, float *out_pad) {
    float pad = h * 0.4f + 4.0f;
    int mw = (int)((w + 2 * pad) * SS), mh = (int)((h + 2 * pad) * SS);
    unsigned char *mask = malloc((size_t)mw * mh);
    if (!mask) return NULL;
    g_tab_rng = fnv_hash(seed) | 1;
    float r = h * corner;
    float tb = 0.05f * h, lr = tb * 0.7f;
    float left = pad + lr, right = pad + w - lr, top = pad + tb, bottom = pad + h - tb;
    float corners[4][2];
    corners[0][0] = left + tab_randf() * 0.03f * h; corners[0][1] = top + tab_randf() * 0.03f * h;
    corners[1][0] = right - tab_randf() * 0.03f * h; corners[1][1] = top + tab_randf() * 0.03f * h;
    corners[2][0] = right - tab_randf() * 0.03f * h; corners[2][1] = bottom - tab_randf() * 0.03f * h;
    corners[3][0] = left + tab_randf() * 0.03f * h; corners[3][1] = bottom - tab_randf() * 0.03f * h;
    /* puffed outline: 24 steps per edge, bulge sin(pi t) */
    static float pts[4 * 24 * 2];
    int n = 0;
    const int steps = 24;
    for (int i = 0; i < 4; i++) {
        float x0 = corners[i][0], y0 = corners[i][1];
        float x1 = corners[(i + 1) % 4][0], y1 = corners[(i + 1) % 4][1];
        float len = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
        if (len <= 0) len = 1;
        float nx = (y1 - y0) / len, ny = -(x1 - x0) / len; /* outward for clockwise order */
        float bulge = (i % 2 == 0) ? tb : lr;
        for (int j = 0; j < steps; j++) {
            float t = (float)j / steps;
            float out = sinf(3.14159265f * t) * bulge;
            pts[n++] = x0 + (x1 - x0) * t + nx * out;
            pts[n++] = y0 + (y1 - y0) * t + ny * out;
        }
    }
    poly_mask(pts, n / 2, SS, mw, mh, mask);
    /* rounded corners: blur and cut at half (the gentle curves keep their shape) */
    int blur = (int)(r * SS * 0.55f);
    if (blur < 1) blur = 1;
    box_blur(mask, mw, mh, blur);
    for (int i = 0; i < mw * mh; i++) mask[i] = mask[i] > 128 ? 255 : 0;
    *out_pad = pad;
    return mask;
}

/* ---- text (Fredoka, via stb_truetype) ---- */
enum { W_REGULAR = 400, W_MEDIUM = 500, W_SEMIBOLD = 600, W_BOLD = 700 };
static int font_upem(void) {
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
}
static float glyph_advance(int prev, int g, float sc) {
    int adv = 0, lsb = 0;
    stbtt_GetGlyphHMetrics(&g_font, g, &adv, &lsb);
    int kern = prev ? stbtt_GetGlyphKernAdvance(&g_font, prev, g) : 0;
    return (adv + kern) * sc;
}
static void font_vmetrics(int size, float *asc, float *desc) {
    float sc = font_scale(size);
    int a = 0, d = 0, lg = 0;
    stbtt_GetFontVMetrics(&g_font, &a, &d, &lg);
    *asc = a * sc / SS;
    *desc = -d * sc / SS;
}
static float measure_text(const char *str, int size) {
    if (!g_font_ok || !str) return 0;
    float sc = font_scale(size);
    float w = 0;
    int prev = 0;
    const char *p = str;
    int cp;
    while ((cp = utf8_next(&p)) != 0) {
        int g = stbtt_FindGlyphIndex(&g_font, cp);
        w += glyph_advance(prev, g, sc) / SS;
        prev = g;
    }
    return w;
}
/* draw text with its ascender top at (x,y) in design coords; returns its width in design px */
static float draw_text(SDL_Surface *s, float x, float y, const char *str, int size, int weight,
                       Color col, const Color *outline_col, float outline_w) {
    if (!g_font_ok || !str || !*str) return 0;
    float sc = font_scale(size);
    float asc, desc;
    font_vmetrics(size, &asc, &desc);
    float tw = measure_text(str, size);
    float m = outline_col ? (outline_w + 1.0f) : 1.0f;
    int bw = (int)((tw + 2 * m) * SS) + 2, bh = (int)((asc + desc + 2 * m) * SS) + 2;
    unsigned char *mask = calloc((size_t)bw * bh, 1);
    unsigned char *dil = NULL;
    if (!mask) return tw;
    /* weight offsets (fake emboldening at SS pixels) */
    static const float off_reg[][2] = {{0, 0}};
    static const float off_med[][2] = {{0, 0}, {0.5f, 0}};
    static const float off_semi[][2] = {{0, 0}, {0.6f, 0}, {-0.6f, 0}};
    static const float off_bold[][2] = {{0, 0}, {0.8f, 0}, {-0.8f, 0}, {0, 0.8f}, {0, -0.8f}};
    const float (*offs)[2] = off_reg;
    int noffs = 1;
    if (weight >= W_BOLD) { offs = off_bold; noffs = 5; }
    else if (weight >= W_SEMIBOLD) { offs = off_semi; noffs = 3; }
    else if (weight >= W_MEDIUM) { offs = off_med; noffs = 2; }
    float pen_x = m * SS;
    float baseline = (m + asc) * SS;
    int prev = 0;
    const char *p = str;
    int cp;
    while ((cp = utf8_next(&p)) != 0) {
        int g = stbtt_FindGlyphIndex(&g_font, cp);
        int gw = 0, gh = 0, gx = 0, gy = 0;
        unsigned char *bmp = stbtt_GetGlyphBitmap(&g_font, sc, sc, g, &gw, &gh, &gx, &gy);
        if (bmp) {
            for (int o = 0; o < noffs; o++) {
                int ox = (int)(pen_x + gx + offs[o][0]), oy = (int)(baseline + gy + offs[o][1]);
                for (int yy = 0; yy < gh; yy++) {
                    for (int xx = 0; xx < gw; xx++) {
                        int X = ox + xx, Y = oy + yy;
                        if (X < 0 || Y < 0 || X >= bw || Y >= bh) continue;
                        unsigned char v = bmp[yy * gw + xx];
                        if (v > mask[Y * bw + X]) mask[Y * bw + X] = v;
                    }
                }
            }
        }
        pen_x += glyph_advance(prev, g, sc);
        prev = g;
    }
    unsigned char *face = mask;
    if (outline_col) {
        dil = calloc((size_t)bw * bh, 1);
        if (dil) {
            int R = (int)(outline_w * SS);
            for (int yy = 0; yy < bh; yy++) {
                for (int xx = 0; xx < bw; xx++) {
                    unsigned char v = mask[yy * bw + xx];
                    if (!v) continue;
                    for (int dy = -R; dy <= R; dy++) {
                        for (int dx = -R; dx <= R; dx++) {
                            if (dx * dx + dy * dy > R * R) continue;
                            int X = xx + dx, Y = yy + dy;
                            if (X < 0 || Y < 0 || X >= bw || Y >= bh) continue;
                            if (v > dil[Y * bw + X]) dil[Y * bw + X] = v;
                        }
                    }
                }
            }
            /* the outline's inner half is covered by the face drawn on top */
            int sx0 = (int)(x * SS), sy0 = (int)(y * SS);
            for (int yy = 0; yy < bh; yy++)
                for (int xx = 0; xx < bw; xx++) {
                    if (dil[yy * bw + xx]) blend_px_c(s, sx0 + xx, sy0 + yy, *outline_col, dil[yy * bw + xx] / 255.0f);
                }
        }
    }
    int sx0 = (int)(x * SS), sy0 = (int)(y * SS);
    for (int yy = 0; yy < bh; yy++)
        for (int xx = 0; xx < bw; xx++) {
            if (face[yy * bw + xx]) blend_px_c(s, sx0 + xx, sy0 + yy, col, face[yy * bw + xx] / 255.0f);
        }
    free(mask);
    free(dil);
    return tw;
}
static float cap_height(int size) {
    int g = stbtt_FindGlyphIndex(&g_font, 'H');
    float sc = font_scale(size);
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    stbtt_GetGlyphBox(&g_font, g, &x0, &y0, &x1, &y1);
    return (y1 - y0) * sc / SS;
}

/* ---- cached dynamic text textures ---- */
typedef struct {
    char key[224];
    SDL_Texture *tex;
    float w, h;       /* full texture size in design px */
    float ox, oy;     /* content (ascender-top-left) offset inside it */
    float cw, ch;     /* content size */
    unsigned stamp;
} TxtTex;
#define TXT_CACHE_MAX 220
static TxtTex g_txt_cache[TXT_CACHE_MAX];
static int g_txt_count = 0;
static unsigned g_txt_clock = 0;
static TxtTex *txt_get(const char *text, int size, int weight, Color col, const Color *outline_col, float outline_w) {
    char key[224];
    snprintf(key, sizeof(key), "%d|%d|%02x%02x%02x|%d|%s", size, weight, col.r, col.g, col.b,
             outline_col ? 1 : 0, text ? text : "");
    for (int i = 0; i < g_txt_count; i++)
        if (!strcmp(g_txt_cache[i].key, key)) { g_txt_cache[i].stamp = ++g_txt_clock; return &g_txt_cache[i]; }
    float asc, desc;
    font_vmetrics(size, &asc, &desc);
    float tw = measure_text(text ? text : "", size);
    float m = outline_col ? (outline_w + 3.0f) : 3.0f;
    float cw = tw, chh = asc + desc;
    SDL_Surface *s = surf_new((int)ceilf(cw + 2 * m) + 1, (int)ceilf(chh + 2 * m) + 1, SS);
    if (!s) return NULL;
    if (text && *text) draw_text(s, m, m, text, size, weight, col, outline_col, outline_w);
    SDL_Texture *tex = SDL_CreateTextureFromSurface(g_ren, s);
    int dw = (int)ceilf(cw + 2 * m) + 1, dh = (int)ceilf(chh + 2 * m) + 1;
    SDL_DestroySurface(s);
    if (!tex) return NULL;
    TxtTex *slot;
    if (g_txt_count < TXT_CACHE_MAX) {
        slot = &g_txt_cache[g_txt_count++];
    } else {
        int old = 0;
        for (int i = 1; i < g_txt_count; i++) if (g_txt_cache[i].stamp < g_txt_cache[old].stamp) old = i;
        SDL_DestroyTexture(g_txt_cache[old].tex);
        slot = &g_txt_cache[old];
    }
    memset(slot, 0, sizeof(*slot));
    str_copy(slot->key, sizeof(slot->key), key);
    slot->tex = tex;
    slot->w = dw; slot->h = dh; slot->ox = m; slot->oy = m; slot->cw = cw; slot->ch = chh;
    slot->stamp = ++g_txt_clock;
    return slot;
}
/* draws so that (x,y) is the content's ascender-top-left, in design coords (scroll already applied by caller) */
static float draw_text_tex(float x, float y, const char *text, int size, int weight, Color col) {
    TxtTex *t = txt_get(text, size, weight, col, NULL, 0);
    if (!t || !t->tex) return measure_text(text ? text : "", size);
    SDL_FRect dst = {x - t->ox, y - t->oy, t->w, t->h};
    SDL_RenderTexture(g_ren, t->tex, NULL, &dst);
    return t->cw;
}
static float draw_text_tex_ol(float x, float y, const char *text, int size, int weight, Color col, Color ol, float ow) {
    TxtTex *t = txt_get(text, size, weight, col, &ol, ow);
    if (!t || !t->tex) return measure_text(text ? text : "", size);
    SDL_FRect dst = {x - t->ox, y - t->oy, t->w, t->h};
    SDL_RenderTexture(g_ren, t->tex, NULL, &dst);
    return t->cw;
}
/* text centred vertically on cy (capitals), like the theme's tabs */
static float draw_text_mid(float x, float cy, const char *text, int size, int weight, Color col) {
    float cap = cap_height(size);
    return draw_text_tex(x, cy - cap / 2, text, size, weight, col);
}
static void blit(SDL_Texture *tex, float x, float y, float w, float h) {
    if (!tex) return;
    SDL_FRect dst = {x, y, w, h};
    SDL_RenderTexture(g_ren, tex, NULL, &dst);
}
static void blit_rot_c(SDL_Texture *tex, float cx, float cy, float w, float h, double angle_deg) {
    if (!tex) return;
    SDL_FRect dst = {cx - w / 2, cy - h / 2, w, h};
    SDL_FPoint centre = {w / 2, h / 2};
    SDL_RenderTextureRotated(g_ren, tex, NULL, &dst, angle_deg, &centre, SDL_FLIP_NONE);
}
/* cut `text` with an ellipsis to fit maxw design px (Launcher.fit) */
static void fit_text(char *out, size_t cap, const char *text, float maxw, int size) {
    if (!text) text = "";
    if (measure_text(text, size) <= maxw) { str_copy(out, cap, text); return; }
    char buf[512];
    str_copy(buf, sizeof(buf), text);
    const char *ell = "....";
    while (buf[0] && measure_text(buf, size) + measure_text(ell, size) > maxw) {
        int cut = utf8_prev_cp(buf, (int)strlen(buf));
        buf[cut] = 0;
    }
    while (buf[0] && buf[strlen(buf) - 1] == ' ') buf[strlen(buf) - 1] = 0;
    snprintf(out, cap, "%s%s", buf, ell);
}
/* wrap text to maxw; returns height in design px (line step size*spacing) */
static int wrap_lines(const char *text, int size, int weight, float maxw, char lines[][160], int maxlines) {
    (void)weight;
    int nlines = 0;
    char line[160] = "";
    const char *p = text ? text : "";
    /* iterate words, UTF-8 safe */
    char word[160];
    word[0] = 0;
    int wi = 0;
    const char *q = p;
    for (;;) {
        int cp = utf8_next(&q);
        if (cp == ' ' || cp == '\n' || cp == 0) {
            word[wi] = 0;
            if (wi > 0) {
                char trial[320];
                snprintf(trial, sizeof(trial), "%s%s%s", line, line[0] ? " " : "", word);
                if (line[0] && measure_text(trial, size) > maxw) {
                    if (nlines < maxlines) str_copy(lines[nlines++], 160, line);
                    str_copy(line, sizeof(line), word);
                } else {
                    str_copy(line, sizeof(line), trial);
                }
                wi = 0;
                word[0] = 0;
            }
            if (cp == '\n' && line[0]) {
                if (nlines < maxlines) str_copy(lines[nlines++], 160, line);
                line[0] = 0;
            }
            if (cp == 0) break;
        } else {
            if (wi < 158) {
                char tmp[8] = "";
                const char *r = q - 1;
                /* re-encode cp */
                char enc[8] = "";
                utf8_append(enc, sizeof(enc), cp);
                (void)r; (void)tmp;
                strncat(word, enc, sizeof(word) - wi - 1);
                wi = (int)strlen(word);
            }
        }
    }
    if (line[0] && nlines < maxlines) str_copy(lines[nlines++], 160, line);
    return nlines;
}
static float paragraph_height(const char *text, int size, float maxw, float spacing) {
    static char lines[40][160];
    int n = wrap_lines(text, size, 0, maxw, lines, 40);
    return n * size * spacing;
}
static void draw_paragraph(float x, float y, const char *text, int size, int weight, Color col, float maxw) {
    static char lines[40][160];
    int n = wrap_lines(text, size, weight, maxw, lines, 40);
    float step = size * 1.35f;
    for (int i = 0; i < n; i++)
        draw_text_tex(x, y + i * step, lines[i], size, weight, col);
}

/* ---- felt, banner, logo, title bar, panels, tabs, checkbox, badge, tag ---- */
static unsigned char *g_noise_grid = NULL;
#define NOISE_W 296
#define NOISE_H 262
static void noise_init(void) {
    if (g_noise_grid) return;
    g_noise_grid = malloc(NOISE_W * NOISE_H);
    Uint32 save = g_rng;
    g_rng = 3;
    for (int i = 0; i < NOISE_W * NOISE_H; i++) g_noise_grid[i] = (unsigned char)(rng_next() >> 24);
    g_rng = save;
}
static int noise_at(float gx, float gy) {
    gx = clampf(gx, 0, NOISE_W - 1.001f);
    gy = clampf(gy, 0, NOISE_H - 1.001f);
    int x0 = (int)gx, y0 = (int)gy;
    float fx = gx - x0, fy = gy - y0;
    float v00 = g_noise_grid[y0 * NOISE_W + x0], v10 = g_noise_grid[y0 * NOISE_W + x0 + 1 < NOISE_W ? x0 + 1 : x0];
    float v01 = g_noise_grid[(y0 + 1 < NOISE_H ? y0 + 1 : y0) * NOISE_W + x0];
    float v11 = g_noise_grid[(y0 + 1 < NOISE_H ? y0 + 1 : y0) * NOISE_W + (x0 + 1 < NOISE_W ? x0 + 1 : x0)];
    float top = v00 + (v10 - v00) * fx;
    float bot = v01 + (v11 - v01) * fx;
    return (int)(top + (bot - top) * fy);
}
static void felt_fill(SDL_Surface *s, int ss, Color base, float fibres) {
    /* s is w*ss x h*ss; coords here in surface px, sample scaled to the full-window grid */
    Uint32 save = g_rng;
    g_rng = 3;
    for (int y = 0; y < s->h; y++) {
        float gy = (float)y / ss / DH * NOISE_H;
        for (int x = 0; x < s->w; x++) {
            float gx = (float)x / ss / DW * NOISE_W;
            int v = noise_at(gx, gy);
            int f = v - 110;
            if (f < 0) f = 0;
            f = f * 2 > 255 ? 255 : f * 2;
            Color c;
            c.r = base.r + (16 * f) / 255; c.g = base.g + (16 * f) / 255; c.b = base.b + (16 * f) / 255; c.a = 255;
            ((Uint32 *)s->pixels)[y * (s->pitch / 4) + x] = pk(c);
        }
    }
    g_rng = save;
    if (fibres > 0) {
        Uint32 fr = 0xBADA55u;
        int count = (int)((s->w / ss) * (s->h / ss) / fibres);
        for (int i = 0; i < count; i++) {
            fr ^= fr << 13; fr ^= fr >> 17; fr ^= fr << 5;
            int x = (int)(fr % (unsigned)s->w);
            fr ^= fr << 13; fr ^= fr >> 17; fr ^= fr << 5;
            int y = (int)(fr % (unsigned)s->h);
            fr ^= fr << 13; fr ^= fr >> 17; fr ^= fr << 5;
            float ang = (fr >> 8) / 16777216.0f * 6.2831853f;
            float len = (4.0f + ((fr >> 3) % 100) / 100.0f * 6.0f) * ss;
            int delta = 8 + (int)(fr % 15);
            Color c = {base.r + delta > 255 ? 255 : base.r + delta, base.g + delta > 255 ? 255 : base.g + delta,
                       base.b + delta > 255 ? 255 : base.b + delta, 255};
            int steps = (int)len;
            for (int k = 0; k <= steps; k++) {
                int X = x + (int)(cosf(ang) * k), Y = y + (int)(sinf(ang) * k);
                if (X >= 0 && Y >= 0 && X < s->w && Y < s->h)
                    ((Uint32 *)s->pixels)[Y * (s->pitch / 4) + X] = pk(c);
            }
        }
    }
}
static SDL_Texture *g_tex_felt = NULL, *g_tex_titlebar = NULL, *g_tex_banner = NULL;
static SDL_Texture *g_tex_globe_title = NULL, *g_tex_globe_banner = NULL;
static const char *g_game_title = "LittleBigPlanet 3";

static SDL_Surface *image_resize_surface(const unsigned char *src, int sw, int sh, int dw, int dh) {
    /* bilinear resize of an RGBA image into a surface of dw x dh pixels (surface px, not design) */
    SDL_Surface *s = SDL_CreateSurface(dw, dh, SDL_PIXELFORMAT_RGBA8888);
    if (!s) return NULL;
    for (int y = 0; y < dh; y++) {
        float sy = (y + 0.5f) / dh * sh - 0.5f;
        int y0 = (int)floorf(sy), fyv = (int)(255 * (sy - y0));
        int ya = y0 < 0 ? 0 : y0 >= sh ? sh - 1 : y0;
        int yb = y0 + 1 < 0 ? 0 : y0 + 1 >= sh ? sh - 1 : y0 + 1;
        for (int x = 0; x < dw; x++) {
            float sx = (x + 0.5f) / dw * sw - 0.5f;
            int x0 = (int)floorf(sx), fxv = (int)(255 * (sx - x0));
            int xa = x0 < 0 ? 0 : x0 >= sw ? sw - 1 : x0;
            int xb = x0 + 1 < 0 ? 0 : x0 + 1 >= sw ? sw - 1 : x0 + 1;
            int vals[4] = {0, 0, 0, 0};
            const int offsets[4] = {0, 1, 2, 3};
            for (int ch = 0; ch < 4; ch++) {
                int top = (src[(ya * sw + xa) * 4 + ch] * (255 - fxv) + src[(ya * sw + xb) * 4 + ch] * fxv) / 255;
                int bot = (src[(yb * sw + xa) * 4 + ch] * (255 - fxv) + src[(yb * sw + xb) * 4 + ch] * fxv) / 255;
                vals[ch] = (top * (255 - fyv) + bot * fyv) / 255;
            }
            (void)offsets;
            ((Uint32 *)s->pixels)[y * (s->pitch / 4) + x] =
                ((Uint32)vals[0] << 24) | ((Uint32)vals[1] << 16) | ((Uint32)vals[2] << 8) | (Uint32)vals[3];
        }
    }
    return s;
}
static SDL_Texture *shadowed_logo_texture(int size_design) {
    if (!g_logo) return NULL;
    int m = (int)roundf(size_design / 8.0f);
    int globe = size_design - 2 * m;
    int S = size_design * SS;
    SDL_Surface *s = surf_new(size_design, size_design, SS);
    if (!s) return NULL;
    SDL_Surface *gl = image_resize_surface(g_logo, g_logo_w, g_logo_h, globe * SS, globe * SS);
    if (gl) {
        int cw = S, chh = S;
        unsigned char *alpha = calloc((size_t)cw * chh, 1);
        if (alpha) {
            int ox = m * SS, oy = m * SS;
            for (int y = 0; y < gl->h; y++)
                for (int x = 0; x < gl->w; x++) {
                    Uint32 p = ((Uint32 *)gl->pixels)[y * (gl->pitch / 4) + x];
                    int X = ox + x, Y = oy + y;
                    if (X >= 0 && Y >= 0 && X < cw && Y < chh) alpha[Y * cw + X] = (unsigned char)(((p & 255) * 170) / 255);
                }
            box_blur(alpha, cw, chh, m * SS > 0 ? m * SS / 2 : 1);
            int shy = (int)(m * 0.3f * SS);
            Color shade = {5, 6, 12, 255};
            for (int y = 0; y < chh; y++)
                for (int x = 0; x < cw; x++) {
                    int v = alpha[y * cw + x];
                    if (v) blend_px_c(s, x, y + shy, shade, v / 255.0f);
                }
            free(alpha);
        }
        for (int y = 0; y < gl->h; y++)
            for (int x = 0; x < gl->w; x++) {
                Uint32 p = ((Uint32 *)gl->pixels)[y * (gl->pitch / 4) + x];
                blend_px(s, m * SS + x, m * SS + y, (p >> 24) & 255, (p >> 16) & 255, (p >> 8) & 255, (p & 255) / 255.0f);
            }
        SDL_DestroySurface(gl);
    }
    SDL_Texture *t = SDL_CreateTextureFromSurface(g_ren, s);
    SDL_DestroySurface(s);
    return t;
}
static SDL_Texture *plain_logo_texture(int size_design) {
    if (!g_logo) return NULL;
    SDL_Surface *gl = image_resize_surface(g_logo, g_logo_w, g_logo_h, size_design * SS, size_design * SS);
    if (!gl) return NULL;
    SDL_Texture *t = SDL_CreateTextureFromSurface(g_ren, gl);
    SDL_DestroySurface(gl);
    return t;
}
/* ---- banner / title bar / panels / tabs / checkbox / badge / tag ---- */
static void read_sfo_title(const char *game_path, char *out, size_t cap) {
    str_copy(out, cap, "LittleBigPlanet 3");
    char path[640];
    snprintf(path, sizeof(path), "%s/sce_sys/param.sfo", game_path);
    FILE *f = fopen(path, "rb");
    if (!f) return;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 20 || n > 1 << 20) { fclose(f); return; }
    unsigned char *data = malloc(n);
    if (!data || fread(data, 1, n, f) != (size_t)n) { free(data); fclose(f); return; }
    fclose(f);
    if (memcmp(data, "\0PSF", 4)) { free(data); return; }
    unsigned key_table = (unsigned)data[8] | data[9] << 8 | data[10] << 16 | (unsigned)data[11] << 24;
    unsigned data_table = (unsigned)data[12] | data[13] << 8 | data[14] << 16 | (unsigned)data[15] << 24;
    unsigned count = (unsigned)data[16] | data[17] << 8 | data[18] << 16 | (unsigned)data[19] << 24;
    for (unsigned i = 0; i < count; i++) {
        unsigned off = 20 + i * 16;
        if (off + 16 > (unsigned)n) break;
        unsigned koff = data[off] | data[off + 1] << 8;
        unsigned fmt = (unsigned)data[off + 4] | data[off + 5] << 8 | data[off + 6] << 16 | (unsigned)data[off + 7] << 24;
        unsigned len = (unsigned)data[off + 8] | data[off + 9] << 8 | data[off + 10] << 16 | (unsigned)data[off + 11] << 24;
        unsigned doff = (unsigned)data[off + 12] | data[off + 13] << 8 | data[off + 14] << 16 | (unsigned)data[off + 15] << 24;
        if (key_table + koff >= (unsigned)n) continue;
        const char *key = (const char *)data + key_table + koff;
        if (!strcmp(key, "TITLE") && fmt != 0x0404 && data_table + doff + len <= (unsigned)n) {
            char tmp[128];
            size_t m = len < sizeof(tmp) - 1 ? len : sizeof(tmp) - 1;
            memcpy(tmp, data + data_table + doff, m);
            tmp[m] = 0;
            /* drop trademark signs, collapse spaces (draw_banner) */
            char clean[128];
            int ci = 0, last_space = 1;
            for (size_t k = 0; tmp[k]; k++) {
                unsigned char c = (unsigned char)tmp[k];
                if (c == 0xE2 && (unsigned char)tmp[k + 1] == 0x84 && ((unsigned char)tmp[k + 2] == 0xA2 || (unsigned char)tmp[k + 2] == 0xAE)) {
                    k += 2;
                    if (!last_space && ci < 120) clean[ci++] = ' ';
                    last_space = 1;
                    continue;
                }
                if (c == ' ') { if (!last_space && ci < 120) clean[ci++] = ' '; last_space = 1; }
                else { clean[ci++] = (char)c; last_space = 0; }
                if (ci >= 127) break;
            }
            clean[ci] = 0;
            while (ci > 0 && clean[ci - 1] == ' ') clean[--ci] = 0;
            if (clean[0]) str_copy(out, cap, clean);
            break;
        }
    }
    free(data);
}
static SDL_Texture *make_banner_texture(const char *game_path) {
    int w = DW, h = BANNER_H;
    SDL_Surface *s = surf_new(w, h, SS);
    if (!s) return NULL;
    char path[640];
    snprintf(path, sizeof(path), "%s/sce_sys/pic1.png", game_path);
    int iw = 0, ih = 0, nch = 0;
    size_t piclen = 0;
    char *picdata = read_whole_file(path, &piclen);
    unsigned char *img = picdata ? stbi_load_from_memory((unsigned char *)picdata, (int)piclen, &iw, &ih, &nch, 4) : NULL;
    if (img && iw > 0 && ih > 0) {
        float scale = w / (float)iw > h / (float)ih ? w / (float)iw : h / (float)ih;
        float crop_y = (ih - h / scale) / 3.0f;
        for (int y = 0; y < s->h; y++) {
            float dy = y / (float)SS;
            float fade = (dy / h - 0.45f) / 0.55f;
            if (fade < 0) fade = 0;
            fade = powf(fade, 1.3f);
            int sy = (int)(crop_y + dy / scale);
            sy = sy < 0 ? 0 : sy >= ih ? ih - 1 : sy;
            for (int x = 0; x < s->w; x++) {
                float dx = x / (float)SS;
                int sx = (int)(dx / scale);
                sx = sx < 0 ? 0 : sx >= iw ? iw - 1 : sx;
                const unsigned char *p = img + (sy * iw + sx) * 4;
                int r = (int)(p[0] + (C_NIGHT.r - p[0]) * fade);
                int g = (int)(p[1] + (C_NIGHT.g - p[1]) * fade);
                int b = (int)(p[2] + (C_NIGHT.b - p[2]) * fade);
                ((Uint32 *)s->pixels)[y * (s->pitch / 4) + x] = pk((Color){r, g, b, 255});
            }
        }
        stbi_image_free(img);
        free(picdata);
    } else {
        free(picdata);
        Color base = {40, 46, 72, 255};
        felt_fill(s, SS, base, 1800);
        for (int y = 0; y < s->h; y++) {
            float dy = y / (float)SS;
            float fade = (dy / h - 0.45f) / 0.55f;
            if (fade < 0) fade = 0;
            fade = powf(fade, 1.3f);
            for (int x = 0; x < s->w; x++) {
                Uint32 *cell = (Uint32 *)s->pixels + y * (s->pitch / 4) + x;
                Uint32 p = *cell;
                int r = (int)(((p >> 24) & 255) + (C_NIGHT.r - ((p >> 24) & 255)) * fade);
                int g = (int)(((p >> 16) & 255) + (C_NIGHT.g - ((p >> 16) & 255)) * fade);
                int b = (int)(((p >> 8) & 255) + (C_NIGHT.b - ((p >> 8) & 255)) * fade);
                *cell = pk((Color){r, g, b, 255});
            }
        }
    }
    /* torn paper edge: alpha cut below a jittered line (seeded, as the theme) */
    {
        Uint32 rs = 7;
        float edge_pts[220];
        int nseg = w / 6 + 2;
        for (int i = 0; i <= nseg; i++) {
            rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5;
            edge_pts[i] = i >= nseg ? h : h - 3 - ((rs >> 8) % 1000) / 1000.0f * 4.0f;
        }
        for (int y = 0; y < s->h; y++) {
            float dy = y / (float)SS;
            for (int x = 0; x < s->w; x++) {
                float dx = x / (float)SS;
                int seg = (int)(dx / 6.0f);
                if (seg > nseg - 1) seg = nseg - 1;
                float fx = (dx - seg * 6.0f) / 6.0f;
                float ey = edge_pts[seg] + (edge_pts[seg + 1] - edge_pts[seg]) * fx;
                if (dy > ey) ((Uint32 *)s->pixels)[y * (s->pitch / 4) + x] = 0;
            }
        }
    }
    SDL_Texture *t = SDL_CreateTextureFromSurface(g_ren, s);
    SDL_DestroySurface(s);
    return t;
}
static SDL_Texture *make_titlebar_texture(float *sticker_end_x) {
    SDL_Surface *s = surf_new(DW, TITLE_H, SS);
    if (!s) return NULL;
    felt_fill(s, SS, C_TITLEFELT, 1800);
    draw_rect_d(s, 0, TITLE_H - 2, DW, 2, C_LIME);
    float asc, desc;
    font_vmetrics(23, &asc, &desc);
    float tw = measure_text("LBPMobile", 23);
    float ow = 2.5f;
    float sx = 60;
    draw_text(s, sx, (TITLE_H - 2) / 2.0f - (asc + desc) / 2 - ow, "LBPMobile", 23, W_BOLD, C_ORANGE, &C_CREAM, ow);
    float ex = sx + tw + 2 * ow + 8;
    float a2, d2;
    font_vmetrics(13, &a2, &d2);
    draw_text(s, ex, (TITLE_H - 2) / 2.0f - (a2 + d2) / 2, VERSION_STR " beta", 13, W_MEDIUM,
              (Color){170, 178, 196, 255}, NULL, 0);
    if (sticker_end_x) *sticker_end_x = ex;
    SDL_Texture *t = SDL_CreateTextureFromSurface(g_ren, s);
    SDL_DestroySurface(s);
    return t;
}
typedef struct { int w, h; char title[64]; SDL_Texture *tex; } PanelTex;
static PanelTex g_panels[40];
static int g_panels_n = 0;
static SDL_Texture *panel_texture(int w, int h, const char *title) {
    for (int i = 0; i < g_panels_n; i++)
        if (g_panels[i].w == w && g_panels[i].h == h && !strcmp(g_panels[i].title, title)) return g_panels[i].tex;
    SDL_Surface *s = surf_new(w, h, SS);
    if (!s) return NULL;
    draw_rounded(s, 0, 0, w, h, 20, C_PANEL, C_LIME, 3);
    char upper[64];
    str_copy(upper, sizeof(upper), title);
    for (char *p = upper; *p; p++) *p = (char)toupper((unsigned char)*p);
    draw_text(s, 20, 11, upper, 14, W_MEDIUM, C_PANELTITLE, NULL, 0);
    float end = 20 + measure_text(upper, 14) + 36;
    for (float x = 20; x < end; x += 12) {
        float dw2 = x + 7 < end ? 7 : end - x;
        if (dw2 > 0.5f) draw_rect_d(s, x, 33, dw2, 2, C_LIME);
    }
    SDL_Texture *t = SDL_CreateTextureFromSurface(g_ren, s);
    SDL_DestroySurface(s);
    if (!t) return NULL;
    if (g_panels_n < 40) {
        g_panels[g_panels_n].w = w;
        g_panels[g_panels_n].h = h;
        str_copy(g_panels[g_panels_n].title, 64, title);
        g_panels[g_panels_n].tex = t;
        g_panels_n++;
    }
    return t;
}
static SDL_Texture *g_tex_check_on = NULL, *g_tex_check_off = NULL;
static SDL_Texture *make_checkbox_texture(int on) {
    SDL_Surface *s = surf_new(22, 22, SS);
    if (!s) return NULL;
    draw_rounded(s, 1, 1, 20, 20, 5, RGB(36, 42, 62), C_LIME, 2);
    if (on) {
        draw_thick_line(s, 5, 11, 10, 16, 4, C_GREEN);
        draw_thick_line(s, 10, 16, 18, 5, 4, C_GREEN);
    }
    SDL_Texture *t = SDL_CreateTextureFromSurface(g_ren, s);
    SDL_DestroySurface(s);
    return t;
}
static SDL_Texture *make_badge_texture(int number) {
    SDL_Surface *s = surf_new(26, 26, SS);
    if (!s) return NULL;
    draw_circle_d(s, 13, 13, 13, C_LIME);
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", number);
    float asc, desc;
    font_vmetrics(15, &asc, &desc);
    float tw = measure_text(buf, 15);
    draw_text(s, 13 - tw / 2, 13 - (asc + desc) / 2 + 1, buf, 15, W_BOLD, C_NIGHT, NULL, 0);
    SDL_Texture *t = SDL_CreateTextureFromSurface(g_ren, s);
    SDL_DestroySurface(s);
    return t;
}
static SDL_Texture *make_tag_texture(const char *text, Color tcol, float *out_w, float *out_h) {
    float asc, desc;
    font_vmetrics(12, &asc, &desc);
    float tw = measure_text(text, 12);
    float w = tw + 44, h = asc + desc + 14;
    float padm = 8;
    SDL_Surface *s = surf_new((int)ceilf(w + 2 * padm), (int)ceilf(h + 2 * padm), SS);
    if (!s) return NULL;
    int mw = s->w, mh = s->h;
    unsigned char *mask = calloc((size_t)mw * mh, 1);
    if (!mask) { SDL_DestroySurface(s); return NULL; }
    float pts[10] = {padm, padm + h / 2, padm + 13, padm, padm + w, padm, padm + w, padm + h, padm + 13, padm + h};
    poly_mask(pts, 5, SS, mw, mh, mask);
    unsigned char *sh = malloc((size_t)mw * mh);
    if (sh) {
        memcpy(sh, mask, (size_t)mw * mh);
        for (int i = 0; i < mw * mh; i++) sh[i] = (unsigned char)(sh[i] * 150 / 255);
        box_blur(sh, mw, mh, 2 * SS);
        Color shade = {5, 6, 12, 255};
        for (int y = 0; y < mh; y++)
            for (int x = 0; x < mw; x++)
                if (sh[y * mw + x]) blend_px_c(s, x, y + 2 * SS, shade, sh[y * mw + x] / 255.0f);
        free(sh);
    }
    Color cream = {250, 244, 230, 255};
    for (int y = 0; y < mh; y++)
        for (int x = 0; x < mw; x++)
            if (mask[y * mw + x]) blend_px_c(s, x, y, cream, mask[y * mw + x] / 255.0f);
    free(mask);
    draw_circle_d(s, padm + 12, padm + h / 2, 3, RGB(150, 112, 72));
    draw_text(s, padm + 23, padm + h / 2 - (asc + desc) / 2, text, 12, W_SEMIBOLD, tcol, NULL, 0);
    SDL_Texture *t = SDL_CreateTextureFromSurface(g_ren, s);
    SDL_DestroySurface(s);
    float dw2 = w + 2 * padm, dh2 = h + 2 * padm;
    if (out_w) *out_w = dw2;
    if (out_h) *out_h = dh2;
    return t;
}
/* one hand-cut tab texture (theme.tab), with its shadow; design size returned via out_w/out_h (shape size) */
typedef struct { SDL_Texture *tex; float tw, th; float shape_w, shape_h; } TabTex;
static TabTex make_tab_texture(const char *label, int size, float padx, float pady, int weight, Color fill) {
    TabTex r;
    memset(&r, 0, sizeof(r));
    float tw = measure_text(label, size);
    float cap = cap_height(size);
    float shape_w = tw + 2 * padx, shape_h = cap + 2 * pady;
    r.shape_w = shape_w; r.shape_h = shape_h;
    float padm = 0;
    unsigned char *mask = handcut_mask(shape_w, shape_h, label, 0.12f, &padm);
    if (!mask) return r;
    int mw = (int)((shape_w + 2 * padm) * SS), mh = (int)((shape_h + 2 * padm) * SS);
    r.tw = mw / (float)SS; r.th = mh / (float)SS;
    SDL_Surface *s = SDL_CreateSurface(mw, mh, SDL_PIXELFORMAT_RGBA8888);
    if (!s) { free(mask); return r; }
    memset(s->pixels, 0, (size_t)s->pitch * s->h);
    unsigned char *sh = malloc((size_t)mw * mh);
    if (sh) {
        memcpy(sh, mask, (size_t)mw * mh);
        for (int i = 0; i < mw * mh; i++) sh[i] = (unsigned char)(sh[i] * 90 / 255);
        box_blur(sh, mw, mh, 2 * SS);
        Color shade = {5, 6, 12, 255};
        for (int y = 0; y < mh; y++)
            for (int x = 0; x < mw; x++) {
                int Y = y + 2 * SS;
                if (Y < mh && sh[y * mw + x]) blend_px_c(s, x, Y, shade, sh[y * mw + x] / 255.0f);
            }
        free(sh);
    }
    for (int y = 0; y < mh; y++)
        for (int x = 0; x < mw; x++)
            if (mask[y * mw + x]) blend_px_c(s, x, y, fill, mask[y * mw + x] / 255.0f);
    free(mask);
    float asc, desc;
    font_vmetrics(size, &asc, &desc);
    float tx = padm + padx + ((shape_w - 2 * padx) - tw) / 2;
    float ty = padm + pady - (asc - cap);
    draw_text(s, tx, ty, label, size, weight, RGB(255, 255, 255), NULL, 0);
    r.tex = SDL_CreateTextureFromSurface(g_ren, s);
    SDL_DestroySurface(s);
    return r;
}

/* ---- files: lbppc.ini, launcher.json, input.ini, keys.json ---- */
static char g_base[512] = "/data/data/com.lbpmobile.lbp3/files";
static char g_ini_path[640], g_json_path[640], g_input_path[640], g_keys_path[640];
static char g_game_crash_marker_path[640];
static void mkdir_p(const char *path) {
    char tmp[768];
    str_copy(tmp, sizeof(tmp), path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') { *p = 0; mkdir(tmp, 0755); *p = '/'; }
    }
    mkdir(tmp, 0755);
}
static char *read_whole_file(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0 || n > (1 << 22)) { fclose(f); return NULL; }
    char *buf = malloc((size_t)n + 1);
    if (!buf) { fclose(f); return NULL; }
    if (n > 0 && fread(buf, 1, n, f) != (size_t)n) { free(buf); fclose(f); return NULL; }
    fclose(f);
    buf[n] = 0;
    if (out_len) *out_len = (size_t)n;
    return buf;
}
static int write_whole_file(const char *path, const char *data) {
    char dir[640];
    str_copy(dir, sizeof(dir), path);
    char *slash = strrchr(dir, '/');
    if (slash) { *slash = 0; mkdir_p(dir); }
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    fputs(data, f);
    fclose(f);
    return 1;
}
typedef struct { char key[56]; char val[280]; } IniEnt;
static IniEnt g_ini[160];
static int g_ini_n = 0;
static void ini_load(void) {
    g_ini_n = 0;
    char *text = read_whole_file(g_ini_path, NULL);
    if (!text) return;
    char *save = NULL;
    for (char *line = strtok_r(text, "\n", &save); line && g_ini_n < 160; line = strtok_r(NULL, "\n", &save)) {
        while (*line == ' ' || *line == '\t') line++;
        if (!*line || *line == '#' || *line == ';') continue;
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        char *v = eq + 1;
        while (*v == ' ' || *v == '\t') v++;
        char *end = v + strlen(v);
        while (end > v && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r')) *--end = 0;
        end = line + strlen(line);
        while (end > line && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r')) *--end = 0;
        str_copy(g_ini[g_ini_n].key, sizeof(g_ini[g_ini_n].key), line);
        str_copy(g_ini[g_ini_n].val, sizeof(g_ini[g_ini_n].val), v);
        g_ini_n++;
    }
    free(text);
}
static const char *ini_get(const char *key, const char *def) {
    for (int i = 0; i < g_ini_n; i++) if (!strcmp(g_ini[i].key, key)) return g_ini[i].val;
    return def;
}
static int ini_has(const char *key) {
    for (int i = 0; i < g_ini_n; i++) if (!strcmp(g_ini[i].key, key)) return 1;
    return 0;
}
static void ini_write_file(void) {
    char buf[32768];
    buf[0] = 0;
    for (int i = 0; i < g_ini_n; i++) {
        char line[384];
        snprintf(line, sizeof(line), "%s=%s\n", g_ini[i].key, g_ini[i].val);
        strncat(buf, line, sizeof(buf) - strlen(buf) - 1);
    }
    write_whole_file(g_ini_path, buf);
}
static void ini_set(const char *key, const char *val) {
    for (int i = 0; i < g_ini_n; i++)
        if (!strcmp(g_ini[i].key, key)) { str_copy(g_ini[i].val, sizeof(g_ini[i].val), val); ini_write_file(); return; }
    if (g_ini_n < 160) {
        str_copy(g_ini[g_ini_n].key, sizeof(g_ini[g_ini_n].key), key);
        str_copy(g_ini[g_ini_n].val, sizeof(g_ini[g_ini_n].val), val);
        g_ini_n++;
    }
    ini_write_file();
}
static int opt_index(const char *const *values, int n, const char *v) {
    for (int i = 0; i < n; i++) if (!strcmp(values[i], v)) return i;
    return -1;
}
typedef struct { const char *label; const char *value; } Opt;
/* diagnostics (DIAGNOSTICS in lbppc_launcher.py): key, env, title, hint, default on */
static const struct { const char *key, *env, *title, *hint; int on; } DIAG[9] = {
    {"frame_stats", "BB_FRAME_STATS", "Frame log", "Frame rate, pacing and every slow frame in the log.", 1},
    {"profile", "LBPPC_PROFILE", "Slow-frame profiler", "What the game waited for in each slow frame, and the CPU each thread used.", 0},
    {"positions", "LBPPC_POS_LOG", "Player positions", "Each player's position and buttons at every step. Large logs: for chasing a bug.", 0},
    {"no_readback", "LBPPC_WRITE_FAULT_NO_READBACK", "Skip slow GPU reads", "Faster in busy levels. Turn it off if something flickers or looks wrong.", 1},
    {"toggles", "LBPPC_TOGGLES", "Optimization switches", "Turns optimizations off while the game runs, from user/toggles.txt. For chasing a bug.", 0},
    {"friends_log", "LBPPC_FRIENDS_LOG", "Friends menu log", "What the game's Friends menu holds, every 5 seconds while online.", 0},
    {"async_shaders", "BB_ASYNC_PIPELINES", "Background shader builds", "Builds new shaders without pausing. Off: no pop-in, but short freezes.", 1},
    {"disable_smoke", "LBPPC_DISABLE_SMOKE", "Disable smoke particles", "Stops LBP3 CPU particle systems such as smoke and steam; other particle effects may also disappear.", 0},
    {"disable_gas", "LBPPC_DISABLE_GAS", "Hide gas clouds", "Skips LBP3 gas-cloud render passes; game-side gas updates may continue.", 0},
};
typedef struct {
    char game[512], resolution[24], display[16], frame_gen[16], frame_rate[16], language[8];
    char upscaling[16], upscaling_quality[16], sharpening[16];
    char online_name[48], password[160], server[64], discord[16];
    int online, vsync, beta_seen;
    int diag[9];
    char save_file[48];
    char update[512], dlc[512];
    int touch_enabled;
    char touch_layout[12];
    int touch_opacity, touch_scale, touch_x, touch_y;
    char touch_buttons[256];
} LSet;
static LSet g_set;
static int json_get_str(const char *json, const char *key, char *out, size_t cap) {
    char pat[80];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return 0;
    p = strchr(p + strlen(pat), ':');
    if (!p) return 0;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\n') p++;
    if (*p != '"') return 0;
    p++;
    size_t i = 0;
    while (*p && *p != '"' && i + 1 < cap) {
        if (*p == '\\' && p[1]) p++;
        out[i++] = *p++;
    }
    out[i] = 0;
    return 1;
}
static int json_get_bool(const char *json, const char *key, int def) {
    char pat[80];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return def;
    p = strchr(p + strlen(pat), ':');
    if (!p) return def;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\n') p++;
    if (!strncmp(p, "true", 4)) return 1;
    if (!strncmp(p, "false", 5)) return 0;
    return def;
}
static void json_escape(char *out, size_t cap, const char *in) {
    size_t o = 0;
    for (const char *p = in; *p && o + 3 < cap; p++) {
        if (*p == '"' || *p == '\\') { out[o++] = '\\'; out[o++] = *p; }
        else if ((unsigned char)*p < 0x20) { out[o++] = '?'; }
        else out[o++] = *p;
    }
    out[o] = 0;
}
static void settings_defaults(void) {
    memset(&g_set, 0, sizeof(g_set));
    str_copy(g_set.game, sizeof(g_set.game), "/data/local/tmp/lbppc/game");
    str_copy(g_set.resolution, sizeof(g_set.resolution), "1920x1080");
    str_copy(g_set.display, sizeof(g_set.display), "fullscreen");
    str_copy(g_set.frame_gen, sizeof(g_set.frame_gen), "off");
    str_copy(g_set.frame_rate, sizeof(g_set.frame_rate), "60");
    str_copy(g_set.language, sizeof(g_set.language), "auto");
    str_copy(g_set.upscaling, sizeof(g_set.upscaling), "off");
    str_copy(g_set.upscaling_quality, sizeof(g_set.upscaling_quality), "quality");
    str_copy(g_set.sharpening, sizeof(g_set.sharpening), "medium");
    g_set.vsync = 1;
    str_copy(g_set.server, sizeof(g_set.server), "play.lbppc.com");
    str_copy(g_set.discord, sizeof(g_set.discord), "launcher");
    str_copy(g_set.save_file, sizeof(g_set.save_file), "Main");
    g_set.touch_enabled = 1;
    str_copy(g_set.touch_layout, sizeof(g_set.touch_layout), "text");
    g_set.touch_opacity = 80;
    g_set.touch_scale = 100;
    g_set.touch_x = 0;
    g_set.touch_y = 0;
    for (int i = 0; i < 9; i++) g_set.diag[i] = DIAG[i].on;
}
static void settings_load(void) {
    settings_defaults();
    char *json = read_whole_file(g_json_path, NULL);
    if (json) {
        char tmp[640];
        if (json_get_str(json, "game", tmp, sizeof(tmp)) && tmp[0]) str_copy(g_set.game, sizeof(g_set.game), tmp);
        if (json_get_str(json, "resolution", tmp, sizeof(tmp))) str_copy(g_set.resolution, sizeof(g_set.resolution), tmp);
        if (json_get_str(json, "display", tmp, sizeof(tmp)) && !strcmp(tmp, "fullscreen")) str_copy(g_set.display, sizeof(g_set.display), tmp);
        if (json_get_str(json, "frame_gen", tmp, sizeof(tmp))) str_copy(g_set.frame_gen, sizeof(g_set.frame_gen), tmp);
        if (json_get_str(json, "frame_rate", tmp, sizeof(tmp))) str_copy(g_set.frame_rate, sizeof(g_set.frame_rate), tmp);
        if (json_get_str(json, "language", tmp, sizeof(tmp))) str_copy(g_set.language, sizeof(g_set.language), tmp);
        if (json_get_str(json, "upscaling", tmp, sizeof(tmp))) str_copy(g_set.upscaling, sizeof(g_set.upscaling), tmp);
        if (json_get_str(json, "upscaling_quality", tmp, sizeof(tmp))) str_copy(g_set.upscaling_quality, sizeof(g_set.upscaling_quality), tmp);
        if (json_get_str(json, "sharpening", tmp, sizeof(tmp))) str_copy(g_set.sharpening, sizeof(g_set.sharpening), tmp);
        if (json_get_str(json, "online_name", tmp, sizeof(tmp))) str_copy(g_set.online_name, sizeof(g_set.online_name), tmp);
        if (json_get_str(json, "password", tmp, sizeof(tmp))) str_copy(g_set.password, sizeof(g_set.password), tmp);
        if (json_get_str(json, "server", tmp, sizeof(tmp)) && tmp[0]) str_copy(g_set.server, sizeof(g_set.server), tmp);
        if (json_get_str(json, "discord", tmp, sizeof(tmp))) str_copy(g_set.discord, sizeof(g_set.discord), tmp);
        if (json_get_str(json, "save_file", tmp, sizeof(tmp)) && tmp[0]) str_copy(g_set.save_file, sizeof(g_set.save_file), tmp);
        if (json_get_str(json, "update", tmp, sizeof(tmp))) str_copy(g_set.update, sizeof(g_set.update), tmp);
        if (json_get_str(json, "dlc", tmp, sizeof(tmp))) str_copy(g_set.dlc, sizeof(g_set.dlc), tmp);
        g_set.online = json_get_bool(json, "online", 0);
        g_set.beta_seen = json_get_bool(json, "beta_notice_seen", 0);
        /* vsync is not a PC launcher.json key; keep our own beside the PC ones */
        g_set.vsync = json_get_bool(json, "vsync", 1);
        /* discord presence (launcher.json discord_presence) unless the ini says the game owns it */
        int presence = json_get_bool(json, "discord_presence", 1);
        if (!ini_has("discord_in_game")) str_copy(g_set.discord, sizeof(g_set.discord), presence ? "launcher" : "off");
        for (int i = 0; i < 9; i++) {
            char key[48];
            snprintf(key, sizeof(key), "\"%s\"", DIAG[i].key);
            if (strstr(json, key)) g_set.diag[i] = json_get_bool(json, DIAG[i].key, DIAG[i].on);
        }
        free(json);
    }
    /* lbppc.ini wins for frame generation, frame rate and upscaling (read_ini_choices) */
    const char *fg = ini_get("frame_gen", NULL);
    if (fg && (!strcmp(fg, "off") || !strcmp(fg, "fsr3"))) str_copy(g_set.frame_gen, sizeof(g_set.frame_gen), fg);
    else if (fg && !strcmp(fg, "dlss")) str_copy(g_set.frame_gen, sizeof(g_set.frame_gen), "off");
    const char *fr = ini_get("frame_rate_limit", NULL);
    if (fr && (!strcmp(fr, "30") || !strcmp(fr, "60") || !strcmp(fr, "120") || !strcmp(fr, "0")))
        str_copy(g_set.frame_rate, sizeof(g_set.frame_rate), fr);
    const char *up = ini_get("upscaling", NULL);
    if (up && (!strcmp(up, "off") || !strcmp(up, "fsr1") || !strcmp(up, "fsr3")))
        str_copy(g_set.upscaling, sizeof(g_set.upscaling), up);
    const char *uq = ini_get("upscaling_quality", NULL);
    if (uq && (!strcmp(uq, "native") || !strcmp(uq, "quality") || !strcmp(uq, "balanced") || !strcmp(uq, "performance")))
        str_copy(g_set.upscaling_quality, sizeof(g_set.upscaling_quality), uq);
    const char *dig = ini_get("discord_in_game", NULL);
    if (dig) str_copy(g_set.discord, sizeof(g_set.discord), !strcmp(dig, "1") ? "game" : g_set.discord);
    /* the Android touch controller (lbppc.ini, written when changed) */
    g_set.touch_enabled = strcmp(ini_get("touch_pad", "1"), "1") == 0;
    {
        const char *tl = ini_get("touch_pad_layout", "text");
        str_copy(g_set.touch_layout, sizeof(g_set.touch_layout),
                 !strcmp(tl, "symbols") ? "symbols" : "text");
        int op = atoi(ini_get("touch_pad_opacity", "80"));
        g_set.touch_opacity = op < 0 ? 0 : op > 100 ? 100 : op;
        int scale = atoi(ini_get("touch_pad_scale", "100"));
        g_set.touch_scale = scale < 50 ? 50 : scale > 150 ? 150 : scale;
        int x = atoi(ini_get("touch_pad_x", "0"));
        g_set.touch_x = x < -260 ? -260 : x > 260 ? 260 : x;
        int y = atoi(ini_get("touch_pad_y", "0"));
        g_set.touch_y = y < -160 ? -160 : y > 160 ? 160 : y;
        str_copy(g_set.touch_buttons, sizeof(g_set.touch_buttons), ini_get("touch_pad_buttons", ""));
    }
}
static void settings_save(void) {
    char eg[640], er[32], en[64], ep[192], es[80], ed[32], esf[64], eu[640], edlc[640], etb[320];
    json_escape(eg, sizeof(eg), g_set.game);
    json_escape(eu, sizeof(eu), g_set.update);
    json_escape(edlc, sizeof(edlc), g_set.dlc);
    json_escape(er, sizeof(er), g_set.resolution);
    json_escape(en, sizeof(en), g_set.online_name);
    json_escape(ep, sizeof(ep), g_set.password);
    json_escape(es, sizeof(es), g_set.server);
    json_escape(ed, sizeof(ed), g_set.discord);
    json_escape(esf, sizeof(esf), g_set.save_file);
    json_escape(etb, sizeof(etb), g_set.touch_buttons);
    char buf[8192];
    snprintf(buf, sizeof(buf),
             "{\n"
             "  \"game\": \"%s\",\n"
             "  \"update\": \"%s\",\n"
             "  \"language\": \"%s\",\n"
             "  \"resolution\": \"%s\",\n"
             "  \"display\": \"fullscreen\",\n"
             "  \"frame_gen\": \"%s\",\n"
             "  \"frame_rate\": \"%s\",\n"
             "  \"latency\": \"off\",\n"
             "  \"vsync\": %s,\n"
             "  \"upscaling\": \"%s\",\n"
             "  \"upscaling_quality\": \"%s\",\n"
             "  \"sharpening\": \"%s\",\n"
             "  \"beta_notice_seen\": %s,\n"
             "  \"online\": %s,\n"
             "  \"online_name\": \"%s\",\n"
             "  \"password\": \"%s\",\n"
             "  \"discord\": \"%s\",\n"
             "  \"discord_presence\": %s,\n"
             "  \"save_file\": \"%s\",\n"
             "  \"dlc\": \"%s\",\n"
             "  \"server\": \"%s\",\n"
             "  \"touch_pad_layout\": \"%s\",\n"
             "  \"touch_pad_opacity\": \"%d\",\n"
             "  \"touch_pad_scale\": \"%d\",\n"
             "  \"touch_pad_x\": \"%d\",\n"
             "  \"touch_pad_y\": \"%d\",\n"
             "  \"touch_pad_buttons\": \"%s\",\n"
             "  \"diagnostics\": {\"frame_stats\": %s, \"profile\": %s, \"positions\": %s, \"no_readback\": %s, \"toggles\": %s, \"friends_log\": %s, \"async_shaders\": %s, \"disable_smoke\": %s, \"disable_gas\": %s}\n"
             "}\n",
             eg, eu, g_set.language, er, g_set.frame_gen, g_set.frame_rate,
             g_set.vsync ? "true" : "false", g_set.upscaling, g_set.upscaling_quality, g_set.sharpening,
             g_set.beta_seen ? "true" : "false", g_set.online ? "true" : "false", en, ep, ed,
             !strcmp(g_set.discord, "launcher") ? "true" : "false", esf, edlc, es,
             g_set.touch_layout, g_set.touch_opacity, g_set.touch_scale, g_set.touch_x, g_set.touch_y, etb,
             g_set.diag[0] ? "true" : "false", g_set.diag[1] ? "true" : "false", g_set.diag[2] ? "true" : "false",
             g_set.diag[3] ? "true" : "false", g_set.diag[4] ? "true" : "false", g_set.diag[5] ? "true" : "false",
             g_set.diag[6] ? "true" : "false", g_set.diag[7] ? "true" : "false",
             g_set.diag[8] ? "true" : "false");
    if (write_whole_file(g_json_path, buf)) chmod(g_json_path, 0600);
    ini_set("frame_gen", g_set.frame_gen);
    if (strcmp(g_set.frame_rate, "60") || ini_has("frame_rate_limit")) ini_set("frame_rate_limit", g_set.frame_rate);
    ini_set("upscaling", g_set.upscaling);
    if (!strcmp(g_set.upscaling, "fsr3")) ini_set("upscaling_quality", g_set.upscaling_quality);
}
static void apply_play_env(void) {
    SDL_setenv_unsafe("LBPPC_RENDER_RES", g_set.resolution, 1);
    SDL_setenv_unsafe("BB_WINDOW_MODE", "fullscreen", 1);
    SDL_setenv_unsafe("BB_FSR1", !strcmp(g_set.upscaling, "fsr1") ? "1" : "0", 1);
    const char *lang = g_set.language;
    if (!strcmp(lang, "auto")) lang = "1";
    SDL_setenv_unsafe("BB_LANGUAGE", lang, 1);
    static const int sharpen_attr[5] = {0, 800, 250, 100, 0};
    static const char *sharpen_vals[5] = {"off", "low", "medium", "high", "max"};
    int si = opt_index(sharpen_vals, 5, g_set.sharpening);
    if (si < 0) si = 2;
    SDL_setenv_unsafe("BB_RCAS", si == 0 ? "0" : "1", 1);
    char num[16];
    snprintf(num, sizeof(num), "%d", sharpen_attr[si]);
    SDL_setenv_unsafe("BB_RCAS_ATTENUATION", num, 1);
    if (g_set.vsync) { SDL_setenv_unsafe("BB_LOW_LATENCY", "off", 1); SDL_setenv_unsafe("BB_VBLANK_HZ", "60", 1); SDL_setenv_unsafe("BB_FPS_LIMIT", "-1", 1); }
    else { SDL_setenv_unsafe("BB_LOW_LATENCY", "off", 1); SDL_setenv_unsafe("BB_VBLANK_HZ", "0", 1); SDL_setenv_unsafe("BB_FPS_LIMIT", "-1", 1); }
    for (int i = 0; i < 9; i++) SDL_setenv_unsafe(DIAG[i].env, g_set.diag[i] ? "1" : "0", 1);
    SDL_setenv_unsafe("LBPPC_VERSION", VERSION_STR, 1);
    if (g_set.online_name[0]) SDL_setenv_unsafe("BB_USER_NAME", g_set.online_name, 1);
    SDL_setenv_unsafe("LBPPC_EXACT_MATH", "1", 0);
    SDL_setenv_unsafe("LBPPC_LOW_BASE", "0x400000", 0);
    SDL_setenv_unsafe("BB_DRAW_PIPE", "0", 0);
    SDL_setenv_unsafe("BB_PREP_WORKERS", "0", 0);
    SDL_setenv_unsafe("LBPPC_LBP_CAMERA", "1", 0);
    SDL_setenv_unsafe("LBPPC_NO_BUFFER_IMAGE_INVALIDATE", "1", 0);
    SDL_setenv_unsafe("TMPDIR", "/data/local/tmp", 0);
    SDL_setenv_unsafe("HOME", g_base, 0);
    {
        char ub[640];
        snprintf(ub, sizeof(ub), "%s/user", g_base);
        SDL_setenv_unsafe("BB_GPU_USER_DIR", ub, 0);
        SDL_setenv_unsafe("LBP3_GPU_USER_DIR", ub, 0);
    }
    SDL_setenv_unsafe("LBPPC_SPU_PRX_BASE", "0x16c0000", 0);
    SDL_setenv_unsafe("LBPPC_ICON", "/data/local/tmp/lbppc/logo-128.rgba", 0);
    SDL_setenv_unsafe("LBPPC_FILE_EDITS", "/data/local/tmp/lbppc/out/file_edits.bin", 0);
}
/* ---- input.ini model (launcher/input_settings.py) ---- */
typedef struct { const char *output; const char *label; const char *hint; const char *def_keys; const char *def_pad; } ActionDef;
static const ActionDef ACTIONS[30] = {
    {"cross", "Cross", "jump", "space", "cross"},
    {"circle", "Circle", "", "lshift", "circle"},
    {"square", "Square", "Popit", "e", "square"},
    {"triangle", "Triangle", "", "v", "triangle"},
    {"l1", "L1", "", "1", "l1"},
    {"r1", "R1", "grab", "3", "r1"},
    {"l2", "L2", "", "r", "l2"},
    {"r2", "R2", "", "f", "r2"},
    {"l3", "L3", "", "z", "l3"},
    {"r3", "R3", "", "q c", "r3"},
    {"options", "Options", "pause", "enter", "options"},
    {"touchpad_left", "Touchpad (left)", "", "tab", "back"},
    {"touchpad_right", "Touchpad (right)", "", "backspace", ""},
    {"pad_up", "D-pad up", "", "i", "pad_up"},
    {"pad_down", "D-pad down", "", "k", "pad_down"},
    {"pad_left", "D-pad left", "", "j", "pad_left"},
    {"pad_right", "D-pad right", "", "l", "pad_right"},
    {"axis_left_y_minus", "Left stick up", "move", "w", ""},
    {"axis_left_y_plus", "Left stick down", "move", "s", ""},
    {"axis_left_x_minus", "Left stick left", "move", "a", ""},
    {"axis_left_x_plus", "Left stick right", "move", "d", ""},
    {"axis_right_y_minus", "Right stick up", "", "up", ""},
    {"axis_right_y_plus", "Right stick down", "", "down", ""},
    {"axis_right_x_minus", "Right stick left", "", "left", ""},
    {"axis_right_x_plus", "Right stick right", "", "right", ""},
    {"tilt_left", "Tilt left", "head", "kp4", ""},
    {"tilt_right", "Tilt right", "head", "kp6", ""},
    {"tilt_forward", "Tilt forward", "head", "kp8", ""},
    {"tilt_back", "Tilt back", "head", "kp2", ""},
    {"leftjoystick_halfmode", "Walk (half left stick)", "", "", ""},
    /* leftjoystick_halfmode is the 28th row in the PC list (Walk); axes above are 8 stick dirs */
};
static const char *KEY_NAMES[] = {
    "a","b","c","d","e","f","g","h","i","j","k","l","m","n","o","p","q","r","s","t","u","v","w","x","y","z",
    "0","1","2","3","4","5","6","7","8","9",
    "f1","f2","f3","f4","f5","f6","f7","f8","f9","f10","f11","f12",
    "escape","backspace","delete","insert","home","end","pgup","pgdown","tab","capslock","enter",
    "lshift","rshift","lctrl","rctrl","lalt","ralt","lmeta","rmeta","lwin","rwin","space",
    "up","down","left","right",
    "kp0","kp1","kp2","kp3","kp4","kp5","kp6","kp7","kp8","kp9",
    "kpperiod","kpcomma","kpslash","kpasterisk","kpminus","kpplus","kpequals","kpenter",
    "grave","minus","equals","lbracket","rbracket","backslash","semicolon","apostrophe","comma","period","slash",
    "printscreen","scrolllock","pausebreak", NULL
};
static const char *PAD_NAMES[] = {
    "cross","circle","square","triangle","l1","r1","l2","r2","l3","r3","options","back",
    "pad_up","pad_down","pad_left","pad_right","lpaddle_high","lpaddle_low","rpaddle_high","rpaddle_low","qam",
    "axis_left_x_minus","axis_left_x_plus","axis_left_y_minus","axis_left_y_plus",
    "axis_right_x_minus","axis_right_x_plus","axis_right_y_minus","axis_right_y_plus",
    "axis_left_x","axis_left_y","axis_right_x","axis_right_y", NULL
};
static const char *pad_label_of(const char *name) {
    static const struct { const char *name, *label; } PAD_LABELS[] = {
        {"cross","Cross"},{"circle","Circle"},{"square","Square"},{"triangle","Triangle"},
        {"l1","L1"},{"r1","R1"},{"l2","L2"},{"r2","R2"},{"l3","L3"},{"r3","R3"},
        {"options","Options"},{"back","Share / Back"},
        {"pad_up","D-pad up"},{"pad_down","D-pad down"},{"pad_left","D-pad left"},{"pad_right","D-pad right"},
        {"lpaddle_high","Left paddle 1"},{"lpaddle_low","Left paddle 2"},{"rpaddle_high","Right paddle 1"},{"rpaddle_low","Right paddle 2"},
        {"qam","Extra button"},
        {"axis_left_x_minus","Left stick left"},{"axis_left_x_plus","Left stick right"},
        {"axis_left_y_minus","Left stick up"},{"axis_left_y_plus","Left stick down"},
        {"axis_right_x_minus","Right stick left"},{"axis_right_x_plus","Right stick right"},
        {"axis_right_y_minus","Right stick up"},{"axis_right_y_plus","Right stick down"},
        {NULL, NULL}
    };
    for (int i = 0; PAD_LABELS[i].name; i++) if (!strcmp(PAD_LABELS[i].name, name)) return PAD_LABELS[i].label;
    return name;
}
static void key_label_of(const char *name, char *out, size_t cap) {
    static const struct { const char *name, *label; } KEY_LABELS[] = {
        {"space","Space"},{"lshift","Left Shift"},{"rshift","Right Shift"},{"lctrl","Left Ctrl"},{"rctrl","Right Ctrl"},
        {"lalt","Left Alt"},{"ralt","Right Alt"},{"lmeta","Left Win"},{"rmeta","Right Win"},{"lwin","Left Win"},{"rwin","Right Win"},
        {"enter","Enter"},{"tab","Tab"},{"backspace","Backspace"},{"escape","Esc"},{"delete","Delete"},{"insert","Insert"},
        {"home","Home"},{"end","End"},{"pgup","Page Up"},{"pgdown","Page Down"},{"capslock","Caps Lock"},
        {"up","Up"},{"down","Down"},{"left","Left"},{"right","Right"},
        {"kpperiod","Num ."},{"kpcomma","Num ,"},{"kpslash","Num /"},{"kpasterisk","Num *"},{"kpminus","Num -"},
        {"kpplus","Num +"},{"kpequals","Num ="},{"kpenter","Num Enter"},
        {"grave","`"},{"minus","-"},{"equals","="},{"lbracket","["},{"rbracket","]"},{"backslash","\\"},
        {"semicolon",";"},{"apostrophe","'"},{"comma",","},{"period","."},{"slash","/"},
        {"printscreen","Print Screen"},{"scrolllock","Scroll Lock"},{"pausebreak","Pause"},
        {"leftbutton","Left mouse"},{"middlebutton","Middle mouse"},{"rightbutton","Right mouse"},
        {"sidebuttonback","Mouse back"},{"sidebuttonforward","Mouse forward"},
        {"mousewheelup","Wheel up"},{"mousewheeldown","Wheel down"},{"mousewheelleft","Wheel left"},{"mousewheelright","Wheel right"},
        {NULL, NULL}
    };
    if (!name || !*name) { str_copy(out, cap, ""); return; }
    for (int i = 0; KEY_LABELS[i].name; i++) if (!strcmp(KEY_LABELS[i].name, name)) { str_copy(out, cap, KEY_LABELS[i].label); return; }
    if (!strncmp(name, "kp", 2) && isdigit((unsigned char)name[2]) && !name[3]) { snprintf(out, cap, "Num %s", name + 2); return; }
    size_t len = strlen(name);
    if (len >= cap) len = cap - 1;
    for (size_t i = 0; i < len; i++) out[i] = (char)toupper((unsigned char)name[i]);
    out[len] = 0;
}
static int name_in_list(const char *const *list, const char *name) {
    for (int i = 0; list[i]; i++) if (!strcmp(list[i], name)) return 1;
    return 0;
}
typedef struct {
    char keys[4][40];
    int nkeys;
    char pad[2][40];
    int npad;
} ActionBind;
static ActionBind g_bind[30];
static char g_input_other[80][192];
static int g_input_other_n = 0;
static double g_mouse_move[3] = {0.5, 1.0, 0.125};
static int g_mouse_invert = 0;
static double g_mouse_vert = 1.0;
static int action_index(const char *output) {
    for (int i = 0; i < 30; i++) if (!strcmp(ACTIONS[i].output, output)) return i;
    return -1;
}
static int is_stick_output(const char *output) { return !strncmp(output, "axis_", 5); }
static void split_words(const char *s, char out[][40], int maxn, int *outn) {
    *outn = 0;
    const char *p = s;
    while (*p && *outn < maxn) {
        while (*p == ' ') p++;
        if (!*p) break;
        int i = 0;
        while (*p && *p != ' ' && i < 39) out[*outn][i++] = *p++;
        out[*outn][i] = 0;
        if (i) (*outn)++;
        while (*p && *p != ' ') p++;
    }
}
static void input_defaults(void) {
    memset(g_bind, 0, sizeof(g_bind));
    g_input_other_n = 0;
    g_mouse_move[0] = 0.5; g_mouse_move[1] = 1.0; g_mouse_move[2] = 0.125;
    g_mouse_invert = 0; g_mouse_vert = 1.0;
    for (int i = 0; i < 30; i++) {
        split_words(ACTIONS[i].def_keys, g_bind[i].keys, 4, &g_bind[i].nkeys);
        split_words(ACTIONS[i].def_pad, g_bind[i].pad, 2, &g_bind[i].npad);
    }
}
static void input_load(void) {
    input_defaults();
    char *text = read_whole_file(g_input_path, NULL);
    if (!text) return;
    memset(g_bind, 0, sizeof(g_bind));
    g_input_other_n = 0;
    char *save = NULL;
    for (char *line = strtok_r(text, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        /* strip comment for parsing, keep the trimmed line for "other" */
        char trimmed[256];
        str_copy(trimmed, sizeof(trimmed), line);
        char *hash = strchr(trimmed, '#');
        if (hash) *hash = 0;
        char *s = trimmed;
        while (*s == ' ' || *s == '\t') s++;
        char *e = s + strlen(s);
        while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r')) *--e = 0;
        if (!*s) continue;
        char *eq = strchr(s, '=');
        if (!eq) { if (g_input_other_n < 80) str_copy(g_input_other[g_input_other_n++], 192, s); continue; }
        *eq = 0;
        char *v = eq + 1;
        while (*v == ' ' || *v == '\t') v++;
        char outname[64], val[128];
        str_copy(outname, sizeof(outname), s);
        e = outname + strlen(outname);
        while (e > outname && (e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
        str_copy(val, sizeof(val), v);
        for (char *p = outname; *p; p++) *p = (char)tolower((unsigned char)*p);
        for (char *p = val; *p; p++) *p = (char)tolower((unsigned char)*p);
        int ai = action_index(outname);
        if (!strcmp(outname, "mouse_to_joystick")) {
            /* mouse stays off here, as on PC without mouse support */
        } else if (!strcmp(outname, "mouse_movement_params")) {
            double a = 0, b = 0, c = 0;
            if (sscanf(val, "%lf,%lf,%lf", &a, &b, &c) == 3) { g_mouse_move[0] = a; g_mouse_move[1] = b; g_mouse_move[2] = c; }
            else if (g_input_other_n < 80) { snprintf(g_input_other[g_input_other_n++], 192, "%s = %s", outname, val); }
        } else if (!strcmp(outname, "mouse_invert_y")) {
            g_mouse_invert = !strcmp(val, "on");
        } else if (!strcmp(outname, "mouse_sensitivity_y")) {
            g_mouse_vert = atof(val);
        } else if (ai >= 0 && !strchr(val, ',') && name_in_list(KEY_NAMES, val)) {
            if (g_bind[ai].nkeys < 4) str_copy(g_bind[ai].keys[g_bind[ai].nkeys++], 40, val);
        } else if (ai >= 0 && !strchr(val, ',') && name_in_list(PAD_NAMES, val) && !is_stick_output(outname)) {
            if (g_bind[ai].npad < 2) str_copy(g_bind[ai].pad[g_bind[ai].npad++], 40, val);
        } else {
            if (g_input_other_n < 80) {
                /* PC keeps the stripped original line */
                char orig[192];
                str_copy(orig, sizeof(orig), line);
                char *o = orig;
                while (*o == ' ' || *o == '\t') o++;
                char *oe = o + strlen(o);
                while (oe > o && (oe[-1] == ' ' || oe[-1] == '\t' || oe[-1] == '\r')) *--oe = 0;
                str_copy(g_input_other[g_input_other_n++], 192, o);
            }
        }
    }
    free(text);
}
static void input_save(void) {
    /* first save keeps a .bak, as InputSettings.save */
    char tmp[700];
    char bak[720];
    snprintf(bak, sizeof(bak), "%s.bak", g_input_path);
    struct stat st;
    if (stat(g_input_path, &st) == 0 && stat(bak, &st) != 0) {
        char *data = read_whole_file(g_input_path, NULL);
        if (data) { write_whole_file(bak, data); free(data); }
    }
    char buf[16384];
    buf[0] = 0;
    strncat(buf, "# LBPPC input (shadPS4 syntax: output = input, one input per line). The launcher's Controls\n"
                 "# page writes this file; F7 captures the mouse in game, F8 reloads this file.\n\n# Keyboard and mouse\n",
            sizeof(buf) - strlen(buf) - 1);
    for (int i = 0; i < 30; i++)
        for (int k = 0; k < g_bind[i].nkeys; k++) {
            char line[96];
            snprintf(line, sizeof(line), "%s = %s\n", ACTIONS[i].output, g_bind[i].keys[k]);
            strncat(buf, line, sizeof(buf) - strlen(buf) - 1);
        }
    char num[256];
    snprintf(num, sizeof(num), "\n# Mouse\n# mouse_to_joystick = right\nmouse_movement_params = %g, %g, %g\n",
             g_mouse_move[0], g_mouse_move[1], g_mouse_move[2]);
    strncat(buf, num, sizeof(buf) - strlen(buf) - 1);
    if (g_mouse_invert) strncat(buf, "mouse_invert_y = on\n", sizeof(buf) - strlen(buf) - 1);
    if (g_mouse_vert != 1.0) {
        snprintf(num, sizeof(num), "mouse_sensitivity_y = %g\n", g_mouse_vert);
        strncat(buf, num, sizeof(buf) - strlen(buf) - 1);
    }
    strncat(buf, "\n# Controller\n", sizeof(buf) - strlen(buf) - 1);
    for (int i = 0; i < 30; i++)
        for (int k = 0; k < g_bind[i].npad; k++) {
            char line[96];
            snprintf(line, sizeof(line), "%s = %s\n", ACTIONS[i].output, g_bind[i].pad[k]);
            strncat(buf, line, sizeof(buf) - strlen(buf) - 1);
        }
    if (g_input_other_n) {
        strncat(buf, "\n# Other settings (kept as they were)\n", sizeof(buf) - strlen(buf) - 1);
        for (int i = 0; i < g_input_other_n; i++) {
            strncat(buf, g_input_other[i], sizeof(buf) - strlen(buf) - 1);
            strncat(buf, "\n", sizeof(buf) - strlen(buf) - 1);
        }
    }
    (void)tmp;
    write_whole_file(g_input_path, buf);
}
static int input_owner(const char *name) {
    for (int i = 0; i < 30; i++)
        for (int k = 0; k < g_bind[i].nkeys; k++)
            if (!strcmp(g_bind[i].keys[k], name)) return i;
    return -1;
}
static int input_bind_key(int ai, int slot, const char *name) {
    int prev = input_owner(name);
    if (prev >= 0 && prev != ai) {
        for (int k = 0; k < g_bind[prev].nkeys; k++)
            if (!strcmp(g_bind[prev].keys[k], name)) {
                memmove(g_bind[prev].keys[k], g_bind[prev].keys[k + 1], sizeof(g_bind[prev].keys[0]) * (3 - k));
                g_bind[prev].nkeys--;
                break;
            }
    }
    if (prev == ai) return -1;
    if (slot < g_bind[ai].nkeys) str_copy(g_bind[ai].keys[slot], 40, name);
    else if (g_bind[ai].nkeys < 4) str_copy(g_bind[ai].keys[g_bind[ai].nkeys++], 40, name);
    return prev;
}
static void input_clear_key(int ai, int slot) {
    if (slot >= g_bind[ai].nkeys) return;
    for (int k = slot; k + 1 < g_bind[ai].nkeys; k++) str_copy(g_bind[ai].keys[k], 40, g_bind[ai].keys[k + 1]);
    g_bind[ai].nkeys--;
}
static int input_key_to_sdl_name(SDL_Keycode key, char *out, size_t cap) {
    /* SDL key to input.ini name (input_settings.TK_KEYS + keypad), or 0 */
    if (key >= SDLK_A && key <= SDLK_Z) { out[0] = (char)tolower((int)key); out[1] = 0; return 1; }
    if (key >= SDLK_1 && key <= SDLK_9) { out[0] = (char)key; out[1] = 0; return 1; }
    if (key == SDLK_0) { str_copy(out, cap, "0"); return 1; }
    if (key >= SDLK_F1 && key <= SDLK_F12) { snprintf(out, cap, "f%d", (int)(key - SDLK_F1 + 1)); return 1; }
    if (key >= SDLK_KP_0 && key <= SDLK_KP_9) { snprintf(out, cap, "kp%d", (int)(key - SDLK_KP_0)); return 1; }
    const char *name = NULL;
    switch (key) {
        case SDLK_SPACE: name = "space"; break;
        case SDLK_RETURN: name = "enter"; break;
        case SDLK_KP_ENTER: name = "kpenter"; break;
        case SDLK_BACKSPACE: name = "backspace"; break;
        case SDLK_DELETE: name = "delete"; break;
        case SDLK_INSERT: name = "insert"; break;
        case SDLK_HOME: name = "home"; break;
        case SDLK_END: name = "end"; break;
        case SDLK_PAGEUP: name = "pgup"; break;
        case SDLK_PAGEDOWN: name = "pgdown"; break;
        case SDLK_TAB: name = "tab"; break;
        case SDLK_CAPSLOCK: name = "capslock"; break;
        case SDLK_LSHIFT: name = "lshift"; break;
        case SDLK_RSHIFT: name = "rshift"; break;
        case SDLK_LCTRL: name = "lctrl"; break;
        case SDLK_RCTRL: name = "rctrl"; break;
        case SDLK_LALT: name = "lalt"; break;
        case SDLK_RALT: name = "ralt"; break;
        case SDLK_LGUI: name = "lwin"; break;
        case SDLK_RGUI: name = "rwin"; break;
        case SDLK_UP: name = "up"; break;
        case SDLK_DOWN: name = "down"; break;
        case SDLK_LEFT: name = "left"; break;
        case SDLK_RIGHT: name = "right"; break;
        case SDLK_KP_PERIOD: name = "kpperiod"; break;
        case SDLK_KP_COMMA: name = "kpcomma"; break;
        case SDLK_KP_DIVIDE: name = "kpslash"; break;
        case SDLK_KP_MULTIPLY: name = "kpasterisk"; break;
        case SDLK_KP_MINUS: name = "kpminus"; break;
        case SDLK_KP_PLUS: name = "kpplus"; break;
        case SDLK_GRAVE: name = "grave"; break;
        case SDLK_MINUS: name = "minus"; break;
        case SDLK_EQUALS: name = "equals"; break;
        case SDLK_LEFTBRACKET: name = "lbracket"; break;
        case SDLK_RIGHTBRACKET: name = "rbracket"; break;
        case SDLK_BACKSLASH: name = "backslash"; break;
        case SDLK_SEMICOLON: name = "semicolon"; break;
        case SDLK_APOSTROPHE: name = "apostrophe"; break;
        case SDLK_COMMA: name = "comma"; break;
        case SDLK_PERIOD: name = "period"; break;
        case SDLK_SLASH: name = "slash"; break;
        case SDLK_PRINTSCREEN: name = "printscreen"; break;
        case SDLK_SCROLLLOCK: name = "scrolllock"; break;
        case SDLK_PAUSE: name = "pausebreak"; break;
        default: break;
    }
    if (!name) return 0;
    str_copy(out, cap, name);
    return 1;
}
static const char *reserved_reason(const char *name) {
    if (!strcmp(name, "insert")) return "opens the in-game menu";
    if (!strcmp(name, "f9")) return "records input";
    if (!strcmp(name, "f7")) return "captures the mouse";
    if (!strcmp(name, "f8")) return "reloads the controls";
    return NULL;
}

static int file_exists2(const char *path);
/* ---- game/update folder checks (scripts/game_setup.py) ---- */
static int sfo_get_key(const char *sfo_path, const char *want_key, char *out, size_t cap) {
    out[0] = 0;
    size_t n = 0;
    char *data = read_whole_file(sfo_path, &n);
    if (!data || n < 20 || memcmp(data, "\0PSF", 4)) { free(data); return 0; }
    unsigned key_table = (unsigned)data[8] | data[9] << 8 | data[10] << 16 | (unsigned)data[11] << 24;
    unsigned data_table = (unsigned)data[12] | data[13] << 8 | data[14] << 16 | (unsigned)data[15] << 24;
    unsigned count = (unsigned)data[16] | data[17] << 8 | data[18] << 16 | (unsigned)data[19] << 24;
    int found = 0;
    for (unsigned i = 0; i < count; i++) {
        unsigned off = 20 + i * 16;
        if (off + 16 > n) break;
        unsigned koff = data[off] | data[off + 1] << 8;
        unsigned fmt = (unsigned)data[off + 4] | data[off + 5] << 8 | data[off + 6] << 16 | (unsigned)data[off + 7] << 24;
        unsigned len = (unsigned)data[off + 8] | data[off + 9] << 8 | data[off + 10] << 16 | (unsigned)data[off + 11] << 24;
        unsigned doff = (unsigned)data[off + 12] | data[off + 13] << 8 | data[off + 14] << 16 | (unsigned)data[off + 15] << 24;
        if (key_table + koff >= n) continue;
        const char *key = data + key_table + koff;
        if (strcmp(key, want_key)) continue;
        if (fmt == 0x0404 && len == 4 && data_table + doff + 4 <= n) {
            unsigned v = (unsigned)data[data_table + doff] | data[data_table + doff + 1] << 8 |
                         data[data_table + doff + 2] << 16 | (unsigned)data[data_table + doff + 3] << 24;
            snprintf(out, cap, "%u", v);
        } else if (data_table + doff + len <= n) {
            size_t m = len < cap - 1 ? len : cap - 1;
            memcpy(out, data + data_table + doff, m);
            out[m] = 0;
            while (m > 0 && out[m - 1] == 0) out[--m] = 0;
        }
        found = 1;
        break;
    }
    free(data);
    return found;
}
static int is_root_dir(const char *dir) {
    char p[768];
    snprintf(p, sizeof(p), "%s/eboot.bin", dir);
    if (file_exists2(p)) return 1;
    snprintf(p, sizeof(p), "%s/sce_sys/param.sfo", dir);
    return file_exists2(p);
}
static int str_ieq(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == *b;
}
static int cmp_str(const void *a, const void *b) { return strcmp((const char *)a, (const char *)b); }
/* the folder holding eboot.bin (or sce_sys/param.sfo): itself, or exactly one such folder
   one/two levels down; *count_out says how many were found (PC find_root/candidates) */
static int find_root_ex(const char *chosen, char *out, size_t cap, int *count_out) {
    *count_out = 0;
    if (!chosen || !*chosen) return 0;
    struct stat st;
    if (stat(chosen, &st) != 0 || !S_ISDIR(st.st_mode)) return 0;
    if (is_root_dir(chosen)) {
        str_copy(out, cap, chosen);
        *count_out = 1;
        return 1;
    }
    char found[4][640];
    int nfound = 0;
    char names[64][128];
    int nn = 0;
    DIR *d = opendir(chosen);
    if (d) {
        struct dirent *de;
        while ((de = readdir(d)) != NULL && nn < 64) {
            if (de->d_name[0] == '.') continue;
            str_copy(names[nn++], 128, de->d_name);
        }
        closedir(d);
    }
    qsort(names, nn, 128, cmp_str);
    for (int i = 0; i < nn; i++) {
        if (str_ieq(names[i], "sc0")) continue;
        char child[640];
        snprintf(child, sizeof(child), "%s/%s", chosen, names[i]);
        struct stat cst;
        if (stat(child, &cst) != 0 || !S_ISDIR(cst.st_mode)) continue;
        if (is_root_dir(child)) {
            if (nfound < 4) str_copy(found[nfound], 640, child);
            nfound++;
            continue;
        }
        DIR *d2 = opendir(child);
        if (!d2) continue;
        char gnames[32][128];
        int gn = 0;
        struct dirent *ge;
        while ((ge = readdir(d2)) != NULL && gn < 32) {
            if (ge->d_name[0] == '.') continue;
            str_copy(gnames[gn++], 128, ge->d_name);
        }
        closedir(d2);
        qsort(gnames, gn, 128, cmp_str);
        for (int j = 0; j < gn; j++) {
            if (str_ieq(gnames[j], "sc0")) continue;
            char grand[704];
            snprintf(grand, sizeof(grand), "%s/%s", child, gnames[j]);
            struct stat gst;
            if (stat(grand, &gst) != 0 || !S_ISDIR(gst.st_mode)) continue;
            if (is_root_dir(grand)) {
                if (nfound < 4) str_copy(found[nfound], 640, grand);
                nfound++;
            }
        }
    }
    *count_out = nfound;
    if (nfound == 1) {
        str_copy(out, cap, found[0]);
        return 1;
    }
    return 0;
}
typedef enum { FS_EMPTY, FS_OK, FS_PROBLEM } FolderState;
static FolderState folder_status(const char *chosen, int what, char *out, size_t cap, Color *col_out) {
    /* what: 0 game, 1 update, 2 dlc */
    if (!chosen || !*chosen) {
        str_copy(out, cap, what == 0 ? "Not chosen yet."
                                     : what == 1 ? "Not needed if your game is already version 1.28."
                                                 : "Optional. Choose an extracted DLC, or a folder holding several.");
        *col_out = C_MUTED;
        return FS_EMPTY;
    }
    struct stat st;
    if (stat(chosen, &st) != 0 || !S_ISDIR(st.st_mode)) {
        str_copy(out, cap, "That folder doesn't exist.");
        *col_out = C_ERROR;
        return FS_PROBLEM;
    }
    if (what == 2) {
        str_copy(out, cap, "Folder found.");
        *col_out = C_GOOD;
        return FS_OK;
    }
    char root[640];
    int count = 0;
    if (!find_root_ex(chosen, root, sizeof(root), &count)) {
        if (count > 1)
            snprintf(out, cap, "This folder holds %d game folders. Choose the %s itself.", count,
                     what == 0 ? "game folder" : "update folder");
        else
            str_copy(out, cap, "No eboot.bin in this folder. Choose the folder it was extracted to (with eboot.bin inside).");
        *col_out = C_ERROR;
        return FS_PROBLEM;
    }
    /* title id + version from param.sfo (sce_sys, then Sc0 in/beside the root) */
    char sfo[768];
    const char *tries[6];
    char buf1[768], buf2[768], buf3[768], buf4[768];
    snprintf(buf1, sizeof(buf1), "%s/sce_sys/param.sfo", root);
    snprintf(buf2, sizeof(buf2), "%s/Sc0/param.sfo", root);
    snprintf(buf3, sizeof(buf3), "%s/sc0/param.sfo", root);
    {
        char parent[640];
        str_copy(parent, sizeof(parent), root);
        char *slash = strrchr(parent, '/');
        if (slash) *slash = 0;
        snprintf(buf4, sizeof(buf4), "%s/Sc0/param.sfo", parent);
    }
    tries[0] = buf1; tries[1] = buf2; tries[2] = buf3; tries[3] = buf4; tries[4] = NULL;
    char title_id[32] = "", app_ver[32] = "";
    sfo[0] = 0;
    for (int i = 0; tries[i]; i++) {
        if (file_exists2(tries[i])) { str_copy(sfo, sizeof(sfo), tries[i]); break; }
    }
    if (sfo[0]) {
        sfo_get_key(sfo, "TITLE_ID", title_id, sizeof(title_id));
        sfo_get_key(sfo, "APP_VER", app_ver, sizeof(app_ver));
    }
    char eb[768];
    snprintf(eb, sizeof(eb), "%s/eboot.bin", root);
    int has_eb = file_exists2(eb);
    char farc[768];
    snprintf(farc, sizeof(farc), "%s/base_001.farc", root);
    int full = file_exists2(farc);
    if (!title_id[0]) {
        str_copy(out, cap, "No param.sfo found (sce_sys or Sc0). The extraction looks incomplete.");
        *col_out = C_ERROR;
        return FS_PROBLEM;
    }
    if (strcmp(title_id, "CUSA00473") && strcmp(title_id, "CUSA00063")) {
        snprintf(out, cap, "This isn't LittleBigPlanet 3 (%s). LBPPC needs CUSA00473 / CUSA00063.", title_id);
        *col_out = C_ERROR;
        return FS_PROBLEM;
    }
    if (what == 0 && !has_eb) {
        str_copy(out, cap, "No eboot.bin in this folder. Choose the folder it was extracted to (with eboot.bin inside).");
        *col_out = C_ERROR;
        return FS_PROBLEM;
    }
    if (what == 0 && !full) {
        str_copy(out, cap, "That's the update, not the game (it has no base_001.farc). Choose the base game folder first, then the update.");
        *col_out = C_ERROR;
        return FS_PROBLEM;
    }
    const char *v = app_ver;
    while (*v == '0') v++;
    if (!*v) v = "1.28";
    snprintf(out, cap, "%s, version %s", full ? "LittleBigPlanet 3 game" : "LittleBigPlanet 3 update", v);
    *col_out = C_GOOD;
    return FS_OK;
}
/* ---- trophy key (keys.json TrophyKeySet.ReleaseTrophyKey) ---- */
static void trophy_key_load(char *out, size_t cap) {
    out[0] = 0;
    char *json = read_whole_file(g_keys_path, NULL);
    if (!json) return;
    const char *p = strstr(json, "ReleaseTrophyKey");
    if (p) {
        p = strchr(p, ':');
        if (p) {
            p = strchr(p, '"');
            if (p) {
                p++;
                size_t i = 0;
                while (*p && *p != '"' && i + 1 < cap) out[i++] = *p++;
                out[i] = 0;
            }
        }
    }
    free(json);
}
static int trophy_key_normalize(const char *in, char *out, size_t cap, char *err, size_t errcap) {
    char clean[256];
    int n = 0;
    for (const char *p = in; *p; p++) {
        if (!strncmp(p, "0x", 2) || !strncmp(p, "0X", 2)) { p++; continue; }
        unsigned char c = (unsigned char)*p;
        if (c == ' ' || c == ',' || c == ':' || c == '\t') continue;
        if (n < 250) clean[n++] = (char)c;
    }
    clean[n] = 0;
    if (n == 0) { out[0] = 0; return 1; }
    for (int i = 0; i < n; i++)
        if (!isxdigit((unsigned char)clean[i])) { str_copy(err, errcap, "Only 0-9 and A-F (spaces and 0x are fine)."); return 0; }
    if (n != 32) {
        snprintf(err, errcap, "A trophy key is 32 hex digits; this has %d.", n);
        return 0;
    }
    for (int i = 0; i < n; i++) clean[i] = (char)toupper((unsigned char)clean[i]);
    str_copy(out, cap, clean);
    return 1;
}
static void trophy_key_save(const char *hex32) {
    char buf[512];
    snprintf(buf, sizeof(buf), "{\n    \"TrophyKeySet\": {\n        \"ReleaseTrophyKey\": \"%s\"\n    }\n}\n", hex32);
    write_whole_file(g_keys_path, buf);
    chmod(g_keys_path, 0600);
}

/* ---- launcher log ring + report zip ---- */
static char g_loglines[400][176];
static int g_logn = 0;
static int g_previous_game_crash = 0;
static void log_line(const char *fmt, ...) {
    if (g_logn >= 400) {
        memmove(g_loglines[0], g_loglines[1], sizeof(g_loglines[0]) * 399);
        g_logn = 399;
    }
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_loglines[g_logn], sizeof(g_loglines[0]), fmt, ap);
    va_end(ap);
    LOGI("%s", g_loglines[g_logn]);
    g_logn++;
}
static int write_game_crash_state(const char *state) {
    int fd = open(g_game_crash_marker_path, O_WRONLY | O_CREAT | O_TRUNC | O_SYNC, 0600);
    if (fd < 0) return 0;
    size_t len = strlen(state);
    ssize_t written = write(fd, state, len);
    int sync_result = fsync(fd);
    int close_result = close(fd);
    return written == (ssize_t)len && sync_result == 0 && close_result == 0;
}
static int game_crash_marker(int active) {
    if (active) return write_game_crash_state("running\n");
    if (unlink(g_game_crash_marker_path) == 0 || errno == ENOENT) return 1;
    return 0;
}
static int game_log_has_crash(void) {
    char path[704], tail[32 * 1024 + 1];
    snprintf(path, sizeof(path), "%s/user/game.log", g_base);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return 0;
    }
    long end = ftell(f);
    if (end < 0) {
        fclose(f);
        return 0;
    }
    long start = end > (long)sizeof(tail) - 1 ? end - (long)sizeof(tail) + 1 : 0;
    if (fseek(f, start, SEEK_SET) != 0) {
        fclose(f);
        return 0;
    }
    size_t size = fread(tail, 1, sizeof(tail) - 1, f);
    fclose(f);
    tail[size] = 0;
    return strstr(tail, "STOP: GPU library assertion failed") ||
           strstr(tail, "Guest fault (signal") || strstr(tail, "Fatal signal") ||
           strstr(tail, "Failed to create swapchain:");
}
static void load_previous_game_crash(void) {
    FILE *marker = fopen(g_game_crash_marker_path, "r");
    int crashed = 0;
    if (marker) {
        char state[24] = {0};
        if (fgets(state, sizeof(state), marker) && !strncmp(state, "running", 7)) crashed = 1;
        fclose(marker);
    } else {
        crashed = game_log_has_crash();
    }
    if (!crashed) return;
    g_previous_game_crash = 1;
    if (!write_game_crash_state("seen\n")) {
        log_line("Launcher: could not mark the previous crash log as seen: %s", strerror(errno));
    }
    log_line("Previous game did not close normally. Showing the saved game log.");

    char path[704];
    snprintf(path, sizeof(path), "%s/user/game.log", g_base);
    FILE *f = fopen(path, "rb");
    if (!f) {
        log_line("Launcher: saved game log is unavailable: %s", strerror(errno));
        return;
    }
    if (fseek(f, 0, SEEK_END) == 0) {
        long end = ftell(f);
        if (end > 128 * 1024) fseek(f, end - 128 * 1024, SEEK_SET);
        else rewind(f);
        if (end > 128 * 1024) {
            int ch;
            while ((ch = fgetc(f)) != EOF && ch != '\n') {}
        }
        char line[1024];
        while (fgets(line, sizeof(line), f)) {
            line[strcspn(line, "\r\n")] = 0;
            if (line[0]) log_line("%s", line);
        }
    } else {
        log_line("Launcher: could not seek to the end of the saved game log.");
    }
    fclose(f);
}
static unsigned long crc32_table[256];
static int crc32_ready = 0;
static unsigned long crc32_of(const unsigned char *data, size_t len) {
    if (!crc32_ready) {
        for (unsigned long i = 0; i < 256; i++) {
            unsigned long c = i;
            for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320ul ^ (c >> 1) : c >> 1;
            crc32_table[i] = c;
        }
        crc32_ready = 1;
    }
    unsigned long crc = 0xFFFFFFFFul;
    for (size_t i = 0; i < len; i++) crc = crc32_table[(crc ^ data[i]) & 255] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFul;
}
static void put16(unsigned char *p, unsigned v) { p[0] = v & 255; p[1] = (v >> 8) & 255; }
static void put32(unsigned char *p, unsigned long v) { p[0] = v & 255; p[1] = (v >> 8) & 255; p[2] = (v >> 16) & 255; p[3] = (v >> 24) & 255; }
static void make_report(void) {
    char dir[640];
    snprintf(dir, sizeof(dir), "%s/out/reports", g_base);
    mkdir_p(dir);
    time_t now = time(NULL);
    struct tm tmv;
    localtime_r(&now, &tmv);
    char name[64];
    strftime(name, sizeof(name), "LBPPC-report-%Y%m%d-%H%M%S.zip", &tmv);
    char path[768];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    /* log text */
    char *logtext = malloc(400 * 180 + 1);
    size_t loglen = 0;
    if (logtext) {
        logtext[0] = 0;
        for (int i = 0; i < g_logn; i++) {
            size_t l = strlen(g_loglines[i]);
            if (loglen + l + 2 < 400 * 180) { memcpy(logtext + loglen, g_loglines[i], l); loglen += l; logtext[loglen++] = '\n'; logtext[loglen] = 0; }
        }
    }
    struct { const char *arc; const char *data; size_t len; const char *path; } entries[8];
    int ne = 0;
    char *json = read_whole_file(g_json_path, NULL);
    if (json) { entries[ne].arc = "launcher.json"; entries[ne].data = json; entries[ne].len = strlen(json); entries[ne].path = NULL; ne++; }
    char *ini = read_whole_file(g_ini_path, NULL);
    if (ini) { entries[ne].arc = "lbppc.ini"; entries[ne].data = ini; entries[ne].len = strlen(ini); entries[ne].path = NULL; ne++; }
    char *inp = read_whole_file(g_input_path, NULL);
    if (inp) { entries[ne].arc = "input.ini"; entries[ne].data = inp; entries[ne].len = strlen(inp); entries[ne].path = NULL; ne++; }
    if (logtext) { entries[ne].arc = "log.txt"; entries[ne].data = logtext; entries[ne].len = loglen; entries[ne].path = NULL; ne++; }
    FILE *f = fopen(path, "wb");
    if (!f) { free(json); free(ini); free(inp); free(logtext); log_line("Launcher: the report could not be made"); return; }
    unsigned dos_time = (tmv.tm_hour << 11) | (tmv.tm_min << 5) | (tmv.tm_sec / 2);
    unsigned dos_date = ((tmv.tm_year - 100) << 9) | ((tmv.tm_mon + 1) << 5) | tmv.tm_mday;
    unsigned long central_at[8];
    unsigned long offset = 0;
    for (int i = 0; i < ne; i++) {
        central_at[i] = offset;
        unsigned long crc = crc32_of((const unsigned char *)entries[i].data, entries[i].len);
        unsigned char hdr[30];
        memset(hdr, 0, sizeof(hdr));
        put32(hdr, 0x04034b50ul);
        put16(hdr + 4, 20);
        put16(hdr + 6, 0x0800); /* UTF-8 filenames */
        put16(hdr + 8, 0);
        put16(hdr + 10, dos_time); put16(hdr + 12, dos_date);
        put32(hdr + 14, crc);
        put32(hdr + 18, (unsigned long)entries[i].len);
        put32(hdr + 22, (unsigned long)entries[i].len);
        put16(hdr + 26, (unsigned)strlen(entries[i].arc));
        fwrite(hdr, 1, 30, f);
        fwrite(entries[i].arc, 1, strlen(entries[i].arc), f);
        fwrite(entries[i].data, 1, entries[i].len, f);
        offset += 30 + strlen(entries[i].arc) + entries[i].len;
    }
    unsigned long cd_start = offset;
    for (int i = 0; i < ne; i++) {
        unsigned long crc = crc32_of((const unsigned char *)entries[i].data, entries[i].len);
        unsigned char hdr[46];
        memset(hdr, 0, sizeof(hdr));
        put32(hdr, 0x02014b50ul);
        put16(hdr + 4, 20);
        put16(hdr + 6, 20);
        put16(hdr + 8, 0x0800);
        put16(hdr + 12, dos_time); put16(hdr + 14, dos_date);
        put32(hdr + 16, crc);
        put32(hdr + 20, (unsigned long)entries[i].len);
        put32(hdr + 24, (unsigned long)entries[i].len);
        put16(hdr + 28, (unsigned)strlen(entries[i].arc));
        put32(hdr + 42, central_at[i]);
        fwrite(hdr, 1, 46, f);
        fwrite(entries[i].arc, 1, strlen(entries[i].arc), f);
        offset += 46 + strlen(entries[i].arc);
    }
    unsigned char end[22];
    memset(end, 0, sizeof(end));
    put32(end, 0x06054b50ul);
    put16(end + 8, ne); put16(end + 10, ne);
    put32(end + 12, offset - cd_start);
    put32(end + 16, cd_start);
    fwrite(end, 1, 22, f);
    fclose(f);
    free(json); free(ini); free(inp); free(logtext);
    log_line("Report saved: %s", name);
}
static void write_log_file(void) {
    char path[640];
    snprintf(path, sizeof(path), "%s/out/last_run.log", g_base);
    {
        char dir[640];
        str_copy(dir, sizeof(dir), path);
        char *slash = strrchr(dir, '/');
        if (slash) { *slash = 0; mkdir_p(dir); }
    }
    FILE *f = fopen(path, "w");
    if (!f) return;
    for (int i = 0; i < g_logn; i++) fprintf(f, "%s\n", g_loglines[i]);
    fclose(f);
}
/* ---- widgets ---- */
typedef struct { float x, y, w, h; } Rect;
static int rect_hit(Rect r, float x, float y) { return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h; }
enum { PAGE_GAME = 0, PAGE_CONTROLS = 1, PAGE_EXTRAS = 2, PAGE_DEBUG = 3, PAGE_ALL = -1, PAGE_CUSTOM = 99 };
enum { CB_RES, CB_DISPLAY, CB_FRAMERATE, CB_FRAMEGEN, CB_VSYNC, CB_UPSCALING, CB_UPSCALE_DETAIL,
       CB_LANGUAGE, CB_SAVEFILE, CB_DISCORD, CB_MENULOOK, CB_TOUCH_LAYOUT, CB_COUNT };
enum { FLD_GAME, FLD_NAME, FLD_PASS, FLD_FRIEND, FLD_TROPHY, FLD_WIZ_GAME, FLD_WIZ_UPDATE, FLD_WIZ_DLC, FLD_COUNT };
enum { TA_PAGE, TA_PLAY, TA_STOP, TA_BROWSE, TA_SETUP, TA_CREATE_ACCT, TA_SIGNIN, TA_JOIN_DISCORD,
       TA_GOTIT, TA_SAVE_TROPHY, TA_ADD_FRIEND, TA_SHOWPASS, TA_MOREITEMS, TA_CLEAR_CACHE,
       TA_RESET_INPUTS, TA_BAR_DISCORD, TA_BAR_REPORT, TA_BAR_SHOWLOG, TA_BAR_SHORTCUT,
       TA_OPEN_LOGFILE, TA_RENAME_SAVE, TA_WIZ_GO, TA_WIZ_CANCEL, TA_WIZ_BROWSE,
       TA_BR_SELECT, TA_BR_CANCEL, TA_ANDROID_OPTIMIZE };
enum { LINK_SHOWPASS, LINK_MORE, LINK_CLEAR_CACHE, LINK_RESET, LINK_BAR_DISCORD, LINK_BAR_REPORT,
       LINK_BAR_SHOWLOG, LINK_BAR_SHORTCUT, LINK_OPEN_LOGFILE, LINK_TROPHY_SHOW,
       LINK_ANDROID_OPTIMIZE, LINK_COUNT };
typedef struct { char text[288]; Color col; } Status;
static Status g_st_extras, g_st_pads, g_st_debug, g_st_buttons, g_st_friends, g_st_account, g_st_trophy;
static char g_state_text[200];
static Color g_state_col;
static int g_page = PAGE_GAME;
static int g_play_requested = 0;
static int g_vk_ready = 1; /* bbgpu_vulkan_ready() result, asked once at startup */
static char *g_game_argv[12];
static int g_game_argc = 0;
static int g_game_ready = 0, g_game_warn = 0;
static SDL_Texture *g_tag_tex = NULL;
static float g_tag_w = 0, g_tag_h = 0;
static char g_tag_text[288];
static Color g_tag_col;
static void set_status(Status *s, const char *text, Color col) {
    str_copy(s->text, sizeof(s->text), text);
    s->col = col;
}
static void set_state(const char *text, Color col) {
    str_copy(g_state_text, sizeof(g_state_text), text);
    g_state_col = col;
    if ((col.r == C_WARN.r && col.g == C_WARN.g && col.b == C_WARN.b) ||
        (col.r == C_ERROR.r && col.g == C_ERROR.g && col.b == C_ERROR.b))
        g_scroll = g_maxscroll;
}
/* runtime_signin.c opens lbppc.com through this (the browser the player signs in at) */
static void menu_open_url(const char *url, void *user) {
    (void)user;
    SDL_OpenURL(url);
}
static int file_exists2(const char *path) { struct stat st; return stat(path, &st) == 0; }
static int file_readable2(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode) && access(path, R_OK) == 0;
}
static void refresh_game_status(int rebuild_banner) {
    char eb[700], pic[700];
    snprintf(eb, sizeof(eb), "%s/eboot.bin", g_set.game);
    snprintf(pic, sizeof(pic), "%s/sce_sys/pic1.png", g_set.game);
    struct stat st;
    int folder = stat(g_set.game, &st) == 0;
    int have = file_exists2(eb) || file_exists2(pic);
    const char *text;
    Color col;
    if (!folder) {
        text = "Choose your game's folder, or click Set up... to be walked through it.";
        col = RGB(190, 60, 50);
        g_game_ready = 0; g_game_warn = 0;
    } else if (have) {
        text = "Ready: LittleBigPlanet 3 (1.28)";
        col = RGB(70, 140, 40);
        g_game_ready = 1; g_game_warn = 0;
    } else {
        text = "Game files not found in this folder";
        col = RGB(190, 110, 20);
        g_game_ready = 0; g_game_warn = 1;
    }
    if (strcmp(text, g_tag_text) || rebuild_banner) {
        if (g_tag_tex) SDL_DestroyTexture(g_tag_tex);
        float tw = 0, th = 0;
        g_tag_tex = make_tag_texture(text, col, &tw, &th);
        g_tag_w = tw; g_tag_h = th;
        str_copy(g_tag_text, sizeof(g_tag_text), text);
        g_tag_col = col;
    }
    if (rebuild_banner) {
        if (g_tex_banner) SDL_DestroyTexture(g_tex_banner);
        g_tex_banner = make_banner_texture(g_set.game);
        static char titlebuf[128];
        read_sfo_title(g_set.game, titlebuf, sizeof(titlebuf));
        g_game_title = titlebuf;
    }
    /* keep the Play tab in step (may not exist yet on the first call) */
}
/* tabs */
typedef struct {
    char label[56];
    TabTex tex[3];
    float cx, cy, w, h, tilt;
    int pagevis, action, arg, enabled, is_page_tab;
    float scale_cur;
} Tab;
#define MAX_TABS 44
static Tab g_tabs[MAX_TABS];
static int g_tabs_n = 0;
static int tab_add(const char *label, int size, float padx, float pady, int weight, float tilt,
                   int fillkind, int pagevis, int action, int arg, int enabled, int is_page_tab) {
    if (g_tabs_n >= MAX_TABS) return -1;
    Tab *t = &g_tabs[g_tabs_n];
    memset(t, 0, sizeof(*t));
    str_copy(t->label, sizeof(t->label), label);
    Color rest = fillkind == 1 ? C_GREEN : fillkind == 2 ? C_GREY : fillkind == 3 ? C_BLURPLE : C_BLUE;
    t->tex[0] = make_tab_texture(label, size, padx, pady, weight, rest);
    t->tex[1] = make_tab_texture(label, size, padx, pady, weight, C_GREEN);
    t->tex[2] = make_tab_texture(label, size, padx, pady, weight, C_GREY);
    t->w = t->tex[0].shape_w;
    t->h = t->tex[0].shape_h;
    t->tilt = tilt;
    t->pagevis = pagevis;
    t->action = action;
    t->arg = arg;
    t->enabled = enabled;
    t->is_page_tab = is_page_tab;
    t->scale_cur = 1.0f;
    return g_tabs_n++;
}
static void tab_move_right(int i, float right_edge, float cy) {
    if (i < 0) return;
    g_tabs[i].cx = right_edge - g_tabs[i].w / 2;
    g_tabs[i].cy = cy;
}
static void tab_move_left(int i, float left_edge, float cy) {
    if (i < 0) return;
    g_tabs[i].cx = left_edge + g_tabs[i].w / 2;
    g_tabs[i].cy = cy;
}
static float tab_right(int i) { return g_tabs[i].cx + g_tabs[i].w / 2; }
static Rect tab_hit_rect(int i) {
    Tab *t = &g_tabs[i];
    float w = t->w * t->scale_cur, h = t->h * t->scale_cur;
    /* a touch target is a little larger than the painted tab, as on the PC canvas images,
       and never smaller than a comfortable finger target */
    float hw = w / 2 + 16, hh = h / 2 + 12;
    if (hw < 24) hw = 24;
    if (hh < 22) hh = 22;
    return (Rect){t->cx - hw, t->cy - hh, hw * 2, hh * 2};
}
static int tab_paint_contains(const Tab *t, float x, float y) {
    float angle = t->tilt * (float)(3.141592653589793 / 180.0);
    float dx = x - t->cx, dy = y - t->cy;
    float local_x = dx * cosf(angle) + dy * sinf(angle);
    float local_y = -dx * sinf(angle) + dy * cosf(angle);
    return fabsf(local_x) <= t->w * t->scale_cur / 2 &&
           fabsf(local_y) <= t->h * t->scale_cur / 2;
}
static int g_tab_browse = -1, g_tab_setup = -1, g_tab_create = -1, g_tab_signin = -1;
static int g_tab_play = -1, g_tab_stop = -1, g_tab_rename = -1;
static int g_tab_addfriend = -1, g_tab_joindiscord = -1, g_tab_savetrophy = -1;
static int g_tab_gotit = -1, g_tab_betajoin = -1;
static int g_tab_wiz_browse[3] = {-1, -1, -1};
static int g_tab_wiz_go_setup = -1, g_tab_wiz_go_use = -1, g_tab_wiz_cancel = -1;
/* combos */
typedef struct {
    int id, page;
    Rect rect;
    float cellx, celly;
    const char *title;
    const Opt *opts;
    int nopts, cur;
    char hint[220];
    int hint_warn;
    int detail_kind; /* upscale detail: 0 none, 1 quality, 2 sharpening */
} Combo;
static Combo g_combos[CB_COUNT];
static int g_combos_ready = 0;
static Combo *combo_by_id(int id) { return &g_combos[id]; }
static int opts_find(const Opt *opts, int n, const char *value) {
    for (int i = 0; i < n; i++) if (!strcmp(opts[i].value, value)) return i;
    return 0;
}
static const Opt RES_OPTS[] = {
    {"1280 x 720 (lighter on the GPU)", "1280x720"}, {"1920 x 1080 (original)", "1920x1080"},
    {"2560 x 1440", "2560x1440"}, {"3840 x 2160 (4K)", "3840x2160"},
    {"2560 x 1080 (21:9)", "2560x1080"}, {"3440 x 1440 (21:9)", "3440x1440"},
    {"3840 x 1600 (21:9)", "3840x1600"}, {"3840 x 1080 (32:9)", "3840x1080"},
    {"4480 x 1260 (32:9)", "4480x1260"},
};
static const Opt DISPLAY_OPTS[] = {{"Fullscreen", "fullscreen"}};
static const Opt FRAMERATE_OPTS[] = {
    {"30 (original)", "30"}, {"60", "60"}, {"120", "120"}, {"Match display", "0"},
};
static const Opt FRAMEGEN_OPTS[] = {{"Off", "off"}, {"FSR 3.1 (any GPU)", "fsr3"}};
static const Opt VSYNC_OPTS[] = {{"On", "on"}, {"Off", "off"}};
static const Opt UPSCALING_OPTS[] = {
    {"Off", "off"}, {"FSR 1 (sharpens a lower resolution)", "fsr1"}, {"FSR 3.1 (any GPU)", "fsr3"},
};
static const Opt QUALITY_OPTS[] = {
    {"Native AA", "native"}, {"Quality", "quality"}, {"Balanced", "balanced"}, {"Performance", "performance"},
};
static const Opt SHARPENING_OPTS[] = {
    {"No sharpening", "off"}, {"Low sharpening", "low"}, {"Medium sharpening", "medium"},
    {"High sharpening", "high"}, {"Maximum sharpening", "max"},
};
static const Opt LANGUAGE_OPTS[] = {
    {"Automatic", "auto"}, {"English (US)", "1"}, {"English (UK)", "18"}, {"Fran\u00e7ais", "2"},
    {"Espa\u00f1ol (Espa\u00f1a)", "3"}, {"Espa\u00f1ol (Latinoam\u00e9rica)", "20"}, {"Deutsch", "4"}, {"Italiano", "5"},
    {"Nederlands", "6"}, {"Portugu\u00eas (Portugal)", "7"}, {"Portugu\u00eas (Brasil)", "17"},
    {"Suomi", "12"}, {"Svenska", "13"}, {"Dansk", "14"}, {"Norsk", "15"},
};
/* the PC list names them with their accents; Fredoka carries them, so they are stored properly below */
static const Opt SAVEFILE_OPTS[] = {{"Main", "Main"}};
static const Opt TOUCH_LAYOUT_OPTS[] = {{"Text", "text"}, {"Symbols", "symbols"}};
static const Opt DISCORD_OPTS[] = {
    {"Off", "off"}, {"Playing LittleBigPlanet 3", "launcher"}, {"Playing + where I am (pod, level, Create)", "game"},
};
static Opt g_menulook_opts[5];
static int g_menulook_n = 0;
static const char *PAD_BUTTONS_LIST[] = {
    "cross","circle","square","triangle","l1","r1","l2","r2","l3","r3","options","back",
    "pad_up","pad_down","pad_left","pad_right","lpaddle_high","lpaddle_low","rpaddle_high","rpaddle_low","qam", NULL
};
static const char *PAD_HALF_LIST[] = {
    "axis_left_x_minus","axis_left_x_plus","axis_left_y_minus","axis_left_y_plus",
    "axis_right_x_minus","axis_right_x_plus","axis_right_y_minus","axis_right_y_plus", NULL
};
static Opt g_pad_opts[30];
static int g_pad_opts_n = 0;
/* fields */
typedef struct {
    int id, page;
    Rect rect;
    char buf[512];
    int cursor;
    int hidden, shown, maxlen;
} Field;
static Field g_fields[FLD_COUNT];
static int g_focus = -1;
static int g_widgets_ready = 0;
static void pull_fields(void) {
    if (!g_widgets_ready) return;
    char tmp[512];
    str_copy(tmp, sizeof(tmp), g_fields[FLD_GAME].buf);
    char *s = tmp;
    while (*s == ' ' || *s == '\t') s++;
    char *e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
    str_copy(g_set.game, sizeof(g_set.game), s);
    str_copy(tmp, sizeof(tmp), g_fields[FLD_NAME].buf);
    str_copy(g_set.online_name, sizeof(g_set.online_name), tmp);
    s = g_set.online_name;
    e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
    str_copy(g_set.password, sizeof(g_set.password), g_fields[FLD_PASS].buf);
}
static void store_settings(void) {
    pull_fields();
    settings_save();
}
/* switches */
typedef struct { const char *key, *label; int def, page, group; } IniSwDef;
static const IniSwDef INI_SW_DEFS[] = {
    {"show_fps", "FPS", 0, PAGE_EXTRAS, 0}, {"show_frame_times", "Frame times", 0, PAGE_EXTRAS, 0},
    {"show_fps_graph", "Frame time graph", 0, PAGE_EXTRAS, 0}, {"show_gpu", "GPU usage", 0, PAGE_EXTRAS, 0},
    {"show_cpu", "CPU usage", 0, PAGE_EXTRAS, 0}, {"show_ram", "RAM usage", 0, PAGE_EXTRAS, 0},
    {"show_latency", "Render latency", 0, PAGE_EXTRAS, 1}, {"show_vram", "VRAM", 0, PAGE_EXTRAS, 1},
    {"show_vram_driver", "VRAM (driver)", 0, PAGE_EXTRAS, 1}, {"show_gpu_3d", "GPU 3D engine", 0, PAGE_EXTRAS, 1},
    {"show_upscaling", "Upscaler", 0, PAGE_EXTRAS, 1}, {"show_ram_total", "PC's total RAM", 0, PAGE_EXTRAS, 1},
    {"graph_game_frames", "Graph the game's own frames", 1, PAGE_EXTRAS, 1},
    {"counter_colors", "Colour-coded values", 1, PAGE_EXTRAS, 1},
    {"recording", "Video recording (F9)", 0, PAGE_EXTRAS, 0},
    {"record_generated", "Frame generation's frames too", 0, PAGE_EXTRAS, 0},
    {"bug_report", "F12 saves a bug report", 0, PAGE_EXTRAS, 0},
    {"report_picture", "Picture of the game in the report", 0, PAGE_EXTRAS, 0},
    {"trophies", "Trophies", 1, PAGE_EXTRAS, 0},
    {"save_chooser", "Save list with pictures", 0, PAGE_EXTRAS, 0},
    {"mute_unfocused", "Mute in the background", 0, PAGE_EXTRAS, 0},
    {"pad_background", "Controllers in the background", 1, PAGE_CONTROLS, 0},
    {"mouse_create", "Mouse in Create mode", 1, PAGE_CONTROLS, 0},
    {"local_coop", "Local co-op", 1, PAGE_CONTROLS, 0},
    {"touch_pad", "Touch controller", 1, PAGE_CONTROLS, 0},
    {"effect_capture", "Effect capture (F10)", 0, PAGE_DEBUG, 0},
};
#define N_INI_SW ((int)(sizeof(INI_SW_DEFS) / sizeof(INI_SW_DEFS[0])))
typedef struct { const IniSwDef *def; Rect rect; int on; } IniSw;
static IniSw g_inisw[N_INI_SW];
static int inisw_by_key(const char *key) {
    for (int i = 0; i < N_INI_SW; i++) if (!strcmp(INI_SW_DEFS[i].key, key)) return i;
    return -1;
}
typedef struct { int idx; Rect rect; } DiagSw;
static DiagSw g_diagsw[9];
static Rect g_online_rect;
static const char *record_generated_reason(void) {
    int rec = inisw_by_key("recording");
    if (rec < 0 || !g_inisw[rec].on) return "Needs video recording";
    if (!strcmp(g_set.frame_gen, "off")) return "Frame generation is off";
    return NULL;
}
/* links */
typedef struct {
    int id, pagevis, action;
    char text[72];
    Rect rect;
    Color col;
} Link;
static Link g_links[LINK_COUNT];
static int g_links_ready = 0;
static Link *link_by_id(int id) { return &g_links[id]; }
static void link_place_left(Link *l, float x, float cy) {
    float w = measure_text(l->text, 13);
    l->rect = (Rect){x, cy - 11, w + 4, 22};
}
static void link_place_right(Link *l, float right, float cy) {
    float w = measure_text(l->text, 13);
    l->rect = (Rect){right - w - 4, cy - 11, w + 4, 22};
}
/* popup dropdown */
typedef struct {
    int open, kind; /* 0 combo, 1 pad row */
    int combo_id, row;
    const Opt *opts;
    int nopts, cur;
    float scroll;
    Rect rect;
} Popup;
static Popup g_popup;
static void popup_close(void) { g_popup.open = 0; }
static void popup_open_for(const Opt *opts, int nopts, int cur, Rect field_rect, int kind, int combo_id, int row) {
    g_popup.open = 1;
    g_popup.kind = kind;
    g_popup.combo_id = combo_id;
    g_popup.row = row;
    g_popup.opts = opts;
    g_popup.nopts = nopts;
    g_popup.cur = cur;
    g_popup.scroll = 0;
    float row_h = 34;
    int rows = nopts < 9 ? nopts : 9;
    float h = rows * row_h + 2;
    float vis_h = g_scale > 0 ? g_winh / g_scale : DH;
    float x = field_rect.x;
    float w = field_rect.w;
    if (x + w > DW - 8) x = DW - w - 8;
    if (x < 8) x = 8;
    float y = field_rect.y + field_rect.h + 2;
    if (y + h > g_scroll + vis_h) y = field_rect.y - h - 2;
    if (y < g_scroll + 4) y = field_rect.y + field_rect.h + 2;
    g_popup.rect = (Rect){x, y, w, h};
    if (cur * row_h > g_popup.scroll) g_popup.scroll = 0;
}
/* gyro slider */
static float g_gyro = 1.0f;
static Rect g_gyro_track;
static Rect g_touch_track, g_touch_size_track, g_touch_x_track, g_touch_y_track;
static float g_touch_y = 0, g_btn_panel_top = 0, g_btn_panel_h = 490;
static int g_touch_slider_id = 1;
static float gyro_pos(void) {
    if (g_gyro <= 0) return 0;
    return logf(g_gyro / 0.25f) / logf(4.0f / 0.25f);
}
static float gyro_from_pos(float pos) {
    pos = clampf(pos, 0, 1);
    if (pos <= 0.001f) return 0;
    float v = 0.25f * powf(4.0f / 0.25f, pos);
    return roundf(v * 100.0f) / 100.0f;
}
/* buttons page state */
static float g_btn_scroll = 0;
static Rect g_btn_list_rect;
static int g_capture_row = -1, g_capture_slot = 0;
static int g_reset_armed = 0;
static Uint32 g_reset_arm_at = 0;
static int g_cache_armed = 0;
static Uint32 g_cache_arm_at = 0;
/* extras page state */
static int g_extras_more = 0;
static float g_ex_counter_y, g_ex_counter_h, g_ex_rec_y, g_ex_gy, g_ex_trophy_y;
static float g_visible_design_h(void) { return g_scale > 0 ? g_winh / g_scale : (float)DH; }
/* beta card */
static int g_beta_open = 0, g_beta_dont = 0;
static float g_beta_prog = 0;
static SDL_Texture *g_beta_tex = NULL;
static float g_beta_x, g_beta_y, g_beta_w, g_beta_h, g_beta_buttons_y;
static Rect g_beta_check_rect;
/* log overlay */
static int g_log_open = 0;
static int g_log_scroll = 0; /* lines above the bottom */
static Rect g_log_close_rect;
static SDL_Texture *g_tex_dot = NULL, *g_tex_tri = NULL, *g_tex_closebtn = NULL;
static float g_closebtn_w = 38, g_closebtn_h = 38;
static SDL_Texture *make_dot_texture(void) {
    SDL_Surface *s = SDL_CreateSurface(48, 48, SDL_PIXELFORMAT_RGBA8888);
    if (!s) return NULL;
    memset(s->pixels, 0, (size_t)s->pitch * s->h);
    for (int y = 0; y < 48; y++)
        for (int x = 0; x < 48; x++) {
            float dx = x + 0.5f - 24, dy = y + 0.5f - 24;
            float d = sqrtf(dx * dx + dy * dy);
            float cov = clampf(0.5f - (d - 23.0f), 0, 1);
            if (cov > 0) blend_px(s, x, y, 255, 255, 255, cov);
        }
    SDL_Texture *t = SDL_CreateTextureFromSurface(g_ren, s);
    SDL_DestroySurface(s);
    return t;
}
static SDL_Texture *make_tri_texture(void) {
    SDL_Surface *s = SDL_CreateSurface(28, 20, SDL_PIXELFORMAT_RGBA8888);
    if (!s) return NULL;
    memset(s->pixels, 0, (size_t)s->pitch * s->h);
    float pts[6] = {2, 3, 26, 3, 14, 17};
    unsigned char *mask = calloc((size_t)28 * 20, 1);
    if (mask) {
        poly_mask(pts, 3, 1, 28, 20, mask);
        /* poly_mask works in surface px when ss=1 and points are in surface coords */
        for (int y = 0; y < 20; y++)
            for (int x = 0; x < 28; x++)
                if (mask[y * 28 + x]) blend_px(s, x, y, 255, 255, 255, 1.0f);
        free(mask);
    }
    SDL_Texture *t = SDL_CreateTextureFromSurface(g_ren, s);
    SDL_DestroySurface(s);
    return t;
}
static void surface_blit_rotated(SDL_Surface *dst, SDL_Surface *src, float cx_d, float cy_d, float angle_deg);
/* ---- beta notice card (BetaNotice in the PC launcher) ---- */
static void surface_blit_area(SDL_Surface *dst, SDL_Surface *src, float dx_d, float dy_d) {
    int ox = (int)(dx_d * SS), oy = (int)(dy_d * SS);
    for (int y = 0; y < src->h; y++)
        for (int x = 0; x < src->w; x++) {
            Uint32 p = ((Uint32 *)src->pixels)[y * (src->pitch / 4) + x];
            int a = p & 255;
            if (a) blend_px(dst, ox + x, oy + y, (p >> 24) & 255, (p >> 16) & 255, (p >> 8) & 255, a / 255.0f);
        }
}
static SDL_Surface *surface_tinted_shadow(SDL_Surface *src, int blur_px, int alpha_scale) {
    SDL_Surface *s = SDL_CreateSurface(src->w, src->h, SDL_PIXELFORMAT_RGBA8888);
    if (!s) return NULL;
    memset(s->pixels, 0, (size_t)s->pitch * s->h);
    unsigned char *alpha = calloc((size_t)src->w * src->h, 1);
    if (!alpha) { SDL_DestroySurface(s); return NULL; }
    for (int i = 0; i < src->w * src->h; i++) {
        Uint32 p = ((Uint32 *)src->pixels)[i];
        alpha[i] = (unsigned char)(((p & 255) * alpha_scale) / 255);
    }
    box_blur(alpha, src->w, src->h, blur_px > 0 ? blur_px : 1);
    Color shade = {5, 6, 12, 255};
    for (int y = 0; y < src->h; y++)
        for (int x = 0; x < src->w; x++)
            if (alpha[y * src->w + x]) blend_px_c(s, x, y, shade, alpha[y * src->w + x] / 255.0f);
    free(alpha);
    return s;
}
static void surface_blit_rotated(SDL_Surface *dst, SDL_Surface *src, float cx_d, float cy_d, float angle_deg) {
    float rad = angle_deg * 3.14159265f / 180.0f;
    float cs = cosf(rad), sn = sinf(rad);
    float radius = 0.5f * sqrtf((float)src->w * src->w + (float)src->h * src->h) / SS;
    int x0 = (int)((cx_d - radius) * SS), x1 = (int)((cx_d + radius) * SS);
    int y0 = (int)((cy_d - radius) * SS), y1 = (int)((cy_d + radius) * SS);
    for (int iy = y0; iy <= y1; iy++) {
        float dy = (iy + 0.5f) / SS - cy_d;
        for (int ix = x0; ix <= x1; ix++) {
            float dx = (ix + 0.5f) / SS - cx_d;
            float sx = cx_d + dx * cs + dy * sn;
            float sy = cy_d - dx * sn + dy * cs;
            int X = (int)(sx * SS), Y = (int)(sy * SS);
            /* src is centred on (cx_d, cy_d) too */
            int TX = X - (int)((cx_d) * SS) + src->w / 2;
            int TY = Y - (int)((cy_d) * SS) + src->h / 2;
            if (TX < 0 || TY < 0 || TX >= src->w || TY >= src->h) continue;
            Uint32 p = ((Uint32 *)src->pixels)[TY * (src->pitch / 4) + TX];
            int a = p & 255;
            if (a) blend_px(dst, ix, iy, (p >> 24) & 255, (p >> 16) & 255, (p >> 8) & 255, a / 255.0f);
        }
    }
}
static void draw_wrapped_into(SDL_Surface *s, float x, float y, const char *text, int size, int weight, Color col, float maxw) {
    static char lines[24][160];
    int n = wrap_lines(text, size, weight, maxw, lines, 24);
    float step = size * 1.35f;
    for (int i = 0; i < n; i++) draw_text(s, x, y + i * step, lines[i], size, weight, col, NULL, 0);
}
static void beta_build(void) {
    char intro[320];
    snprintf(intro, sizeof(intro),
             "LBPPC %s is a beta. Most of LittleBigPlanet 3 plays well, but you may run into effects that draw "
             "wrongly in some levels, the odd crash, or rough edges online.", VERSION_STR);
    const char *steps[3] = {
        "Close the game.",
        "Click Make a report at the bottom of the launcher. It saves a zip of the game's logs and opens its "
        "folder. Your password and Windows user name are left out.",
        "Post the zip in the bug reports forum on our Discord, with the level and what you were doing.",
    };
    const char *thanks = "Every report helps us fix what's broken. Thanks for testing!";
    const char *title = "Welcome to the beta!";
    float tw = measure_text(title, 26);
    float tasc, tdesc;
    font_vmetrics(26, &tasc, &tdesc);
    float ow = 2.5f, tpad = ow + 2;
    float titleW = tw + 2 * tpad, titleH = tasc + tdesc + 2 * tpad;
    float introH = paragraph_height(intro, 14, 540, 1.35f);
    float hasc, hdesc;
    font_vmetrics(15, &hasc, &hdesc);
    float headingH = hasc + hdesc;
    float stepH[3];
    for (int i = 0; i < 3; i++) stepH[i] = paragraph_height(steps[i], 14, 498, 1.35f);
    float thanksH = paragraph_height(thanks, 13, 540, 1.35f);
    float y = 44;
    float titleTop = y - 14;
    y += titleH - 14;
    float introTop = y;
    y += introH + 14;
    float headingTop = y;
    y += headingH + 10;
    float stepTop[3];
    for (int i = 0; i < 3; i++) {
        stepTop[i] = y;
        y += (stepH[i] > 26 ? stepH[i] : 26) + 8;
    }
    y += 4;
    float thanksTop = y;
    y += thanksH + 18;
    float buttonsY = y + 18;
    float cardH = buttonsY + 40;
    g_beta_w = 600;
    g_beta_h = cardH;
    g_beta_buttons_y = buttonsY;
    g_beta_x = (DW - 600) / 2.0f;
    g_beta_y = (DH - cardH) / 2.0f - 20;
    SDL_Surface *s = surf_new(600, (int)ceilf(cardH), SS);
    if (!s) return;
    felt_fill(s, SS, C_NIGHT, 1800);
    /* clip to rounded corners */
    for (int iy = 0; iy < s->h; iy++) {
        float py = (iy + 0.5f) / SS;
        for (int ix = 0; ix < s->w; ix++) {
            float px = (ix + 0.5f) / SS;
            float d = sd_roundbox(px, py, 300, cardH / 2, 300, cardH / 2, 20);
            float cov = clampf(0.5f - 2.0f * d, 0, 1);
            Uint32 *cell = (Uint32 *)s->pixels + iy * (s->pitch / 4) + ix;
            Uint32 p = *cell;
            *cell = (p & 0xFFFFFF00u) | (Uint32)((p & 255) * cov);
        }
    }
    draw_rounded(s, 0, 0, 600, cardH, 20, (Color){0, 0, 0, 0}, C_LIME, 3);
    draw_text(s, 20, 11, "BETA", 14, W_MEDIUM, C_PANELTITLE, NULL, 0);
    float end = 20 + measure_text("BETA", 14) + 36;
    for (float x = 20; x < end; x += 12) {
        float dw2 = x + 7 < end ? 7 : end - x;
        if (dw2 > 0.5f) draw_rect_d(s, x, 33, dw2, 2, C_LIME);
    }
    /* title sticker, shadowed and tilted 1.5 degrees, as the theme draws it */
    SDL_Surface *ts = surf_new((int)ceilf(titleW), (int)ceilf(titleH), SS);
    if (ts) {
        draw_text(ts, tpad, tpad, title, 26, W_BOLD, C_ORANGE, &C_CREAM, ow);
        SDL_Surface *tsh = surface_tinted_shadow(ts, 3 * SS, 170);
        float tcx = 20 + titleW / 2, tcy = titleTop + titleH / 2;
        if (tsh) { surface_blit_rotated(s, tsh, tcx, tcy + 2, 1.5f); SDL_DestroySurface(tsh); }
        surface_blit_rotated(s, ts, tcx, tcy, 1.5f);
        SDL_DestroySurface(ts);
    }
    draw_wrapped_into(s, 30, introTop, intro, 14, W_REGULAR, C_TEXT, 540);
    draw_text(s, 30, headingTop, "Found a problem?", 15, W_SEMIBOLD, C_LIME, NULL, 0);
    float asc15, desc15;
    font_vmetrics(15, &asc15, &desc15);
    for (int i = 0; i < 3; i++) {
        float bcx = 30 + 13, bcy = stepTop[i] - 2 + 13;
        draw_circle_d(s, bcx, bcy, 13, C_LIME);
        char nb[8];
        snprintf(nb, sizeof(nb), "%d", i + 1);
        float ntw = measure_text(nb, 15);
        draw_text(s, bcx - ntw / 2, bcy - (asc15 + desc15) / 2 + 1, nb, 15, W_BOLD, C_NIGHT, NULL, 0);
        draw_wrapped_into(s, 72, stepTop[i], steps[i], 14, W_REGULAR, C_TEXT, 498);
    }
    draw_wrapped_into(s, 30, thanksTop, thanks, 13, W_REGULAR, C_MUTED, 540);
    if (g_beta_tex) SDL_DestroyTexture(g_beta_tex);
    g_beta_tex = SDL_CreateTextureFromSurface(g_ren, s);
    SDL_DestroySurface(s);
    /* tabs in absolute design coords (card position without the opening rise) */
    g_tab_gotit = tab_add("Got it", 15, 12, 9, W_BOLD, 0, 0, PAGE_CUSTOM, TA_GOTIT, 0, 1, 0);
    tab_move_right(g_tab_gotit, g_beta_x + 600 - 30, g_beta_y + buttonsY);
    g_tab_betajoin = tab_add("Join the Discord", 15, 12, 9, W_BOLD, 0, 3, PAGE_CUSTOM, TA_JOIN_DISCORD, 0, 1, 0);
    tab_move_right(g_tab_betajoin, g_tabs[g_tab_gotit].cx - g_tabs[g_tab_gotit].w / 2 - 16, g_beta_y + buttonsY);
    LOGI("beta card x=%.1f y=%.1f h=%.1f buttonsY=%.1f gotit cx=%.1f cy=%.1f w=%.1f h=%.1f texw=%.1f texh=%.1f",
         g_beta_x, g_beta_y, g_beta_h, g_beta_buttons_y,
         g_tabs[g_tab_gotit].cx, g_tabs[g_tab_gotit].cy, g_tabs[g_tab_gotit].w, g_tabs[g_tab_gotit].h,
         g_tabs[g_tab_gotit].tex[0].tw, g_tabs[g_tab_gotit].tex[0].th);
    float cw2 = measure_text("Don't show this again", 13);
    g_beta_check_rect = (Rect){g_beta_x + 30, g_beta_y + buttonsY - 11, 34 + cw2, 24};
}
static void touch_pad_attach(void);
static void touch_pad_detach(void);
static void all_files_settings_launch(void);
static void draw_touch_overlay(void);
static void draw_wizard(void);
static void layout_wizard(void);
static int cp_count2(const char *s);
/* ---- widget construction ---- */
static void combo_setup(int id, int page, const char *title, const Opt *opts, int nopts) {
    Combo *c = &g_combos[id];
    memset(c, 0, sizeof(*c));
    c->id = id;
    c->page = page;
    c->title = title;
    c->opts = opts;
    c->nopts = nopts;
}
static void widgets_init(void) {
    memset(g_tabs, 0, sizeof(g_tabs));
    g_tabs_n = 0;
    memset(g_combos, 0, sizeof(g_combos));
    memset(&g_popup, 0, sizeof(g_popup));
    /* menu looks, as LO.menu_looks: LBPPC(4), Blueprint(3), Plain(0); a kept Dark(1)/Craft(2) if chosen */
    {
        int cur = 4;
        const char *ms = ini_get("menu_style", NULL);
        if (ms) cur = atoi(ms);
        if (cur == 0 && !ini_has("menu_style_seen")) cur = 4;
        g_menulook_opts[0] = (Opt){"LBPPC", "4"};
        g_menulook_opts[1] = (Opt){"Blueprint", "3"};
        g_menulook_opts[2] = (Opt){"Plain", "0"};
        g_menulook_n = 3;
        if (cur == 1) { g_menulook_opts[g_menulook_n++] = (Opt){"Dark", "1"}; }
        if (cur == 2) { g_menulook_opts[g_menulook_n++] = (Opt){"Craft", "2"}; }
    }
    combo_setup(CB_RES, PAGE_GAME, "Resolution", RES_OPTS, 9);
    combo_setup(CB_DISPLAY, PAGE_GAME, "Display mode", DISPLAY_OPTS, 1);
    combo_setup(CB_FRAMERATE, PAGE_GAME, "Frame rate", FRAMERATE_OPTS, 4);
    combo_setup(CB_FRAMEGEN, PAGE_GAME, "Frame generation", FRAMEGEN_OPTS, 2);
    combo_setup(CB_VSYNC, PAGE_GAME, "VSync", VSYNC_OPTS, 2);
    combo_setup(CB_UPSCALING, PAGE_GAME, "Upscaler", UPSCALING_OPTS, 3);
    combo_setup(CB_UPSCALE_DETAIL, PAGE_GAME, "", QUALITY_OPTS, 4);
    combo_setup(CB_LANGUAGE, PAGE_GAME, "Language", LANGUAGE_OPTS, 15);
    combo_setup(CB_SAVEFILE, PAGE_GAME, "Save file", SAVEFILE_OPTS, 1);
    combo_setup(CB_DISCORD, PAGE_GAME, "Discord status", DISCORD_OPTS, 3);
    combo_setup(CB_MENULOOK, PAGE_EXTRAS, "In-game menu look", g_menulook_opts, g_menulook_n);
    combo_setup(CB_TOUCH_LAYOUT, PAGE_CONTROLS, "Layout", TOUCH_LAYOUT_OPTS, 2);
    g_combos[CB_RES].cur = opts_find(RES_OPTS, 9, g_set.resolution);
    g_combos[CB_DISPLAY].cur = 0;
    g_combos[CB_FRAMERATE].cur = opts_find(FRAMERATE_OPTS, 4, g_set.frame_rate);
    g_combos[CB_FRAMEGEN].cur = opts_find(FRAMEGEN_OPTS, 2, g_set.frame_gen);
    g_combos[CB_VSYNC].cur = g_set.vsync ? 0 : 1;
    g_combos[CB_UPSCALING].cur = opts_find(UPSCALING_OPTS, 3, g_set.upscaling);
    g_combos[CB_LANGUAGE].cur = opts_find(LANGUAGE_OPTS, 15, g_set.language);
    g_combos[CB_SAVEFILE].cur = 0;
    g_combos[CB_DISCORD].cur = opts_find(DISCORD_OPTS, 3, g_set.discord);
    {
        const char *ms = ini_get("menu_style", "4");
        int curstyle = atoi(ms);
        if (curstyle == 0 && !ini_has("menu_style_seen")) curstyle = 4;
        char vbuf[8];
        snprintf(vbuf, sizeof(vbuf), "%d", curstyle);
        g_combos[CB_MENULOOK].cur = opts_find(g_menulook_opts, g_menulook_n, vbuf);
    }
    g_combos[CB_TOUCH_LAYOUT].cur = opts_find(TOUCH_LAYOUT_OPTS, 2, g_set.touch_layout);
    str_copy(g_combos[CB_RES].hint, sizeof(g_combos[CB_RES].hint), "Lower runs faster; wider than 16:9 shows more.");
    str_copy(g_combos[CB_DISPLAY].hint, sizeof(g_combos[CB_DISPLAY].hint), "Drawn full-screen on this device.");
    str_copy(g_combos[CB_VSYNC].hint, sizeof(g_combos[CB_VSYNC].hint), "Drawn in step with your screen.");
    str_copy(g_combos[CB_LANGUAGE].hint, sizeof(g_combos[CB_LANGUAGE].hint), "The game and this launcher. Automatic follows Android.");
    str_copy(g_combos[CB_SAVEFILE].hint, sizeof(g_combos[CB_SAVEFILE].hint), "Separate progress. Settings and your account are shared.");
    g_combos_ready = 1;
    /* pad dropdown options (Controls page) */
    g_pad_opts_n = 0;
    g_pad_opts[g_pad_opts_n++] = (Opt){"None", ""};
    for (int i = 0; PAD_BUTTONS_LIST[i] && g_pad_opts_n < 30; i++)
        g_pad_opts[g_pad_opts_n++] = (Opt){pad_label_of(PAD_BUTTONS_LIST[i]), PAD_BUTTONS_LIST[i]};
    for (int i = 0; PAD_HALF_LIST[i] && g_pad_opts_n < 30; i++)
        g_pad_opts[g_pad_opts_n++] = (Opt){pad_label_of(PAD_HALF_LIST[i]), PAD_HALF_LIST[i]};
    /* fields */
    memset(g_fields, 0, sizeof(g_fields));
    g_focus = -1;
    g_fields[FLD_GAME].id = FLD_GAME; g_fields[FLD_GAME].page = PAGE_GAME; g_fields[FLD_GAME].maxlen = 500;
    str_copy(g_fields[FLD_GAME].buf, sizeof(g_fields[FLD_GAME].buf), g_set.game);
    g_fields[FLD_NAME].id = FLD_NAME; g_fields[FLD_NAME].page = PAGE_GAME; g_fields[FLD_NAME].maxlen = 63;
    str_copy(g_fields[FLD_NAME].buf, sizeof(g_fields[FLD_NAME].buf), g_set.online_name);
    g_fields[FLD_PASS].id = FLD_PASS; g_fields[FLD_PASS].page = PAGE_GAME; g_fields[FLD_PASS].maxlen = 159;
    g_fields[FLD_PASS].hidden = 1;
    str_copy(g_fields[FLD_PASS].buf, sizeof(g_fields[FLD_PASS].buf), g_set.password);
    g_fields[FLD_FRIEND].id = FLD_FRIEND; g_fields[FLD_FRIEND].page = PAGE_ALL; g_fields[FLD_FRIEND].maxlen = 47;
    g_fields[FLD_TROPHY].id = FLD_TROPHY; g_fields[FLD_TROPHY].page = PAGE_EXTRAS; g_fields[FLD_TROPHY].maxlen = 127;
    g_fields[FLD_TROPHY].hidden = 1;
    trophy_key_load(g_fields[FLD_TROPHY].buf, sizeof(g_fields[FLD_TROPHY].buf));
    g_fields[FLD_WIZ_GAME].id = FLD_WIZ_GAME; g_fields[FLD_WIZ_GAME].page = PAGE_CUSTOM; g_fields[FLD_WIZ_GAME].maxlen = 500;
    str_copy(g_fields[FLD_WIZ_GAME].buf, sizeof(g_fields[FLD_WIZ_GAME].buf), g_set.game);
    g_fields[FLD_WIZ_UPDATE].id = FLD_WIZ_UPDATE; g_fields[FLD_WIZ_UPDATE].page = PAGE_CUSTOM; g_fields[FLD_WIZ_UPDATE].maxlen = 500;
    str_copy(g_fields[FLD_WIZ_UPDATE].buf, sizeof(g_fields[FLD_WIZ_UPDATE].buf), g_set.update);
    g_fields[FLD_WIZ_DLC].id = FLD_WIZ_DLC; g_fields[FLD_WIZ_DLC].page = PAGE_CUSTOM; g_fields[FLD_WIZ_DLC].maxlen = 500;
    str_copy(g_fields[FLD_WIZ_DLC].buf, sizeof(g_fields[FLD_WIZ_DLC].buf), g_set.dlc);
    for (int i = 0; i < FLD_COUNT; i++) g_fields[i].cursor = (int)strlen(g_fields[i].buf);
    /* switches */
    for (int i = 0; i < N_INI_SW; i++) {
        g_inisw[i].def = &INI_SW_DEFS[i];
        const char *v = ini_get(INI_SW_DEFS[i].key, INI_SW_DEFS[i].def ? "1" : "0");
        g_inisw[i].on = v && !strcmp(v, "1");
    }
    for (int i = 0; i < 9; i++) {
        g_diagsw[i].idx = i;
    }
    /* links */
    memset(g_links, 0, sizeof(g_links));
    struct { int id; const char *text; int action; int pagevis; Color col; } linkdefs[LINK_COUNT] = {
        {LINK_SHOWPASS, "Show", TA_SHOWPASS, PAGE_GAME, {200, 225, 150, 255}},
        {LINK_MORE, "More items (8)", TA_MOREITEMS, PAGE_EXTRAS, {200, 225, 150, 255}},
        {LINK_CLEAR_CACHE, "Clear shader cache", TA_CLEAR_CACHE, PAGE_DEBUG, {200, 225, 150, 255}},
        {LINK_RESET, "Reset to defaults", TA_RESET_INPUTS, PAGE_CONTROLS, {200, 225, 150, 255}},
        {LINK_BAR_DISCORD, "Discord", TA_BAR_DISCORD, PAGE_ALL, {140, 158, 255, 255}},
        {LINK_BAR_REPORT, "Make a report", TA_BAR_REPORT, PAGE_ALL, {200, 225, 150, 255}},
        {LINK_BAR_SHOWLOG, "Show log", TA_BAR_SHOWLOG, PAGE_ALL, {200, 225, 150, 255}},
        {LINK_BAR_SHORTCUT, "Shortcut", TA_BAR_SHORTCUT, PAGE_ALL, {200, 225, 150, 255}},
        {LINK_OPEN_LOGFILE, "Open log file", TA_OPEN_LOGFILE, PAGE_CUSTOM, {200, 225, 150, 255}},
        {LINK_TROPHY_SHOW, "Show", TA_SHOWPASS, PAGE_EXTRAS, {200, 225, 150, 255}},
        {LINK_ANDROID_OPTIMIZE, "Optimize for Android", TA_ANDROID_OPTIMIZE, PAGE_GAME, {200, 225, 150, 255}},
    };
    for (int i = 0; i < LINK_COUNT; i++) {
        g_links[linkdefs[i].id].id = linkdefs[i].id;
        str_copy(g_links[linkdefs[i].id].text, sizeof(g_links[linkdefs[i].id].text), linkdefs[i].text);
        g_links[linkdefs[i].id].action = linkdefs[i].action;
        g_links[linkdefs[i].id].pagevis = linkdefs[i].pagevis;
        g_links[linkdefs[i].id].col = linkdefs[i].col;
    }
    g_links_ready = 1;
    /* page tabs on the banner, right aligned (Game, Controls, Extras, Debug) */
    float tab_y = TITLE_H + BANNER_H - 16;
    int t_debug = tab_add("Debug", 14, 12, 9, W_BOLD, -3, 0, PAGE_ALL, TA_PAGE, PAGE_DEBUG, 1, 1);
    tab_move_right(t_debug, PANEL_X + PANEL_W - 4, tab_y);
    int t_extras = tab_add("Extras", 14, 12, 9, W_BOLD, 2, 0, PAGE_ALL, TA_PAGE, PAGE_EXTRAS, 1, 1);
    tab_move_right(t_extras, g_tabs[t_debug].cx - g_tabs[t_debug].w / 2 - 14, tab_y);
    int t_controls = tab_add("Controls", 14, 12, 9, W_BOLD, 3, 0, PAGE_ALL, TA_PAGE, PAGE_CONTROLS, 1, 1);
    tab_move_right(t_controls, g_tabs[t_extras].cx - g_tabs[t_extras].w / 2 - 14, tab_y);
    int t_game = tab_add("Game", 14, 12, 9, W_BOLD, -3, 0, PAGE_ALL, TA_PAGE, PAGE_GAME, 1, 1);
    tab_move_right(t_game, g_tabs[t_controls].cx - g_tabs[t_controls].w / 2 - 14, tab_y);
    /* game folder panel tabs */
    g_tab_browse = tab_add("Browse...", 14, 12, 9, W_BOLD, 3, 0, PAGE_GAME, TA_BROWSE, 0, 1, 0);
    tab_move_right(g_tab_browse, PANEL_X + PANEL_W - 20, GAME_Y + 61);
    g_tab_setup = tab_add("Set up...", 14, 12, 9, W_BOLD, -2, 1, PAGE_GAME, TA_SETUP, 0, 1, 0);
    tab_move_right(g_tab_setup, g_tabs[g_tab_browse].cx - g_tabs[g_tab_browse].w / 2 - 12, GAME_Y + 61);
    /* online panel tabs */
    g_tab_create = tab_add("Create account", 15, 12, 9, W_BOLD, -3, 0, PAGE_GAME, TA_CREATE_ACCT, 0, 1, 0);
    tab_move_left(g_tab_create, PANEL_X + 20, ONLINE_Y + 174);
    g_tab_signin = tab_add("Sign in with lbppc.com", 15, 12, 9, W_BOLD, 2, 0, PAGE_GAME, TA_SIGNIN, 0, 1, 0);
    tab_move_left(g_tab_signin, tab_right(g_tab_create) + 16, ONLINE_Y + 174);
    /* bottom bar */
    g_tab_play = tab_add("Play", 30, 30, 16, W_BOLD, -4, 0, PAGE_ALL, TA_PLAY, 0, 1, 0);
    tab_move_left(g_tab_play, PANEL_X + 6, BAR_Y + 30);
    g_tab_stop = tab_add("Stop", 17, 15, 10, W_BOLD, 3, 2, PAGE_ALL, TA_STOP, 0, 0, 0);
    tab_move_left(g_tab_stop, tab_right(g_tab_play) + 24, BAR_Y + 30);
    /* save file cell's rename tab (greyed on Main, as on PC) */
    g_tab_rename = tab_add("Rename / delete", 13, 12, 9, W_BOLD, 2, 0, PAGE_GAME, TA_RENAME_SAVE, 0, 0, 0);
    /* friends side panel */
    g_tab_addfriend = tab_add("Add", 14, 12, 9, W_BOLD, 3, 0, PAGE_ALL, TA_ADD_FRIEND, 0, 1, 0);
    tab_move_right(g_tab_addfriend, SIDE_X + SIDE_W - 18, GAME_Y + 61);
    g_tab_joindiscord = tab_add("Join the Discord", 17, 18, 10, W_BOLD, -3, 3, PAGE_ALL, TA_JOIN_DISCORD, 0, 1, 0);
    g_tabs[g_tab_joindiscord].cx = SIDE_X + SIDE_W / 2.0f;
    g_tabs[g_tab_joindiscord].cy = GAME_Y + 700 - 34;
    /* trophy key Save tab (positioned in the extras layout) */
    g_tab_savetrophy = tab_add("Save", 12, 10, 6, W_BOLD, -2, 0, PAGE_EXTRAS, TA_SAVE_TROPHY, 0, 1, 0);
    /* setup wizard + folder browser tabs (positioned when they open) */
    g_tab_wiz_browse[0] = tab_add("Browse...", 14, 12, 9, W_BOLD, 3, 0, PAGE_CUSTOM, TA_WIZ_BROWSE, 0, 1, 0);
    g_tab_wiz_browse[1] = tab_add("Browse...", 14, 12, 9, W_BOLD, -3, 0, PAGE_CUSTOM, TA_WIZ_BROWSE, 1, 1, 0);
    g_tab_wiz_browse[2] = tab_add("Browse...", 14, 12, 9, W_BOLD, 2, 0, PAGE_CUSTOM, TA_WIZ_BROWSE, 2, 1, 0);
    g_tab_wiz_go_setup = tab_add("Set up", 16, 12, 9, W_BOLD, 0, 0, PAGE_CUSTOM, TA_WIZ_GO, 0, 1, 0);
    g_tab_wiz_go_use = tab_add("Use these folders", 16, 12, 9, W_BOLD, 0, 0, PAGE_CUSTOM, TA_WIZ_GO, 0, 1, 0);
    g_tab_wiz_cancel = tab_add("Cancel", 15, 12, 9, W_BOLD, 0, 2, PAGE_CUSTOM, TA_WIZ_CANCEL, 0, 1, 0);
    /* state */
    g_widgets_ready = 1;
    g_page = PAGE_GAME;
    g_extras_more = 0;
    g_btn_scroll = 0;
    g_capture_row = -1;
    g_reset_armed = 0;
    g_cache_armed = 0;
    g_log_open = 0;
    g_log_scroll = 0;
    g_focus = -1;
    {
        const char *gv = ini_get("gyro_sensitivity", "1");
        float gv2 = atof(gv);
        g_gyro = gv2 <= 0 ? 0 : gv2 < 0.25f ? 0.25f : gv2 > 4.0f ? 4.0f : gv2;
    }
    set_status(&g_st_extras, "Insert in the game changes these while you play.", C_MUTED);
    set_status(&g_st_pads, "Player 1 uses the first controller. In the game, Insert > Controls picks who has which controller.", C_MUTED);
    set_status(&g_st_debug, "Used the next time you press Play. Logs go in the report from Make a report.", C_MUTED);
    set_status(&g_st_buttons, "Click a key, then press the new key. Right-click a key to clear it.", C_MUTED);
    set_status(&g_st_friends, "Add a friend by their online name.", C_MUTED);
    set_status(&g_st_account, "New here? Choose a name and password, then Create account.", C_MUTED);
    if (g_fields[FLD_TROPHY].buf[0])
        set_status(&g_st_trophy, "Key saved. It is checked once your game is set up.", C_MUTED);
    else
        set_status(&g_st_trophy, "No key: trophies still unlock, without names", C_MUTED);
    set_state("Ready", C_MUTED);
    /* beta notice, until "Don't show this again" (as on PC) */
    g_beta_open = !g_set.beta_seen;
    g_beta_dont = 0;
    g_beta_prog = g_beta_open ? 0.0f : 1.0f;
    if (g_beta_open) beta_build();
    /* prebuild the static panels now, so the first frame does not hitch */
    panel_texture(PANEL_W, 104, "Game folder");
    panel_texture(PANEL_W, 366, "Settings");
    panel_texture(PANEL_W, 202, "Online");
    panel_texture(SIDE_W, 700, "Friends");
    panel_texture(PANEL_W, 198, "Controllers");
    panel_texture(PANEL_W, 176, "Touch controller");
    panel_texture(PANEL_W, 302, "Buttons");
    panel_texture(PANEL_W, 138, "Stats");
    panel_texture(PANEL_W, 240, "Stats");
    panel_texture(PANEL_W, 158, "Recording and reports");
    panel_texture(PANEL_W, 236, "Menus and trophies");
    panel_texture(PANEL_W, 220, "Logs");
    panel_texture(PANEL_W, 152, "Fixes");
    panel_texture(900, 520, "Game log");
    refresh_game_status(1);
    if (g_tab_play >= 0) g_tabs[g_tab_play].enabled = g_game_ready || g_game_warn;
    for (int i = 0; i < g_tabs_n; i++) {
        if (!g_tabs[i].is_page_tab) continue;
        Rect r = tab_hit_rect(i);
        LOGI("layout tab %d %s cx=%.1f cy=%.1f w=%.1f h=%.1f hit=%.1f,%.1f %.1fx%.1f",
             i, g_tabs[i].label, g_tabs[i].cx, g_tabs[i].cy, g_tabs[i].w, g_tabs[i].h,
             r.x, r.y, r.w, r.h);
    }
}
/* ---- transform + layout (one layout for drawing and hit-testing) ---- */
static void update_transform(void) {
    SDL_GetWindowSize(g_win, &g_winw, &g_winh);
    if (g_winw <= 0 || g_winh <= 0) return;
    float aspect = (float)g_winw / (float)g_winh;
    float fit = aspect >= (float)DW / DH * 0.8f
                    ? (g_winw / (float)DW < g_winh / (float)DH ? g_winw / (float)DW : g_winh / (float)DH)
                    : g_winw / (float)DW;
    float zoomed = fit * 1.18f;
    float maxw = g_winw / (float)DW;
    if (zoomed > maxw) zoomed = maxw;
    g_scale = zoomed > 0 ? zoomed : 1.0f;
    g_ox = (g_winw - DW * g_scale) / 2.0f;
    /* zoomed past fit-all: top-aligned, the page scrolls; otherwise centred */
    g_oy = (fit > 0 && g_scale > fit + 0.001f) ? 0.0f
           : (aspect >= (float)DW / DH * 0.8f ? (g_winh - DH * g_scale) / 2.0f : 0.0f);
    float vis = g_winh / g_scale;
    g_maxscroll = DH > vis ? DH - vis : 0;
    if (g_scroll > g_maxscroll) g_scroll = g_maxscroll;
    if (g_scroll < 0) g_scroll = 0;
}
/* SDL scales viewport origins along with the render scale. Viewport values are
   therefore in design units, while the window size and g_ox/g_oy are in window
   units. Account for the renderer's pixel size on high-DPI displays as well. */
static void set_design_view(void) {
    launcher_set_view(g_ren, g_winw, g_winh, g_scale, g_ox, g_oy, DW, DH);
}
static void window_to_design(float wx, float wy, float *x, float *y) {
    set_design_view();
    launcher_window_to_design(g_ren, wx, wy, g_scroll, x, y);
}
static float g_trophy_status_x = 0, g_trophy_status_w = 0;
static float g_ptr_x = 0, g_ptr_y = 0;
static float g_dbg_logs_y = 240, g_dbg_fixes_y = 472;
static void switch_layout_rect(Rect *r, const char *label, float x, float y) {
    *r = (Rect){x, y, 30 + measure_text(label, 13) + 10, 26};
}
static void layout_game(void) {
    float half = (PANEL_W - 40) / 2 - 10;
    float right = PANEL_X + 20 + half + 20;
    link_place_right(link_by_id(LINK_ANDROID_OPTIMIZE), PANEL_X + PANEL_W - 22, GRAPHICS_Y + 18);
    const int order[8] = {CB_RES, CB_DISPLAY, CB_FRAMERATE, CB_FRAMEGEN, CB_VSYNC, CB_UPSCALING, CB_LANGUAGE, CB_SAVEFILE};
    for (int i = 0; i < 8; i++) {
        Combo *c = combo_by_id(order[i]);
        float cx = (i % 2) ? right : PANEL_X + 20;
        float cy = GRAPHICS_Y + 44 + (i / 2) * 76;
        c->cellx = cx;
        c->celly = cy;
        c->rect = (Rect){cx, cy + 22, half, 28};
    }
    /* the Upscaler's detail list beside it (Quality or FSR 1's Sharpening), as on PC */
    Combo *up = combo_by_id(CB_UPSCALING);
    Combo *det = combo_by_id(CB_UPSCALE_DETAIL);
    det->detail_kind = !strcmp(g_set.upscaling, "fsr3") ? 1 : !strcmp(g_set.upscaling, "fsr1") ? 2 : 0;
    det->cellx = up->cellx;
    det->celly = up->celly;
    if (det->detail_kind == 1) {
        det->opts = QUALITY_OPTS; det->nopts = 4;
        det->cur = opts_find(QUALITY_OPTS, 4, g_set.upscaling_quality);
    } else if (det->detail_kind == 2) {
        det->opts = SHARPENING_OPTS; det->nopts = 5;
        det->cur = opts_find(SHARPENING_OPTS, 5, g_set.sharpening);
    }
    if (det->detail_kind) {
        float split = half * 11 / 20.0f;
        up->rect.w = split;
        det->rect = (Rect){up->cellx + split + 8, up->celly + 22, half - split - 8, 28};
    }
    /* save-file cell's rename tab, greyed while Main is chosen (as on PC) */
    if (g_tab_rename >= 0) {
        Combo *sv = combo_by_id(CB_SAVEFILE);
        tab_move_right(g_tab_rename, sv->cellx + half, sv->celly + 36);
        g_tabs[g_tab_rename].enabled = strcmp(g_set.save_file, "Main") != 0;
    }
    /* hints that follow the choices (Launcher.frame_rate_hint, simplified to the Android cells) */
    Combo *fr = combo_by_id(CB_FRAMERATE);
    Combo *fg = combo_by_id(CB_FRAMEGEN);
    Combo *us = combo_by_id(CB_UPSCALING);
    if (!strcmp(g_set.frame_rate, "30"))
        str_copy(fr->hint, sizeof(fr->hint), "Above 30 the game draws extra frames itself.");
    else
        str_copy(fr->hint, sizeof(fr->hint), "The game draws the extra frames itself, online too.");
    fr->hint_warn = 0;
    if (!strcmp(g_set.frame_gen, "off"))
        str_copy(fg->hint, sizeof(fg->hint), "Adds generated frames between the game's.");
    else if (!strcmp(g_set.frame_rate, "0"))
        str_copy(fg->hint, sizeof(fg->hint), "Adds frames between the game's own.");
    else {
        int base = atoi(g_set.frame_rate);
        if (base <= 0) base = 30;
        snprintf(fg->hint, sizeof(fg->hint), "Adds frames between the game's %d: %d fps or more.", base, base * 2);
    }
    fg->hint_warn = 0;
    if (!strcmp(g_set.upscaling, "off"))
        str_copy(us->hint, sizeof(us->hint), "Drawn at the Resolution, stretched to the window.");
    else
        str_copy(us->hint, sizeof(us->hint), "Sharper when the resolution is below your screen's.");
    us->hint_warn = 0;
    /* fields and the online row */
    g_fields[FLD_GAME].rect = (Rect){PANEL_X + 20, GAME_Y + 46, PANEL_W - 300, 30};
    g_fields[FLD_NAME].rect = (Rect){PANEL_X + 20, ONLINE_Y + 98, half, 30};
    g_fields[FLD_PASS].rect = (Rect){right, ONLINE_Y + 98, half, 30};
    g_online_rect = (Rect){PANEL_X + 20, ONLINE_Y + 44, 26, 26};
    combo_by_id(CB_DISCORD)->rect = (Rect){right + 130, ONLINE_Y + 40, half - 130, 28};
    Link *sp = link_by_id(LINK_SHOWPASS);
    str_copy(sp->text, sizeof(sp->text), g_fields[FLD_PASS].shown ? "Hide" : "Show");
    link_place_right(sp, right + half, ONLINE_Y + 84);
    /* friends side panel (drawn on every page, as on PC) */
    float fw = SIDE_W - 40 - (g_tab_addfriend >= 0 ? g_tabs[g_tab_addfriend].w : 0) - 14;
    g_fields[FLD_FRIEND].rect = (Rect){SIDE_X + 20, GAME_Y + 46, fw, 30};
}
static void layout_controls(void) {
    int i1 = inisw_by_key("pad_background"), i2 = inisw_by_key("mouse_create"), i3 = inisw_by_key("local_coop");
    float cy0 = GAME_Y;
    if (i1 >= 0) switch_layout_rect(&g_inisw[i1].rect, g_inisw[i1].def->label, PANEL_X + 20, cy0 + 44);
    if (i2 >= 0) switch_layout_rect(&g_inisw[i2].rect, g_inisw[i2].def->label, PANEL_X + 20, cy0 + 44 + 38);
    if (i3 >= 0) switch_layout_rect(&g_inisw[i3].rect, g_inisw[i3].def->label, PANEL_X + 20, cy0 + 44 + 76);
    float half = (PANEL_W - 40) / 2 - 10;
    float right = PANEL_X + 20 + half + 20;
    g_gyro_track = (Rect){right + 160, cy0 + 93, half - 160 - 60, 18};
    /* Touch controller panel between Controllers and Buttons */
    g_touch_y = GAME_Y + 210;
    {
        int itch = inisw_by_key("touch_pad");
        if (itch >= 0) switch_layout_rect(&g_inisw[itch].rect, g_inisw[itch].def->label, PANEL_X + 20, g_touch_y + 44);
    }
    combo_by_id(CB_TOUCH_LAYOUT)->rect = (Rect){right + 130, g_touch_y + 40, half - 130, 28};
    g_touch_track = (Rect){PANEL_X + 110, g_touch_y + 95, 220, 18};
    g_touch_size_track = (Rect){right + 70, g_touch_y + 95, 240, 18};
    g_touch_x_track = (Rect){PANEL_X + 110, g_touch_y + 145, 220, 18};
    g_touch_y_track = (Rect){right + 70, g_touch_y + 145, 240, 18};
    g_btn_panel_top = g_touch_y + 192 + 12;
    g_btn_panel_h = (GAME_Y + 700) - g_btn_panel_top;
    g_btn_list_rect = (Rect){PANEL_X + 14, g_btn_panel_top + 66, PANEL_W - 28, g_btn_panel_h - 104};
    Link *rs = link_by_id(LINK_RESET);
    if (g_reset_armed) { str_copy(rs->text, sizeof(rs->text), "Reset everything? Click again"); rs->col = C_ERROR; }
    else { str_copy(rs->text, sizeof(rs->text), "Reset to defaults"); rs->col = C_LINK; }
    link_place_right(rs, PANEL_X + PANEL_W - 20, g_btn_panel_top + 21);
}
static void layout_extras(void) {
    float x = PANEL_X;
    float counterY = GAME_Y;
    g_ex_counter_y = counterY;
    float main_rows = 2;
    float more_rows = 3;
    g_ex_counter_h = 44 + main_rows * 34 + 26 + (g_extras_more ? more_rows * 34 : 0);
    float column_w = (PANEL_W - 40) / 3.0f;
    for (int i = 0; i < N_INI_SW; i++) {
        const IniSwDef *d = &INI_SW_DEFS[i];
        if (d->page != PAGE_EXTRAS) continue;
        if (d->group == 1) {
            int idx = -1, cnt = 0;
            for (int j = 0; j < N_INI_SW; j++) if (INI_SW_DEFS[j].page == PAGE_EXTRAS && INI_SW_DEFS[j].group == 1 && j < i) cnt++;
            idx = cnt;
            float cx = x + 20 + (idx % 3) * column_w;
            float cy = counterY + 44 + main_rows * 34 + (idx / 3) * 34;
            switch_layout_rect(&g_inisw[i].rect, d->label, cx, cy);
        } else if (!strcmp(d->key, "show_fps") || !strcmp(d->key, "show_frame_times") || !strcmp(d->key, "show_fps_graph") ||
                   !strcmp(d->key, "show_gpu") || !strcmp(d->key, "show_cpu") || !strcmp(d->key, "show_ram")) {
            int idx = 0;
            for (int j = 0; j < i; j++) if (INI_SW_DEFS[j].page == PAGE_EXTRAS && INI_SW_DEFS[j].group == 0 && INI_SW_DEFS[j].key[0] == 's') idx++;
            /* counter main items are the first six group-0 entries in table order */
            static const char *counter_main[6] = {"show_fps", "show_frame_times", "show_fps_graph", "show_gpu", "show_cpu", "show_ram"};
            idx = -1;
            for (int k = 0; k < 6; k++) if (!strcmp(counter_main[k], d->key)) idx = k;
            if (idx >= 0) {
                float cx = x + 20 + (idx % 3) * column_w;
                float cy = counterY + 44 + (idx / 3) * 34;
                switch_layout_rect(&g_inisw[i].rect, d->label, cx, cy);
            }
        }
    }
    Link *more = link_by_id(LINK_MORE);
    str_copy(more->text, sizeof(more->text), g_extras_more ? "Fewer items" : "More items (8)");
    link_place_right(more, x + PANEL_W - 22, counterY + 18);
    float ry = counterY + g_ex_counter_h + 12;
    g_ex_rec_y = ry;
    float half = (PANEL_W - 40) / 2 - 10;
    float right = x + 20 + half + 20;
    int irec = inisw_by_key("recording"), igen = inisw_by_key("record_generated");
    int ibug = inisw_by_key("bug_report"), ipic = inisw_by_key("report_picture");
    if (irec >= 0) switch_layout_rect(&g_inisw[irec].rect, g_inisw[irec].def->label, x + 20, ry + 44);
    if (igen >= 0) switch_layout_rect(&g_inisw[igen].rect, g_inisw[igen].def->label, x + 50, ry + 44 + 34);
    if (ibug >= 0) switch_layout_rect(&g_inisw[ibug].rect, g_inisw[ibug].def->label, right, ry + 44);
    if (ipic >= 0) switch_layout_rect(&g_inisw[ipic].rect, g_inisw[ipic].def->label, right, ry + 44 + 34);
    float gy = ry + 158 + 12;
    g_ex_gy = gy;
    int itr = inisw_by_key("trophies"), isav = inisw_by_key("save_chooser"), imut = inisw_by_key("mute_unfocused");
    float cy = gy + 44;
    if (itr >= 0) switch_layout_rect(&g_inisw[itr].rect, g_inisw[itr].def->label, x + 20, cy);
    cy += 34;
    if (isav >= 0) switch_layout_rect(&g_inisw[isav].rect, g_inisw[isav].def->label, x + 20, cy);
    cy += 34 + 18;
    if (imut >= 0) switch_layout_rect(&g_inisw[imut].rect, g_inisw[imut].def->label, x + 20, cy);
    cy += 34;
    float trophy_y = cy + 4;
    g_ex_trophy_y = trophy_y;
    float labelw = measure_text("Trophy key", 13);
    float field_x = x + 20 + labelw + 14;
    g_fields[FLD_TROPHY].rect = (Rect){field_x, trophy_y, 270, 28};
    Link *ts = link_by_id(LINK_TROPHY_SHOW);
    str_copy(ts->text, sizeof(ts->text), g_fields[FLD_TROPHY].shown ? "Hide" : "Show");
    link_place_left(ts, field_x + 270 + 12, trophy_y + 14);
    if (g_tab_savetrophy >= 0) tab_move_left(g_tab_savetrophy, field_x + 270 + 62, trophy_y + 14);
    g_trophy_status_x = g_tab_savetrophy >= 0 ? tab_right(g_tab_savetrophy) + 16 : field_x + 400;
    g_trophy_status_w = (x + PANEL_W - 22) - g_trophy_status_x;
    if (g_trophy_status_w < 40) g_trophy_status_w = 40;
    combo_by_id(CB_MENULOOK)->rect = (Rect){right, gy + 64, half, 28};
    str_copy(combo_by_id(CB_MENULOOK)->hint, sizeof(combo_by_id(CB_MENULOOK)->hint),
             "The look of the Insert menu and the stats.");
    (void)main_rows;
}
static void layout_debug(void) {
    int logs_order[4] = {0, 1, 2, 5};
    int fixes_order[5] = {6, 3, 4, 7, 8};
    g_dbg_logs_y = GAME_Y;
    for (int i = 0; i < 4; i++) {
        int di = logs_order[i];
        switch_layout_rect(&g_diagsw[di].rect, DIAG[di].title, PANEL_X + 20, g_dbg_logs_y + 44 + i * 34);
    }
    int ieff = inisw_by_key("effect_capture");
    if (ieff >= 0) switch_layout_rect(&g_inisw[ieff].rect, g_inisw[ieff].def->label, PANEL_X + 20, g_dbg_logs_y + 44 + 4 * 34);
    g_dbg_fixes_y = g_dbg_logs_y + 220 + 12;
    for (int i = 0; i < 5; i++) {
        int di = fixes_order[i];
        switch_layout_rect(&g_diagsw[di].rect, DIAG[di].title, PANEL_X + 20, g_dbg_fixes_y + 44 + i * 34);
    }
    Link *cc = link_by_id(LINK_CLEAR_CACHE);
    if (g_cache_armed) { str_copy(cc->text, sizeof(cc->text), "Press again to delete the cache"); cc->col = C_ERROR; }
    else { str_copy(cc->text, sizeof(cc->text), "Clear shader cache"); cc->col = C_LINK; }
    link_place_right(cc, PANEL_X + PANEL_W - 22, g_dbg_fixes_y + 18);
}
static void layout_bar(void) {
    if (g_tab_play >= 0) g_tabs[g_tab_play].enabled = g_game_ready || g_game_warn;
    float cy = BAR_Y + 28;
    Link *d = link_by_id(LINK_BAR_DISCORD);
    Link *r = link_by_id(LINK_BAR_REPORT);
    Link *l = link_by_id(LINK_BAR_SHOWLOG);
    Link *s = link_by_id(LINK_BAR_SHORTCUT);
    str_copy(l->text, sizeof(l->text), g_log_open ? "Hide log" : "Show log");
    link_place_right(d, DW - 28, cy);
    link_place_right(r, d->rect.x - 18, cy);
    link_place_right(l, r->rect.x - 18, cy);
    link_place_right(s, l->rect.x - 18, cy);
}
static void layout_log_overlay(void) {
    g_log_close_rect = (Rect){140 + 900 - 14 - g_closebtn_w, 250 + 10, g_closebtn_w, g_closebtn_h};
    link_place_right(link_by_id(LINK_OPEN_LOGFILE), 140 + 900 - 22 - 44, 250 + 21);
    if (g_reset_armed && SDL_GetTicks() - g_reset_arm_at > 4000) g_reset_armed = 0;
    if (g_cache_armed && SDL_GetTicks() - g_cache_arm_at > 4000) g_cache_armed = 0;
}
static void layout_all(void) {
    update_transform();
    layout_game();
    layout_controls();
    layout_extras();
    layout_debug();
    layout_bar();
    layout_log_overlay();
    layout_wizard();
}
/* ---- drawing helpers ---- */
static void draw_set_color(Color c) { SDL_SetRenderDrawColor(g_ren, (Uint8)c.r, (Uint8)c.g, (Uint8)c.b, (Uint8)c.a); }
static void fill_rect_d(Rect r, Color c) {
    SDL_FRect fr = {r.x, DY(r.y), r.w, r.h};
    draw_set_color(c);
    SDL_RenderFillRect(g_ren, &fr);
}
static void stroke_rect_d(Rect r, Color c, float lw) {
    fill_rect_d((Rect){r.x, r.y, r.w, lw}, c);
    fill_rect_d((Rect){r.x, r.y + r.h - lw, r.w, lw}, c);
    fill_rect_d((Rect){r.x, r.y, lw, r.h}, c);
    fill_rect_d((Rect){r.x + r.w - lw, r.y, lw, r.h}, c);
}
static void blit_d(SDL_Texture *tex, float x, float y, float w, float h) {
    if (!tex) return;
    SDL_FRect fr = {x, DY(y), w, h};
    SDL_RenderTexture(g_ren, tex, NULL, &fr);
}
static float dtext(float x, float y, const char *t, int size, int weight, Color c) {
    return draw_text_tex(x, DY(y), t, size, weight, c);
}
static float dtext_mid(float x, float cy, const char *t, int size, int weight, Color c) {
    float cap = cap_height(size);
    return draw_text_tex(x, DY(cy) - cap / 2, t, size, weight, c);
}
static void dpara(float x, float y, const char *text, int size, int weight, Color col, float maxw) {
    static char lines[24][160];
    int n = wrap_lines(text, size, weight, maxw, lines, 24);
    float step = size * 1.35f;
    for (int i = 0; i < n; i++) dtext(x, y + i * step, lines[i], size, weight, col);
}
static float dpara_centred(float cx, float y, const char *text, int size, int weight, Color col, float maxw) {
    static char lines[24][160];
    int n = wrap_lines(text, size, weight, maxw, lines, 24);
    float step = size * 1.35f;
    for (int i = 0; i < n; i++) {
        float tw = measure_text(lines[i], size);
        dtext(cx - tw / 2, y + i * step, lines[i], size, weight, col);
    }
    return n * step;
}
static void draw_dot(float cx, float cy, float size, Color c) {
    if (!g_tex_dot) return;
    SDL_SetTextureColorMod(g_tex_dot, (Uint8)c.r, (Uint8)c.g, (Uint8)c.b);
    blit_d(g_tex_dot, cx - size / 2, cy - size / 2, size, size);
    SDL_SetTextureColorMod(g_tex_dot, 255, 255, 255);
}
static void draw_field(Field *f) {
    int focused = g_focus == f->id;
    fill_rect_d(f->rect, C_FIELD);
    stroke_rect_d(f->rect, focused ? C_LIME : C_FIELD_EDGE, focused ? 2 : 1);
    char disp[640];
    if (f->hidden && !f->shown) {
        /* one bullet per codepoint */
        int count = 0;
        const char *p = f->buf;
        while (utf8_next(&p)) count++;
        if (count > 200) count = 200;
        disp[0] = 0;
        for (int i = 0; i < count; i++) utf8_append(disp, sizeof(disp), 0x2022);
    } else {
        str_copy(disp, sizeof(disp), f->buf);
    }
    float maxw = f->rect.w - 16;
    float asc, desc;
    font_vmetrics(13, &asc, &desc);
    /* show the tail if the text is too long (as a scrolling entry does) */
    int trimmed_cps = 0;
    while (measure_text(disp, 13) > maxw && disp[0]) {
        const char *p = disp;
        utf8_next(&p);
        memmove(disp, p, strlen(p) + 1);
        trimmed_cps++;
    }
    float ty = f->rect.y + (f->rect.h - (asc + desc)) / 2;
    dtext(f->rect.x + 8, ty, disp, 13, W_MEDIUM, C_TEXT);
    if (focused && ((SDL_GetTicks() / 500) % 2 == 0)) {
        /* caret after the codepoint at the cursor (masked: bullets) */
        int want = f->cursor - trimmed_cps;
        if (want < 0) want = 0;
        char pre[640];
        pre[0] = 0;
        const char *p = disp;
        int done = 0;
        while (done < want) {
            const char *q = p;
            int cp = utf8_next(&q);
            if (!cp) break;
            utf8_append(pre, sizeof(pre), cp);
            p = q;
            done++;
        }
        float cxp = f->rect.x + 8 + measure_text(pre, 13);
        fill_rect_d((Rect){cxp, f->rect.y + 5, 2, f->rect.h - 10}, C_TEXT);
    }
}
static void draw_combo(Combo *c) {
    if (c->nopts <= 0) return;
    int open_here = g_popup.open && g_popup.kind == 0 && g_popup.combo_id == c->id;
    fill_rect_d(c->rect, C_FIELD);
    stroke_rect_d(c->rect, open_here ? C_LIME : C_FIELD_EDGE, open_here ? 2 : 1);
    const char *label = c->opts[c->cur].label;
    char fitted[256];
    fit_text(fitted, sizeof(fitted), label, c->rect.w - 40, 13);
    dtext_mid(c->rect.x + 8, c->rect.y + c->rect.h / 2, fitted, 13, W_MEDIUM, C_TEXT);
    if (g_tex_tri) {
        SDL_SetTextureColorMod(g_tex_tri, (Uint8)C_LIME.r, (Uint8)C_LIME.g, (Uint8)C_LIME.b);
        float cy = c->rect.y + c->rect.h / 2;
        blit_d(g_tex_tri, c->rect.x + c->rect.w - 22, cy - 5, 14, 10);
        SDL_SetTextureColorMod(g_tex_tri, 255, 255, 255);
    }
}
static void draw_switch_at(Rect r, const char *label, int on, int disabled) {
    SDL_Texture *tex = on ? g_tex_check_on : g_tex_check_off;
    if (tex) blit_d(tex, r.x, r.y, 22, 22);
    dtext_mid(r.x + 30, r.y + 11, label, 13, W_MEDIUM, disabled ? C_MUTED : C_TEXT);
}
static int g_hover_tab = -1, g_press_tab = -1;
static void draw_tab_idx(int i, float extra_dy, int apply_scroll) {
    if (i < 0 || i >= g_tabs_n) return;
    Tab *t = &g_tabs[i];
    int state = 0;
    if (!t->enabled) state = 2;
    else if (g_press_tab == i || g_hover_tab == i) state = 1;
    else if (t->is_page_tab && t->arg == g_page) state = 1;
    TabTex tt = t->tex[state];
    if (!tt.tex) return;
    float w = tt.tw * t->scale_cur, h = tt.th * t->scale_cur;
    float cy = t->cy + extra_dy - (apply_scroll ? g_scroll : 0);
    blit_rot_c(tt.tex, t->cx, cy, w, h, t->tilt);
}
static void draw_link(Link *l) {
    dtext_mid(l->rect.x + 2, l->rect.y + l->rect.h / 2, l->text, 13, W_SEMIBOLD, l->col);
}
static void draw_linear_slider(Rect track, float pos, const char *value_text) {
    float x = track.x, cy = track.y + track.h / 2, w = track.w;
    float kx = x + clampf(pos, 0, 1) * w;
    fill_rect_d((Rect){x, cy - 4, w, 8}, C_FIELD_EDGE);
    fill_rect_d((Rect){x, cy - 4, kx - x > 0 ? kx - x : 0, 8}, C_LIME);
    draw_dot(kx, cy, 24, C_LIME);
    draw_dot(kx, cy, 17, RGB(255, 255, 255));
    dtext_mid(x + w + 18, cy, value_text, 13, W_SEMIBOLD, C_TEXT);
}
static Rect touch_track_by_id(int id) {
    switch (id) {
        case 1: return g_touch_track;
        case 2: return g_touch_size_track;
        case 3: return g_touch_x_track;
        case 4: return g_touch_y_track;
        default: return (Rect){0, 0, 0, 0};
    }
}
static void touch_setting_drag_to(int id, float x) {
    Rect track = touch_track_by_id(id);
    float pos = (x - track.x) / (track.w > 0 ? track.w : 1);
    pos = clampf(pos, 0, 1);
    if (id == 1) g_set.touch_opacity = (int)roundf(pos * 100);
    else if (id == 2) g_set.touch_scale = 50 + (int)roundf(pos * 100);
    else if (id == 3) g_set.touch_x = -260 + (int)roundf(pos * 520);
    else if (id == 4) g_set.touch_y = -160 + (int)roundf(pos * 320);
}
static void touch_setting_save(int id) {
    char value[24];
    const char *key = NULL;
    int number = 0;
    if (id == 1) { key = "touch_pad_opacity"; number = g_set.touch_opacity; }
    else if (id == 2) { key = "touch_pad_scale"; number = g_set.touch_scale; }
    else if (id == 3) { key = "touch_pad_x"; number = g_set.touch_x; }
    else if (id == 4) { key = "touch_pad_y"; number = g_set.touch_y; }
    if (!key) return;
    snprintf(value, sizeof(value), "%d", number);
    ini_set(key, value);
    set_status(&g_st_pads, "Saved.", C_GOOD);
    log_line("Setting %s = %s", key, value);
}
static void draw_gyro(void) {
    float x = g_gyro_track.x, cy = g_gyro_track.y + g_gyro_track.h / 2, w = g_gyro_track.w;
    float pos = gyro_pos();
    float kx = x + pos * w;
    fill_rect_d((Rect){x, cy - 4, w, 8}, C_FIELD_EDGE);
    fill_rect_d((Rect){x, cy - 4, kx - x > 0 ? kx - x : 0, 8}, C_LIME);
    draw_dot(kx, cy, 24, C_LIME);
    draw_dot(kx, cy, 17, RGB(255, 255, 255));
    char buf[32];
    if (g_gyro <= 0) str_copy(buf, sizeof(buf), "Off");
    else snprintf(buf, sizeof(buf), "%.2fx", g_gyro);
    dtext_mid(x + w + 18, cy, buf, 13, W_SEMIBOLD, C_TEXT);
}
/* ---- pages ---- */
static void draw_game_page(void) {
    blit_d(panel_texture(PANEL_W, 104, "Game folder"), PANEL_X, GAME_Y, PANEL_W, 104);
    draw_field(&g_fields[FLD_GAME]);
    if (g_tag_tex && g_tag_w > 0) {
        float cx = PANEL_X + 16 + g_tag_w / 2, cy = GAME_Y + 84 + g_tag_h / 2;
        blit_rot_c(g_tag_tex, cx, DY(cy), g_tag_w, g_tag_h, -2.0);
    }
    blit_d(panel_texture(PANEL_W, 366, "Settings"), PANEL_X, GRAPHICS_Y, PANEL_W, 366);
    draw_link(link_by_id(LINK_ANDROID_OPTIMIZE));
    const int order[8] = {CB_RES, CB_DISPLAY, CB_FRAMERATE, CB_FRAMEGEN, CB_VSYNC, CB_UPSCALING, CB_LANGUAGE, CB_SAVEFILE};
    for (int i = 0; i < 8; i++) {
        Combo *c = combo_by_id(order[i]);
        dtext(c->cellx, c->celly, c->title, 13, W_MEDIUM, C_TEXT);
        draw_combo(c);
        char fitted[256];
        fit_text(fitted, sizeof(fitted), c->hint, c->rect.w > 8 ? c->rect.w - 4 : c->rect.w, 12);
        dtext(c->cellx + 2, c->celly + 54, fitted, 12, W_REGULAR, c->hint_warn ? C_WARN : C_MUTED);
    }
    Combo *det = combo_by_id(CB_UPSCALE_DETAIL);
    if (det->detail_kind) draw_combo(det);
    blit_d(panel_texture(PANEL_W, 202, "Online"), PANEL_X, ONLINE_Y, PANEL_W, 202);
    SDL_Texture *online_tex = g_set.online ? g_tex_check_on : g_tex_check_off;
    if (online_tex) blit_d(online_tex, g_online_rect.x, g_online_rect.y, 22, 22);
    dtext_mid(g_online_rect.x + 30, g_online_rect.y + 11, "Play online on the LBPPC server", 13, W_MEDIUM, C_TEXT);
    {
        float right = PANEL_X + 20 + ((PANEL_W - 40) / 2 - 10) + 20;
        dtext(right, ONLINE_Y + 45, "Discord status", 13, W_MEDIUM, C_TEXT);
    }
    draw_combo(combo_by_id(CB_DISCORD));
    dtext(PANEL_X + 20, ONLINE_Y + 76, "Online name", 13, W_MEDIUM, C_TEXT);
    dtext(PANEL_X + 20 + ((PANEL_W - 40) / 2 - 10) + 20, ONLINE_Y + 76, "Password", 13, W_MEDIUM, C_TEXT);
    draw_field(&g_fields[FLD_NAME]);
    draw_field(&g_fields[FLD_PASS]);
    draw_link(link_by_id(LINK_SHOWPASS));
    {
        char fitted[320];
        fit_text(fitted, sizeof(fitted),
                 "3 to 16 letters, digits, - or _, and a password of 8 or more characters. Only your friends can join your game.",
                 PANEL_W - 48, 12);
        dtext(PANEL_X + 22, ONLINE_Y + 134, fitted, 12, W_REGULAR, C_MUTED);
    }
    /* account status paragraph to the right of the buttons */
    if (g_tab_signin >= 0) {
        float sx = tab_right(g_tab_signin) + 18;
        float sh = paragraph_height(g_st_account.text, 12, 430, 1.35f);
        dpara(sx, ONLINE_Y + 174 - sh / 2, g_st_account.text, 12, W_REGULAR, g_st_account.col, 430);
    }
    for (int i = 0; i < g_tabs_n; i++)
        if (g_tabs[i].pagevis == PAGE_GAME) draw_tab_idx(i, 0, 1);
}
static int name_valid(const char *s) {
    size_t n = strlen(s);
    if (n < 3 || n > 16) return 0;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (!isalnum(c) && c != '-' && c != '_') return 0;
    }
    return 1;
}
static void draw_friends(void) {
    blit_d(panel_texture(SIDE_W, 700, "Friends"), SIDE_X, GAME_Y, SIDE_W, 700);
    draw_field(&g_fields[FLD_FRIEND]);
    draw_tab_idx(g_tab_addfriend, 0, 1);
    dpara(SIDE_X + 21, GAME_Y + 84, g_st_friends.text, 12, W_REGULAR, g_st_friends.col, SIDE_W - 42);
    fill_rect_d((Rect){SIDE_X + 14, GAME_Y + 112, SIDE_W - 28, 700 - 206}, C_LISTBG);
    const char *msg;
    if (name_valid(g_fields[FLD_NAME].buf) && strlen(g_fields[FLD_PASS].buf) >= 8)
        msg = "Friends sign in arrives with the full game build.";
    else
        msg = "Create an account (Online, on the left) and your friends show here: requests to answer, friends, and requests you sent.";
    dpara_centred(SIDE_X + SIDE_W / 2.0f, GAME_Y + 112 + 40, msg, 12, W_REGULAR, C_MUTED, SIDE_W - 68);
    {
        const char *bt = "Find people to play with, get help and hear about updates:";
        float bh = paragraph_height(bt, 12, SIDE_W - 42, 1.35f);
        dpara(SIDE_X + 21, GAME_Y + 700 - 72 - bh / 2, bt, 12, W_REGULAR, C_MUTED, SIDE_W - 42);
    }
    draw_tab_idx(g_tab_joindiscord, 0, 1);
}
static void draw_controls_page(void) {
    float cy0 = GAME_Y;
    blit_d(panel_texture(PANEL_W, 198, "Controllers"), PANEL_X, cy0, PANEL_W, 198);
    int i1 = inisw_by_key("pad_background"), i2 = inisw_by_key("mouse_create"), i3 = inisw_by_key("local_coop");
    if (i1 >= 0) draw_switch_at(g_inisw[i1].rect, g_inisw[i1].def->label, g_inisw[i1].on, 0);
    if (i2 >= 0) draw_switch_at(g_inisw[i2].rect, g_inisw[i2].def->label, g_inisw[i2].on, 0);
    if (i3 >= 0) draw_switch_at(g_inisw[i3].rect, g_inisw[i3].def->label, g_inisw[i3].on, 0);
    if (g_set.online && i2 >= 0) {
        dpara(PANEL_X + 215, g_inisw[i2].rect.y - 5,
              "Online: new, tell us if co-op goes out of step", 12, W_REGULAR, C_WARN, 182);
    }
    if (i3 >= 0) {
        const char *hint = g_inisw[i3].on
                               ? "Up to 4 players: press Options / Start or PS / Guide on another controller in the game to join."
                               : "One player: nobody can join, and any controller plays as player 1.";
        dpara(PANEL_X + 215, g_inisw[i3].rect.y - 5, hint, 12, W_REGULAR, C_MUTED, PANEL_W - 235);
    }
    dpara(PANEL_X + 22, cy0 + 198 - 42, g_st_pads.text, 12, W_REGULAR, g_st_pads.col, PANEL_W - 44);
    float half = (PANEL_W - 40) / 2 - 10;
    float right = PANEL_X + 20 + half + 20;
    dtext(right, cy0 + 83, "Motion sensitivity", 13, W_MEDIUM, C_TEXT);
    draw_gyro();
    /* Touch controller panel */
    blit_d(panel_texture(PANEL_W, 192, "Touch controller"), PANEL_X, g_touch_y, PANEL_W, 192);
    {
        int itch = inisw_by_key("touch_pad");
        if (itch >= 0) draw_switch_at(g_inisw[itch].rect, g_inisw[itch].def->label, g_inisw[itch].on, 0);
        float right2 = PANEL_X + 20 + ((PANEL_W - 40) / 2 - 10) + 20;
        dtext(right2, g_touch_y + 45, "Layout", 13, W_MEDIUM, C_TEXT);
        draw_combo(combo_by_id(CB_TOUCH_LAYOUT));
        dtext(PANEL_X + 20, g_touch_y + 96, "Opacity", 13, W_MEDIUM, C_TEXT);
        char value[16];
        snprintf(value, sizeof(value), "%d%%", g_set.touch_opacity);
        draw_linear_slider(g_touch_track, g_set.touch_opacity / 100.0f, value);
        dtext(right2, g_touch_y + 96, "Size", 13, W_MEDIUM, C_TEXT);
        snprintf(value, sizeof(value), "%d%%", g_set.touch_scale);
        draw_linear_slider(g_touch_size_track, (g_set.touch_scale - 50) / 100.0f, value);
        dtext(PANEL_X + 20, g_touch_y + 146, "Position X", 13, W_MEDIUM, C_TEXT);
        snprintf(value, sizeof(value), "%+d", g_set.touch_x);
        draw_linear_slider(g_touch_x_track, (g_set.touch_x + 260) / 520.0f, value);
        dtext(right2, g_touch_y + 146, "Position Y", 13, W_MEDIUM, C_TEXT);
        snprintf(value, sizeof(value), "%+d", g_set.touch_y);
        draw_linear_slider(g_touch_y_track, (g_set.touch_y + 160) / 320.0f, value);
    }
    float by = g_btn_panel_top;
    blit_d(panel_texture(PANEL_W, (int)g_btn_panel_h, "Buttons"), PANEL_X, by, PANEL_W, g_btn_panel_h);
    draw_link(link_by_id(LINK_RESET));
    dtext(PANEL_X + 26, by + 46, "Game button", 12, W_SEMIBOLD, C_MUTED);
    dtext(PANEL_X + 14 + 250, by + 46, "Key", 12, W_SEMIBOLD, C_MUTED);
    dtext(PANEL_X + 14 + 410, by + 46, "Second key", 12, W_SEMIBOLD, C_MUTED);
    dtext(PANEL_X + 14 + 580, by + 46, "Controller", 12, W_SEMIBOLD, C_MUTED);
    /* the bindings list */
    Rect lr = g_btn_list_rect;
    fill_rect_d(lr, C_LISTBG);
    SDL_Rect clip;
    clip.x = (int)lr.x; clip.y = (int)DY(lr.y); clip.w = (int)lr.w; clip.h = (int)lr.h;
    SDL_SetRenderClipRect(g_ren, &clip);
    const int cols[3] = {250, 410, 580};
    for (int i = 0; i < 30; i++) {
        float rowTop = lr.y + 6 + i * 36 - g_btn_scroll;
        if (rowTop + 36 < lr.y || rowTop > lr.y + lr.h) continue;
        if (i % 2 == 1) fill_rect_d((Rect){lr.x, rowTop - 2, lr.w, 34}, RGB(20, 26, 43));
        float lw = dtext_mid(lr.x + 12, rowTop + 16, ACTIONS[i].label, 13, W_SEMIBOLD, C_TEXT);
        if (ACTIONS[i].hint[0])
            dtext_mid(lr.x + 12 + lw + 8, rowTop + 16, ACTIONS[i].hint, 12, W_REGULAR, C_MUTED);
        for (int slot = 0; slot < 2; slot++) {
            int capturing = g_capture_row == i && g_capture_slot == slot;
            if (slot == 1 && g_bind[i].nkeys == 0 && !capturing) continue;
            Rect cell = {lr.x + cols[slot], rowTop + 2, 150, 26};
            fill_rect_d(cell, C_FIELD);
            stroke_rect_d(cell, capturing ? C_ORANGE : C_FIELD_EDGE, capturing ? 2 : 1);
            char txt[64];
            Color tc;
            if (capturing) { str_copy(txt, sizeof(txt), "Press a key..."); tc = C_ORANGE; }
            else if (slot < g_bind[i].nkeys) { key_label_of(g_bind[i].keys[slot], txt, sizeof(txt)); tc = C_TEXT; }
            else { str_copy(txt, sizeof(txt), "Add"); tc = C_MUTED; }
            float asc, desc;
            font_vmetrics(13, &asc, &desc);
            float tw = measure_text(txt, 13);
            dtext(cell.x + (cell.w - tw) / 2, cell.y + (cell.h - (asc + desc)) / 2, txt, 13, W_MEDIUM, tc);
        }
        if (is_stick_output(ACTIONS[i].output)) {
            dtext_mid(lr.x + cols[2] + 6, rowTop + 16, "The stick itself", 12, W_REGULAR, C_MUTED);
        } else {
            Rect cell = {lr.x + cols[2], rowTop + 2, 170, 26};
            fill_rect_d(cell, C_FIELD);
            stroke_rect_d(cell, C_FIELD_EDGE, 1);
            const char *plab = g_bind[i].npad ? pad_label_of(g_bind[i].pad[0]) : "None";
            dtext_mid(cell.x + 8, rowTop + 16, plab, 13, W_MEDIUM, C_TEXT);
            if (g_tex_tri) {
                SDL_SetTextureColorMod(g_tex_tri, (Uint8)C_LIME.r, (Uint8)C_LIME.g, (Uint8)C_LIME.b);
                blit_d(g_tex_tri, cell.x + cell.w - 20, rowTop + 10, 14, 10);
                SDL_SetTextureColorMod(g_tex_tri, 255, 255, 255);
            }
        }
    }
    SDL_SetRenderClipRect(g_ren, NULL);
    {
        char fitted[320];
        fit_text(fitted, sizeof(fitted), g_st_buttons.text, PANEL_W - 48, 12);
        dtext_mid(PANEL_X + 20, by + g_btn_panel_h - 22, fitted, 12, W_REGULAR, g_st_buttons.col);
    }
}
static void draw_extras_page(void) {
    float x = PANEL_X;
    float counterY = g_ex_counter_y;
    float used_h = g_ex_counter_h;
    blit_d(panel_texture(PANEL_W, (int)used_h, "Stats"), x, counterY, PANEL_W, used_h);
    for (int i = 0; i < N_INI_SW; i++) {
        const IniSwDef *d = &INI_SW_DEFS[i];
        if (d->page != PAGE_EXTRAS) continue;
        if (d->group == 1 && !g_extras_more) continue;
        int disabled = !strcmp(d->key, "record_generated") && record_generated_reason() != NULL;
        draw_switch_at(g_inisw[i].rect, d->label, g_inisw[i].on, disabled);
    }
    draw_link(link_by_id(LINK_MORE));
    {
        char fitted[320];
        fit_text(fitted, sizeof(fitted), "Their corner, size and layout: in the game, Insert > Stats.", PANEL_W - 48, 12);
        dtext_mid(x + 22, counterY + used_h - 22, fitted, 12, W_REGULAR, C_MUTED);
    }
    float ry = g_ex_rec_y;
    blit_d(panel_texture(PANEL_W, 158, "Recording and reports"), x, ry, PANEL_W, 158);
    int irec = inisw_by_key("recording"), igen = inisw_by_key("record_generated");
    int ibug = inisw_by_key("bug_report"), ipic = inisw_by_key("report_picture");
    if (irec >= 0) draw_switch_at(g_inisw[irec].rect, g_inisw[irec].def->label, g_inisw[irec].on, 0);
    if (igen >= 0) draw_switch_at(g_inisw[igen].rect, g_inisw[igen].def->label, g_inisw[igen].on,
                                  record_generated_reason() != NULL);
    if (ibug >= 0) draw_switch_at(g_inisw[ibug].rect, g_inisw[ibug].def->label, g_inisw[ibug].on, 0);
    if (ipic >= 0) draw_switch_at(g_inisw[ipic].rect, g_inisw[ipic].def->label, g_inisw[ipic].on, 0);
    float half = (PANEL_W - 40) / 2 - 10;
    float right = x + 20 + half + 20;
    dpara(x + 22, ry + 44 + 68 + 4, "Ticking only turns the F9 key on. Videos are saved in LBPPC's user folder.",
          12, W_REGULAR, C_MUTED, half - 8);
    dpara(right + 2, ry + 44 + 68 + 4, "Saved on this PC; nothing is sent. The picture shows what is on screen.",
          12, W_REGULAR, C_MUTED, half - 8);
    float gy = g_ex_gy;
    blit_d(panel_texture(PANEL_W, 236, "Menus and trophies"), x, gy, PANEL_W, 236);
    int itr = inisw_by_key("trophies"), isav = inisw_by_key("save_chooser"), imut = inisw_by_key("mute_unfocused");
    if (itr >= 0) draw_switch_at(g_inisw[itr].rect, g_inisw[itr].def->label, g_inisw[itr].on, 0);
    if (isav >= 0) {
        draw_switch_at(g_inisw[isav].rect, g_inisw[isav].def->label, g_inisw[isav].on, 0);
        char fitted[256];
        fit_text(fitted, sizeof(fitted), "A list to pick from when the game asks which save to use.", half - 32, 12);
        dtext(x + 52, g_inisw[isav].rect.y + 34 - 12, fitted, 12, W_REGULAR, C_MUTED);
    }
    if (imut >= 0) draw_switch_at(g_inisw[imut].rect, g_inisw[imut].def->label, g_inisw[imut].on, 0);
    float trophy_y = g_ex_trophy_y;
    dtext(x + 20, trophy_y + 5, "Trophy key", 13, W_MEDIUM, C_TEXT);
    draw_field(&g_fields[FLD_TROPHY]);
    draw_link(link_by_id(LINK_TROPHY_SHOW));
    draw_tab_idx(g_tab_savetrophy, 0, 1);
    {
        char fitted[256];
        fit_text(fitted, sizeof(fitted), g_st_trophy.text, g_trophy_status_w, 12);
        dtext_mid(g_trophy_status_x, trophy_y + 14, fitted, 12, W_REGULAR, g_st_trophy.col);
    }
    {
        char fitted[512];
        fit_text(fitted, sizeof(fitted),
                 "Your own PS4's trophy key, as shadPS4 uses (32 hex digits): it gives trophies their names. LBPPC never ships it or asks for it online.",
                 PANEL_W - 48, 12);
        dtext(x + 22, trophy_y + 38, fitted, 12, W_REGULAR, C_MUTED);
    }
    dtext(right, gy + 42, "In-game menu look", 13, W_MEDIUM, C_TEXT);
    draw_combo(combo_by_id(CB_MENULOOK));
    {
        char fitted[256];
        fit_text(fitted, sizeof(fitted), "The look of the Insert menu and the stats.", half, 12);
        dtext(right + 2, gy + 98, fitted, 12, W_REGULAR, C_MUTED);
    }
    dpara(x + 22, gy + 236 + 10, g_st_extras.text, 12, W_REGULAR, g_st_extras.col, PANEL_W - 44);
}
static void draw_debug_page(void) {
    float x = PANEL_X;
    blit_d(panel_texture(PANEL_W, 220, "Logs"), x, g_dbg_logs_y, PANEL_W, 220);
    int logs_order[4] = {0, 1, 2, 5};
    for (int i = 0; i < 4; i++) {
        int di = logs_order[i];
        draw_switch_at(g_diagsw[di].rect, DIAG[di].title, g_set.diag[di], 0);
        char fitted[300];
        fit_text(fitted, sizeof(fitted), DIAG[di].hint, PANEL_W - 74, 12);
        dtext(x + 52, g_diagsw[di].rect.y + 22, fitted, 12, W_REGULAR, C_MUTED);
    }
    int ieff = inisw_by_key("effect_capture");
    if (ieff >= 0) {
        draw_switch_at(g_inisw[ieff].rect, g_inisw[ieff].def->label, g_inisw[ieff].on, 0);
        char fitted[300];
        fit_text(fitted, sizeof(fitted),
                 "F10 writes the next frames' draw lists and timings under user/captures, for a bug report.",
                 PANEL_W - 74, 12);
        dtext(x + 52, g_inisw[ieff].rect.y + 22, fitted, 12, W_REGULAR, C_MUTED);
    }
    blit_d(panel_texture(PANEL_W, 220, "Performance and effects"), x, g_dbg_fixes_y, PANEL_W, 220);
    int fixes_order[5] = {6, 3, 4, 7, 8};
    for (int i = 0; i < 5; i++) {
        int di = fixes_order[i];
        draw_switch_at(g_diagsw[di].rect, DIAG[di].title, g_set.diag[di], 0);
        char fitted[300];
        fit_text(fitted, sizeof(fitted), DIAG[di].hint, PANEL_W - 74, 12);
        dtext(x + 52, g_diagsw[di].rect.y + 22, fitted, 12, W_REGULAR, C_MUTED);
    }
    draw_link(link_by_id(LINK_CLEAR_CACHE));
    dpara(x + 22, g_dbg_fixes_y + 220 + 12, g_st_debug.text, 12, W_REGULAR, g_st_debug.col, PANEL_W - 44);
}
static void draw_bar(void) {
    for (int i = 0; i < g_tabs_n; i++) {
        if (i == g_tab_addfriend || i == g_tab_joindiscord) continue; /* drawn with the friends panel */
        if (g_tabs[i].pagevis == PAGE_ALL && !g_tabs[i].is_page_tab) draw_tab_idx(i, 0, 1);
    }
    float dotcx = tab_right(g_tab_stop) + 32;
    float cy = BAR_Y + 30;
    draw_dot(dotcx, cy, 12, g_state_col);
    {
        char fitted[160];
        fit_text(fitted, sizeof(fitted), g_state_text, 200, 13);
        dtext_mid(dotcx + 20, cy, fitted, 13, W_SEMIBOLD, C_TEXT);
    }
    draw_link(link_by_id(LINK_BAR_DISCORD));
    draw_link(link_by_id(LINK_BAR_REPORT));
    draw_link(link_by_id(LINK_BAR_SHOWLOG));
    draw_link(link_by_id(LINK_BAR_SHORTCUT));
    {
        const char *foot = "Play your own copy. LBPPC includes no game files. Help, news and co-op partners on the Discord.";
        float tw = measure_text(foot, 11);
        float asc, desc;
        font_vmetrics(11, &asc, &desc);
        dtext(DW / 2.0f - tw / 2, DH - 16 - (asc + desc) / 2, foot, 11, W_REGULAR, C_FOOTER);
    }
}
static void draw_page_tabs_bar(void) {
    /* the bottom bar's play/stop were drawn above; the friends tabs too. Page tabs sit on the banner. */
}
static void draw_banner_part(void) {
    if (g_tex_banner) blit_d(g_tex_banner, 0, TITLE_H, DW, BANNER_H);
    /* the game's own title as a sticker, tilted 2 degrees, with its shadow */
    Color shadow_col = {5, 6, 12, 255};
    TxtTex *sh = txt_get(g_game_title, 32, W_BOLD, shadow_col, NULL, 0);
    Color ol = C_CREAM;
    TxtTex *st = txt_get(g_game_title, 32, W_BOLD, C_ORANGE, &ol, 2.5f);
    if (st && st->tex) {
        float cx = 14 + st->w / 2, cy = TITLE_H + BANNER_H - 90 + st->h / 2;
        if (sh && sh->tex) blit_rot_c(sh->tex, cx, DY(cy) + 3, sh->w, sh->h, 2.0);
        blit_rot_c(st->tex, cx, DY(cy), st->w, st->h, 2.0);
    }
    if (g_tex_globe_banner) blit_d(g_tex_globe_banner, SIDE_X + (SIDE_W - 176) / 2.0f, TITLE_H + (BANNER_H - 176) / 2.0f, 176, 176);
}
static void draw_titlebar_part(void) {
    if (g_tex_titlebar) blit_d(g_tex_titlebar, 0, 0, DW, TITLE_H);
    if (g_tex_globe_title) blit_d(g_tex_globe_title, 10, 4, 42, 42);
    for (int i = 0; i < g_tabs_n; i++) if (g_tabs[i].is_page_tab) draw_tab_idx(i, 0, 1);
}
static void draw_popup(void) {
    if (!g_popup.open) return;
    Rect r = g_popup.rect;
    fill_rect_d(r, C_FIELD);
    stroke_rect_d(r, C_FIELD_EDGE, 1);
    float row_h = 34;
    int first = (int)(g_popup.scroll / row_h);
    int rows_vis = (int)((r.h - 2) / row_h);
    /* hover row under the pointer (mouse) */
    int hover = -1;
    float px = g_ptr_x, py = g_ptr_y;
    if (rect_hit(r, px, py)) {
        hover = first + (int)((py - r.y + g_popup.scroll - (g_popup.scroll - first * row_h)) / row_h);
        /* simpler: row from the offset into the popup */
        hover = first + (int)((py - r.y) / row_h);
        /* adjust for a partial first row hidden by scrolling */
        hover = (int)((py - r.y + g_popup.scroll) / row_h);
    }
    SDL_Rect clip;
    clip.x = (int)r.x; clip.y = (int)DY(r.y); clip.w = (int)r.w; clip.h = (int)r.h;
    SDL_SetRenderClipRect(g_ren, &clip);
    for (int i = first; i < g_popup.nopts && i < first + rows_vis + 1; i++) {
        float ry = r.y + i * row_h - g_popup.scroll;
        if (i == g_popup.cur) fill_rect_d((Rect){r.x + 1, ry, r.w - 2, row_h}, C_BLUE);
        else if (i == hover) fill_rect_d((Rect){r.x + 1, ry, r.w - 2, row_h}, C_FIELD_EDGE);
        const char *lab = g_popup.opts[i].label;
        char fitted[256];
        fit_text(fitted, sizeof(fitted), lab, r.w - 24, 13);
        dtext_mid(r.x + 10, ry + row_h / 2, fitted, 13, W_MEDIUM, i == g_popup.cur ? RGB(255, 255, 255) : C_TEXT);
    }
    SDL_SetRenderClipRect(g_ren, NULL);
    if (g_popup.nopts > rows_vis) {
        float th = r.h * rows_vis / (float)g_popup.nopts;
        float ty = r.y + (r.h - th) * (g_popup.scroll / ((g_popup.nopts - rows_vis) * row_h > 0 ? (g_popup.nopts - rows_vis) * row_h : 1));
        fill_rect_d((Rect){r.x + r.w - 8, r.y + 2, 5, r.h - 4}, C_FIELD_EDGE);
        fill_rect_d((Rect){r.x + r.w - 8, ty, 5, th > 10 ? th : 10}, C_LIME);
    }
}
static void draw_log_overlay(void) {
    if (!g_log_open) return;
    SDL_FRect fr = {0, 0, (float)g_winw / g_scale, (float)g_winh / g_scale};
    draw_set_color((Color){0, 0, 0, 115});
    SDL_RenderFillRect(g_ren, &fr);
    float px = 140, py = 250;
    /* panel texture (drawn without page scroll) */
    {
        SDL_Texture *pt = panel_texture(900, 520, "Game log");
        if (pt) {
            SDL_FRect dst = {px, py, 900, 520};
            SDL_RenderTexture(g_ren, pt, NULL, &dst);
        }
    }
    {
        char fitted[128];
        fit_text(fitted, sizeof(fitted), "Open log file", 200, 13);
        (void)fitted;
    }
    /* close button */
    if (g_tex_closebtn) {
        SDL_FRect dst = {g_log_close_rect.x - 4, g_log_close_rect.y - 4, g_closebtn_w + 8, g_closebtn_h + 8};
        SDL_FPoint centre = {(g_closebtn_w + 8) / 2, (g_closebtn_h + 8) / 2};
        SDL_RenderTextureRotated(g_ren, g_tex_closebtn, NULL, &dst, 3.0, &centre, SDL_FLIP_NONE);
    }
    /* text area */
    Rect ta = {px + 20, py + 46, 900 - 40 - 16, 520 - 46 - 20 - 16};
    {
        SDL_FRect fr2 = {ta.x, ta.y, ta.w, ta.h};
        draw_set_color(RGB(14, 17, 28));
        SDL_RenderFillRect(g_ren, &fr2);
        SDL_FRect er = {ta.x, ta.y, ta.w, ta.h};
        draw_set_color(C_FIELD_EDGE);
        SDL_RenderRect(g_ren, &er);
    }
    float line_h = 15;
    int visible = (int)(ta.h / line_h);
    int endi = g_logn - g_log_scroll;
    if (endi < 0) endi = 0;
    int starti = endi - visible;
    if (starti < 0) starti = 0;
    for (int i = starti; i < endi; i++) {
        Color col = C_MUTED;
        const char *ln = g_loglines[i];
        if (!strncmp(ln, "Fault", 5) || !strncmp(ln, "STOP", 4) || !strncmp(ln, "Game exited", 11) ||
            strstr(ln, "Failed to create swapchain") || strstr(ln, "ErrorSurfaceLostKHR") ||
            strstr(ln, "Fatal signal") || strstr(ln, "SIGSEGV"))
            col = C_ERROR;
        else if (!strncmp(ln, "Launcher:", 9) || !strncmp(ln, "LBPPC_", 6)) col = C_WARN;
        char fitted[256];
        fit_text(fitted, sizeof(fitted), ln, ta.w - 16, 11);
        float yy = ta.y + 6 + (i - starti) * line_h;
        draw_text_tex(ta.x + 8, yy, fitted, 11, W_REGULAR, col);
    }
    /* "Open log file" link, top right of the panel title row */
    Link *ol = link_by_id(LINK_OPEN_LOGFILE);
    draw_text_tex(ol->rect.x, ol->rect.y + 4, ol->text, 13, W_SEMIBOLD, ol->col);
}
static void draw_beta(void) {
    if (!g_beta_open) return;
    float amount = 1.0f - (1.0f - g_beta_prog) * (1.0f - g_beta_prog) * (1.0f - g_beta_prog);
    float rise = 18.0f * (1.0f - amount);
    /* dim over the whole window (raw coords, no page scroll) */
    {
        SDL_FRect fr = {0, 0, (float)g_winw / g_scale, (float)g_winh / g_scale};
        draw_set_color((Color){0, 0, 0, (int)(0.6f * amount * 255)});
        SDL_RenderFillRect(g_ren, &fr);
    }
    if (g_beta_tex) {
        SDL_FRect dst = {g_beta_x, g_beta_y + rise, g_beta_w, g_beta_h};
        SDL_RenderTexture(g_ren, g_beta_tex, NULL, &dst);
    }
    draw_tab_idx(g_tab_gotit, rise, 0);
    draw_tab_idx(g_tab_betajoin, rise, 0);
    SDL_Texture *cb = g_beta_dont ? g_tex_check_on : g_tex_check_off;
    if (cb) {
        SDL_FRect dst = {g_beta_x + 30, g_beta_y + rise + g_beta_buttons_y - 11, 22, 22};
        SDL_RenderTexture(g_ren, cb, NULL, &dst);
    }
    draw_text_tex(g_beta_x + 60, g_beta_y + rise + g_beta_buttons_y - 10,
                  "Don't show this again", 13, W_MEDIUM, C_TEXT);
}
static void draw_frame(SDL_Renderer *ren) {
    (void)ren;
    /* letterbox in night felt, then the design window letterboxed to fit */
    SDL_SetRenderViewport(g_ren, NULL);
    SDL_SetRenderScale(g_ren, 1, 1);
    draw_set_color(C_NIGHT);
    SDL_RenderClear(g_ren);
    set_design_view();
    if (g_tex_felt) blit_d(g_tex_felt, 0, 0, DW, DH);
    draw_banner_part();
    switch (g_page) {
        case PAGE_CONTROLS: draw_controls_page(); break;
        case PAGE_EXTRAS: draw_extras_page(); break;
        case PAGE_DEBUG: draw_debug_page(); break;
        default: draw_game_page(); break;
    }
    draw_friends();
    draw_bar();
    draw_titlebar_part();
    draw_touch_overlay();
    draw_popup();
    draw_wizard();
    if (g_maxscroll > 0.5f) {
        float vis_h = g_visible_design_h();
        float track_h = DH - 160;
        float thumb_h = track_h * vis_h / DH;
        float ty = 80 + (track_h - thumb_h) * (g_scroll / g_maxscroll);
        SDL_FRect tr = {DW - 14, 80, 6, track_h};
        draw_set_color(C_FIELD_EDGE);
        SDL_RenderFillRect(g_ren, &tr);
        SDL_FRect th = {DW - 14, ty, 6, thumb_h};
        draw_set_color(C_LIME);
        SDL_RenderFillRect(g_ren, &th);
    }
    draw_log_overlay();
    draw_beta();
    SDL_SetRenderViewport(g_ren, NULL);
    SDL_SetRenderScale(g_ren, 1, 1);
}
/* ---- touch DualShock pad (Controls page's "Touch controller") ----
   Layout after the usual on-screen DualShock overlays (VirtualGamePad-style): left stick +
   d-pad on the left, face-button diamond + right stick on the right, shoulders at the top.
   Buttons are drawn as text pills (or PS symbols), multi-touch tracked per finger, and fed to
   an SDL virtual gamepad (the same desc the runtime's test pads use) so the game reads them
   exactly like a DualShock. */
static const char *TB_LABEL[TBA_COUNT] = {
    "CROSS", "CIRCLE", "SQUARE", "TRIANGLE", "L1", "R1", "L2", "R2",
    "L3", "R3", "SHARE", "PS", "OPTIONS", "TOUCHPAD",
    "UP", "DOWN", "LEFT", "RIGHT", "GRAB", "SLAUNCHER",
};
enum { TB_DESIGN_WIDTH = 1280, TB_DESIGN_HEIGHT = 576 };
static Rect g_tb_rect[TBA_COUNT];
static float g_tb_stick_c[3][2];
static float g_tb_stick_r[3];
static int g_tb_pressed[TBA_COUNT];
static float g_touch_axis[4];
typedef struct { SDL_FingerID id; int action; int stick; float x, y; } TouchFinger;
static TouchFinger g_tfingers[10];
static int g_tf_count = 0;
static SDL_JoystickID g_touch_vid = 0;
static SDL_Joystick *g_touch_joy = NULL;
static volatile int g_touch_in_game = 0; /* set by the game session (lbpmobile_touch_pad_set_in_game) */
static SDL_Mutex *g_touch_state_mutex = NULL;
static void touch_layout(void) {
    memset(g_tb_rect, 0, sizeof(g_tb_rect));
    /* Coordinates and artwork sizes mirror lbptouchc/ControllerLayout.ui.qml (1280x576). */
    g_tb_rect[TBA_OPTIONS] = (Rect){585, 0, 116, 36};
    g_tb_rect[TBA_L1] = (Rect){913, 136, 94, 94};
    g_tb_rect[TBA_L2] = (Rect){90, 78, 152, 152};
    g_tb_rect[TBA_R2] = (Rect){1044, 78, 152, 152};
    g_tb_rect[TBA_DUP] = (Rect){338, 52, 68, 68};
    g_tb_rect[TBA_DDOWN] = (Rect){338, 163, 68, 68};
    g_tb_rect[TBA_DLEFT] = (Rect){283, 108, 68, 68};
    g_tb_rect[TBA_DRIGHT] = (Rect){395, 108, 68, 68};
    g_tb_rect[TBA_SQUARE] = (Rect){900, 278, 118, 118};
    g_tb_rect[TBA_GRAB] = (Rect){1004, 316, 138, 138};
    g_tb_rect[TBA_TRIANGLE] = (Rect){915, 433, 98, 98};
    g_tb_rect[TBA_CROSS] = (Rect){1085, 392, 168, 168};
    g_tb_rect[TBA_SLAUNCHER] = (Rect){1196, 27, 66, 66};

    const float u = fminf((float)TB_DESIGN_WIDTH / 3200.0f, (float)TB_DESIGN_HEIGHT / 1440.0f);
    g_tb_stick_c[0][0] = TB_DESIGN_WIDTH * 0.166f;
    g_tb_stick_c[0][1] = TB_DESIGN_HEIGHT * 0.669f;
    g_tb_stick_r[0] = 240.0f * u;
    g_tb_stick_c[1][0] = TB_DESIGN_WIDTH * 0.13f;
    g_tb_stick_c[1][1] = TB_DESIGN_HEIGHT * 0.268f;
    g_tb_stick_r[1] = 190.0f * u;
    g_tb_stick_c[2][0] = TB_DESIGN_WIDTH * 0.875f;
    g_tb_stick_c[2][1] = TB_DESIGN_HEIGHT * 0.268f;
    g_tb_stick_r[2] = 190.0f * u;

    /* Optional per-button entries as dx,dy[,scale] in the same order as TBA_*.
       The third field is the button's size in % of its base art, written by the
       launcher's touch editor; sscanf skips the tail so old two-field strings
       still parse, and old readers ignore the tail on new strings. */
    const char *offset = g_set.touch_buttons;
    for (int i = 0; i < TBA_COUNT && offset && *offset; ++i) {
        int dx = 0, dy = 0, per = 100;
        const int n = sscanf(offset, "%d,%d,%d", &dx, &dy, &per);
        if (n < 2) break;
        if (n < 3) per = 100;
        if (per < 30) per = 30;
        if (per > 300) per = 300;
        if (g_tb_rect[i].w > 0 && g_tb_rect[i].h > 0) {
            if (per != 100) {
                /* size changes around the art's own centre, before the offset */
                const float cx = g_tb_rect[i].x + g_tb_rect[i].w / 2.0f;
                const float cy = g_tb_rect[i].y + g_tb_rect[i].h / 2.0f;
                g_tb_rect[i].w *= per / 100.0f;
                g_tb_rect[i].h *= per / 100.0f;
                g_tb_rect[i].x = cx - g_tb_rect[i].w / 2.0f;
                g_tb_rect[i].y = cy - g_tb_rect[i].h / 2.0f;
            }
            g_tb_rect[i].x += dx;
            g_tb_rect[i].y += dy;
        }
        const int stick = i == TBA_L3 ? 0 : i == TBA_L2 ? 1 : i == TBA_R2 ? 2 : -1;
        if (stick >= 0) {
            if (per != 100) g_tb_stick_r[stick] *= per / 100.0f;
            g_tb_stick_c[stick][0] += dx;
            g_tb_stick_c[stick][1] += dy;
        }
        const char *next = strchr(offset, ';');
        if (!next) break;
        offset = next + 1;
    }

    const float scale = g_set.touch_scale / 100.0f;
    for (int i = 0; i < TBA_COUNT; i++) {
        Rect *r = &g_tb_rect[i];
        if (r->w <= 0 || r->h <= 0) continue;
        const float cx = (r->x + r->w / 2.0f - TB_DESIGN_WIDTH / 2.0f) * scale + TB_DESIGN_WIDTH / 2.0f + g_set.touch_x;
        const float cy = (r->y + r->h / 2.0f - TB_DESIGN_HEIGHT / 2.0f) * scale + TB_DESIGN_HEIGHT / 2.0f + g_set.touch_y;
        r->w *= scale;
        r->h *= scale;
        r->x = cx - r->w / 2.0f;
        r->y = cy - r->h / 2.0f;
    }
    for (int i = 0; i < 3; i++) {
        g_tb_stick_c[i][0] = (g_tb_stick_c[i][0] - TB_DESIGN_WIDTH / 2.0f) * scale + TB_DESIGN_WIDTH / 2.0f + g_set.touch_x;
        g_tb_stick_c[i][1] = (g_tb_stick_c[i][1] - TB_DESIGN_HEIGHT / 2.0f) * scale + TB_DESIGN_HEIGHT / 2.0f + g_set.touch_y;
        g_tb_stick_r[i] *= scale;
    }
}
static int touch_overlay_hit(float x, float y, int *stick_out) {
    *stick_out = -1;
    touch_layout();
    for (int s = 0; s < 3; s++) {
        float dx = x - g_tb_stick_c[s][0], dy = y - g_tb_stick_c[s][1];
        if (sqrtf(dx * dx + dy * dy) < g_tb_stick_r[s] + 14) {
            *stick_out = s;
            return s == 1 ? TBA_L2 : s == 2 ? TBA_R2 : -2;
        }
    }
    for (int a = 0; a < TBA_COUNT; a++) {
        Rect r = g_tb_rect[a];
        if (r.w > 0 && r.h > 0 && rect_hit(r, x, y)) return a;
    }
    return -1;
}
static void touch_pad_update(void) {
    if (!g_touch_joy) return;
    static const struct { int action; SDL_GamepadButton btn; } map[] = {
        {TBA_CROSS, SDL_GAMEPAD_BUTTON_SOUTH}, {TBA_CIRCLE, SDL_GAMEPAD_BUTTON_EAST},
        {TBA_SQUARE, SDL_GAMEPAD_BUTTON_WEST}, {TBA_TRIANGLE, SDL_GAMEPAD_BUTTON_NORTH},
        {TBA_L1, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER}, {TBA_R1, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
        {TBA_L3, SDL_GAMEPAD_BUTTON_LEFT_STICK}, {TBA_R3, SDL_GAMEPAD_BUTTON_RIGHT_STICK},
        {TBA_SLAUNCHER, SDL_GAMEPAD_BUTTON_LEFT_STICK}, {TBA_SLAUNCHER, SDL_GAMEPAD_BUTTON_RIGHT_STICK},
        {TBA_SHARE, SDL_GAMEPAD_BUTTON_BACK}, {TBA_PS, SDL_GAMEPAD_BUTTON_GUIDE},
        {TBA_OPTIONS, SDL_GAMEPAD_BUTTON_START}, {TBA_TOUCHPAD, SDL_GAMEPAD_BUTTON_TOUCHPAD},
        {TBA_DUP, SDL_GAMEPAD_BUTTON_DPAD_UP}, {TBA_DDOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN},
        {TBA_DLEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT}, {TBA_DRIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT},
    };
    for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++)
        SDL_SetJoystickVirtualButton(g_touch_joy, map[i].btn, g_tb_pressed[map[i].action] != 0);
    for (int a = 0; a < 4; a++)
        SDL_SetJoystickVirtualAxis(g_touch_joy, a, (Sint16)clampf(g_touch_axis[a] * 32767.0f, -32767, 32767));
    SDL_SetJoystickVirtualAxis(g_touch_joy, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, g_tb_pressed[TBA_L2] ? 32767 : -32768);
    SDL_SetJoystickVirtualAxis(g_touch_joy, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER,
                               (g_tb_pressed[TBA_R2] || g_tb_pressed[TBA_GRAB]) ? 32767 : -32768);
    SDL_UpdateJoysticks();
    SDL_UpdateGamepads();
}
static void touch_pad_attach(void) {
    if (g_touch_joy) return;
    if (!g_touch_state_mutex) g_touch_state_mutex = SDL_CreateMutex();
    SDL_InitSubSystem(SDL_INIT_GAMEPAD);
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    desc.button_mask = (1u << SDL_GAMEPAD_BUTTON_COUNT) - 1;
    desc.axis_mask = (1u << SDL_GAMEPAD_AXIS_COUNT) - 1;
    desc.name = "LBPMobile touch controller";
    desc.vendor_id = 0x1d50;
    desc.product_id = 0x6189;
    g_touch_vid = SDL_AttachVirtualJoystick(&desc);
    g_touch_joy = g_touch_vid ? SDL_OpenJoystick(g_touch_vid) : NULL;
    if (g_touch_joy) {
        touch_pad_update();
        LOGI("touch pad attached (virtual DualShock)");
    } else {
        LOGE("touch pad attach failed: %s", SDL_GetError());
    }
}
static void touch_pad_detach(void) {
    if (g_touch_state_mutex) SDL_LockMutex(g_touch_state_mutex);
    memset(g_tb_pressed, 0, sizeof(g_tb_pressed));
    memset(g_touch_axis, 0, sizeof(g_touch_axis));
    g_tf_count = 0;
    if (g_touch_joy) {
        SDL_CloseJoystick(g_touch_joy);
        g_touch_joy = NULL;
    }
    if (g_touch_vid) {
        SDL_DetachVirtualJoystick(g_touch_vid);
        g_touch_vid = 0;
    }
    if (g_touch_state_mutex) SDL_UnlockMutex(g_touch_state_mutex);
}
static void touch_recompute_pressed(void) {
    memset(g_tb_pressed, 0, sizeof(g_tb_pressed));
    for (int i = 0; i < g_tf_count; i++) {
        if (g_tfingers[i].action >= 0) g_tb_pressed[g_tfingers[i].action] = 1;
    }
}
static void touch_stick_apply(int stick, float x, float y) {
    const int axis = stick == 2 ? 2 : 0;
    float range = fmaxf(1.0f, g_tb_stick_r[stick] * 0.74f);
    float dx = (x - g_tb_stick_c[stick][0]) / range;
    float dy = (y - g_tb_stick_c[stick][1]) / range;
    float len = sqrtf(dx * dx + dy * dy);
    if (len > 1.0f) { dx /= len; dy /= len; }
    g_touch_axis[axis] = dx;
    g_touch_axis[axis + 1] = dy;
}
static void touch_recompute_sticks(void) {
    g_touch_axis[0] = g_touch_axis[1] = g_touch_axis[2] = g_touch_axis[3] = 0.0f;
    /* The most recently pressed finger owns each stick until it lifts. */
    for (int i = 0; i < g_tf_count; i++)
        if (g_tfingers[i].stick >= 0)
            touch_stick_apply(g_tfingers[i].stick, g_tfingers[i].x, g_tfingers[i].y);
}
static void touch_finger_down(SDL_FingerID fid, int action, int stick, float x, float y) {
    if (g_tf_count >= 10) return;
    g_tfingers[g_tf_count].id = fid;
    g_tfingers[g_tf_count].action = action;
    g_tfingers[g_tf_count].stick = stick;
    g_tfingers[g_tf_count].x = x;
    g_tfingers[g_tf_count].y = y;
    g_tf_count++;
    if (stick < 0 && action >= 0) log_line("Touch pad: %s pressed", TB_LABEL[action]);
    touch_recompute_pressed();
    touch_recompute_sticks();
    touch_pad_update();
}
static int touch_finger_motion(SDL_FingerID fid, float x, float y) {
    for (int i = 0; i < g_tf_count; i++) {
        if (g_tfingers[i].id != fid) continue;
        if (g_tfingers[i].stick >= 0) {
            g_tfingers[i].x = x;
            g_tfingers[i].y = y;
            touch_recompute_sticks();
            touch_pad_update();
        }
        return 1;
    }
    return 0;
}
static int touch_finger_up(SDL_FingerID fid) {
    for (int i = 0; i < g_tf_count; i++) {
        if (g_tfingers[i].id != fid) continue;
        memmove(&g_tfingers[i], &g_tfingers[i + 1], sizeof(g_tfingers[0]) * (g_tf_count - i - 1));
        g_tf_count--;
        touch_recompute_pressed();
        touch_recompute_sticks();
        touch_pad_update();
        return 1;
    }
    return 0;
}
/* ---- in-game touch pad session: input thread feeding the virtual DualShock ----
   SDL on Android allows exactly one window, and the game owns it, so the pad cannot draw
   its own overlay window while the game runs (that breaks the game's window creation).
   Instead this thread pumps the game's finger events into the virtual pad at the same
   layout positions the launcher draws, and pushes every other event straight back for
   the game. In the launcher this never runs: g_touch_in_game stays 0 there. */
/* Called around lbppc_game_main: the in-game overlay routes touch events to this virtual pad. */
void lbpmobile_touch_pad_load_settings(void) {
    /* The Qt launcher writes these files before starting the SDL game activity. */
    snprintf(g_ini_path, sizeof(g_ini_path), "%s/lbppc.ini", g_base);
    snprintf(g_json_path, sizeof(g_json_path), "%s/user/launcher.json", g_base);
    ini_load();
    settings_load();
}
void lbpmobile_touch_pad_set_in_game(int on) {
    if (on) {
        __atomic_store_n(&g_touch_in_game, 1, __ATOMIC_RELEASE);
        if (g_set.touch_enabled) touch_pad_attach();
    } else {
        __atomic_store_n(&g_touch_in_game, 0, __ATOMIC_RELEASE);
        touch_pad_detach();
    }
}
int lbpmobile_touch_pad_enabled(void) {
    return __atomic_load_n(&g_touch_in_game, __ATOMIC_ACQUIRE) && g_set.touch_enabled;
}
int lbpmobile_touch_pad_handle_touch(int phase, int64_t finger_id, float x, float y, int width, int height) {
    if (!lbpmobile_touch_pad_enabled() || !g_touch_joy || width <= 0 || height <= 0 ||
        phase < LBPMOBILE_TOUCH_DOWN || phase > LBPMOBILE_TOUCH_UP) {
        return 0;
    }
    if (g_touch_state_mutex) SDL_LockMutex(g_touch_state_mutex);
    const float aspect = (float)width / (float)height;
    const float fit = aspect >= (float)TB_DESIGN_WIDTH / TB_DESIGN_HEIGHT * 0.8f
                          ? fminf((float)width / TB_DESIGN_WIDTH, (float)height / TB_DESIGN_HEIGHT)
                          : (float)width / TB_DESIGN_WIDTH;
    float scale = fit * 1.18f;
    const float max_width_scale = (float)width / TB_DESIGN_WIDTH;
    if (scale > max_width_scale) scale = max_width_scale;
    if (scale <= 0.0f) {
        if (g_touch_state_mutex) SDL_UnlockMutex(g_touch_state_mutex);
        return 0;
    }
    const float offset_x = ((float)width - TB_DESIGN_WIDTH * scale) / 2.0f;
    const float offset_y = (scale > fit + 0.001f || aspect < (float)TB_DESIGN_WIDTH / TB_DESIGN_HEIGHT * 0.8f)
                               ? 0.0f
                               : ((float)height - TB_DESIGN_HEIGHT * scale) / 2.0f;
    const float design_x = (x * width - offset_x) / scale;
    const float design_y = (y * height - offset_y) / scale;
    int handled = 0;
    if (phase == LBPMOBILE_TOUCH_DOWN) {
        int stick = -1;
        const int action = touch_overlay_hit(design_x, design_y, &stick);
        if (action >= 0 || stick >= 0) {
            touch_finger_down((SDL_FingerID)finger_id, action, stick, design_x, design_y);
            handled = 1;
        }
    } else if (phase == LBPMOBILE_TOUCH_MOTION) {
        handled = touch_finger_motion((SDL_FingerID)finger_id, design_x, design_y);
    } else {
        handled = touch_finger_up((SDL_FingerID)finger_id);
    }
    if (g_touch_state_mutex) SDL_UnlockMutex(g_touch_state_mutex);
    return handled;
}
void lbpmobile_touch_pad_get_layout(struct LbpmobileTouchRect buttons[TBA_COUNT],
                                    struct LbpmobileTouchStick sticks[3], int *symbols, int *opacity) {
    if (g_touch_state_mutex) SDL_LockMutex(g_touch_state_mutex);
    touch_layout();
    if (buttons) {
        for (int i = 0; i < TBA_COUNT; i++) {
            buttons[i] = (struct LbpmobileTouchRect){
                g_tb_rect[i].x, g_tb_rect[i].y, g_tb_rect[i].w, g_tb_rect[i].h
            };
        }
    }
    if (sticks) {
        for (int i = 0; i < 3; i++) {
            sticks[i] = (struct LbpmobileTouchStick){
                g_tb_stick_c[i][0], g_tb_stick_c[i][1], g_tb_stick_r[i]
            };
        }
    }
    if (symbols) *symbols = !strcmp(g_set.touch_layout, "symbols");
    if (opacity) *opacity = g_set.touch_opacity;
    if (g_touch_state_mutex) SDL_UnlockMutex(g_touch_state_mutex);
}
void lbpmobile_touch_pad_get_state(int pressed[TBA_COUNT], float axes[4]) {
    if (g_touch_state_mutex) SDL_LockMutex(g_touch_state_mutex);
    if (pressed) memcpy(pressed, g_tb_pressed, sizeof(g_tb_pressed));
    if (axes) memcpy(axes, g_touch_axis, sizeof(g_touch_axis));
    if (g_touch_state_mutex) SDL_UnlockMutex(g_touch_state_mutex);
}
const char *lbpmobile_touch_pad_asset_dir(void) {
    static char path[640];
    snprintf(path, sizeof(path), "%s/out/controller", g_base);
    return path;
}
static void fill_rect_raw(Rect r, Color c) {
    SDL_FRect fr = {r.x, r.y, r.w, r.h};
    draw_set_color(c);
    SDL_RenderFillRect(g_ren, &fr);
}
static void stroke_rect_raw(Rect r, Color c, float lw) {
    fill_rect_raw((Rect){r.x, r.y, r.w, lw}, c);
    fill_rect_d((Rect){r.x, r.y + r.h - lw, r.w, lw}, c);
    fill_rect_d((Rect){r.x, r.y, lw, r.h}, c);
    fill_rect_d((Rect){r.x + r.w - lw, r.y, lw, r.h}, c);
}
static void draw_dot_raw(float cx, float cy, float size, Color c) {
    if (!g_tex_dot) return;
    SDL_SetTextureColorMod(g_tex_dot, (Uint8)c.r, (Uint8)c.g, (Uint8)c.b);
    SDL_SetTextureAlphaMod(g_tex_dot, (Uint8)c.a);
    SDL_FRect fr = {cx - size / 2, cy - size / 2, size, size};
    SDL_RenderTexture(g_ren, g_tex_dot, NULL, &fr);
    SDL_SetTextureColorMod(g_tex_dot, 255, 255, 255);
    SDL_SetTextureAlphaMod(g_tex_dot, 255);
}
static void draw_line_raw(float x1, float y1, float x2, float y2, Color c) {
    float dx = x2 - x1, dy = y2 - y1;
    float len = sqrtf(dx * dx + dy * dy);
    float px = len > 0 ? -dy / len : 0, py = len > 0 ? dx / len : 0;
    draw_set_color(c);
    for (int o = -1; o <= 1; o++)
        SDL_RenderLine(g_ren, x1 + px * o, y1 + py * o, x2 + px * o, y2 + py * o);
}
static Color tb_fill(int pressed, int alpha255) {
    Color c = pressed ? C_GREEN : RGB(18, 22, 36);
    c.a = (int)(alpha255 * (g_set.touch_opacity / 100.0f));
    return c;
}
static Color tb_edge(int pressed, int alpha255) {
    Color c = pressed ? C_CREAM : C_LIME;
    c.a = (int)(alpha255 * (g_set.touch_opacity / 100.0f));
    return c;
}
static void draw_touch_button(int a) {
    Rect r = g_tb_rect[a];
    float cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    int pressed = g_tb_pressed[a];
    int symbols = !strcmp(g_set.touch_layout, "symbols");
    int is_face = a == TBA_CROSS || a == TBA_CIRCLE || a == TBA_SQUARE || a == TBA_TRIANGLE;
    if (symbols && is_face) {
        draw_dot_raw(cx, cy, r.w, tb_fill(pressed, 235));
        Color line = tb_edge(pressed, 255);
        float u = r.w / 2;
        if (a == TBA_CROSS) {
            draw_line_raw(cx - u * 0.42f, cy - u * 0.42f, cx + u * 0.42f, cy + u * 0.42f, line);
            draw_line_raw(cx + u * 0.42f, cy - u * 0.42f, cx - u * 0.42f, cy + u * 0.42f, line);
        } else if (a == TBA_CIRCLE) {
            draw_dot_raw(cx, cy, u * 1.25f, line);
            draw_dot_raw(cx, cy, u * 0.85f, tb_fill(pressed, 235));
        } else if (a == TBA_SQUARE) {
            stroke_rect_raw((Rect){cx - u * 0.55f, cy - u * 0.55f, u * 1.1f, u * 1.1f}, line, 3);
        } else {
            draw_line_raw(cx, cy - u * 0.6f, cx - u * 0.62f, cy + u * 0.45f, line);
            draw_line_raw(cx - u * 0.62f, cy + u * 0.45f, cx + u * 0.62f, cy + u * 0.45f, line);
            draw_line_raw(cx + u * 0.62f, cy + u * 0.45f, cx, cy - u * 0.6f, line);
        }
        return;
    }
    if (a == TBA_PS) {
        draw_dot_raw(cx, cy, r.w, tb_fill(pressed, 235));
        draw_dot_raw(cx, cy, r.w - 6, tb_edge(pressed, 0));
        float asc, desc;
        font_vmetrics(15, &asc, &desc);
        float tw = measure_text("PS", 15);
        draw_text_tex(cx - tw / 2, cy - (asc + desc) / 2, "PS", 15, W_BOLD, tb_edge(pressed, 255));
        return;
    }
    fill_rect_raw(r, tb_fill(pressed, 205));
    stroke_rect_raw(r, tb_edge(pressed, 220), 2);
    if (symbols && (a == TBA_DUP || a == TBA_DDOWN || a == TBA_DLEFT || a == TBA_DRIGHT)) {
        Color line = tb_edge(pressed, 255);
        float u = r.w / 2;
        float x1 = 0, y1 = 0, x2 = 0, y2 = 0, x3 = 0, y3 = 0;
        if (a == TBA_DUP) { x1 = cx - 14; y1 = cy + 10; x2 = cx + 14; y2 = cy + 10; x3 = cx; y3 = cy - 14; }
        else if (a == TBA_DDOWN) { x1 = cx - 14; y1 = cy - 10; x2 = cx + 14; y2 = cy - 10; x3 = cx; y3 = cy + 14; }
        else if (a == TBA_DLEFT) { x1 = cx + 10; y1 = cy - 14; x2 = cx + 10; y2 = cy + 14; x3 = cx - 14; y3 = cy; }
        else { x1 = cx - 10; y1 = cy - 14; x2 = cx - 10; y2 = cy + 14; x3 = cx + 14; y3 = cy; }
        (void)u;
        draw_line_raw(x1, y1, x3, y3, line);
        draw_line_raw(x3, y3, x2, y2, line);
        draw_line_raw(x2, y2, x1, y1, line);
        return;
    }
    {
        float asc, desc;
        font_vmetrics(14, &asc, &desc);
        float tw = measure_text(TB_LABEL[a], 14);
        draw_text_tex(cx - tw / 2, cy - (asc + desc) / 2, TB_LABEL[a], 14, W_BOLD, tb_edge(pressed, 255));
    }
}
static void draw_touch_overlay(void) {
    /* The live LBP3 artwork is drawn by bbport_overlay.cpp. Keep this old
       launcher-menu hook inert so the former text controller cannot overlap it. */
}

/* ---- folder choice: the Android system folder picker ----
   Browse... on PC is the OS folder dialog; on Android that is DocumentsUI's tree picker,
   reached through the transparent FolderPickerActivity trampoline (no UI of ours). The
   picked tree URI is converted back to a filesystem path for local volumes. */
enum { BR_GAME, BR_WIZ_GAME, BR_WIZ_UPDATE, BR_WIZ_DLC };
static int g_wizard_open = 0;
static char g_wiz_override[288];
static Color g_wiz_override_col;
static int g_wiz_override_on = 0;
static int g_dirty_force = 0;
static int url_decode_into(char *out, size_t cap, const char *in) {
    size_t n = 0;
    for (const char *p = in; *p && n + 1 < cap; p++) {
        if (*p == '%' && isxdigit((unsigned char)p[1]) && isxdigit((unsigned char)p[2])) {
            char hex[3] = {p[1], p[2], 0};
            out[n++] = (char)strtol(hex, NULL, 16);
            p += 2;
        } else {
            out[n++] = *p;
        }
    }
    out[n] = 0;
    return (int)n;
}
static int content_uri_to_path(const char *uri, char *out, size_t cap) {
    if (strncmp(uri, "content://", 10) != 0) {
        str_copy(out, cap, uri);
        return 1;
    }
    const char *doc = NULL;
    const char *mark = strstr(uri, "/document/");
    if (mark) doc = mark + 10;
    else {
        mark = strstr(uri, "/tree/");
        if (mark) doc = mark + 6;
    }
    if (!doc) return 0;
    char decoded[768];
    if (url_decode_into(decoded, sizeof(decoded), doc) <= 0) return 0;
    char *colon = strchr(decoded, ':');
    if (!colon) return 0;
    *colon = 0;
    const char *rest = colon + 1;
    char base[160];
    if (!strcmp(decoded, "primary")) str_copy(base, sizeof(base), "/storage/emulated/0");
    else if (!strcmp(decoded, "home")) str_copy(base, sizeof(base), "/storage/emulated/0");
    else snprintf(base, sizeof(base), "/storage/%s", decoded);
    if (!*rest) snprintf(out, cap, "%s", base);
    else snprintf(out, cap, "%s/%s", base, rest);
    return 1;
}
static int find_root_up(const char *path, char *out, size_t cap, int *count_out) {
    char cur[640];
    str_copy(cur, sizeof(cur), path);
    for (;;) {
        if (find_root_ex(cur, out, cap, count_out)) return 1;
        if (*count_out > 1) return 0;
        char *slash = strrchr(cur, '/');
        if (!slash || slash == cur) return 0;
        *slash = 0;
    }
}
static void browser_apply_path(const char *cur, int target) {
    if (access(cur, F_OK) != 0 && (errno == EACCES || errno == EPERM)) {
        const char *msg = "Android blocked that folder. Allow All files access, then pick it again.";
        if (target >= BR_WIZ_GAME && g_wizard_open) {
            str_copy(g_wiz_override, sizeof(g_wiz_override), msg);
            g_wiz_override_col = C_WARN;
            g_wiz_override_on = 1;
        } else {
            set_state(msg, C_WARN);
        }
        log_line("Folder picker: access denied for %s, opening All files access settings", cur);
        LOGI("folder picker: access denied for %s, opening All files access settings", cur);
        all_files_settings_launch();
        return;
    }
    char root[640];
    int count = 0;
    const char *dest = NULL;
    char err[256];
    err[0] = 0;
    if (target == BR_GAME || target == BR_WIZ_GAME) {
        if (find_root_up(cur, root, sizeof(root), &count)) dest = root;
        else if (count > 1)
            snprintf(err, sizeof(err), "This folder holds %d game folders. Choose the game folder itself.", count);
        else
            str_copy(err, sizeof(err), "No eboot.bin found there. Pick a file in your game folder (eboot.bin).");
    } else if (target == BR_WIZ_UPDATE) {
        if (find_root_up(cur, root, sizeof(root), &count)) dest = root;
        else {
            char sfo[768];
            snprintf(sfo, sizeof(sfo), "%s/sce_sys/param.sfo", cur);
            if (file_exists2(sfo)) dest = cur;
            else str_copy(err, sizeof(err), "No eboot.bin found there. Pick a file in your update folder (eboot.bin).");
        }
    } else {
        dest = cur;
    }
    if (!dest) {
        if (target >= BR_WIZ_GAME && g_wizard_open) {
            str_copy(g_wiz_override, sizeof(g_wiz_override), err);
            g_wiz_override_col = C_WARN;
            g_wiz_override_on = 1;
        } else {
            set_state(err, C_WARN);
        }
        log_line("Folder dialog: %s (%s)", err, cur);
        return;
    }
    char destbuf[640];
    str_copy(destbuf, sizeof(destbuf), dest);
    Field *f = NULL;
    if (target == BR_GAME) f = &g_fields[FLD_GAME];
    else if (target == BR_WIZ_GAME) f = &g_fields[FLD_WIZ_GAME];
    else if (target == BR_WIZ_UPDATE) f = &g_fields[FLD_WIZ_UPDATE];
    else f = &g_fields[FLD_WIZ_DLC];
    str_copy(f->buf, sizeof(f->buf), destbuf);
    f->cursor = cp_count2(f->buf);
    if (target == BR_GAME) {
        pull_fields();
        refresh_game_status(1);
    }
    log_line("Folder chosen: %s", destbuf);
}
static char g_folder_result[768];
static volatile int g_folder_result_ready = 0;
static int g_folder_target = BR_GAME;
/* Called from FolderPickerActivity on the UI thread with the picked tree URI (or null).
   Only stores the result; the launcher loop applies it on its own thread. */
JNIEXPORT void JNICALL Java_com_lbppc_FolderPickerActivity_onFolderPicked(JNIEnv *env, jclass clazz,
                                                                          jstring uri) {
    (void)clazz;
    g_folder_result[0] = 0;
    if (uri) {
        const char *str = (*env)->GetStringUTFChars(env, uri, NULL);
        if (str) {
            str_copy(g_folder_result, sizeof(g_folder_result), str);
            (*env)->ReleaseStringUTFChars(env, uri, str);
        }
    }
    LOGI("folder picker result (uri %s)", uri ? "set" : "null");
    g_folder_result_ready = 1;
    g_dirty_force = 1;
}
static jclass folder_picker_class(JNIEnv *env, jobject activity) {
    jclass cls = (*env)->FindClass(env, "com/lbppc/FolderPickerActivity");
    if (!cls && (*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    if (!cls) {
        /* fall back to the activity's classloader */
        jclass act_cls = (*env)->GetObjectClass(env, activity);
        if (act_cls) {
            jmethodID get_loader = (*env)->GetMethodID(env, act_cls, "getClassLoader",
                                                       "()Ljava/lang/ClassLoader;");
            if (get_loader) {
                jobject loader = (*env)->CallObjectMethod(env, activity, get_loader);
                if (loader) {
                    jmethodID load = (*env)->GetMethodID(
                        env, (*env)->GetObjectClass(env, loader), "loadClass",
                        "(Ljava/lang/String;)Ljava/lang/Class;");
                    if (load) {
                        jstring name = (*env)->NewStringUTF(env, "com.lbppc.FolderPickerActivity");
                        cls = (jclass)(*env)->CallObjectMethod(env, loader, load, name);
                    }
                }
            }
        }
        if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    }
    return cls;
}
static int folder_picker_launch(void) {
    JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
    jobject activity = (jobject)SDL_GetAndroidActivity();
    if (!env || !activity) return 0;
    jclass cls = folder_picker_class(env, activity);
    if (!cls) return 0;
    jmethodID open = (*env)->GetStaticMethodID(env, cls, "open", "(Landroid/app/Activity;)V");
    if (!open) {
        if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
        return 0;
    }
    (*env)->CallStaticVoidMethod(env, cls, open, activity);
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        return 0;
    }
    return 1;
}
/* Play rotates the device to landscape (sensor): the emulator panel starts portrait, the
   launcher canvas and the game are landscape. The manifest also locks sensorLandscape. */
static void rotate_to_landscape(void) {
    JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
    jobject activity = (jobject)SDL_GetAndroidActivity();
    if (!env || !activity) return;
    jclass cls = (*env)->GetObjectClass(env, activity);
    if (!cls) return;
    jmethodID m = (*env)->GetMethodID(env, cls, "setRequestedOrientation", "(I)V");
    if (!m) {
        if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
        return;
    }
    (*env)->CallVoidMethod(env, activity, m, 6); /* ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE */
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    LOGI("Play: rotation requested (sensor landscape)");
}
static void all_files_settings_launch(void) {
    JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
    jobject activity = (jobject)SDL_GetAndroidActivity();
    if (!env || !activity) return;
    jclass cls = folder_picker_class(env, activity);
    if (!cls) return;
    jmethodID open = (*env)->GetStaticMethodID(env, cls, "openAllFilesSettings",
                                               "(Landroid/app/Activity;)V");
    if (!open) {
        if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
        return;
    }
    (*env)->CallStaticVoidMethod(env, cls, open, activity);
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
}
static void browser_open(int target, const char *start) {
    (void)start; /* the system picker starts at its own last location */
    g_folder_target = target;
    g_folder_result[0] = 0;
    g_folder_result_ready = 0;
    if (!folder_picker_launch()) {
        const char *msg = "The system folder picker isn't available.";
        if (g_wizard_open) {
            str_copy(g_wiz_override, sizeof(g_wiz_override), msg);
            g_wiz_override_col = C_WARN;
            g_wiz_override_on = 1;
        } else {
            set_state(msg, C_WARN);
        }
        log_line("Folder picker launch failed");
        return;
    }
    log_line("Folder picker opened (target %d)", target);
}

/* the setup wizard card (PC SetupWizard): game, update and DLC folders, checked as chosen */
static float g_wizard_prog = 0;
static SDL_Texture *g_wiz_tex = NULL;
static int g_wiz_built = 0;
static float g_wiz_x, g_wiz_y, g_wiz_w, g_wiz_h, g_wiz_buttons_y, g_wiz_summary_y;
static float g_wiz_field_y[3];
static char g_wiz_last_in[3][512];
static char g_wiz_note[3][288];
static Color g_wiz_note_col[3];
static Color g_wiz_summary_col;
static char g_wiz_summary[288];
static int g_wiz_state[3];
static void wizard_build(void) {
    const char *intro =
        "LBPPC runs LittleBigPlanet 3 version 1.28 (US CUSA00473, or European CUSA00063). Choose your game and "
        "its 1.28 update: as in shadPS4, the update is read from its own folder and neither folder is changed. "
        "Choose folders you extracted yourself (a .pkg must be extracted first).";
    const char *headings[3] = {"Your game folder", "The 1.28 update folder", "Your DLC (optional)"};
    float tw = measure_text("Set up your game", 26);
    float tasc, tdesc;
    font_vmetrics(26, &tasc, &tdesc);
    float ow = 2.5f, tpad = ow + 2;
    float titleW = tw + 2 * tpad, titleH = tasc + tdesc + 2 * tpad;
    float introH = paragraph_height(intro, 14, 600, 1.35f);
    float hasc, hdesc;
    font_vmetrics(15, &hasc, &hdesc);
    float headingH = hasc + hdesc;
    float y = 44;
    float titleTop = y - 14;
    y += titleH - 14;
    float introTop = y;
    y += introH + 18;
    float headingTop[3];
    for (int i = 0; i < 3; i++) {
        headingTop[i] = y;
        y += 30;
        g_wiz_field_y[i] = y;
        y += 30 + 52;
    }
    float untouchedY = y;
    y += 58;
    g_wiz_summary_y = y;
    float untouchedH = paragraph_height(
        "The update is read from its own folder when you play, as in shadPS4: the same folders keep working there.",
        12, 600, 1.35f);
    (void)untouchedH;
    y += 76;
    g_wiz_buttons_y = y;
    float cardH = y + 40;
    g_wiz_w = 660;
    g_wiz_h = cardH;
    g_wiz_x = (DW - 660) / 2.0f;
    g_wiz_y = (DH - cardH) / 2.0f - 10;
    SDL_Surface *s = surf_new(660, (int)ceilf(cardH), SS);
    if (!s) return;
    felt_fill(s, SS, C_NIGHT, 1800);
    for (int iy = 0; iy < s->h; iy++) {
        float py = (iy + 0.5f) / SS;
        for (int ix = 0; ix < s->w; ix++) {
            float px = (ix + 0.5f) / SS;
            float d = sd_roundbox(px, py, 330, cardH / 2, 330, cardH / 2, 20);
            float cov = clampf(0.5f - 2.0f * d, 0, 1);
            Uint32 *cell = (Uint32 *)s->pixels + iy * (s->pitch / 4) + ix;
            Uint32 p = *cell;
            *cell = (p & 0xFFFFFF00u) | (Uint32)((p & 255) * cov);
        }
    }
    draw_rounded(s, 0, 0, 660, cardH, 20, (Color){0, 0, 0, 0}, C_LIME, 3);
    draw_text(s, 20, 11, "SETUP", 14, W_MEDIUM, C_PANELTITLE, NULL, 0);
    {
        float end = 20 + measure_text("SETUP", 14) + 36;
        for (float x = 20; x < end; x += 12) {
            float dw2 = x + 7 < end ? 7 : end - x;
            if (dw2 > 0.5f) draw_rect_d(s, x, 33, dw2, 2, C_LIME);
        }
    }
    SDL_Surface *ts = surf_new((int)ceilf(titleW), (int)ceilf(titleH), SS);
    if (ts) {
        draw_text(ts, tpad, tpad, "Set up your game", 26, W_BOLD, C_ORANGE, &C_CREAM, ow);
        SDL_Surface *tsh = surface_tinted_shadow(ts, 3 * SS, 170);
        float tcx = 20 + titleW / 2, tcy = titleTop + titleH / 2;
        if (tsh) { surface_blit_rotated(s, tsh, tcx, tcy + 2, 1.5f); SDL_DestroySurface(tsh); }
        surface_blit_rotated(s, ts, tcx, tcy, 1.5f);
        SDL_DestroySurface(ts);
    }
    draw_wrapped_into(s, 30, introTop, intro, 14, W_REGULAR, C_TEXT, 600);
    for (int i = 0; i < 3; i++) {
        float bcx = 30 + 13, bcy = headingTop[i] - 3 + 13;
        draw_circle_d(s, bcx, bcy, 13, C_LIME);
        char nb[8];
        snprintf(nb, sizeof(nb), "%d", i + 1);
        float ntw = measure_text(nb, 15);
        draw_text(s, bcx - ntw / 2, bcy - (hasc + hdesc) / 2 + 1, nb, 15, W_BOLD, C_NIGHT, NULL, 0);
        draw_text(s, 30 + 36, headingTop[i], headings[i], 15, W_SEMIBOLD, C_LIME, NULL, 0);
    }
    draw_text(s, 30, untouchedY, "Your game and update folders are never changed", 13, W_MEDIUM, C_LIME, NULL, 0);
    draw_wrapped_into(s, 32, untouchedY + 26,
                      "The update is read from its own folder when you play, as in shadPS4: the same folders keep working there.",
                      12, W_REGULAR, C_MUTED, 600);
    if (g_wiz_tex) SDL_DestroyTexture(g_wiz_tex);
    g_wiz_tex = SDL_CreateTextureFromSurface(g_ren, s);
    SDL_DestroySurface(s);
    for (int i = 0; i < 3; i++)
        tab_move_right(g_tab_wiz_browse[i], g_wiz_x + 660 - 30, g_wiz_y + g_wiz_field_y[i] + 15);
    int go = g_tab_wiz_go_use >= 0 ? g_tab_wiz_go_use : g_tab_wiz_go_setup;
    tab_move_right(go, g_wiz_x + 660 - 30, g_wiz_y + g_wiz_buttons_y);
    tab_move_right(g_tab_wiz_go_setup, g_wiz_x + 660 - 30, g_wiz_y + g_wiz_buttons_y);
    tab_move_right(g_tab_wiz_go_use, g_wiz_x + 660 - 30, g_wiz_y + g_wiz_buttons_y);
    tab_move_right(g_tab_wiz_cancel, g_tabs[go].cx - g_tabs[go].w / 2 - 16, g_wiz_y + g_wiz_buttons_y);
    g_tabs[g_tab_wiz_cancel].cx = g_tabs[g_tab_wiz_go_setup].cx - g_tabs[g_tab_wiz_go_setup].w / 2 - 16;
    g_wiz_built = 1;
}
static void wizard_open(void) {
    str_copy(g_fields[FLD_WIZ_GAME].buf, sizeof(g_fields[FLD_WIZ_GAME].buf), g_set.game);
    g_fields[FLD_WIZ_GAME].cursor = cp_count2(g_fields[FLD_WIZ_GAME].buf);
    str_copy(g_fields[FLD_WIZ_UPDATE].buf, sizeof(g_fields[FLD_WIZ_UPDATE].buf), g_set.update);
    g_fields[FLD_WIZ_UPDATE].cursor = cp_count2(g_fields[FLD_WIZ_UPDATE].buf);
    str_copy(g_fields[FLD_WIZ_DLC].buf, sizeof(g_fields[FLD_WIZ_DLC].buf), g_set.dlc);
    g_fields[FLD_WIZ_DLC].cursor = cp_count2(g_fields[FLD_WIZ_DLC].buf);
    for (int i = 0; i < 3; i++) g_wiz_last_in[i][0] = 0;
    g_wiz_override_on = 0;
    if (!g_wiz_built) wizard_build();
    g_wizard_open = 1;
    g_wizard_prog = 0;
}
static int wizard_plan_ready(void) {
    return g_wiz_state[0] == FS_OK && (g_wiz_state[1] == FS_OK || g_wiz_state[1] == FS_EMPTY) &&
           g_wiz_state[2] != FS_PROBLEM;
}
static void wizard_go(void) {
    Field *fg = &g_fields[FLD_WIZ_GAME];
    Field *fu = &g_fields[FLD_WIZ_UPDATE];
    /* chosen the wrong way round? (the PC Plan swaps them) */
    {
        char rg[640], ru[640];
        int cg = 0, cu = 0;
        int gfound = find_root_ex(fg->buf, rg, sizeof(rg), &cg);
        int ufound = fu->buf[0] ? find_root_ex(fu->buf, ru, sizeof(ru), &cu) : 0;
        char farc[700];
        int gfull = 0, ufull = 0;
        if (gfound) { snprintf(farc, sizeof(farc), "%s/base_001.farc", rg); gfull = file_exists2(farc); }
        if (ufound) { snprintf(farc, sizeof(farc), "%s/base_001.farc", ru); ufull = file_exists2(farc); }
        if (gfound && !gfull && ufound && ufull) {
            char tmp[512];
            str_copy(tmp, sizeof(tmp), rg);
            str_copy(fg->buf, sizeof(fg->buf), ru);
            str_copy(fu->buf, sizeof(fu->buf), tmp);
            fg->cursor = cp_count2(fg->buf);
            fu->cursor = cp_count2(fu->buf);
            log_line("Setup: game and update folders swapped (chosen the wrong way round)");
        }
    }
    if (!wizard_plan_ready()) {
        str_copy(g_wiz_override, sizeof(g_wiz_override),
                 g_wiz_state[0] != FS_OK ? "Choose a game folder holding eboot.bin first."
                                         : "Fix the folder marked in red above.");
        g_wiz_override_col = C_WARN;
        g_wiz_override_on = 1;
        return;
    }
    {
        char root[640];
        int count = 0;
        if (find_root_ex(fg->buf, root, sizeof(root), &count)) str_copy(g_set.game, sizeof(g_set.game), root);
        else str_copy(g_set.game, sizeof(g_set.game), fg->buf);
        if (fu->buf[0] && find_root_ex(fu->buf, root, sizeof(root), &count))
            str_copy(g_set.update, sizeof(g_set.update), root);
        else
            str_copy(g_set.update, sizeof(g_set.update), fu->buf);
        str_copy(g_set.dlc, sizeof(g_set.dlc), g_fields[FLD_WIZ_DLC].buf);
    }
    g_wizard_open = 0;
    g_wizard_prog = 0;
    {
        Field *mf = &g_fields[FLD_GAME];
        str_copy(mf->buf, sizeof(mf->buf), g_set.game);
        mf->cursor = cp_count2(mf->buf);
    }
    store_settings();
    refresh_game_status(1);
    set_state("Game folder set.", C_GOOD);
    log_line("Setup: game folder set to %s", g_set.game);
}
static void layout_wizard(void) {
    if (!g_wizard_open || !g_wiz_built) return;
    int fids[3] = {FLD_WIZ_GAME, FLD_WIZ_UPDATE, FLD_WIZ_DLC};
    for (int i = 0; i < 3; i++) {
        g_fields[fids[i]].rect = (Rect){g_wiz_x + 30, g_wiz_y + g_wiz_field_y[i], 440, 30};
        if (strcmp(g_fields[fids[i]].buf, g_wiz_last_in[i])) {
            str_copy(g_wiz_last_in[i], sizeof(g_wiz_last_in[i]), g_fields[fids[i]].buf);
            g_wiz_state[i] = folder_status(g_fields[fids[i]].buf, i, g_wiz_note[i], sizeof(g_wiz_note[i]),
                                           &g_wiz_note_col[i]);
            g_wiz_override_on = 0;
        }
    }
    if (g_wiz_override_on) {
        str_copy(g_wiz_summary, sizeof(g_wiz_summary), g_wiz_override);
        g_wiz_summary_col = g_wiz_override_col;
    } else if (g_wiz_state[0] == FS_EMPTY) {
        str_copy(g_wiz_summary, sizeof(g_wiz_summary), "Choose your game folder to begin.");
        g_wiz_summary_col = C_MUTED;
    } else if (g_wiz_state[0] == FS_PROBLEM || g_wiz_state[1] == FS_PROBLEM || g_wiz_state[2] == FS_PROBLEM) {
        str_copy(g_wiz_summary, sizeof(g_wiz_summary), "Fix the folder marked in red above.");
        g_wiz_summary_col = C_WARN;
    } else {
        str_copy(g_wiz_summary, sizeof(g_wiz_summary), "Ready: the update is read over the game when you play.");
        g_wiz_summary_col = C_GOOD;
    }
}
static void draw_wizard(void) {
    if (!g_wizard_open) return;
    float amount = 1.0f - (1.0f - g_wizard_prog) * (1.0f - g_wizard_prog) * (1.0f - g_wizard_prog);
    float rise = 18.0f * (1.0f - amount);
    {
        SDL_FRect fr = {0, 0, (float)g_winw / g_scale, (float)g_winh / g_scale};
        draw_set_color((Color){0, 0, 0, (int)(0.6f * amount * 255)});
        SDL_RenderFillRect(g_ren, &fr);
    }
    if (g_wiz_tex) {
        SDL_FRect dst = {g_wiz_x, g_wiz_y + rise, g_wiz_w, g_wiz_h};
        SDL_RenderTexture(g_ren, g_wiz_tex, NULL, &dst);
    }
    int fids[3] = {FLD_WIZ_GAME, FLD_WIZ_UPDATE, FLD_WIZ_DLC};
    for (int i = 0; i < 3; i++) {
        /* fields sit at absolute coords; the rise is over by the time they are usable */
        draw_field(&g_fields[fids[i]]);
        char fitted[256];
        fit_text(fitted, sizeof(fitted), g_wiz_note[i], 600, 12);
        draw_text_tex(g_wiz_x + 32, g_wiz_y + g_wiz_field_y[i] + 34, fitted, 12, W_REGULAR, g_wiz_note_col[i]);
        draw_tab_idx(g_tab_wiz_browse[i], rise, 0);
    }
    {
        char fitted[256];
        fit_text(fitted, sizeof(fitted), g_wiz_summary, 600, 13);
        draw_text_tex(g_wiz_x + 30, g_wiz_y + g_wiz_summary_y, fitted, 13, W_SEMIBOLD, g_wiz_summary_col);
    }
    draw_tab_idx(wizard_plan_ready() ? g_tab_wiz_go_use : g_tab_wiz_go_setup, rise, 0);
    draw_tab_idx(g_tab_wiz_cancel, rise, 0);
}

/* ---- hit testing, actions, events, main loop ---- */
enum { H_NONE, H_TAB, H_COMBO, H_FIELD, H_INISW, H_DIAGSW, H_ONLINE, H_LINK, H_SLIDER,
       H_POPUP_ROW, H_POPUP, H_POPUP_OUT, H_BTN_CELL, H_BTN_COMBO, H_BETA_CHECK,
       H_LOG_CLOSE, H_LOG_AREA, H_BROWSER_ROW };
typedef struct { int kind, idx, aux; } Hit;
static Hit g_press = {H_NONE, -1, 0};
static float g_down_x = 0, g_down_y = 0;
static int g_dragging = 0, g_drag_kind = 0; /* 1 page, 2 buttons list, 3 popup, 4 log, 5 slider */
static int g_pointer_down = 0;
static float g_down_scroll = 0, g_down_btnscroll = 0, g_down_popupscroll = 0;
static int g_down_logscroll = 0;
static int g_running = 0;
static int cp_count2(const char *s) { int n = 0; const char *p = s; while (utf8_next(&p)) n++; return n; }
static int cp_byte_pos(const char *s, int cpidx) {
    const char *p = s;
    int n = 0;
    while (n < cpidx) {
        const char *q = p;
        if (!utf8_next(&q)) break;
        p = q;
        n++;
    }
    return (int)(p - s);
}
static void field_blur_save(void) {
    if (g_focus < 0) return;
    int id = g_focus;
    g_focus = -1;
    SDL_StopTextInput(g_win);
    if (id == FLD_GAME) {
        pull_fields();
        refresh_game_status(1);
    } else if (id == FLD_NAME || id == FLD_PASS) {
        store_settings();
    }
}
static void field_focus(int id) {
    if (g_focus == id) return;
    field_blur_save();
    g_focus = id;
    SDL_StartTextInput(g_win);
}
static void field_insert(int id, const char *txt) {
    Field *f = &g_fields[id];
    if (!txt || !*txt) return;
    char add[256];
    str_copy(add, sizeof(add), txt);
    size_t room = (size_t)f->maxlen - strlen(f->buf);
    if (strlen(add) > room) add[room] = 0;
    if (!add[0]) return;
    int pos = cp_byte_pos(f->buf, f->cursor);
    if (pos < 0) pos = 0;
    if (pos > (int)strlen(f->buf)) pos = (int)strlen(f->buf);
    memmove(f->buf + pos + strlen(add), f->buf + pos, strlen(f->buf + pos) + 1);
    memcpy(f->buf + pos, add, strlen(add));
    f->cursor += cp_count2(add);
}
static void field_backspace(int id) {
    Field *f = &g_fields[id];
    if (f->cursor <= 0) return;
    int pos = cp_byte_pos(f->buf, f->cursor);
    int prev = cp_byte_pos(f->buf, f->cursor - 1);
    memmove(f->buf + prev, f->buf + pos, strlen(f->buf + pos) + 1);
    f->cursor--;
}
static void field_delete_fwd(int id) {
    Field *f = &g_fields[id];
    int pos = cp_byte_pos(f->buf, f->cursor);
    int next = cp_byte_pos(f->buf, f->cursor + 1);
    if (next <= pos) return;
    memmove(f->buf + pos, f->buf + next, strlen(f->buf + next) + 1);
}
static int delete_tree(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    if (!S_ISDIR(st.st_mode)) return unlink(path) == 0 ? 1 : 0;
    DIR *d = opendir(path);
    if (!d) return 0;
    int n = 0;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, "..")) continue;
        char sub[720];
        snprintf(sub, sizeof(sub), "%s/%s", path, de->d_name);
        n += delete_tree(sub);
    }
    closedir(d);
    if (rmdir(path) == 0) n++;
    return n;
}
static void do_play(void) {
    if (!(g_game_ready || g_game_warn)) {
        set_state("Choose your game folder first (Browse... or Set up...).", C_WARN);
        log_line("Play pressed but no game folder is ready");
        return;
    }
    pull_fields();
    refresh_game_status(0);
    if (!(g_game_ready || g_game_warn)) {
        set_state("Game folder not found. Use Browse... or Set up... to choose it.", C_WARN);
        log_line("Play pressed but game folder not found: %s", g_set.game);
        return;
    }
    store_settings();
    apply_play_env();
    log_line("Play: settings saved for %s", g_set.game);
#ifdef __ANDROID__
    /* The game's renderer needs Vulkan 1.2/1.3 core entry points. Android's loader only
       dispatches them when the platform is new enough, and the emulator's gfxstream driver
       is Vulkan 1.1: say so in the menu instead of failing inside the GPU init. */
    if (!g_vk_ready) {
        set_state("This device's Vulkan driver is too old for the game (Vulkan 1.3 required).",
                  C_WARN);
        log_line("Play: the Vulkan driver lacks 1.2/1.3 entry points");
        return;
    }
#endif
    typedef int (*GameMainFn)(int, char **);
    GameMainFn fn = (GameMainFn)dlsym(RTLD_DEFAULT, "lbppc_game_main");
    if (fn) {
        /* the prepared boot image pushed with the dump (android/files/lbppc.args) */
        static char boot_path[640], content_path[640], user_path[640];
        snprintf(boot_path, sizeof(boot_path), "/data/local/tmp/lbppc/out/boot-linked.bin");
        snprintf(content_path, sizeof(content_path), "/data/local/tmp/lbppc/out/content.bin");
        const char *missing = !file_readable2(boot_path) ? boot_path
                            : !file_readable2(content_path) ? content_path : NULL;
        if (missing) {
            set_state("Prepared game files are missing. Run the Android prep and push steps.", C_WARN);
            log_line("Play: required prepared file is missing or unreadable: %s", missing);
            return;
        }
        snprintf(user_path, sizeof(user_path), "%s/user", g_base);
        g_game_argv[0] = (char *)"lbppc";
        g_game_argv[1] = boot_path;
        g_game_argv[2] = (char *)"--content-profile";
        g_game_argv[3] = content_path;
        g_game_argv[4] = (char *)"--app0";
        g_game_argv[5] = g_set.game;
        g_game_argv[6] = (char *)"--user";
        g_game_argv[7] = user_path;
        g_game_argv[8] = (char *)"--timeout";
        g_game_argv[9] = (char *)"0";
        g_game_argv[10] = NULL;
        g_game_argc = 10;
        set_state("Starting...", C_WARN);
        log_line("Play: starting the game (%s)", g_set.game);
        if (!game_crash_marker(1)) {
            set_state("Crash recovery logging could not be enabled.", C_ERROR);
            log_line("Launcher: could not save the game crash marker: %s", strerror(errno));
        }
        rotate_to_landscape();
        g_play_requested = 1;
    } else {
        set_state("Settings saved.", C_GOOD);
    }
}
static void beta_close(void) {
    if (!g_beta_open) return;
    if (g_beta_dont) {
        g_set.beta_seen = 1;
        store_settings();
    }
    g_beta_open = 0;
    g_beta_prog = 0;
    log_line("Beta notice closed");
}
static int name_equal_fold(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == *b;
}
static void friend_add_action(void) {
    pull_fields();
    char other[64];
    str_copy(other, sizeof(other), g_fields[FLD_FRIEND].buf);
    char *s = other;
    while (*s == ' ' || *s == '\t') s++;
    char *e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
    if (!name_valid(s) || name_equal_fold(s, g_set.online_name)) {
        set_status(&g_st_friends, "Type another player's online name.", C_ERROR);
        return;
    }
    if (!name_valid(g_set.online_name) || strlen(g_set.password) < 8) {
        set_status(&g_st_friends, "Create an account (Online, on the left) to add friends.", C_ERROR);
        return;
    }
    set_status(&g_st_friends, "Friends sign in arrives with the full game build.", C_WARN);
    log_line("Add friend %s (not sent in this build)", s);
}
static void trophy_save_action(void) {
    char norm[64], err[128];
    if (!trophy_key_normalize(g_fields[FLD_TROPHY].buf, norm, sizeof(norm), err, sizeof(err))) {
        set_status(&g_st_trophy, err, C_ERROR);
        return;
    }
    str_copy(g_fields[FLD_TROPHY].buf, sizeof(g_fields[FLD_TROPHY].buf), norm);
    g_fields[FLD_TROPHY].cursor = cp_count2(norm);
    trophy_key_save(norm);
    if (norm[0])
        set_status(&g_st_trophy, "Key saved. It is checked once your game is set up.", C_MUTED);
    else
        set_status(&g_st_trophy, "No key: trophies still unlock, without names", C_MUTED);
    log_line("Trophy key saved");
}
static void clear_cache_action(void) {
    if (!g_cache_armed) {
        g_cache_armed = 1;
        g_cache_arm_at = SDL_GetTicks();
        set_status(&g_st_debug, "Press Clear shader cache again to delete it.", C_WARN);
        return;
    }
    g_cache_armed = 0;
    char cache[640];
    snprintf(cache, sizeof(cache), "%s/user/cache", g_base);
    DIR *d = opendir(cache);
    int removed = 0, found = 0;
    if (d) {
        struct dirent *de;
        char names[16][128];
        int nn = 0;
        while ((de = readdir(d)) != NULL && nn < 16) {
            if (strncmp(de->d_name, "CUSA", 4)) continue;
            char sub[720];
            snprintf(sub, sizeof(sub), "%s/%s", cache, de->d_name);
            struct stat st;
            if (stat(sub, &st) == 0 && S_ISDIR(st.st_mode)) str_copy(names[nn++], 128, de->d_name);
        }
        closedir(d);
        found = nn > 0;
        for (int i = 0; i < nn; i++) {
            char sub[720];
            snprintf(sub, sizeof(sub), "%s/%s", cache, names[i]);
            removed += delete_tree(sub);
        }
    }
    if (!found)
        set_status(&g_st_debug, "The shader cache is already empty.", C_GOOD);
    else {
        set_status(&g_st_debug, "Shader cache cleared. It is rebuilt the next time you press Play.", C_GOOD);
        log_line("Shader cache cleared (%d entries)", removed);
    }
}
static void reset_inputs_action(void) {
    if (!g_reset_armed) {
        g_reset_armed = 1;
        g_reset_arm_at = SDL_GetTicks();
        set_status(&g_st_buttons, "Reset everything? Click Reset to defaults again.", C_WARN);
        return;
    }
    g_reset_armed = 0;
    input_defaults();
    input_save();
    set_status(&g_st_buttons, "Controls reset to the defaults.", C_GOOD);
    log_line("Controls reset to the defaults");
}
static void toggle_log_overlay(void) {
    g_log_open = !g_log_open;
    if (g_log_open) {
        g_log_scroll = 0;
        write_log_file();
    }
}
static void combo_apply(Combo *c) {
    const char *v = c->opts[c->cur].value;
    switch (c->id) {
        case CB_RES: str_copy(g_set.resolution, sizeof(g_set.resolution), v); break;
        case CB_FRAMERATE: str_copy(g_set.frame_rate, sizeof(g_set.frame_rate), v); break;
        case CB_FRAMEGEN: str_copy(g_set.frame_gen, sizeof(g_set.frame_gen), v); break;
        case CB_VSYNC: g_set.vsync = !strcmp(v, "on"); break;
        case CB_UPSCALING: str_copy(g_set.upscaling, sizeof(g_set.upscaling), v); break;
        case CB_UPSCALE_DETAIL:
            if (c->detail_kind == 1) str_copy(g_set.upscaling_quality, sizeof(g_set.upscaling_quality), v);
            else if (c->detail_kind == 2) str_copy(g_set.sharpening, sizeof(g_set.sharpening), v);
            break;
        case CB_LANGUAGE:
            str_copy(g_set.language, sizeof(g_set.language), v);
            set_state("The launcher changes language the next time it starts.", C_MUTED);
            break;
        case CB_SAVEFILE: str_copy(g_set.save_file, sizeof(g_set.save_file), v); break;
        case CB_DISCORD:
            str_copy(g_set.discord, sizeof(g_set.discord), v);
            ini_set("discord_in_game", !strcmp(v, "game") ? "1" : "0");
            break;
        case CB_TOUCH_LAYOUT:
            str_copy(g_set.touch_layout, sizeof(g_set.touch_layout), v);
            ini_set("touch_pad_layout", v);
            break;
        case CB_MENULOOK:
            ini_set("menu_style_seen", "4");
            ini_set("menu_style", v);
            break;
        default: break;
    }
    store_settings();
    log_line("Setting %s = %s", c->title && c->title[0] ? c->title : "Upscaler detail", v);
}
static void capture_cancel(const char *msg) {
    g_capture_row = -1;
    if (msg) set_status(&g_st_buttons, msg, C_MUTED);
}
static void capture_assign(const char *name) {
    int row = g_capture_row, slot = g_capture_slot;
    if (row < 0) return;
    const char *reason = reserved_reason(name);
    char kl[48];
    key_label_of(name, kl, sizeof(kl));
    if (reason) {
        char buf[256];
        snprintf(buf, sizeof(buf), "%s %s in the game. Press another key, or Esc.", kl, reason);
        set_status(&g_st_buttons, buf, C_ERROR);
        return;
    }
    int prev = input_bind_key(row, slot, name);
    input_save();
    g_capture_row = -1;
    char buf[256];
    if (prev >= 0 && prev != row)
        snprintf(buf, sizeof(buf), "%s moved from %s to %s.", kl, ACTIONS[prev].label, ACTIONS[row].label);
    else
        snprintf(buf, sizeof(buf), "%s: %s.", ACTIONS[row].label, kl);
    set_status(&g_st_buttons, buf, C_GOOD);
    log_line("Controls: %s", buf);
}
static int DIAG_ORDER[9] = {0, 1, 2, 5, 6, 3, 4, 7, 8};
static Hit widget_at(float x, float y) {
    Hit none = {H_NONE, -1, 0};
    float ry = y - g_scroll; /* modals are drawn without page scroll */
    if (g_beta_open) {
        if (g_beta_prog < 0.9f) return none;
        if (x >= g_beta_check_rect.x && x <= g_beta_check_rect.x + g_beta_check_rect.w &&
            ry >= g_beta_check_rect.y && ry <= g_beta_check_rect.y + g_beta_check_rect.h) {
            Hit h = {H_BETA_CHECK, -1, 0};
            return h;
        }
        int order[2] = {g_tab_gotit, g_tab_betajoin};
        for (int i = 0; i < 2; i++) {
            int ti = order[i];
            if (ti >= 0 && rect_hit(tab_hit_rect(ti), x, ry)) {
                Hit h = {H_TAB, ti, 0};
                return h;
            }
        }
        return none;
    }
    if (g_wizard_open) {
        if (g_wizard_prog < 0.9f) return none;
        int wfids[3] = {FLD_WIZ_GAME, FLD_WIZ_UPDATE, FLD_WIZ_DLC};
        for (int i = 0; i < 3; i++)
            if (rect_hit(g_fields[wfids[i]].rect, x, ry)) {
                Hit h = {H_FIELD, wfids[i], 0};
                return h;
            }
        int wtabs[6] = {g_tab_wiz_browse[0], g_tab_wiz_browse[1], g_tab_wiz_browse[2],
                        g_tab_wiz_go_setup, g_tab_wiz_go_use, g_tab_wiz_cancel};
        for (int i = 0; i < 6; i++) {
            int ti = wtabs[i];
            if (ti >= 0 && rect_hit(tab_hit_rect(ti), x, ry)) {
                Hit h = {H_TAB, ti, 0};
                return h;
            }
        }
        return none;
    }
    if (g_popup.open) {
        if (rect_hit(g_popup.rect, x, y)) {
            int row = (int)((y - g_popup.rect.y + g_popup.scroll) / 34.0f);
            if (row >= 0 && row < g_popup.nopts) {
                Hit h = {H_POPUP_ROW, row, 0};
                return h;
            }
            Hit h = {H_POPUP, -1, 0};
            return h;
        }
        Hit h = {H_POPUP_OUT, -1, 0};
        return h;
    }
    if (g_log_open) {
        if (rect_hit(g_log_close_rect, x, ry)) {
            Hit h = {H_LOG_CLOSE, -1, 0};
            return h;
        }
        Rect panel = {140, 250, 900, 520};
        Rect ta = {160, 296, 844, 438};
        if (rect_hit(ta, x, ry)) {
            Hit h = {H_LOG_AREA, -1, 0};
            return h;
        }
        if (!rect_hit(panel, x, ry)) {
            Hit h = {H_LOG_CLOSE, 1, 0};
            return h;
        }
        return none;
    }
    /* Prefer the painted tab over a neighbour's expanded touch target. */
    {
        int best = -1;
        float bestd = 3.4e38f;
        int best_painted = 0;
        for (int i = g_tabs_n - 1; i >= 0; i--) {
            Tab *t = &g_tabs[i];
            if (t->pagevis == PAGE_CUSTOM) continue;
            if (!(t->pagevis == PAGE_ALL || t->pagevis == g_page)) continue;
            Rect r = tab_hit_rect(i);
            if (!rect_hit(r, x, y)) continue;
            float dx = x - (r.x + r.w / 2), dy = y - (r.y + r.h / 2);
            float d = dx * dx + dy * dy;
            int painted = tab_paint_contains(t, x, y);
            if (painted > best_painted || (painted == best_painted && d < bestd)) {
                bestd = d;
                best = i;
                best_painted = painted;
            }
        }
        if (best >= 0) {
            Hit h = {H_TAB, best, 0};
            return h;
        }
    }
    /* bottom bar links */
    int barlinks[4] = {LINK_BAR_DISCORD, LINK_BAR_REPORT, LINK_BAR_SHOWLOG, LINK_BAR_SHORTCUT};
    for (int i = 0; i < 4; i++) {
        Link *l = link_by_id(barlinks[i]);
        if (rect_hit(l->rect, x, y)) {
            Hit h = {H_LINK, l->id, 0};
            return h;
        }
    }
    /* friends panel field (every page) */
    if (rect_hit(g_fields[FLD_FRIEND].rect, x, y)) {
        Hit h = {H_FIELD, FLD_FRIEND, 0};
        return h;
    }
    if (g_page == PAGE_GAME) {
        if (rect_hit(link_by_id(LINK_ANDROID_OPTIMIZE)->rect, x, y)) {
            Hit h = {H_LINK, LINK_ANDROID_OPTIMIZE, 0};
            return h;
        }
        int order[8] = {CB_RES, CB_DISPLAY, CB_FRAMERATE, CB_FRAMEGEN, CB_VSYNC, CB_UPSCALING, CB_LANGUAGE, CB_SAVEFILE};
        for (int i = 0; i < 8; i++) {
            Combo *c = combo_by_id(order[i]);
            if (rect_hit(c->rect, x, y)) {
                Hit h = {H_COMBO, c->id, 0};
                return h;
            }
        }
        Combo *det = combo_by_id(CB_UPSCALE_DETAIL);
        if (det->detail_kind && rect_hit(det->rect, x, y)) {
            Hit h = {H_COMBO, det->id, 0};
            return h;
        }
        int flds[3] = {FLD_GAME, FLD_NAME, FLD_PASS};
        for (int i = 0; i < 3; i++)
            if (rect_hit(g_fields[flds[i]].rect, x, y)) {
                Hit h = {H_FIELD, flds[i], 0};
                return h;
            }
        if (rect_hit(g_online_rect, x, y)) {
            Hit h = {H_ONLINE, -1, 0};
            return h;
        }
        if (rect_hit(link_by_id(LINK_SHOWPASS)->rect, x, y)) {
            Hit h = {H_LINK, LINK_SHOWPASS, 0};
            return h;
        }
        if (rect_hit(combo_by_id(CB_DISCORD)->rect, x, y)) {
            Hit h = {H_COMBO, CB_DISCORD, 0};
            return h;
        }
    } else if (g_page == PAGE_CONTROLS) {
        const char *keys3[3] = {"pad_background", "mouse_create", "local_coop"};
        for (int i = 0; i < 3; i++) {
            int si = inisw_by_key(keys3[i]);
            if (si >= 0 && rect_hit(g_inisw[si].rect, x, y)) {
                Hit h = {H_INISW, si, 0};
                return h;
            }
        }
        Rect track = {g_gyro_track.x - 4, g_gyro_track.y - 4, g_gyro_track.w + 8, g_gyro_track.h + 8};
        if (rect_hit(track, x, y)) {
            Hit h = {H_SLIDER, -1, 0};
            return h;
        }
        for (int slider = 1; slider <= 4; slider++) {
            Rect track = touch_track_by_id(slider);
            track.x -= 4; track.y -= 4; track.w += 8; track.h += 8;
            if (rect_hit(track, x, y)) {
                Hit h = {H_SLIDER, -1, slider};
                return h;
            }
        }
        if (rect_hit(link_by_id(LINK_RESET)->rect, x, y)) {
            Hit h = {H_LINK, LINK_RESET, 0};
            return h;
        }
        if (rect_hit(g_btn_list_rect, x, y)) {
            float cy = y - (g_btn_list_rect.y + 6) + g_btn_scroll;
            int row = (int)(cy / 36.0f);
            if (row >= 0 && row < 30 && cy >= 0) {
                float rx = x - g_btn_list_rect.x;
                if (rx >= 250 && rx < 400) {
                    Hit h = {H_BTN_CELL, row, 0};
                    return h;
                }
                if (rx >= 410 && rx < 560 && (g_bind[row].nkeys > 0 || (g_capture_row == row && g_capture_slot == 1))) {
                    Hit h = {H_BTN_CELL, row, 1};
                    return h;
                }
                if (rx >= 580 && rx < 750 && !is_stick_output(ACTIONS[row].output)) {
                    Hit h = {H_BTN_COMBO, row, 0};
                    return h;
                }
            }
            Hit h = {H_BTN_CELL, -1, 0};
            return h;
        }
    } else if (g_page == PAGE_EXTRAS) {
        for (int i = 0; i < N_INI_SW; i++) {
            const IniSwDef *d = &INI_SW_DEFS[i];
            if (d->page != PAGE_EXTRAS) continue;
            if (d->group == 1 && !g_extras_more) continue;
            if (rect_hit(g_inisw[i].rect, x, y)) {
                Hit h = {H_INISW, i, 0};
                return h;
            }
        }
        if (rect_hit(g_fields[FLD_TROPHY].rect, x, y)) {
            Hit h = {H_FIELD, FLD_TROPHY, 0};
            return h;
        }
        if (rect_hit(link_by_id(LINK_TROPHY_SHOW)->rect, x, y)) {
            Hit h = {H_LINK, LINK_TROPHY_SHOW, 0};
            return h;
        }
        if (rect_hit(combo_by_id(CB_MENULOOK)->rect, x, y)) {
            Hit h = {H_COMBO, CB_MENULOOK, 0};
            return h;
        }
        if (rect_hit(link_by_id(LINK_MORE)->rect, x, y)) {
            Hit h = {H_LINK, LINK_MORE, 0};
            return h;
        }
    } else if (g_page == PAGE_DEBUG) {
        for (int i = 0; i < 9; i++)
            if (rect_hit(g_diagsw[DIAG_ORDER[i]].rect, x, y)) {
                Hit h = {H_DIAGSW, DIAG_ORDER[i], 0};
                return h;
            }
        int ieff = inisw_by_key("effect_capture");
        if (ieff >= 0 && rect_hit(g_inisw[ieff].rect, x, y)) {
            Hit h = {H_INISW, ieff, 0};
            return h;
        }
        if (rect_hit(link_by_id(LINK_CLEAR_CACHE)->rect, x, y)) {
            Hit h = {H_LINK, LINK_CLEAR_CACHE, 0};
            return h;
        }
    }
    return none;
}
/* Exercise the same render transform and hit tester used by real touches.
   Enable with LBPMOBILE_VERIFY_HITBOXES=1 for device verification. */
static int verify_hit_point(float x, float y, int kind, int idx) {
    float wx, wy, dx, dy;
    if (!SDL_RenderCoordinatesToWindow(g_ren, x, y - g_scroll, &wx, &wy)) return -1;
    if (wx < 0 || wy < 0 || wx >= g_winw || wy >= g_winh) return 0;
    window_to_design(wx, wy, &dx, &dy);
    Hit h = widget_at(dx, dy);
    if (h.kind != kind || h.idx != idx) {
        LOGE("Hitbox mismatch page=%d design=%.1f,%.1f window=%.1f,%.1f expected=%d/%d got=%d/%d",
             g_page, x, y, wx, wy, kind, idx, h.kind, h.idx);
        return -1;
    }
    return 1;
}
static void verify_launcher_hitboxes(void) {
    const char *enabled = getenv("LBPMOBILE_VERIFY_HITBOXES");
    char marker[640];
    snprintf(marker, sizeof(marker), "%s/verify-hitboxes", g_base);
    if ((!enabled || strcmp(enabled, "1")) && access(marker, F_OK) != 0) return;
    int old_page = g_page, old_more = g_extras_more;
    float old_scroll = g_scroll;
    int passed = 0, failed = 0;
    g_extras_more = 1;
    for (int page = PAGE_GAME; page <= PAGE_DEBUG; ++page) {
        g_page = page;
        for (int step = 0; step < 3; ++step) {
            g_scroll = 0;
            layout_all();
            g_scroll = g_maxscroll * step / 2;
            set_design_view();
            for (int i = 0; i < g_tabs_n; ++i) {
                Tab *t = &g_tabs[i];
                if (!t->is_page_tab) continue;
                for (int part = 1; part <= 3; ++part) {
                    float x = t->cx + (part - 2) * t->w * t->scale_cur / 4;
                    int result = verify_hit_point(x, t->cy, H_TAB, i);
                    passed += result > 0; failed += result < 0;
                }
            }
            for (int i = 0; i < N_INI_SW; ++i) {
                if (g_inisw[i].def->page != page) continue;
                Rect r = g_inisw[i].rect;
                if (r.w <= 0 || r.h <= 0) continue;
                for (int part = 0; part < 2; ++part) {
                    int result = verify_hit_point(r.x + (part ? (30 + r.w) / 2 : 11), r.y + 11, H_INISW, i);
                    passed += result > 0; failed += result < 0;
                }
            }
            if (page == PAGE_DEBUG) for (int i = 0; i < 9; ++i) {
                int di = DIAG_ORDER[i];
                Rect r = g_diagsw[di].rect;
                for (int part = 0; part < 2; ++part) {
                    int result = verify_hit_point(r.x + (part ? (30 + r.w) / 2 : 11), r.y + 11, H_DIAGSW, di);
                    passed += result > 0; failed += result < 0;
                }
            }
        }
    }
    g_page = old_page; g_extras_more = old_more; g_scroll = old_scroll;
    layout_all();
    LOGI("Launcher hitbox verification: %d points passed, %d failed", passed, failed);
}
static void activate(Hit h) {
    switch (h.kind) {
        case H_TAB: {
            Tab *t = &g_tabs[h.idx];
            if (!t->enabled) {
                if (t->action == TA_PLAY) {
                    set_state("Choose your game folder first (Browse... or Set up...).", C_WARN);
                    log_line("Play pressed but the game folder isn't ready");
                }
                return;
            }
            switch (t->action) {
                case TA_PAGE: g_page = t->arg; break;
                case TA_PLAY: do_play(); break;
                case TA_BROWSE:
                    browser_open(BR_GAME, g_fields[FLD_GAME].buf);
                    break;
                case TA_SETUP:
                    wizard_open();
                    break;
                case TA_WIZ_BROWSE: {
                    int targets[3] = {FLD_WIZ_GAME, FLD_WIZ_UPDATE, FLD_WIZ_DLC};
                    int bt[3] = {BR_WIZ_GAME, BR_WIZ_UPDATE, BR_WIZ_DLC};
                    browser_open(bt[t->arg], g_fields[targets[t->arg]].buf);
                    break;
                }
                case TA_WIZ_GO: wizard_go(); break;
                case TA_WIZ_CANCEL:
                    g_wizard_open = 0;
                    g_wizard_prog = 0;
                    break;
                case TA_CREATE_ACCT: {
                    store_settings();
                    if (!name_valid(g_set.online_name) || strlen(g_set.password) < 8)
                        set_status(&g_st_account,
                                   "3 to 16 letters, digits, - or _, and a password of 8 or more characters.", C_ERROR);
                    else
                        set_status(&g_st_account, "Account sign-in arrives with the full game build.", C_WARN);
                    log_line("Create account pressed");
                    break;
                }
                case TA_SIGNIN:
                    if (lbppc_signin_signed_in()) {
                        lbppc_signin_sign_out();
                        set_status(&g_st_account, "Signed out.", C_MUTED);
                        log_line("Signed out of lbppc.com");
                    } else if (lbppc_signin_begin(menu_open_url, 0) == 0) {
                        set_status(&g_st_account, "Finish signing in in your browser...", C_MUTED);
                        log_line("lbppc.com sign-in started (browser)");
                    } else {
                        set_status(&g_st_account, lbppc_signin_status(), C_ERROR);
                        log_line("lbppc.com sign-in could not start: %s", lbppc_signin_status());
                    }
                    break;
                case TA_JOIN_DISCORD: SDL_OpenURL("https://discord.gg/YqfBQCU4vc"); break;
                case TA_GOTIT: beta_close(); break;
                case TA_ADD_FRIEND: friend_add_action(); break;
                case TA_SAVE_TROPHY: trophy_save_action(); break;
                case TA_RENAME_SAVE: set_state("Main cannot be renamed.", C_MUTED); break;
                default: break;
            }
            break;
        }
        case H_COMBO: {
            Combo *c = combo_by_id(h.idx);
            popup_open_for(c->opts, c->nopts, c->cur, c->rect, 0, c->id, -1);
            break;
        }
        case H_POPUP_ROW: {
            if (g_popup.kind == 0) {
                Combo *c = combo_by_id(g_popup.combo_id);
                c->cur = h.idx;
                popup_close();
                combo_apply(c);
            } else {
                int row = g_popup.row;
                const char *v = g_pad_opts[h.idx].value;
                if (row >= 0 && row < 30) {
                    if (!v || !*v) g_bind[row].npad = 0;
                    else {
                        str_copy(g_bind[row].pad[0], 40, v);
                        if (g_bind[row].npad < 1) g_bind[row].npad = 1;
                    }
                    input_save();
                    char buf[256];
                    snprintf(buf, sizeof(buf), "%s: %s on the controller.", ACTIONS[row].label,
                             g_pad_opts[h.idx].label);
                    set_status(&g_st_buttons, buf, C_GOOD);
                    log_line("Controls: %s", buf);
                }
                popup_close();
            }
            break;
        }
        case H_POPUP_OUT: popup_close(); break;
        case H_INISW: {
            IniSw *sw = &g_inisw[h.idx];
            const char *key = sw->def->key;
            if (!strcmp(key, "record_generated")) {
                const char *reason = record_generated_reason();
                if (reason) {
                    set_status(&g_st_extras, reason, C_WARN);
                    break;
                }
            }
            sw->on = !sw->on;
            ini_set(key, sw->on ? "1" : "0");
            if (!strcmp(key, "touch_pad")) {
                g_set.touch_enabled = sw->on;
                if (sw->on && g_touch_in_game) touch_pad_attach();
                else touch_pad_detach();
            }
            if (sw->def->page == PAGE_EXTRAS) set_status(&g_st_extras, "Saved.", C_GOOD);
            else if (sw->def->page == PAGE_CONTROLS) set_status(&g_st_pads, "Saved.", C_GOOD);
            else if (sw->def->page == PAGE_DEBUG) set_status(&g_st_debug, "Saved.", C_GOOD);
            log_line("Saved %s=%s", key, sw->on ? "1" : "0");
            break;
        }
        case H_DIAGSW: {
            int di = g_diagsw[h.idx].idx;
            g_set.diag[di] = !g_set.diag[di];
            store_settings();
            set_status(&g_st_debug, "Saved.", C_GOOD);
            log_line("Setting %s = %s", DIAG[di].key, g_set.diag[di] ? "on" : "off");
            break;
        }
        case H_ONLINE:
            g_set.online = !g_set.online;
            store_settings();
            log_line("Online %s", g_set.online ? "on" : "off");
            break;
        case H_LINK: {
            switch (h.idx) {
                case LINK_SHOWPASS: g_fields[FLD_PASS].shown = !g_fields[FLD_PASS].shown; break;
                case LINK_TROPHY_SHOW: g_fields[FLD_TROPHY].shown = !g_fields[FLD_TROPHY].shown; break;
                case LINK_MORE: g_extras_more = !g_extras_more; break;
                case LINK_CLEAR_CACHE: clear_cache_action(); break;
                case LINK_ANDROID_OPTIMIZE:
                    str_copy(g_set.resolution, sizeof(g_set.resolution), "1280x720");
                    str_copy(g_set.frame_rate, sizeof(g_set.frame_rate), "30");
                    str_copy(g_set.frame_gen, sizeof(g_set.frame_gen), "off");
                    str_copy(g_set.upscaling, sizeof(g_set.upscaling), "off");
                    g_set.vsync = 1;
                    g_set.diag[3] = 1;
                    combo_by_id(CB_RES)->cur = opts_find(RES_OPTS, 9, g_set.resolution);
                    combo_by_id(CB_FRAMERATE)->cur = opts_find(FRAMERATE_OPTS, 4, g_set.frame_rate);
                    combo_by_id(CB_FRAMEGEN)->cur = opts_find(FRAMEGEN_OPTS, 2, g_set.frame_gen);
                    combo_by_id(CB_VSYNC)->cur = 0;
                    combo_by_id(CB_UPSCALING)->cur = opts_find(UPSCALING_OPTS, 3, g_set.upscaling);
                    store_settings();
                    set_state("720p performance settings saved for the next Play.", C_GOOD);
                    log_line("Android performance preset: 1280x720, 30 fps, frame generation off");
                    break;
                case LINK_RESET: reset_inputs_action(); break;
                case LINK_BAR_DISCORD: SDL_OpenURL("https://discord.gg/YqfBQCU4vc"); break;
                case LINK_BAR_REPORT:
                    make_report();
                    set_state("Report saved. See files/out/reports.", C_GOOD);
                    break;
                case LINK_BAR_SHOWLOG: toggle_log_overlay(); break;
                case LINK_BAR_SHORTCUT:
                    set_state("On Android, launch LBPMobile from your home screen.", C_MUTED);
                    break;
                case LINK_OPEN_LOGFILE:
                    set_state("Log file: files/out/last_run.log", C_MUTED);
                    log_line("Launcher: log file is files/out/last_run.log");
                    break;
                default: break;
            }
            break;
        }
        case H_BTN_CELL:
            if (h.idx >= 0) {
                g_capture_row = h.idx;
                g_capture_slot = h.aux;
                char buf[256];
                snprintf(buf, sizeof(buf), "Press the new key or mouse button for %s (Esc cancels).",
                         ACTIONS[h.idx].label);
                set_status(&g_st_buttons, buf, C_ORANGE);
            }
            break;
        case H_BTN_COMBO: {
            int row = h.idx;
            int cur = 0;
            if (g_bind[row].npad > 0) cur = opts_find(g_pad_opts, g_pad_opts_n, g_bind[row].pad[0]);
            const int cols[3] = {250, 410, 580};
            Rect cell = {g_btn_list_rect.x + cols[2], g_btn_list_rect.y + 6 + row * 36 - g_btn_scroll + 2, 170, 26};
            popup_open_for(g_pad_opts, g_pad_opts_n, cur, cell, 1, -1, row);
            break;
        }
        case H_BETA_CHECK: g_beta_dont = !g_beta_dont; break;
        case H_LOG_CLOSE:
            g_log_open = 0;
            write_log_file();
            break;
        default: break;
    }
}
static void gyro_drag_to(float x) {
    float pos = (x - g_gyro_track.x) / (g_gyro_track.w > 0 ? g_gyro_track.w : 1);
    g_gyro = gyro_from_pos(pos);
}
static int hits_equal(Hit a, Hit b) { return a.kind == b.kind && a.idx == b.idx && a.aux == b.aux; }
static Uint32 g_last_finger_ms = 0;
static float g_last_finger_x = 0, g_last_finger_y = 0;
static void pointer_down_src(float x, float y, int button, int from_finger, SDL_FingerID fid) {
    (void)button;
    if (from_finger && g_set.touch_enabled && g_touch_in_game && !g_beta_open) {
        float ry = y - g_scroll;
        int stick = -1;
        int act = touch_overlay_hit(x, ry, &stick);
        if (act >= 0 || stick >= 0) {
            touch_finger_down(fid, act, stick, x, ry);
            return;
        }
    }
    g_ptr_x = x;
    g_ptr_y = y;
    g_down_x = x;
    g_down_y = y;
    g_dragging = 0;
    g_pointer_down = 1;
    g_down_scroll = g_scroll;
    g_down_btnscroll = g_btn_scroll;
    g_down_popupscroll = g_popup.open ? g_popup.scroll : 0;
    g_down_logscroll = g_log_scroll;
    if (g_capture_row >= 0) {
        g_press = (Hit){H_NONE, -1, 0};
        g_press_tab = -1;
        g_drag_kind = 0;
        return;
    }
    if (button == 3) {
        Hit h = widget_at(x, y);
        if (h.kind == H_BTN_CELL && h.idx >= 0) {
            input_clear_key(h.idx, h.aux);
            input_save();
            char buf[128];
            snprintf(buf, sizeof(buf), "%s: key cleared.", ACTIONS[h.idx].label);
            set_status(&g_st_buttons, buf, C_GOOD);
            log_line("Controls: %s", buf);
        }
        g_press = (Hit){H_NONE, -1, 0};
        g_press_tab = -1;
        g_drag_kind = 0;
        return;
    }
    Hit h = widget_at(x, y);
    g_press = h;
    g_press_tab = h.kind == H_TAB ? h.idx : -1;
    LOGI("tap down design=%.1f,%.1f win=%dx%d scale=%.3f ox=%.1f oy=%.1f hit kind=%d idx=%d", x, y, g_winw, g_winh, g_scale, g_ox, g_oy, h.kind, h.idx);
    if (h.kind == H_FIELD) {
        field_focus(h.idx);
        g_drag_kind = 0;
        return;
    }
    if (h.kind == H_SLIDER) {
        if (h.aux == 0) {
            g_drag_kind = 5;
            gyro_drag_to(x);
        } else {
            g_drag_kind = 6;
            g_touch_slider_id = h.aux;
            touch_setting_drag_to(g_touch_slider_id, x);
        }
        return;
    }
    if (g_popup.open) g_drag_kind = rect_hit(g_popup.rect, x, y) ? 3 : 0;
    else if (g_log_open) {
        Rect ta = {160, 296, 844, 438};
        g_drag_kind = rect_hit(ta, x, y) ? 4 : 0;
    } else if (g_page == PAGE_CONTROLS && rect_hit(g_btn_list_rect, x, y)) g_drag_kind = 2;
    else g_drag_kind = 1;
    if (h.kind == H_NONE && g_focus >= 0 && !g_popup.open && !g_log_open && !g_beta_open) field_blur_save();
}
static void pointer_motion_src(float x, float y, SDL_FingerID fid) {
    if (fid != 0 && g_set.touch_enabled && g_touch_in_game && touch_finger_motion(fid, x, y - g_scroll)) return;
    g_ptr_x = x;
    g_ptr_y = y;
    if (!g_pointer_down) {
        Hit h = widget_at(x, y);
        g_hover_tab = h.kind == H_TAB ? h.idx : -1;
        return;
    }
    float dx = x - g_down_x, dy = y - g_down_y;
    if (!g_dragging && (fabsf(dx) > 12 || fabsf(dy) > 12)) {
        g_dragging = 1;
        g_press_tab = -1;
    }
    if (g_drag_kind == 5) {
        gyro_drag_to(x);
        return;
    }
    if (g_drag_kind == 6) {
        touch_setting_drag_to(g_touch_slider_id, x);
        return;
    }
    if (!g_dragging) return;
    if (g_drag_kind == 2) {
        float mx = 12 + 30 * 36 - (g_btn_list_rect.h > 0 ? g_btn_list_rect.h : 386);
        if (mx < 0) mx = 0;
        g_btn_scroll = clampf(g_down_btnscroll - dy, 0, mx);
    } else if (g_drag_kind == 3 && g_popup.open) {
        float mx = g_popup.nopts * 34.0f - (g_popup.rect.h - 2);
        if (mx < 0) mx = 0;
        g_popup.scroll = clampf(g_down_popupscroll - dy, 0, mx);
    } else if (g_drag_kind == 4) {
        int vis = 29;
        int mx = g_logn - vis;
        if (mx < 0) mx = 0;
        int v = g_down_logscroll - (int)(dy / 15.0f);
        if (v < 0) v = 0;
        if (v > mx) v = mx;
        g_log_scroll = v;
    } else if (g_drag_kind == 1) {
        g_scroll = clampf(g_down_scroll - dy, 0, g_maxscroll);
    }
}
static void pointer_down(float x, float y, int button) { pointer_down_src(x, y, button, 0, 0); }
static void pointer_motion(float x, float y) { pointer_motion_src(x, y, 0); }
static void pointer_up_src(float x, float y, SDL_FingerID fid) {
    if (fid != 0 && g_set.touch_enabled && g_touch_in_game && touch_finger_up(fid)) return;
    g_ptr_x = x;
    g_ptr_y = y;
    if (g_drag_kind == 5) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%.2f", g_gyro);
        ini_set("gyro_sensitivity", buf);
        set_status(&g_st_pads, "Saved.", C_GOOD);
        log_line("Setting gyro_sensitivity = %s", buf);
    } else if (g_drag_kind == 6) {
        touch_setting_save(g_touch_slider_id);
    } else {
        Hit up = widget_at(x, y);
        float dist = sqrtf((x - g_down_x) * (x - g_down_x) + (y - g_down_y) * (y - g_down_y));
        int scrolled = g_dragging && g_drag_kind != 5 && dist > 24.0f;
        LOGI("tap up design=%.1f,%.1f hit kind=%d idx=%d press kind=%d idx=%d dragging=%d dist=%.1f", x, y, up.kind, up.idx, g_press.kind, g_press.idx, g_dragging, dist);
        if (!scrolled && hits_equal(g_press, up)) activate(up);
        else if (!scrolled && g_press.kind == H_POPUP_OUT && up.kind == H_POPUP_OUT) popup_close();
    }
    g_pointer_down = 0;
    g_dragging = 0;
    g_drag_kind = 0;
    g_press_tab = -1;
    g_press = (Hit){H_NONE, -1, 0};
}
static void pointer_up(float x, float y) { pointer_up_src(x, y, 0); }
/* One frame saying the game is starting, drawn just before the launcher surface goes away. */
static void draw_starting_overlay(void) {
    SDL_SetRenderViewport(g_ren, NULL);
    SDL_SetRenderScale(g_ren, 1, 1);
    draw_set_color((Color){8, 9, 16, 210});
    SDL_FRect all = {0, 0, (float)g_winw, (float)g_winh};
    SDL_RenderFillRect(g_ren, &all);
    set_design_view();
    const char *msg = "Starting...";
    float tw = measure_text(msg, 44);
    draw_text_tex((DW - tw) / 2, DH / 2 - 22, msg, 44, W_BOLD, C_TEXT);
    const char *sub = "the game is loading, this can take a minute";
    float sw = measure_text(sub, 15);
    draw_text_tex((DW - sw) / 2, DH / 2 + 34, sub, 15, W_REGULAR, C_MUTED);
}
static void handle_key(SDL_Event *e) {
    SDL_Keycode key = e->key.key;
    if (e->key.repeat && key != SDLK_BACKSPACE) return;
    if (g_capture_row >= 0) {
        if (key == SDLK_ESCAPE || key == SDLK_AC_BACK) {
            capture_cancel("Not changed.");
            return;
        }
        char name[40];
        if (input_key_to_sdl_name(key, name, sizeof(name))) {
            capture_assign(name);
        } else {
            char buf[256];
            snprintf(buf, sizeof(buf), "That key (%s) cannot be used. Press another, or Esc.", SDL_GetKeyName(key));
            set_status(&g_st_buttons, buf, C_ERROR);
        }
        return;
    }
    if (key == SDLK_ESCAPE || key == SDLK_AC_BACK) {
        if (g_popup.open) popup_close();
        else if (g_beta_open) beta_close();
        else if (g_wizard_open) { g_wizard_open = 0; g_wizard_prog = 0; }
        else if (g_log_open) { g_log_open = 0; write_log_file(); }
        else if (g_focus >= 0) field_blur_save();
        else if (g_page != PAGE_GAME) g_page = PAGE_GAME;
        else {
            store_settings();
            g_running = 0;
        }
        return;
    }
    if (g_focus >= 0) {
        Field *f = &g_fields[g_focus];
        switch (key) {
            case SDLK_BACKSPACE: field_backspace(g_focus); break;
            case SDLK_DELETE: field_delete_fwd(g_focus); break;
            case SDLK_LEFT: if (f->cursor > 0) f->cursor--; break;
            case SDLK_RIGHT: if (f->cursor < cp_count2(f->buf)) f->cursor++; break;
            case SDLK_HOME: f->cursor = 0; break;
            case SDLK_END: f->cursor = cp_count2(f->buf); break;
            case SDLK_RETURN:
            case SDLK_KP_ENTER:
                if (f->id == FLD_TROPHY) trophy_save_action();
                else field_blur_save();
                break;
            default: break;
        }
    }
}
static void handle_event(SDL_Event *e) {
    float x = 0, y = 0;
    switch (e->type) {
        case SDL_EVENT_FINGER_DOWN:
        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_MOTION:
            window_to_design(e->tfinger.x * g_winw, e->tfinger.y * g_winh, &x, &y);
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            window_to_design(e->button.x, e->button.y, &x, &y);
            break;
        case SDL_EVENT_MOUSE_MOTION:
            window_to_design(e->motion.x, e->motion.y, &x, &y);
            break;
        default: break;
    }
    switch (e->type) {
        case SDL_EVENT_QUIT:
            store_settings();
            g_running = 0;
            break;
        case SDL_EVENT_KEY_DOWN: handle_key(e); break;
        case SDL_EVENT_TEXT_INPUT:
            if (g_focus >= 0 && g_capture_row < 0 && e->text.text) field_insert(g_focus, e->text.text);
            break;
        case SDL_EVENT_FINGER_DOWN:
            pointer_down_src(x, y, 1, 1, e->tfinger.fingerID);
            break;
        case SDL_EVENT_FINGER_UP:
            pointer_up_src(x, y, e->tfinger.fingerID);
            break;
        case SDL_EVENT_FINGER_MOTION:
            pointer_motion_src(x, y, e->tfinger.fingerID);
            break;
        case SDL_EVENT_FINGER_CANCELED:
            g_pointer_down = 0;
            g_dragging = 0;
            g_drag_kind = 0;
            g_press_tab = -1;
            g_press = (Hit){H_NONE, -1, 0};
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (e->button.which == SDL_TOUCH_MOUSEID) break; /* the same touch again: finger events own it */
            pointer_down(x, y, e->button.button);
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (e->button.which == SDL_TOUCH_MOUSEID) break;
            if (e->button.button == 1) pointer_up(x, y);
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if (e->motion.which == SDL_TOUCH_MOUSEID) break;
            pointer_motion(x, y);
            break;
        case SDL_EVENT_MOUSE_WHEEL: {
            if (g_capture_row >= 0) break;
            float steps = e->wheel.y;
            if (g_popup.open && rect_hit(g_popup.rect, g_ptr_x, g_ptr_y)) {
                float mx = g_popup.nopts * 34.0f - (g_popup.rect.h - 2);
                if (mx < 0) mx = 0;
                g_popup.scroll = clampf(g_popup.scroll - steps * 34, 0, mx);
            } else if (g_log_open) {
                Rect ta = {160, 296, 844, 438};
                if (rect_hit(ta, g_ptr_x, g_ptr_y)) {
                    int mx = g_logn - 29;
                    if (mx < 0) mx = 0;
                    int v = g_log_scroll - (int)(steps * 3);
                    if (v < 0) v = 0;
                    if (v > mx) v = mx;
                    g_log_scroll = v;
                }
            } else if (g_page == PAGE_CONTROLS && rect_hit(g_btn_list_rect, g_ptr_x, g_ptr_y)) {
                float mx = 12 + 30 * 36 - g_btn_list_rect.h;
                if (mx < 0) mx = 0;
                g_btn_scroll = clampf(g_btn_scroll - steps * 36, 0, mx);
            } else {
                g_scroll = clampf(g_scroll - steps * 76, 0, g_maxscroll);
            }
            break;
        }
        default: break;
    }
}
static int anim_update(float dt) {
    int active = 0;
    if (g_beta_open && g_beta_prog < 1.0f) {
        active = 1;
        g_beta_prog += dt / 0.192f;
        if (g_beta_prog > 1.0f) g_beta_prog = 1.0f;
    }
    if (g_wizard_open && g_wizard_prog < 1.0f) {
        active = 1;
        g_wizard_prog += dt / 0.192f;
        if (g_wizard_prog > 1.0f) g_wizard_prog = 1.0f;
    }
    float k = dt * 16.0f;
    if (k > 1.0f) k = 1.0f;
    if (k < 0.18f) k = 0.18f;
    for (int i = 0; i < g_tabs_n; i++) {
        Tab *t = &g_tabs[i];
        float target = 1.0f;
        if (t->enabled && (g_press_tab == i || g_hover_tab == i || (t->is_page_tab && t->arg == g_page))) target = 1.10f;
        t->scale_cur += (target - t->scale_cur) * k;
        if (fabsf(t->scale_cur - target) < 0.005f) t->scale_cur = target;
        else active = 1;
    }
    return active;
}
static SDL_Texture *make_closebtn_texture(void) {
    float padm = 0;
    unsigned char *mask = handcut_mask(28, 28, "close", 0.34f, &padm);
    if (!mask) return NULL;
    int mw = (int)((28 + 2 * padm) * SS), mh = (int)((28 + 2 * padm) * SS);
    SDL_Surface *s = SDL_CreateSurface(mw, mh, SDL_PIXELFORMAT_RGBA8888);
    if (!s) { free(mask); return NULL; }
    memset(s->pixels, 0, (size_t)s->pitch * s->h);
    unsigned char *sh = malloc((size_t)mw * mh);
    if (sh) {
        memcpy(sh, mask, (size_t)mw * mh);
        for (int i = 0; i < mw * mh; i++) sh[i] = (unsigned char)(sh[i] * 150 / 255);
        box_blur(sh, mw, mh, 2 * SS);
        Color shade = {5, 6, 12, 255};
        for (int y = 0; y < mh; y++)
            for (int x = 0; x < mw; x++) {
                int Y = y + 2 * SS;
                if (Y < mh && sh[y * mw + x]) blend_px_c(s, x, Y, shade, sh[y * mw + x] / 255.0f);
            }
        free(sh);
    }
    for (int y = 0; y < mh; y++)
        for (int x = 0; x < mw; x++)
            if (mask[y * mw + x]) blend_px_c(s, x, y, C_RED, mask[y * mw + x] / 255.0f);
    free(mask);
    float cx = padm + 14, cy = padm + 14;
    draw_thick_line(s, cx - 5, cy - 5, cx + 5, cy + 5, 3, RGB(255, 255, 255));
    draw_thick_line(s, cx - 5, cy + 5, cx + 5, cy - 5, 3, RGB(255, 255, 255));
    SDL_Texture *t = SDL_CreateTextureFromSurface(g_ren, s);
    SDL_DestroySurface(s);
    return t;
}
static void init_static_textures(void) {
    noise_init();
    if (!g_tex_felt) {
        SDL_Surface *s = surf_new(DW, DH, 1);
        if (s) {
            felt_fill(s, 1, C_NIGHT, 1800);
            g_tex_felt = SDL_CreateTextureFromSurface(g_ren, s);
            SDL_DestroySurface(s);
        }
    }
    if (!g_tex_titlebar) g_tex_titlebar = make_titlebar_texture(NULL);
    if (!g_tex_globe_title) g_tex_globe_title = plain_logo_texture(42);
    if (!g_tex_globe_banner) g_tex_globe_banner = shadowed_logo_texture(176);
    if (!g_tex_check_on) g_tex_check_on = make_checkbox_texture(1);
    if (!g_tex_check_off) g_tex_check_off = make_checkbox_texture(0);
    if (!g_tex_dot) g_tex_dot = make_dot_texture();
    if (!g_tex_tri) g_tex_tri = make_tri_texture();
    if (!g_tex_closebtn) g_tex_closebtn = make_closebtn_texture();
}
static void session_reset_globals(void) {
    g_tex_felt = NULL;
    g_tex_titlebar = NULL;
    g_tex_banner = NULL;
    g_tex_globe_title = NULL;
    g_tex_globe_banner = NULL;
    g_tex_check_on = NULL;
    g_tex_check_off = NULL;
    g_tex_dot = NULL;
    g_tex_tri = NULL;
    g_tex_closebtn = NULL;
    g_beta_tex = NULL;
    g_tag_tex = NULL;
    g_tag_text[0] = 0;
    g_tag_w = g_tag_h = 0;
    g_txt_count = 0;
    g_panels_n = 0;
    g_tabs_n = 0;
    g_beta_open = 0;
    g_beta_prog = 0;
    g_log_open = 0;
    g_popup.open = 0;
    g_focus = -1;
    g_hover_tab = -1;
    g_press_tab = -1;
    g_capture_row = -1;
    g_pointer_down = 0;
    g_drag_kind = 0;
    g_dragging = 0;
    g_press = (Hit){H_NONE, -1, 0};
    g_widgets_ready = 0;
    g_scroll = 0;
    g_tf_count = 0;
    memset(g_tb_pressed, 0, sizeof(g_tb_pressed));
    memset(g_touch_axis, 0, sizeof(g_touch_axis));
    g_touch_in_game = 0;
}
static unsigned frame_signature(void) {
    unsigned h = 2166136261u;
#define FMIX(x) h = (h ^ (unsigned)(x)) * 16777619u
    FMIX(g_page + 2);
    FMIX((int)(g_scroll * 2) + 3);
    FMIX(g_hover_tab + 2);
    FMIX(g_press_tab + 2);
    FMIX(g_focus + 2);
    FMIX(g_popup.open ? 1 : 0);
    FMIX((int)g_popup.scroll);
    FMIX(g_popup.combo_id + 2);
    FMIX(g_beta_open);
    FMIX(g_wizard_open);
    FMIX(g_log_open);
    FMIX(g_capture_row + 2);
    FMIX(g_capture_slot);
    FMIX((int)g_btn_scroll);
    FMIX(g_log_scroll);
    FMIX((int)(g_gyro * 100));
    FMIX(g_set.touch_opacity);
    FMIX(g_set.online);
    for (int i = 0; i < CB_COUNT; i++) FMIX(g_combos[i].cur + 1);
    for (int i = 0; i < N_INI_SW; i++) FMIX(g_inisw[i].on);
    for (int i = 0; i < 9; i++) FMIX(g_set.diag[i]);
    for (int i = 0; i < g_tabs_n; i++) FMIX((int)(g_tabs[i].scale_cur * 100));
    for (const char *p = g_state_text; *p; p++) FMIX((unsigned char)*p);
#undef FMIX
    return h;
}
static int run_session(void) {
    g_running = 1;
    g_play_requested = 0;
    Uint64 last = SDL_GetTicks();
    int first = 1;
    int last_blink = -1;
    unsigned last_sig = 0;
    while (g_running) {
        Uint64 iter_start = SDL_GetTicks();
        layout_all();
        int handled = 0;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            int motion_only = e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_FINGER_MOTION;
            handle_event(&e);
            if (!motion_only) handled = 1;
            if (!g_running || g_play_requested) break;
        }
        if (!handled && g_running && !g_play_requested) {
            if (SDL_WaitEventTimeout(&e, 16)) {
                int motion_only = e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_FINGER_MOTION;
                handle_event(&e);
                if (!motion_only) handled = 1;
            }
        }
        if (g_folder_result_ready) {
            g_folder_result_ready = 0;
            g_dirty_force = 1;
            if (g_folder_result[0]) {
                char path[768];
                if (content_uri_to_path(g_folder_result, path, sizeof(path))) {
                    /* the tree picker hands back the folder itself, so apply it as-is;
                       browser_apply_path/find_root_up also cope if a file inside the
                       game folder ever comes back instead */
                    browser_apply_path(path, g_folder_target);
                } else {
                    const char *msg = "That location can't be used as a folder.";
                    if (g_wizard_open) {
                        str_copy(g_wiz_override, sizeof(g_wiz_override), msg);
                        g_wiz_override_col = C_WARN;
                        g_wiz_override_on = 1;
                    } else {
                        set_state(msg, C_WARN);
                    }
                    log_line("Folder picker: unusable location %s", g_folder_result);
                }
            }
        }
        if (!g_running || g_play_requested) {
            if (g_play_requested) {
                /* the launcher surface is about to be replaced by the game's window:
                   say the game is starting instead of a black screen */
                draw_frame(g_ren);
                draw_starting_overlay();
                SDL_RenderPresent(g_ren);
                SDL_Delay(400);
            }
            break;
        }
        /* the lbppc.com sign-in's progress (runtime_signin.c): the browser finishes it while
           the menu is open, so pick its status up here and redraw */
        {
            static int signin_shown = -1;
            int signin_state = lbppc_signin_state();
            const char *signin_text = lbppc_signin_status();
            if (signin_state != signin_shown ||
                (signin_text[0] && strcmp(signin_text, g_st_account.text) != 0)) {
                if (signin_text[0]) {
                    Color col = signin_state == LBPPC_SIGNIN_ERROR ? C_ERROR
                             : signin_state == LBPPC_SIGNIN_SIGNED_IN ? C_GOOD : C_MUTED;
                    set_status(&g_st_account, signin_text, col);
                }
                signin_shown = signin_state;
                g_dirty_force = 1;
            }
        }
        Uint64 now = SDL_GetTicks();
        float dt = (float)(now - last) / 1000.0f;
        if (dt > 0.1f) dt = 0.1f;
        if (dt < 0) dt = 0;
        last = now;
        int anim = anim_update(dt);
        int blink = g_focus >= 0 ? (int)((now / 500) % 2) : -1;
        unsigned sig = frame_signature();
        if (first || handled || anim || blink != last_blink || g_dirty_force || sig != last_sig) {
            draw_frame(g_ren);
            SDL_RenderPresent(g_ren);
            first = 0;
            g_dirty_force = 0;
            last_sig = sig;
        }
        last_blink = blink;
        Uint64 elapsed = SDL_GetTicks() - iter_start;
        if (elapsed < 16) SDL_Delay((Uint32)(16 - elapsed));
    }
    return g_play_requested;
}
int lbpmobile_launcher_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    /* the GPU layer reads its user dir lazily now, but have it ready from the start */
    setenv("LBP3_GPU_USER_DIR", "/data/data/com.lbpmobile.lbp3/files/user", 1);
    setenv("BB_GPU_USER_DIR", "/data/data/com.lbpmobile.lbp3/files/user", 1);
    if (!getenv("HOME")) setenv("HOME", "/data/data/com.lbpmobile.lbp3/files", 1);
    lbppc_signin_set_base(g_base); /* the lbppc.com session (user/account.json) */
    lbppc_signin_load();
    snprintf(g_ini_path, sizeof(g_ini_path), "%s/lbppc.ini", g_base);
    snprintf(g_json_path, sizeof(g_json_path), "%s/user/launcher.json", g_base);
    snprintf(g_input_path, sizeof(g_input_path), "%s/input.ini", g_base);
    snprintf(g_keys_path, sizeof(g_keys_path), "%s/keys.json", g_base);
    snprintf(g_game_crash_marker_path, sizeof(g_game_crash_marker_path), "%s/user/game_running", g_base);
    log_line("LBPMobile launcher starting");
    mkdir_p(g_base);
    mkdir_p("/data/data/com.lbpmobile.lbp3/files/user");
    load_previous_game_crash();
    ini_load();
    settings_load();
    input_load();
    noise_init();
    if (!g_font_ok) {
        g_font_ok = stbtt_InitFont(&g_font, lbpc_fredoka_ttf, 0) != 0;
        if (!g_font_ok) LOGE("Fredoka font init failed");
    }
    if (!g_logo) {
        g_logo = stbi_load_from_memory(lbpc_logo_png, (int)LBPC_LOGO_SIZE, &g_logo_w, &g_logo_h, NULL, 4);
        if (!g_logo) LOGE("logo decode failed");
    }
    /* The renderer needs Vulkan 1.2/1.3 core entry points. Ask once, now, before SDL opens its
       GLES context: a second Vulkan device while the renderer holds the driver deadlocks. */
    g_vk_ready = bbgpu_vulkan_ready();
    log_line("Vulkan 1.2/1.3 entry points available: %d", g_vk_ready);
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    int result = 0;
    int sessions = 0;
    for (;;) {
        sessions++;
        if (sessions > 8) break;
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
            LOGE("SDL_Init failed: %s", SDL_GetError());
            return 1;
        }
        g_win = SDL_CreateWindow("LBPMobile", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_FULLSCREEN);
        if (!g_win) {
            LOGE("SDL_CreateWindow failed: %s", SDL_GetError());
            SDL_Quit();
            return 1;
        }
        g_ren = SDL_CreateRenderer(g_win, NULL);
        if (!g_ren) {
            LOGE("SDL_CreateRenderer failed: %s", SDL_GetError());
            SDL_DestroyWindow(g_win);
            g_win = NULL;
            SDL_Quit();
            return 1;
        }
        SDL_SetRenderVSync(g_ren, 1);
        SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_BLEND);
        init_static_textures();
        widgets_init();
        verify_launcher_hitboxes();
        if (g_previous_game_crash && sessions == 1) {
            g_log_open = 1;
            g_log_scroll = 0;
        }
        int play = run_session();
        if (g_widgets_ready) store_settings();
        touch_pad_detach();
        SDL_DestroyRenderer(g_ren);
        g_ren = NULL;
        SDL_DestroyWindow(g_win);
        g_win = NULL;
        SDL_Quit();
        session_reset_globals();
        if (!play) break;
        typedef int (*GameMainFn)(int, char **);
        GameMainFn fn = (GameMainFn)dlsym(RTLD_DEFAULT, "lbppc_game_main");
        if (!fn) break;
        log_line("Starting the game (full build)...");
        /* Android discards app stdout/stderr: send the game's output to a log file so a
           failed boot can be read back (files/user/game.log). */
        {
            int saved_out = dup(1), saved_err = dup(2);
            char logpath[640];
            snprintf(logpath, sizeof(logpath), "%s/user/game.log", g_base);
            int logfd = -1;
            /* O_SYNC: if the emulator host dies with the game wedged in GPU init, every
               line written so far is already committed and game.log keeps the evidence
               instead of rolling back with the filesystem journal. */
            if (!getenv("LBPMOBILE_GAME_LOGCAT"))
                logfd = open(logpath, O_WRONLY | O_CREAT | O_TRUNC | O_SYNC, 0644);
            if (logfd >= 0) {
                dup2(logfd, 1);
                dup2(logfd, 2);
                if (logfd > 2) close(logfd);
            }
            /* unbuffered from here: if the game wedges in GPU init, game.log still shows
               the last lines it printed instead of losing them in a stdio buffer */
            setvbuf(stdout, NULL, _IONBF, 0);
            setvbuf(stderr, NULL, _IONBF, 0);
            lbpmobile_touch_pad_set_in_game(1); /* pad lives in the game only, never the menu */
            /* signed in through lbppc.com: the game's online environment comes from the session
               (BB_SHADNET_* and friends, lbppc_launcher.py's map) */
            if (lbppc_signin_apply_env() == 0) log_line("lbppc.com session applied to the game");
            LOGI("calling lbppc_game_main");
            result = bbgpu_android_run_game(fn, g_game_argc > 0 ? g_game_argc : argc,
                                           g_game_argc > 0 ? g_game_argv : argv);
            LOGI("lbppc_game_main returned %d", result);
            if (!game_crash_marker(0)) {
                log_line("Launcher: could not clear the game crash marker: %s", strerror(errno));
            }
            lbpmobile_touch_pad_set_in_game(0);
            fflush(NULL);
            if (saved_out >= 0) dup2(saved_out, 1);
            if (saved_err >= 0) dup2(saved_err, 2);
        }
        ini_load();
        settings_load();
        input_load();
        log_line("Game closed.");
    }
    (void)result;
    LOGI("LBPMobile launcher exit");
    return 0;
}

#endif

