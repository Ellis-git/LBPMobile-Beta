/* SDL raster and pointer coordinates must agree at different window sizes and scroll positions. */
#include "../src/launcher_view.h"
#include <stdio.h>

static int check_size(int width, int height) {
    SDL_Window *window = SDL_CreateWindow("launcher coordinate test", width, height, SDL_WINDOW_HIDDEN);
    if (!window) return 1;
    SDL_Renderer *renderer = SDL_CreateRenderer(window, "software");
    if (!renderer) { SDL_DestroyWindow(window); return 1; }
    int ww, wh, pw, ph;
    SDL_GetWindowSize(window, &ww, &wh);
    SDL_GetRenderOutputSize(renderer, &pw, &ph);
    float aspect = (float)ww / wh;
    float fit = aspect >= 1180.0f / 1046 * 0.8f ? fminf(ww / 1180.0f, wh / 1046.0f) : ww / 1180.0f;
    float scale = fminf(fit * 1.18f, ww / 1180.0f);
    float ox = (ww - 1180 * scale) / 2;
    float oy = scale > fit + 0.001f ? 0 : (wh - 1046 * scale) / 2;
    int failed = 0;
    for (int step = 0; step < 3; ++step) {
        float scroll = fmaxf(0, 1046 - wh / scale) * step / 2;
        SDL_SetRenderViewport(renderer, NULL);
        SDL_SetRenderScale(renderer, 1, 1);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        launcher_set_view(renderer, ww, wh, scale, ox, oy, 1180, 1046);
        SDL_FRect box = {500, 300, 60, 40};
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
        SDL_RenderFillRect(renderer, &box);
        float wx, wy, x, y;
        SDL_RenderCoordinatesToWindow(renderer, 530, 320, &wx, &wy);
        launcher_window_to_design(renderer, wx, wy, scroll, &x, &y);
        if (fabsf(x - 530) > 0.1f || fabsf(y - (320 + scroll)) > 0.1f) failed++;
        SDL_SetRenderViewport(renderer, NULL);
        SDL_SetRenderScale(renderer, 1, 1);
        SDL_Surface *pixels = SDL_RenderReadPixels(renderer, NULL);
        Uint8 r = 0, g = 0, b = 0, a = 0;
        if (!pixels || !SDL_ReadSurfacePixel(pixels, (int)(wx * pw / ww), (int)(wy * ph / wh), &r, &g, &b, &a) ||
            r < 240 || g > 10 || b > 10) failed++;
        if (pixels) SDL_DestroySurface(pixels);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    return failed;
}

int main(void) {
    if (!SDL_Init(SDL_INIT_VIDEO)) { fprintf(stderr, "%s\n", SDL_GetError()); return 1; }
    int failed = check_size(1280, 720) + check_size(1920, 1080) + check_size(1080, 1920) + check_size(1180, 1046);
    SDL_Quit();
    printf("Launcher coordinate checks: %d failures\n", failed);
    return failed != 0;
}
