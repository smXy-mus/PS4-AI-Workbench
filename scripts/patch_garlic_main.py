#!/usr/bin/env python3
"""Apply the Workbench explorer screen to the pinned Garlic main loop."""
from pathlib import Path

main = Path(__file__).resolve().parents[1] / "vendor" / "garlic-llm" / "chat" / "main.c"
text = main.read_text(encoding="utf-8")

include = '#include "workbench_app.h"'
# build_chat.py compiles every chat/*.c as its own translation unit. Including
# these .c files from main.c would compile their exported symbols twice.
for source_include in (
    '#include "workbench_input_ps4.c"',
    '#include "workbench_mouse_ps4.c"',
    '#include "workbench_agent_session.c"',
):
    text = text.replace(source_include + "\n", "")
    text = text.replace(source_include, "")
if include not in text:
    anchor = '#include "ui.h"'
    if text.count(anchor) != 1:
        raise SystemExit("Cannot safely locate Garlic ui.h include")
    text = text.replace(anchor, anchor + "\n" + include, 1)

api_begin_anchor = """    api_busy = 1;
    show_chat();
}"""
api_begin_replacement = """    api_busy = 1;
    if (wb_app_active()) {
        ui_backdrop_draw();
        wb_app_draw();
        present();
    } else show_chat();
}"""
if api_begin_replacement not in text:
    if text.count(api_begin_anchor) != 1:
        raise SystemExit("Cannot safely locate Garlic API begin renderer")
    text = text.replace(api_begin_anchor, api_begin_replacement, 1)

api_step_anchor = """    api_step_n = produced, api_step_t = t;
    show_chat();
    return (read_buttons() & ORBIS_PAD_BUTTON_CIRCLE) != 0;
}"""
api_step_replacement = """    api_step_n = produced, api_step_t = t;
    if (wb_app_active()) {
        ui_backdrop_draw();
        wb_app_draw();
        present();
    } else show_chat();
    return (read_buttons() & ORBIS_PAD_BUTTON_CIRCLE) != 0;
}"""
if api_step_replacement not in text:
    if text.count(api_step_anchor) != 1:
        raise SystemExit("Cannot safely locate Garlic API progress renderer")
    text = text.replace(api_step_anchor, api_step_replacement, 1)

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
            /* Ctrl+Enter submits a normal-language task to Garlic's already
             * resident model. No HTTP listener, socket, or second runtime. */
            {
                static char wb_task[2048];
                if (wb_app_take_task(wb_task, sizeof(wb_task))) {
                    api_console_busy(1);
                    say("workbench: local model task submitted (%d bytes)", (int)strlen(wb_task));
                    start_turn(wb_task);
                    prev = read_buttons();
                    continue;
                }
            }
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

required_main = (
    '#include "workbench_app.h"',
    "wb_app_handle(wb_buttons, keyboard)",
    "wb_app_take_task(wb_task, sizeof(wb_task))",
    "start_turn(wb_task)",
    "if (wb_app_active()) {",
    "ui_backdrop_draw();",
    "wb_app_draw();",
    api_begin_replacement,
    api_step_replacement,
)
missing = [marker for marker in required_main if marker not in text]
if missing:
    raise SystemExit("Workbench main-loop patch incomplete; missing: " + ", ".join(missing))

main.write_text(text, encoding="utf-8")

ui = main.parent / "ui.c"
ui_text = ui.read_text(encoding="utf-8")
ui_anchor = '#include "ui_settings.inc"'
ui_include = '#include "workbench_ui_mouse.inc"'
if ui_include not in ui_text:
    if ui_text.count(ui_anchor) != 1:
        raise SystemExit("Cannot safely locate Garlic settings UI include")
    ui_text = ui_text.replace(ui_anchor, ui_anchor + "\n" + ui_include, 1)
    ui.write_text(ui_text, encoding="utf-8")

if ui_include not in ui_text:
    raise SystemExit("Workbench mouse UI include was not installed")
print("Garlic main loop routes input to Workbench; API inference preserves Workbench rendering; mouse UI is installed.")
