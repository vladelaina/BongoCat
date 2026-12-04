#include "test.h"
#include "bongo_cat/input.h"
#include "bongo_cat/mouse.h"

#include <string.h>
#ifdef _WIN32
#include "../src/platform/windows_keys.h"
#endif
#ifdef __linux__
#include "../src/platform/linux_keys.h"
#include <linux/input-event-codes.h>
#endif

void test_input(void) {
#ifdef __linux__
    char linux_name[16];
    CHECK(strcmp(bongo_cat_linux_key_name(KEY_A, linux_name), "KeyA") == 0);
    CHECK(strcmp(bongo_cat_linux_key_name(KEY_Z, linux_name), "KeyZ") == 0);
    CHECK(strcmp(bongo_cat_linux_key_name(KEY_0, linux_name), "Num0") == 0);
    CHECK(strcmp(bongo_cat_linux_key_name(KEY_9, linux_name), "Num9") == 0);
    CHECK(strcmp(bongo_cat_linux_key_name(KEY_F12, linux_name), "F12") == 0);
    CHECK(strcmp(bongo_cat_linux_key_name(KEY_LEFTCTRL, linux_name), "ControlLeft") == 0);
    CHECK(strcmp(bongo_cat_linux_key_name(KEY_RIGHTALT, linux_name), "AltGr") == 0);
    CHECK(strcmp(bongo_cat_linux_key_name(KEY_KP1, linux_name), "Kp1") == 0);
    CHECK(strcmp(bongo_cat_linux_key_name(KEY_SYSRQ, linux_name), "PrintScreen") == 0);
    CHECK(strcmp(bongo_cat_linux_mouse_button_name(BTN_LEFT), "Left") == 0);
    CHECK(strcmp(bongo_cat_linux_mouse_button_name(BTN_RIGHT), "Right") == 0);
    CHECK(strcmp(bongo_cat_linux_mouse_button_name(BTN_SIDE), "Back") == 0);

    BongoCatLinuxTouchpad pad;
    BongoCatLinuxTouchpadFrame frame = {0};
    bongo_cat_linux_touchpad_init(&pad, 0, 3200, 32, 100, 0, 2400, 32, 200, true);
    bongo_cat_linux_touchpad_key(&pad, BTN_TOOL_FINGER, 1, 1000, &frame);
    bongo_cat_linux_touchpad_key(&pad, BTN_TOUCH, 1, 1000, &frame);
    bongo_cat_linux_touchpad_abs(&pad, ABS_X, 500);
    bongo_cat_linux_touchpad_abs(&pad, ABS_Y, 600);
    bongo_cat_linux_touchpad_syn(&pad, &frame);
    CHECK(frame.dx == 0.0 && frame.dy == 0.0 && !frame.tap_button);
    bongo_cat_linux_touchpad_abs(&pad, ABS_X, 504);
    bongo_cat_linux_touchpad_abs(&pad, ABS_Y, 602);
    bongo_cat_linux_touchpad_syn(&pad, &frame);
    CHECK(frame.dx > 2.0 && frame.dy > 1.0);
    frame = (BongoCatLinuxTouchpadFrame){0};
    bongo_cat_linux_touchpad_key(&pad, BTN_TOUCH, 0, 1080, &frame);
    bongo_cat_linux_touchpad_key(&pad, BTN_TOOL_FINGER, 0, 1080, &frame);
    CHECK(frame.tap_button && strcmp(frame.tap_button, "Left") == 0);

    frame = (BongoCatLinuxTouchpadFrame){0};
    bongo_cat_linux_touchpad_key(&pad, BTN_TOOL_DOUBLETAP, 1, 2000, &frame);
    bongo_cat_linux_touchpad_key(&pad, BTN_TOUCH, 1, 2000, &frame);
    bongo_cat_linux_touchpad_abs(&pad, ABS_X, 800);
    bongo_cat_linux_touchpad_syn(&pad, &frame);
    bongo_cat_linux_touchpad_abs(&pad, ABS_X, 1200);
    bongo_cat_linux_touchpad_syn(&pad, &frame);
    CHECK(frame.dx == 0.0 && frame.dy == 0.0);
    bongo_cat_linux_touchpad_key(&pad, BTN_LEFT, 1, 2050, &frame);
    CHECK(frame.button_down && strcmp(frame.button_down, "Right") == 0);
    bongo_cat_linux_touchpad_key(&pad, BTN_TOOL_DOUBLETAP, 0, 2090, &frame);
    bongo_cat_linux_touchpad_key(&pad, BTN_LEFT, 0, 2100, &frame);
    CHECK(frame.button_up && strcmp(frame.button_up, "Right") == 0);
#endif
#ifdef _WIN32
    char key_name[16];
    KBDLLHOOKSTRUCT key = {.vkCode = VK_NUMPAD1};
    CHECK(strcmp(bongo_cat_windows_key_name(&key, key_name), "Kp1") == 0);
    key.vkCode = VK_END;
    CHECK(strcmp(bongo_cat_windows_key_name(&key, key_name), "Kp1") == 0);
    key.flags = LLKHF_EXTENDED;
    CHECK(strcmp(bongo_cat_windows_key_name(&key, key_name), "End") == 0);
    key.vkCode = VK_SNAPSHOT;
    CHECK(strcmp(bongo_cat_windows_key_name(&key, key_name), "PrintScreen") == 0);
    key.vkCode = VK_APPS;
    CHECK(strcmp(bongo_cat_windows_key_name(&key, key_name), "Apps") == 0);
#endif
    BongoCatInputState state;
    bongo_cat_input_init(&state);
    bool edges[BONGO_CAT_INPUT_KEY_STATE_CAP] = {0};
    CHECK(bongo_cat_input_edge(edges, 42, true));
    CHECK(!bongo_cat_input_edge(edges, 42, true));
    CHECK(bongo_cat_input_edge(edges, 42, false));
    CHECK(!bongo_cat_input_edge(edges, 42, false));
    CHECK(bongo_cat_input_edge(edges, BONGO_CAT_INPUT_KEY_STATE_CAP, true));
    BongoCatInputEvent event = {.kind = BONGO_CAT_INPUT_KEY_DOWN, .value = 1.0f};
    memcpy(event.name, "KeyA", sizeof("KeyA"));
    CHECK(bongo_cat_input_push(&state, &event));
    BongoCatInputEvent output;
    CHECK(bongo_cat_input_pop(&state, &output));
    CHECK(output.kind == BONGO_CAT_INPUT_KEY_DOWN);

    memcpy(event.name, "ControlLeft", sizeof("ControlLeft"));
    event.kind = BONGO_CAT_INPUT_KEY_DOWN;
    CHECK(bongo_cat_input_push(&state, &event));
    CHECK(bongo_cat_input_control_down(&state));
    event.kind = BONGO_CAT_INPUT_KEY_UP;
    CHECK(bongo_cat_input_push(&state, &event));
    CHECK(!bongo_cat_input_control_down(&state));
    CHECK(strcmp(output.name, "KeyA") == 0);
    CHECK(bongo_cat_input_pop(&state, &output));
    CHECK(output.kind == BONGO_CAT_INPUT_KEY_DOWN);
    CHECK(bongo_cat_input_pop(&state, &output));
    CHECK(output.kind == BONGO_CAT_INPUT_KEY_UP);
    CHECK(!bongo_cat_input_pop(&state, &output));

    memcpy(event.name, "ShiftRight", sizeof("ShiftRight"));
    event.kind = BONGO_CAT_INPUT_KEY_DOWN;
    CHECK(bongo_cat_input_push(&state, &event));
    CHECK(bongo_cat_input_shift_down(&state));
    event.kind = BONGO_CAT_INPUT_KEY_UP;
    CHECK(bongo_cat_input_push(&state, &event));
    CHECK(!bongo_cat_input_shift_down(&state));
    CHECK(bongo_cat_input_pop(&state, &output));
    CHECK(bongo_cat_input_pop(&state, &output));

    CHECK(bongo_cat_input_mouse(&state, 1.0, 2.0));
    CHECK(!bongo_cat_input_mouse(&state, 8.0, 9.0));
    double x, y;
    CHECK(bongo_cat_input_take_mouse(&state, &x, &y));
    CHECK(x == 8.0 && y == 9.0);
    CHECK(!bongo_cat_input_take_mouse(&state, &x, &y));
    CHECK(bongo_cat_input_mouse(&state, 10.0, 11.0));
    CHECK(bongo_cat_input_take_mouse(&state, &x, &y));
    CHECK(x == 10.0 && y == 11.0);

    BongoCatMouseTracking tracking = {0};
    bongo_cat_mouse_target(&tracking, 0.0, 0.0);
    CHECK(bongo_cat_mouse_step(&tracking, 1.0f / 60.0f, &x, &y));
    CHECK(x == 0.0 && y == 0.0);
    bongo_cat_mouse_target(&tracking, 100.0, 40.0);
    CHECK(bongo_cat_mouse_step(&tracking, 1.0f / 60.0f, &x, &y));
    CHECK(x > 24.99 && x < 25.01 && y > 9.99 && y < 10.01);
    for (int i = 0; i < 64 && !tracking.settled; ++i)
        CHECK(bongo_cat_mouse_step(&tracking, 1.0f / 60.0f, &x, &y));
    CHECK(tracking.settled && x == 100.0 && y == 40.0);
    CHECK(!bongo_cat_mouse_step(&tracking, 1.0f / 60.0f, &x, &y));
    CHECK(bongo_cat_mouse_parameter_value(-30.0f, 30.0f,
        0.0f, 0.5f, 'X', false) == 30.0f);
    CHECK(bongo_cat_mouse_parameter_value(-30.0f, 30.0f,
        1.0f, 0.5f, 'X', false) == -30.0f);
    CHECK(bongo_cat_mouse_parameter_value(-30.0f, 30.0f,
        0.0f, 0.5f, 'X', true) == -30.0f);
    CHECK(bongo_cat_mouse_parameter_value(-30.0f, 30.0f,
        0.5f, 0.0f, 'Y', true) == 30.0f);
    CHECK(bongo_cat_mouse_parameter_value(-30.0f, 30.0f,
        0.0f, 0.0f, 'Z', false) == -30.0f);

    bongo_cat_input_init(&state);
    event.kind = BONGO_CAT_INPUT_KEY_DOWN;
    memcpy(event.name, "Fill", sizeof("Fill"));
    for (int i = 0; i < 255; ++i) CHECK(bongo_cat_input_push(&state, &event));
    BongoCatInputEvent release = {.kind = BONGO_CAT_INPUT_KEY_UP, .timestamp_ms = 7};
    snprintf(release.name, sizeof(release.name), "KeyZ");
    CHECK(bongo_cat_input_push(&state, &release));
    CHECK(bongo_cat_input_pop(&state, &output));
    event.timestamp_ms = 7;
    memcpy(event.name, "KeyZ", sizeof("KeyZ"));
    CHECK(bongo_cat_input_push(&state, &event));
    BongoCatInputKind key_z_order[2] = {0}; size_t key_z_count = 0;
    while (bongo_cat_input_pop(&state, &output))
        if (strcmp(output.name, "KeyZ") == 0 && key_z_count < 2)
            key_z_order[key_z_count++] = output.kind;
    CHECK(key_z_count == 2 && key_z_order[0] == BONGO_CAT_INPUT_KEY_UP &&
        key_z_order[1] == BONGO_CAT_INPUT_KEY_DOWN);
    CHECK(atomic_load(&state.dropped) == 0);

    memcpy(event.name, "ControlLeft", sizeof("ControlLeft"));
    for (int i = 0; i < 255; ++i) CHECK(bongo_cat_input_push(&state, &event));
    CHECK(!bongo_cat_input_push(&state, &event));
    CHECK(bongo_cat_input_control_down(&state));
    event.kind = BONGO_CAT_INPUT_KEY_UP;
    CHECK(bongo_cat_input_push(&state, &event));
    CHECK(!bongo_cat_input_control_down(&state));
    for (unsigned i = 1; i < BONGO_CAT_INPUT_RECOVERY_CAP - 1; ++i) {
        snprintf(release.name, sizeof(release.name), "Release%u", i);
        CHECK(bongo_cat_input_push(&state, &release));
    }
    snprintf(release.name, sizeof(release.name), "RecoveryFull");
    CHECK(!bongo_cat_input_push(&state, &release));
    CHECK(atomic_load(&state.dropped) == 2);

    bongo_cat_input_init(&state);
    event.kind = BONGO_CAT_INPUT_KEY_DOWN;
    event.timestamp_ms = 100;
    memcpy(event.name, "KeyA", sizeof("KeyA"));
    bongo_cat_input_auto_release(&state, &event, 3000);
    CHECK(!bongo_cat_input_take_release(&state, 3099, &output));
    event.timestamp_ms = 200;
    bongo_cat_input_auto_release(&state, &event, 3000);
    CHECK(!bongo_cat_input_take_release(&state, 3199, &output));
    CHECK(bongo_cat_input_take_release(&state, 3200, &output));
    CHECK(output.kind == BONGO_CAT_INPUT_KEY_UP);
    CHECK(strcmp(output.name, "KeyA") == 0);
    bongo_cat_input_auto_release(&state, &event, 3000);
    event.kind = BONGO_CAT_INPUT_KEY_UP;
    bongo_cat_input_auto_release(&state, &event, 0);
    CHECK(!bongo_cat_input_take_release(&state, 9999, &output));

    bongo_cat_input_init(&state);
    event.kind = BONGO_CAT_INPUT_KEY_DOWN;
    event.timestamp_ms = 1000;
    memcpy(event.name, "KeyB", sizeof("KeyB"));
    bongo_cat_input_auto_release(&state, &event, 50);
    CHECK(!bongo_cat_input_take_release(&state, 1049, &output));
    CHECK(bongo_cat_input_take_release(&state, 1050, &output));
    event.timestamp_ms = 2000;
    bongo_cat_input_auto_release(&state, &event, 500);
    CHECK(!bongo_cat_input_take_release(&state, 2499, &output));
    CHECK(bongo_cat_input_take_release(&state, 2500, &output));
}
