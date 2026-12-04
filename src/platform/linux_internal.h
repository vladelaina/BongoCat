#ifndef BONGO_CAT_LINUX_INTERNAL_H
#define BONGO_CAT_LINUX_INTERNAL_H

#include "bongo_cat/platform.h"

typedef struct LinuxEvdevState LinuxEvdevState;

bool bongo_cat_linux_is_wayland(void);

bool bongo_cat_linux_x11_init_window(BongoCatPlatform *platform);
bool bongo_cat_linux_x11_start_input(BongoCatPlatform *platform, BongoCatError *error);
void bongo_cat_linux_x11_stop(BongoCatPlatform *platform);
bool bongo_cat_linux_x11_supported(const BongoCatPlatform *platform);
void bongo_cat_linux_x11_click_through(BongoCatPlatform *platform, bool enabled);
void bongo_cat_linux_x11_configure_capture_window(BongoCatPlatform *platform);
void bongo_cat_linux_x11_begin_drag(BongoCatPlatform *platform);

LinuxEvdevState *bongo_cat_linux_evdev_start(BongoCatPlatform *platform,
    bool *permission_denied, BongoCatError *error);
void bongo_cat_linux_evdev_stop(LinuxEvdevState *state);
bool bongo_cat_linux_evdev_global_mouse(LinuxEvdevState *state,
    SDL_Window *window, double *x, double *y, uint32_t *buttons);
bool bongo_cat_linux_evdev_relative_pointer(LinuxEvdevState *state,
    double *x, double *y);
void bongo_cat_linux_evdev_relative_reset(LinuxEvdevState *state);

BongoCatMenuAction bongo_cat_linux_context_menu(BongoCatPlatform *platform,
    const BongoCatMenuLabels *labels);

#endif
