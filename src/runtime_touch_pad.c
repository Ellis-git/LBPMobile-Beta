/* SPDX-License-Identifier: GPL-2.0-or-later */
/* The launcher's touch DualShock pad (runtime_launcher_menu.c, Android body) made
   portable for iOS: same layout after lbptouchc/ControllerLayout.ui.qml (1280x576),
   same multi-touch tracking, same SDL virtual DualShock the game reads - but its own
   settings, because iOS has no launcher g_set around it: lbpmobile_touch_pad_load_settings
   parses <base>/lbppc.ini itself (the touch_pad_* keys and defaults of the launcher's
   settings_load). The Android build keeps the launcher's copy, where the Controls page
   edits g_set live; this file is empty there.
   The overlay (gpu/shim/bbport_overlay.cpp) draws it and routes the finger events. */
#ifdef __APPLE__
#include <SDL3/SDL.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "runtime.h" /* lbppc_base_dir */
#include "../gpu/shim/lbpmobile_touch_pad.h"

typedef struct { float x, y, w, h; } Rect;
static int rect_hit(Rect r, float x, float y) { return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h; }
static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
/* The launcher's LOGI/LOGE went to logcat and its log_line to the launcher ring; here
   stdout/stderr are redirected to user/game.log by android_args_bootstrap, so a plain
   line to stderr is the same record. */
static void tp_log(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
}

/* The touch fields of the launcher's settings, from lbppc.ini with the same keys and
   defaults as its settings_load (touch_pad on by default: a phone has no controller). */
static struct {
    int touch_enabled;
    char touch_layout[16];
    int touch_opacity, touch_scale, touch_x, touch_y;
    char touch_buttons[320];
} g_set = {1, "text", 80, 100, 0, 0, ""};

/* One key of a flat key=value ini (the launcher's ini_load format: '#'/';' comments,
   no sections), the value in a static buffer - one call at a time, as here. */
static const char *tp_ini_get(const char *path, const char *key, const char *def) {
    static char val[400];
    FILE *f = fopen(path, "rb");
    if (!f) return def;
    char buf[1024];
    size_t klen = strlen(key);
    while (fgets(buf, sizeof buf, f)) {
        char *line = buf;
        while (*line == ' ' || *line == '\t') ++line;
        if (!*line || *line == '#' || *line == ';') continue;
        char *eq = strchr(line, '=');
        if (!eq) continue;
        char *end = eq;
        while (end > line && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r')) --end;
        if ((size_t)(end - line) != klen || strncmp(line, key, klen)) continue;
        char *v = eq + 1;
        while (*v == ' ' || *v == '\t') ++v;
        end = v + strlen(v);
        while (end > v && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' ' || end[-1] == '\t')) *--end = 0;
        snprintf(val, sizeof val, "%s", v);
        fclose(f);
        return val;
    }
    fclose(f);
    return def;
}
static void settings_load(void) {
    char path[640];
    snprintf(path, sizeof path, "%s/lbppc.ini", lbppc_base_dir());
    g_set.touch_enabled = strcmp(tp_ini_get(path, "touch_pad", "1"), "1") == 0;
    const char *tl = tp_ini_get(path, "touch_pad_layout", "text");
    snprintf(g_set.touch_layout, sizeof g_set.touch_layout, "%s",
             !strcmp(tl, "symbols") ? "symbols" : "text");
    int op = atoi(tp_ini_get(path, "touch_pad_opacity", "80"));
    g_set.touch_opacity = op < 0 ? 0 : op > 100 ? 100 : op;
    int scale = atoi(tp_ini_get(path, "touch_pad_scale", "100"));
    g_set.touch_scale = scale < 50 ? 50 : scale > 150 ? 150 : scale;
    int x = atoi(tp_ini_get(path, "touch_pad_x", "0"));
    g_set.touch_x = x < -260 ? -260 : x > 260 ? 260 : x;
    int y = atoi(tp_ini_get(path, "touch_pad_y", "0"));
    g_set.touch_y = y < -160 ? -160 : y > 160 ? 160 : y;
    snprintf(g_set.touch_buttons, sizeof g_set.touch_buttons, "%s",
             tp_ini_get(path, "touch_pad_buttons", ""));
}

/* ---- touch DualShock pad: left stick + d-pad on the left, face-button diamond + right
   stick on the right, shoulders at the top; buttons as text pills (or PS symbols),
   multi-touch tracked per finger, fed to an SDL virtual gamepad (the same desc the
   runtime's test pads use) so the game reads them exactly like a DualShock. ---- */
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
        tp_log("touch pad attached (virtual DualShock)");
    } else {
        tp_log("touch pad attach failed: %s", SDL_GetError());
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
    if (stick < 0 && action >= 0) tp_log("Touch pad: %s pressed", TB_LABEL[action]);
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

/* ---- in-game touch pad session: the overlay's finger events feed the virtual DualShock
   at the layout positions it draws. On iOS, as on Android, the game owns the one window,
   so the pad never opens a window of its own. In the launcher this never runs:
   g_touch_in_game stays 0 there. ---- */
/* Called around lbppc_game_main (probe.c's iOS entry): the in-game overlay routes touch
   events to this virtual pad. */
void lbpmobile_touch_pad_load_settings(void) { settings_load(); }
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
    snprintf(path, sizeof path, "%s/out/controller", lbppc_base_dir());
    return path;
}
#else
typedef int runtime_touch_pad_is_not_an_empty_file;
#endif
