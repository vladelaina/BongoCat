#ifndef BONGO_CAT_LINUX_KEYS_H
#define BONGO_CAT_LINUX_KEYS_H

#include <stdbool.h>
#include <stdint.h>

typedef struct BongoCatLinuxTouchpad {
    double scale_x;
    double scale_y;
    int32_t abs_x;
    int32_t abs_y;
    int32_t last_x;
    int32_t last_y;
    uint64_t touch_start_ms;
    double travel;
    unsigned tool_mask;
    int fingers;
    int max_fingers;
    bool touching;
    bool anchor_valid;
    bool physical_down;
    bool buttonpad;
    const char *active_button;
} BongoCatLinuxTouchpad;

typedef struct BongoCatLinuxTouchpadFrame {
    double dx;
    double dy;
    const char *button_down;
    const char *button_up;
    const char *tap_button;
} BongoCatLinuxTouchpadFrame;

const char *bongo_cat_linux_key_name(unsigned code, char output[16]);
const char *bongo_cat_linux_mouse_button_name(unsigned code);

void bongo_cat_linux_touchpad_init(BongoCatLinuxTouchpad *pad,
    int32_t min_x, int32_t max_x, int32_t res_x, int32_t cur_x,
    int32_t min_y, int32_t max_y, int32_t res_y, int32_t cur_y,
    bool buttonpad);
void bongo_cat_linux_touchpad_key(BongoCatLinuxTouchpad *pad,
    unsigned code, int32_t value, uint64_t now_ms,
    BongoCatLinuxTouchpadFrame *frame);
void bongo_cat_linux_touchpad_abs(BongoCatLinuxTouchpad *pad,
    unsigned code, int32_t value);
void bongo_cat_linux_touchpad_syn(BongoCatLinuxTouchpad *pad,
    BongoCatLinuxTouchpadFrame *frame);

#endif
