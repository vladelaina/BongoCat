#include "linux_keys.h"

#ifdef __linux__
#include <linux/input-event-codes.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

const char *bongo_cat_linux_key_name(unsigned code, char output[16]) {
    static const char row_q[] = "QWERTYUIOP";
    static const char row_a[] = "ASDFGHJKL";
    static const char row_z[] = "ZXCVBNM";
    if (code >= KEY_Q && code <= KEY_P) {
        snprintf(output, 16, "Key%c", row_q[code - KEY_Q]); return output;
    }
    if (code >= KEY_A && code <= KEY_L) {
        snprintf(output, 16, "Key%c", row_a[code - KEY_A]); return output;
    }
    if (code >= KEY_Z && code <= KEY_M) {
        snprintf(output, 16, "Key%c", row_z[code - KEY_Z]); return output;
    }
    if (code >= KEY_1 && code <= KEY_9) {
        snprintf(output, 16, "Num%u", code - KEY_1 + 1u); return output;
    }
    if (code == KEY_0) return "Num0";
    if (code >= KEY_F1 && code <= KEY_F10) {
        snprintf(output, 16, "F%u", code - KEY_F1 + 1u); return output;
    }
    if (code == KEY_F11) return "F11";
    if (code == KEY_F12) return "F12";
    if (code >= KEY_F13 && code <= KEY_F24) {
        snprintf(output, 16, "F%u", code - KEY_F13 + 13u); return output;
    }
    switch (code) {
    case KEY_ESC: return "Escape"; case KEY_TAB: return "Tab";
    case KEY_PAUSE: return "Pause"; case KEY_SYSRQ: return "PrintScreen";
    case KEY_COMPOSE: return "Apps"; case KEY_CAPSLOCK: return "CapsLock";
    case KEY_SPACE: return "Space"; case KEY_BACKSPACE: return "Backspace";
    case KEY_DELETE: return "Delete"; case KEY_INSERT: return "Insert";
    case KEY_HOME: return "Home"; case KEY_END: return "End";
    case KEY_PAGEUP: return "PageUp"; case KEY_PAGEDOWN: return "PageDown";
    case KEY_UP: return "UpArrow"; case KEY_DOWN: return "DownArrow";
    case KEY_LEFT: return "LeftArrow"; case KEY_RIGHT: return "RightArrow";
    case KEY_LEFTMETA: case KEY_RIGHTMETA: return "Meta";
    case KEY_LEFTSHIFT: return "ShiftLeft"; case KEY_RIGHTSHIFT: return "ShiftRight";
    case KEY_LEFTCTRL: return "ControlLeft"; case KEY_RIGHTCTRL: return "ControlRight";
    case KEY_LEFTALT: return "Alt"; case KEY_RIGHTALT: return "AltGr";
    case KEY_ENTER: case KEY_KPENTER: return "Return";
    case KEY_GRAVE: return "BackQuote";
    case KEY_NUMLOCK: return "NumLock"; case KEY_SCROLLLOCK: return "ScrollLock";
    case KEY_KP0: return "Kp0"; case KEY_KP1: return "Kp1";
    case KEY_KP2: return "Kp2"; case KEY_KP3: return "Kp3";
    case KEY_KP4: return "Kp4"; case KEY_KP5: return "Kp5";
    case KEY_KP6: return "Kp6"; case KEY_KP7: return "Kp7";
    case KEY_KP8: return "Kp8"; case KEY_KP9: return "Kp9";
    case KEY_KPASTERISK: return "KpMultiply"; case KEY_KPPLUS: return "KpPlus";
    case KEY_KPMINUS: return "KpMinus"; case KEY_KPDOT: return "KpDecimal";
    case KEY_KPSLASH: return "KpDivide";
    case KEY_MINUS: return "Minus"; case KEY_EQUAL: return "Equal";
    case KEY_LEFTBRACE: return "BracketLeft"; case KEY_RIGHTBRACE: return "BracketRight";
    case KEY_BACKSLASH: case KEY_102ND: return "Backslash";
    case KEY_SEMICOLON: return "Semicolon"; case KEY_APOSTROPHE: return "Quote";
    case KEY_COMMA: return "Comma"; case KEY_DOT: return "Period";
    case KEY_SLASH: return "Slash";
    default: return NULL;
    }
}

const char *bongo_cat_linux_mouse_button_name(unsigned code) {
    switch (code) {
    case BTN_LEFT: return "Left";
    case BTN_RIGHT: return "Right";
    case BTN_MIDDLE: return "Middle";
    case BTN_SIDE: case BTN_BACK: return "Back";
    case BTN_EXTRA: case BTN_FORWARD: return "Forward";
    default: return NULL;
    }
}

