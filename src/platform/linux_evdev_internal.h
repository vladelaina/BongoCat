#ifndef BONGO_CAT_LINUX_EVDEV_INTERNAL_H
#define BONGO_CAT_LINUX_EVDEV_INTERNAL_H

#include "linux_internal.h"
#include "linux_keys.h"
#include <SDL3/SDL.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#define EVDEV_MAX_DEVICES 32

typedef enum EvdevKind {
    EVDEV_KEYBOARD_REL,
    EVDEV_TOUCHPAD,
    EVDEV_ABSOLUTE
} EvdevKind;

typedef struct EvdevDevice {
    int fd;
    unsigned long rdev;
    EvdevKind kind;
    BongoCatLinuxTouchpad touchpad;
    BongoCatLinuxTouchpadFrame pad_frame;
    int32_t min_x, max_x, min_y, max_y;
    int32_t abs_x, abs_y;
    int32_t rel_x, rel_y;
    bool abs_dirty;
} EvdevDevice;

struct LinuxEvdevState {
    BongoCatPlatform *platform;
    SDL_Thread *thread;
    SDL_Mutex *mutex;
    int wake_pipe[2], inotify_fd;
    EvdevDevice devices[EVDEV_MAX_DEVICES];
    size_t device_count;
    bool key_down[BONGO_CAT_INPUT_KEY_STATE_CAP];
    double cursor_x, cursor_y, rel_dx, rel_dy;
    int bounds_x, bounds_y, bounds_w, bounds_h;
    float last_sdl_x, last_sdl_y;
    bool sdl_anchor_ready, rel_rebase;
    uint32_t buttons_mask;
    const char *tap_release_button;
    uint64_t tap_release_due_ms;
    atomic_bool running;
};

bool bongo_cat_linux_evdev_scan(EvdevDevice devices[EVDEV_MAX_DEVICES],
    size_t *count, bool *permission_denied);
void bongo_cat_linux_desktop_bounds(int *x, int *y, int *w, int *h);

#endif
