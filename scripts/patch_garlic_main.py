#!/usr/bin/env python3
"""Apply the Workbench explorer screen to the pinned Garlic main loop."""
from pathlib import Path

main = Path(__file__).resolve().parents[1] / "vendor" / "garlic-llm" / "chat" / "main.c"
text = main.read_text(encoding="utf-8")

include = '#include "workbench_app.h"'
input_include = '#include "workbench_input_ps4.c"'
if include not in text:
    anchor = '#include "ui.h"'
    if text.count(anchor) != 1:
        raise SystemExit("Cannot safely locate Garlic ui.h include")
    text = text.replace(anchor, anchor + "\n" + include + "\n" + input_include, 1)

anchor = """        uint32_t pressed = buttons & ~prev;
        prev = buttons;
        if (generating) {"""
replacement = """        uint32_t pressed = buttons & ~prev;
        prev = buttons;
        /* OPTIONS + TRIANGLE opens/closes the Workbench without changing Garlic's normal controls. */
        if (!generating && (pressed & ORBIS_PAD_BUTTON_OPTIONS) && (pressed & ORBIS_PAD_BUTTON_TRIANGLE)) {
            wb_app_toggle();
            if (wb_app_active()) ui_backdrop_save();
            prev = read_buttons();
            if (wb_app_active()) {
                ui_backdrop_draw();
                wb_app_draw();
                present();
            }
            continue;
        }
        if (wb_app_active()) {
            unsigned wb_buttons = 0;
            if (pressed & ORBIS_PAD_BUTTON_CROSS) wb_buttons |= 0x00000001u;
            if (pressed & ORBIS_PAD_BUTTON_CIRCLE) wb_buttons |= 0x00000002u;
            if (pressed & ORBIS_PAD_BUTTON_TRIANGLE) wb_buttons |= 0x00000004u;
            if (pressed & ORBIS_PAD_BUTTON_UP) wb_buttons |= 0x00000010u;
            if (pressed & ORBIS_PAD_BUTTON_DOWN) wb_buttons |= 0x00000020u;
            if (pressed & ORBIS_PAD_BUTTON_SQUARE) wb_buttons |= 0x00000040u;
            if (pressed & ORBIS_PAD_BUTTON_L1) wb_buttons |= 0x00000080u;
            if (pressed & ORBIS_PAD_BUTTON_R1) wb_buttons |= 0x00000100u;
            wb_app_handle(wb_buttons, keyboard);
            if (wb_app_active()) {
                ui_backdrop_draw();
                wb_app_draw();
                present();
            }
            continue;
        }
        if (generating) {"""
if replacement not in text:
    if text.count(anchor) != 1:
        raise SystemExit("Cannot safely locate main-loop input dispatch")
    text = text.replace(anchor, replacement, 1)

main.write_text(text, encoding="utf-8")
print("Garlic main loop now routes OPTIONS+TRIANGLE to the Workbench explorer.")