void bongo_cat_linux_touchpad_init(BongoCatLinuxTouchpad *pad,
    int32_t min_x, int32_t max_x, int32_t res_x, int32_t cur_x,
    int32_t min_y, int32_t max_y, int32_t res_y, int32_t cur_y,
    bool buttonpad) {
    if (!pad) return;
    memset(pad, 0, sizeof(*pad));
    pad->scale_x = res_x > 0 ? 18.0 / (double)res_x :
        (max_x > min_x ? 1600.0 / (double)(max_x - min_x) : 0.25);
    pad->scale_y = res_y > 0 ? 18.0 / (double)res_y :
        (max_y > min_y ? 1200.0 / (double)(max_y - min_y) : 0.25);
    pad->abs_x = pad->last_x = cur_x;
    pad->abs_y = pad->last_y = cur_y;
    pad->buttonpad = buttonpad;
}

static void update_tool_bit(BongoCatLinuxTouchpad *pad, unsigned bit, bool down) {
    if (down) pad->tool_mask |= bit;
    else pad->tool_mask &= ~bit;
    int next = (pad->tool_mask & 4u) ? 3 : (pad->tool_mask & 2u) ? 2 :
        (pad->tool_mask & 1u) ? 1 : 0;
    if (next != pad->fingers) {
        pad->fingers = next;
        pad->anchor_valid = false;
        if (pad->touching && next > pad->max_fingers) pad->max_fingers = next;
    }
}

void bongo_cat_linux_touchpad_key(BongoCatLinuxTouchpad *pad,
    unsigned code, int32_t value, uint64_t now_ms,
    BongoCatLinuxTouchpadFrame *frame) {
    if (!pad || !frame || value == 2) return;
    bool down = value != 0;
    if (code == BTN_TOOL_FINGER) { update_tool_bit(pad, 1u, down); return; }
    if (code == BTN_TOOL_DOUBLETAP) { update_tool_bit(pad, 2u, down); return; }
    if (code == BTN_TOOL_TRIPLETAP || code == BTN_TOOL_QUADTAP) {
        update_tool_bit(pad, 4u, down); return;
    }
    if (code == BTN_TOUCH) {
        if (down && !pad->touching) {
            pad->touching = true; pad->anchor_valid = false;
            pad->touch_start_ms = now_ms; pad->travel = 0.0;
            pad->max_fingers = pad->fingers > 0 ? pad->fingers : 1;
        } else if (!down && pad->touching) {
            pad->touching = false; pad->anchor_valid = false;
            if (!pad->physical_down && now_ms >= pad->touch_start_ms &&
                now_ms - pad->touch_start_ms <= 180 && pad->travel < 14.0) {
                frame->tap_button = pad->max_fingers == 2 ? "Right" :
                    pad->max_fingers >= 3 ? "Middle" : "Left";
            }
            pad->max_fingers = 0;
        }
        return;
    }
    if (code == BTN_LEFT && pad->buttonpad) {
        if (down) {
            pad->physical_down = true;
            pad->active_button = pad->fingers == 2 ? "Right" :
                pad->fingers >= 3 ? "Middle" : "Left";
            frame->button_down = pad->active_button;
        } else {
            frame->button_up = pad->active_button ? pad->active_button : "Left";
            pad->active_button = NULL; pad->physical_down = false;
        }
        return;
    }
    const char *button = bongo_cat_linux_mouse_button_name(code);
    if (!button) return;
    pad->physical_down = down;
    if (down) frame->button_down = button;
    else frame->button_up = button;
}

void bongo_cat_linux_touchpad_abs(BongoCatLinuxTouchpad *pad,
    unsigned code, int32_t value) {
    if (!pad) return;
    if (code == ABS_X) pad->abs_x = value;
    else if (code == ABS_Y) pad->abs_y = value;
}

void bongo_cat_linux_touchpad_syn(BongoCatLinuxTouchpad *pad,
    BongoCatLinuxTouchpadFrame *frame) {
    if (!pad || !frame || !pad->touching) return;
    if (!pad->anchor_valid) {
        pad->last_x = pad->abs_x; pad->last_y = pad->abs_y;
        pad->anchor_valid = true;
        return;
    }
    double dx = (double)(pad->abs_x - pad->last_x) * pad->scale_x;
    double dy = (double)(pad->abs_y - pad->last_y) * pad->scale_y;
    pad->last_x = pad->abs_x; pad->last_y = pad->abs_y;
    pad->travel += fabs(dx) + fabs(dy);
    if (pad->fingers <= 1 || pad->physical_down) {
        frame->dx += dx; frame->dy += dy;
    }
}
#endif
