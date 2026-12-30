p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
def rep(old, new):
    global s
    assert old in s, old[:90]
    s = s.replace(old, new, 1)

# animations always settle (minimum step), so idle frames stop redrawing
rep("""    float k = dt * 16.0f;
    if (k > 1.0f) k = 1.0f;""",
"""    float k = dt * 16.0f;
    if (k > 1.0f) k = 1.0f;
    if (k < 0.18f) k = 0.18f;""")
rep("""        if (fabsf(t->scale_cur - target) < 0.002f) t->scale_cur = target;""",
"""        if (fabsf(t->scale_cur - target) < 0.005f) t->scale_cur = target;""")
# pace the loop to ~60 Hz even when events flood in (no busy spin on the emulator CPU)
rep("""    while (g_running) {
        layout_all();""",
"""    while (g_running) {
        Uint64 iter_start = SDL_GetTicks();
        layout_all();""")
rep("""        last_blink = blink;
    }""",
"""        last_blink = blink;
        Uint64 elapsed = SDL_GetTicks() - iter_start;
        if (elapsed < 16) SDL_Delay((Uint32)(16 - elapsed));
    }""")

# box blur: sliding window (same edge-truncated mean, O(w*h) instead of O(w*h*radius))
old_blur = """static void box_blur(unsigned char *m, int w, int h, int radius) {
    unsigned char *tmp = malloc((size_t)w * h);
    if (!tmp) return;
    for (int pass = 0; pass < 2; pass++) {
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                int sum = 0, n = 0;
                for (int k = -radius; k <= radius; k++) {
                    int xx = x + k;
                    if (xx < 0 || xx >= w) continue;
                    sum += m[y * w + xx]; n++;
                }
                tmp[y * w + x] = (unsigned char)(sum / n);
            }
        }
        memcpy(m, tmp, (size_t)w * h);
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                int sum = 0, n = 0;
                for (int k = -radius; k <= radius; k++) {
                    int yy = y + k;
                    if (yy < 0 || yy >= h) continue;
                    sum += tmp[yy * w + x]; n++;
                }
                m[y * w + x] = (unsigned char)(sum / n);
            }
        }
    }
    free(tmp);
}"""
new_blur = """static void box_blur(unsigned char *m, int w, int h, int radius) {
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
}"""
rep(old_blur, new_blur)

# rounded rects: solid interior spans skip the per-pixel signed distance entirely
old_rr = """    for (int iy = y0; iy <= y1; iy++) {
        float py = (iy + 0.5f) / SS;
        for (int ix = x0; ix <= x1; ix++) {
            float px = (ix + 0.5f) / SS;
            float d = sd_roundbox(px, py, cx, cy, hx, hy, rad);"""
new_rr = """    Uint32 fill_px = pk(fill);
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
            float d = sd_roundbox(px, py, cx, cy, hx, hy, rad);"""
rep(old_rr, new_rr)
open(p, 'w', encoding='utf-8').write(s)
print('ok')
