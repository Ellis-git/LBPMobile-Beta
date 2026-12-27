/* SPDX-License-Identifier: GPL-3.0-or-later */
/* iOS: the sign-in screen the app shows before the game (there is no Qt launcher on iOS) - plain
   SDL: SDL_RenderDebugText and filled rects, no ImGui (the touch controller's imgui is a different
   thing and stays out of this screen). "Sign in with lbppc.com" opens the browser for the OAuth flow
   of runtime_signin.c; a player who signed in before comes back signed in with no browser at all,
   and the session lives in <pref>/user/account.json for the game to use. */
#include "runtime_signin.h"

#if defined(__APPLE__)
#include <TargetConditionals.h>
#if TARGET_OS_IPHONE

#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

#define SCREEN_W 480
#define SCREEN_H 900
#define TEXT_W 8 /* SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE */

static void screen_open_url(const char *url, void *user)
{
    (void)user;
    SDL_OpenURL(url);
}

static void draw_text(SDL_Renderer *ren, float x, float y, const char *text, SDL_Color color)
{
    SDL_SetRenderDrawColor(ren, color.r, color.g, color.b, color.a);
    SDL_RenderDebugText(ren, x, y, text);
}

static void draw_text_centered(SDL_Renderer *ren, float y, const char *text, SDL_Color color)
{
    draw_text(ren, (SCREEN_W - (float)strlen(text) * TEXT_W) / 2.0f, y, text, color);
}

/* The status line, wrapped: SDL_RenderDebugText does not wrap (and only draws ASCII). */
static void draw_status(SDL_Renderer *ren, float y, const char *text, SDL_Color color)
{
    char line[64];
    size_t len = strlen(text);
    size_t pos = 0;
    while (pos < len) {
        size_t take = len - pos;
        size_t i;
        if (take > 56) {
            take = 56;
            for (i = take; i > 0; i--)
                if (text[pos + i - 1] == ' ') {
                    take = i;
                    break;
                }
        }
        if (take > sizeof(line) - 1) take = sizeof(line) - 1;
        memcpy(line, text + pos, take);
        line[take] = 0;
        draw_text_centered(ren, y, line, color);
        y += TEXT_W + 6;
        pos += take;
        while (pos < len && text[pos] == ' ') pos++;
    }
}

typedef struct {
    SDL_FRect rect;
    const char *label;
    int kind; /* 1 = sign in/out, 2 = continue */
    int enabled;
} ScreenButton;

static void draw_button(SDL_Renderer *ren, const ScreenButton *button, SDL_Color fill,
                        SDL_Color label)
{
    SDL_SetRenderDrawColor(ren, fill.r, fill.g, fill.b, fill.a);
    SDL_RenderFillRect(ren, &button->rect);
    if (button->label)
        draw_text_centered(ren, button->rect.y + (button->rect.h - TEXT_W) / 2.0f, button->label,
                           label);
}

int lbppc_ios_signin_screen(void)
{
    SDL_Window *window;
    SDL_Renderer *renderer;
    int running = 1;
    char base[512];
    char *pref = SDL_GetPrefPath("LBPPC", "lbppc"); /* creates the directory it returns */
    const SDL_Color bg = {22, 26, 42, 255};
    const SDL_Color ink = {240, 240, 232, 255};
    const SDL_Color muted = {150, 155, 175, 255};
    const SDL_Color good = {156, 204, 101, 255};
    const SDL_Color bad = {235, 90, 90, 255};
    const SDL_Color panel = {40, 46, 74, 255};

    if (pref) {
        size_t n;
        snprintf(base, sizeof(base), "%s", pref);
        SDL_free(pref);
        n = strlen(base);
        while (n > 1 && base[n - 1] == '/') base[--n] = 0;
        lbppc_signin_set_base(base);
        lbppc_signin_load(); /* a stored session signs in with no browser at all */
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
    window = SDL_CreateWindow("LBPMobile", SCREEN_W, SCREEN_H, 0);
    if (!window) {
        SDL_Quit();
        return 1;
    }
    renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderVSync(renderer, 1);
    /* one coordinate system for drawing and (through SDL_ConvertEventToRenderCoordinates)
       for touches, whatever the phone's pixels-per-point are */
    SDL_SetRenderLogicalPresentation(renderer, SCREEN_W, SCREEN_H,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);

    while (running) {
        SDL_Event event;
        ScreenButton buttons[2];
        int signed_in = lbppc_signin_signed_in();
        int state = lbppc_signin_state();
        const char *status = lbppc_signin_status();
        SDL_Color status_color = muted;

        buttons[0] = (ScreenButton){{60, 500, 360, 56},
                                    signed_in ? "Sign out" : "Sign in with lbppc.com",
                                    1,
                                    state != LBPPC_SIGNIN_WAITING};
        buttons[1] = (ScreenButton){{60, 576, 360, 56}, "Continue", 2, 1};

        while (SDL_PollEvent(&event)) {
            SDL_ConvertEventToRenderCoordinates(renderer, &event);
            if (event.type == SDL_EVENT_QUIT) running = 0;
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT) {
                int i;
                for (i = 0; i < 2; i++) {
                    const SDL_FRect *r = &buttons[i].rect;
                    if (!buttons[i].enabled) continue;
                    if (event.button.x < r->x || event.button.x > r->x + r->w ||
                        event.button.y < r->y || event.button.y > r->y + r->h)
                        continue;
                    if (buttons[i].kind == 2)
                        running = 0; /* the game takes over from here */
                    else if (signed_in)
                        lbppc_signin_sign_out();
                    else
                        lbppc_signin_begin(screen_open_url, NULL);
                    break;
                }
            }
        }

        if (state == LBPPC_SIGNIN_SIGNED_IN) status_color = good;
        else if (state == LBPPC_SIGNIN_ERROR) status_color = bad;

        SDL_SetRenderDrawColor(renderer, bg.r, bg.g, bg.b, bg.a);
        SDL_RenderClear(renderer);

        /* the panels, as flat rects: the launcher's night felt, at this screen's size */
        {
            SDL_FRect head = {40, 150, 400, 220};
            SDL_SetRenderDrawColor(renderer, panel.r, panel.g, panel.b, 255);
            SDL_RenderFillRect(renderer, &head);
        }
        draw_text_centered(renderer, 96, "LBPMOBILE", ink);
        draw_text_centered(renderer, 120, "LittleBigPlanet 3 on LBPPC", muted);
        draw_status(renderer, 176, status[0] ? status
                                             : (signed_in ? "Signed in through lbppc.com."
                                                          : "Sign in to play online."),
                    status_color);
        draw_text_centered(renderer, 296, signed_in ? "Online name:" : "New here? lbppc.com", muted);
        if (signed_in) {
            const char *name = lbppc_signin_username();
            draw_text_centered(renderer, 318, name[0] ? name : "(unnamed)", good);
        }

        {
            SDL_Color fill, label;
            if (!buttons[0].enabled) {
                fill = (SDL_Color){30, 34, 56, 255};
                label = muted;
            } else if (signed_in) {
                fill = panel;
                label = ink;
            } else {
                fill = good;
                label = (SDL_Color){22, 26, 42, 255};
            }
            draw_button(renderer, &buttons[0], fill, label);
        }
        draw_button(renderer, &buttons[1], panel, ink);
        draw_text_centered(renderer, 840, "Your sign-in stays on this device.", muted);

        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
#endif /* TARGET_OS_IPHONE */
#endif /* __APPLE__ */
