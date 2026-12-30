#ifndef WORKBENCH_INPUT_PS4_H
#define WORKBENCH_INPUT_PS4_H

#include <stdint.h>

/* Normalized edge-triggered keyboard actions shared with the Workbench UI. */
#define WB_INPUT_CROSS      0x00000001u
#define WB_INPUT_CIRCLE     0x00000002u
#define WB_INPUT_UP         0x00000010u
#define WB_INPUT_DOWN       0x00000020u
#define WB_INPUT_LEFT       0x00004000u
#define WB_INPUT_RIGHT      0x00008000u
#define WB_INPUT_CTRL_S     0x00000200u
#define WB_INPUT_CTRL_F     0x00000400u
#define WB_INPUT_CTRL_P     0x00000800u
#define WB_INPUT_CTRL_Z     0x00001000u
#define WB_INPUT_CTRL_Y     0x00002000u
#define WB_INPUT_CTRL_R     0x00000100u
#define WB_INPUT_CTRL_ENTER 0x00010000u
#define WB_INPUT_CTRL_E     0x00020000u
#define WB_INPUT_CTRL_M     0x00040000u

typedef struct WbMouseState {
    int dx;
    int dy;
    int wheel;
    uint32_t pressed;
    uint32_t held;
    int available;
} WbMouseState;

/* Initializes lazily and returns only newly pressed semantic actions. */
unsigned wb_ps4_keyboard_poll(void);
/* Reads relative USB mouse motion, wheel and button edges. */
int wb_ps4_mouse_poll(WbMouseState *state);

#endif
