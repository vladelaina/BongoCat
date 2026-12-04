#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "linux_evdev_internal.h"

#ifdef __linux__
#include <SDL3/SDL.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h>

#define BITS_PER_LONG (sizeof(unsigned long) * 8u)
#define NBITS(x) ((((x) - 1u) / BITS_PER_LONG) + 1u)

static bool test_bit(const unsigned long *bits, unsigned bit) {
    return ((bits[bit / BITS_PER_LONG] >> (bit % BITS_PER_LONG)) & 1ul) != 0;
}

static bool classify_device(int fd, EvdevDevice *dev) {
    unsigned long ev[NBITS(EV_MAX + 1)] = {0};
    unsigned long key[NBITS(KEY_MAX + 1)] = {0};
    unsigned long rel[NBITS(REL_MAX + 1)] = {0};
    unsigned long abs_b[NBITS(ABS_MAX + 1)] = {0};
    unsigned long prop[NBITS(INPUT_PROP_MAX + 1)] = {0};
    if (ioctl(fd, EVIOCGBIT(0, sizeof(ev)), ev) < 0) return false;
    if (test_bit(ev, EV_KEY)) ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(key)), key);
    if (test_bit(ev, EV_REL)) ioctl(fd, EVIOCGBIT(EV_REL, sizeof(rel)), rel);
    if (test_bit(ev, EV_ABS)) ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(abs_b)), abs_b);
    ioctl(fd, EVIOCGPROP(sizeof(prop)), prop);
    bool kbd = test_bit(ev, EV_KEY) && (test_bit(key, KEY_A) ||
        test_bit(key, KEY_SPACE) || test_bit(key, KEY_ENTER));
    bool rel_ptr = test_bit(ev, EV_REL) &&
        test_bit(rel, REL_X) && test_bit(rel, REL_Y);
    bool btn = test_bit(ev, EV_KEY) &&
        (test_bit(key, BTN_LEFT) || test_bit(key, BTN_RIGHT));
    bool abs_xy = test_bit(ev, EV_ABS) &&
        test_bit(abs_b, ABS_X) && test_bit(abs_b, ABS_Y);
    if (test_bit(ev, EV_KEY) && test_bit(key, BTN_SOUTH) && !kbd && !rel_ptr &&
        !test_bit(prop, INPUT_PROP_POINTER)) return false;
    if (abs_xy && !rel_ptr) {
        struct input_absinfo ax = {0}, ay = {0};
        if (ioctl(fd, EVIOCGABS(ABS_X), &ax) == 0 &&
            ioctl(fd, EVIOCGABS(ABS_Y), &ay) == 0 &&
            ax.maximum > ax.minimum && ay.maximum > ay.minimum) {
            bool is_pad = (test_bit(prop, INPUT_PROP_POINTER) &&
                !test_bit(prop, INPUT_PROP_DIRECT)) ||
                test_bit(key, BTN_TOOL_FINGER);
            if (is_pad) {
                dev->kind = EVDEV_TOUCHPAD;
                bongo_cat_linux_touchpad_init(&dev->touchpad,
                    ax.minimum, ax.maximum, ax.resolution, ax.value,
                    ay.minimum, ay.maximum, ay.resolution, ay.value,
                    test_bit(prop, INPUT_PROP_BUTTONPAD));
                return true;
            }
            if (test_bit(prop, INPUT_PROP_DIRECT) ||
                test_bit(prop, INPUT_PROP_POINTER) || btn) {
                dev->kind = EVDEV_ABSOLUTE;
                dev->min_x = ax.minimum;
                dev->max_x = ax.maximum;
                dev->abs_x = ax.value;
                dev->min_y = ay.minimum;
                dev->max_y = ay.maximum;
                dev->abs_y = ay.value;
                return true;
            }
        }
    }
    if (!kbd && !rel_ptr && !btn) return false;
    dev->kind = EVDEV_KEYBOARD_REL;
    return true;
}

bool bongo_cat_linux_evdev_scan(EvdevDevice devices[EVDEV_MAX_DEVICES],
    size_t *count, bool *permission_denied) {
    DIR *dir = opendir("/dev/input");
    if (!dir || !count) {
        if (dir) closedir(dir);
        return false;
    }
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL && *count < EVDEV_MAX_DEVICES) {
        if (strncmp(entry->d_name, "event", 5) != 0) continue;
        char path[64];
        snprintf(path, sizeof(path), "/dev/input/%s", entry->d_name);
        struct stat st;
        if (stat(path, &st) != 0 || !S_ISCHR(st.st_mode)) continue;
        bool known = false;
        for (size_t i = 0; i < *count; ++i)
            if (devices[i].rdev == (unsigned long)st.st_rdev) known = true;
        if (known) continue;
        int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) {
            if ((errno == EACCES || errno == EPERM) && permission_denied)
                *permission_denied = true;
            continue;
        }
        EvdevDevice dev = {.fd = fd, .rdev = (unsigned long)st.st_rdev};
        if (classify_device(fd, &dev)) devices[(*count)++] = dev;
        else close(fd);
    }
    closedir(dir);
    return *count > 0;
}

void bongo_cat_linux_desktop_bounds(int *x, int *y, int *w, int *h) {
    int count = 0, min_x = 0, min_y = 0, max_x = 0, max_y = 0;
    SDL_DisplayID *displays = SDL_GetDisplays(&count);
    bool found = false;
    for (int i = 0; displays && i < count; ++i) {
        SDL_Rect r;
        if (!SDL_GetDisplayBounds(displays[i], &r) || r.w <= 0 || r.h <= 0)
            continue;
        if (!found) {
            min_x = r.x;
            min_y = r.y;
            max_x = r.x + r.w;
            max_y = r.y + r.h;
            found = true;
        } else {
            if (r.x < min_x) min_x = r.x;
            if (r.y < min_y) min_y = r.y;
            if (r.x + r.w > max_x) max_x = r.x + r.w;
            if (r.y + r.h > max_y) max_y = r.y + r.h;
        }
    }
    SDL_free(displays);
    *x = found ? min_x : 0;
    *y = found ? min_y : 0;
    *w = found ? max_x - min_x : 1920;
    *h = found ? max_y - min_y : 1080;
}

bool bongo_cat_linux_evdev_relative_pointer(LinuxEvdevState *state, double *x, double *y) {
    if (!state || !x || !y) return false;
    SDL_LockMutex(state->mutex);
    bool rebase = state->rel_rebase;
    *x = rebase ? 0.0 : state->rel_dx;
    *y = rebase ? 0.0 : state->rel_dy;
    state->rel_dx = state->rel_dy = 0.0;
    state->rel_rebase = false;
    SDL_UnlockMutex(state->mutex);
    return !rebase;
}

void bongo_cat_linux_evdev_relative_reset(LinuxEvdevState *state) {
    if (!state) return;
    SDL_LockMutex(state->mutex);
    state->rel_dx = state->rel_dy = 0.0;
    state->rel_rebase = true;
    SDL_UnlockMutex(state->mutex);
}
#endif
