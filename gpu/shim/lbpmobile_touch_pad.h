// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <stdint.h>

enum LbpmobileTouchAction {
    TBA_CROSS, TBA_CIRCLE, TBA_SQUARE, TBA_TRIANGLE, TBA_L1, TBA_R1, TBA_L2, TBA_R2,
    TBA_L3, TBA_R3, TBA_SHARE, TBA_PS, TBA_OPTIONS, TBA_TOUCHPAD,
    TBA_DUP, TBA_DDOWN, TBA_DLEFT, TBA_DRIGHT,
    TBA_GRAB, TBA_SLAUNCHER, TBA_COUNT
};

struct LbpmobileTouchRect {
    float x, y, w, h;
};

struct LbpmobileTouchStick {
    float x, y, radius;
};

enum LbpmobileTouchPhase {
    LBPMOBILE_TOUCH_DOWN,
    LBPMOBILE_TOUCH_MOTION,
    LBPMOBILE_TOUCH_UP,
};

#ifdef __cplusplus
extern "C" {
#endif

void lbpmobile_touch_pad_set_in_game(int on);
int lbpmobile_touch_pad_enabled(void);
int lbpmobile_touch_pad_handle_touch(int phase, int64_t finger_id, float x, float y, int width, int height);
void lbpmobile_touch_pad_get_layout(struct LbpmobileTouchRect buttons[TBA_COUNT],
                                    struct LbpmobileTouchStick sticks[3], int* symbols, int* opacity);
void lbpmobile_touch_pad_get_state(int pressed[TBA_COUNT], float axes[4]);
const char *lbpmobile_touch_pad_asset_dir(void);

#ifdef __cplusplus
}
#endif
