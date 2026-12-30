#include "workbench_input_ps4.h"

#include <stdbool.h>

#include <orbis/Keyboard.h>
#include <orbis/Sysmodule.h>
#include <orbis/UserService.h>
#include <string.h>

static int keyboard_handle = -1;
static int keyboard_attempted;
static unsigned char key_was_down[256];

static int keyboard_start(void) {
    int user_id = -1;
    if (keyboard_attempted) return keyboard_handle >= 0;
    keyboard_attempted = 1;

    /* These calls may report "already loaded/initialized" on a system where
     * Garlic or another resident component owns the keyboard service. Do not
     * abort before attempting to open the user's physical USB keyboard. */
    (void)sceSysmoduleLoadModule(ORBIS_SYSMODULE_KEYBOARD);
    (void)sceKeyboardInit();
    if (sceUserServiceGetInitialUser(&user_id) != 0 || user_id < 0) return 0;

    keyboard_handle = sceKeyboardOpen(user_id, 0, 0, NULL);
    return keyboard_handle >= 0;
}

unsigned wb_ps4_keyboard_poll(void) {
    OrbisKeyboardData state;
    unsigned pressed = 0;
    int ctrl;
    unsigned char seen[256] = {0};

    if (!keyboard_start()) return 0;
    memset(&state, 0, sizeof(state));
    if (sceKeyboardReadState(keyboard_handle, &state) < 0) return 0;

    if (state.nkeys < 0) state.nkeys = 0;
    if (state.nkeys > 32) state.nkeys = 32;
    ctrl = (state.mods & (ORBIS_KEYBOARD_MOD_LEFT_CTRL | ORBIS_KEYBOARD_MOD_RIGHT_CTRL)) != 0;

    for (int i = 0; i < state.nkeys; ++i) {
        unsigned key = state.keycodes[i];
        if (key >= 256) continue;
        seen[key] = 1;
        if (key_was_down[key]) continue;

        switch (key) {
            case 0x52: pressed |= WB_INPUT_UP; break;       /* HID Arrow Up */
            case 0x51: pressed |= WB_INPUT_DOWN; break;     /* HID Arrow Down */
            case 0x50: pressed |= WB_INPUT_LEFT; break;     /* HID Arrow Left */
            case 0x4f: pressed |= WB_INPUT_RIGHT; break;    /* HID Arrow Right */
            case ORBIS_KEYBOARD_KEY_RETURN: pressed |= WB_INPUT_CROSS; break;
            case ORBIS_KEYBOARD_KEY_ESCAPE: pressed |= WB_INPUT_CIRCLE; break;
            default: break;
        }
    }

    if (ctrl) {
        for (int i = 0; i < state.nkeys; ++i) {
            unsigned key = state.keycodes[i];
            if (key == ORBIS_KEYBOARD_KEY_RETURN && key < 256 && !key_was_down[key])
                pressed |= WB_INPUT_CTRL_ENTER;
        }
        for (int i = 0; i < state.nkeys; ++i) {
            unsigned key = state.keycodes[i];
            if (key >= 256 || key_was_down[key]) continue;
            switch (key) {
                case 22: pressed |= WB_INPUT_CTRL_S; break; /* S */
                case 9:  pressed |= WB_INPUT_CTRL_F; break; /* F */
                case 19: pressed |= WB_INPUT_CTRL_P; break; /* P */
                case 29: pressed |= WB_INPUT_CTRL_Z; break; /* Z */
                case 28: pressed |= WB_INPUT_CTRL_Y; break; /* Y */
                case 21: pressed |= WB_INPUT_CTRL_R; break; /* R */
                case 8:  pressed |= WB_INPUT_CTRL_E; break; /* E */
                case 16: pressed |= WB_INPUT_CTRL_M; break; /* M */
                default: break;
            }
        }
    }

    memcpy(key_was_down, seen, sizeof(key_was_down));
    return pressed;
}
