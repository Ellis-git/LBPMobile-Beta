/* SDL's viewport origin is scaled too. Keep the rendering and pointer transform together. */
#ifndef LBPPC_LAUNCHER_VIEW_H
#define LBPPC_LAUNCHER_VIEW_H
#include <SDL3/SDL.h>
#include <math.h>

static inline void launcher_set_view(SDL_Renderer *renderer, int winw, int winh,
                                     float scale, float ox, float oy, int dw, int dh) {
    int pw = winw, ph = winh;
    if (winw <= 0 || winh <= 0 || scale <= 0 ||
        !SDL_GetRenderOutputSize(renderer, &pw, &ph) || pw <= 0 || ph <= 0) return;
    SDL_Rect vp = {(int)lroundf(ox / scale), (int)lroundf(oy / scale), dw, dh};
    SDL_SetRenderScale(renderer, scale * pw / winw, scale * ph / winh);
    SDL_SetRenderViewport(renderer, &vp);
}

static inline void launcher_window_to_design(SDL_Renderer *renderer, float wx, float wy,
                                             float scroll, float *x, float *y) {
    float rx = 0, ry = 0;
    SDL_RenderCoordinatesFromWindow(renderer, wx, wy, &rx, &ry);
    *x = rx;
    *y = ry + scroll;
}
#endif
