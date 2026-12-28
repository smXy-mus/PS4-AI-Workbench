#ifndef WORKBENCH_INPUT_PS4_H
#define WORKBENCH_INPUT_PS4_H

/* Normalized edge-triggered keyboard actions shared with the Workbench UI. */
#define WB_INPUT_CROSS      0x00000001u
#define WB_INPUT_CIRCLE     0x00000002u
#define WB_INPUT_UP         0x00000010u
#define WB_INPUT_DOWN       0x00000020u
#define WB_INPUT_LEFT       0x00000040u
#define WB_INPUT_RIGHT      0x00000080u
#define WB_INPUT_CTRL_S     0x00000200u
#define WB_INPUT_CTRL_F     0x00000400u
#define WB_INPUT_CTRL_P     0x00000800u
#define WB_INPUT_CTRL_Z     0x00001000u
#define WB_INPUT_CTRL_Y     0x00002000u

/* Initializes lazily and returns only newly pressed semantic actions. */
unsigned wb_ps4_keyboard_poll(void);

#endif
