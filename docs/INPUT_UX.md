# Input and UX specification

## Product requirement

Workbench is a dual-input application, not a controller-only menu with a text-entry keyboard bolted on. DualShock 4 and a USB/Bluetooth keyboard + mouse must both be first-class input methods. Switching devices must not discard focus, selection, open tabs, scroll position, or editor state.

The requirements below describe the target UX. They are not a claim that every input path is already implemented on the PS4.

## Verified current state

- DualShock 4 navigation is wired into the Workbench overlay.
- The existing editor invokes Garlic's keyboard flow for text editing.
- The pinned Garlic source exposes the system IME dialog through OPTIONS; its source comments mention USB-keyboard text entry there.
- A PS4 keyboard adapter polls the OpenOrbis keyboard API while Workbench is open. Arrow keys navigate, Enter opens, Escape backs out, and Ctrl+Z/Ctrl+Y invoke preview undo/redo. Garlic's IME remains the text-entry path.
- A native mouse adapter now resolves `libSceMouse` at runtime so a missing mouse module does not block controller startup. It reads relative motion, three button states, and wheel samples. OpenOrbis currently exposes placeholder mouse prototypes, so the adapter uses a reverse-engineered ABI layout cross-checked against the public OrbisDesk implementation; this is not yet verified on the target console.
- The explorer has a pointer, wheel navigation, single-click row selection, double-click file/folder activation, and right-click back. Double-clicking in a text preview opens Garlic's text-entry flow. Hit-testing uses the same row geometry and font metrics as Garlic's settings renderer.
- Mouse text selection, drag-resizing, tab management, keyboard search/quick-open, and automatic input-mode switching are still not implemented. These adapters are source-integrated and host-compiled, but still require a real PS4 build and USB-device test.

## Input architecture

Keep platform input collection separate from Workbench actions:

1. **Platform adapter:** polls/receives PS4 input events and normalizes them into key-down/key-up, text input, pointer motion, pointer buttons, wheel, and controller events.
2. **Workbench dispatcher:** maps normalized events to semantic actions (focus movement, activate, back, open, save, search, tab navigation, undo/redo).
3. **UI state:** owns focus, selection, pointer position, active pane, and modal state. Switching devices changes the active interaction mode, not the underlying UI state.

The platform adapter must use APIs verified in the pinned OpenOrbis/PS4 SDK. Do not invent HID/mouse APIs or infer that touchpad data is equivalent to a USB mouse. If the available SDK does not expose a usable mouse path, report that limitation and evaluate a small, isolated HID backend before implementing UI-level pointer behavior.

## DualShock 4 baseline mapping

| Input | Action |
|---|---|
| Left stick / D-pad | Move focus / navigate lists |
| Cross | Activate / confirm |
| Circle | Back / cancel |
| Square | Edit/save in text preview; create file in explorer |
| L1 / R1 (text preview) | Undo / redo last saved edit (one level each) |
| Triangle | Toggle details / command palette |
| L1 / R1 | Previous / next tab or panel |
| L2 / R2 | Scroll page / editor |
| L3 | Toggle file tree focus |
| R3 | Toggle preview / secondary pane |
| Options | Main menu |

Mappings must be configurable. Never make a destructive action depend on a single accidental button press.

## Keyboard and mouse target mapping

- Ctrl+P — quick file open
- Ctrl+Shift+P — command palette
- Ctrl+S — save
- Ctrl+F — find
- Ctrl+H — replace
- Ctrl+Z / Ctrl+Y — undo / redo
- Ctrl+Tab / Ctrl+Shift+Tab — next / previous tab
- Esc — close popup / return
- F2 — rename selected file
- Enter — open / activate
- Arrow keys — move focus or caret according to the focused control
- Mouse — pointer, single/double click, text selection, wheel scrolling, drag splitters
- Right click — context menu where applicable

Shortcuts must not intercept text entry. Text input from the system IME and raw key events must be kept as separate event types.

## Screen layout

1. **Top bar:** project name, dirty-state indicator, active input mode, status.
2. **Left pane:** workspace tree and file search.
3. **Center pane:** editor tabs and source editor.
4. **Right pane:** AI/task panel, collapsible.
5. **Bottom pane:** diagnostics, task output, operation history.

On TV-sized displays, panes must support focus-based navigation and adjustable widths. Text and focus indicators must remain readable from a couch.

## Acceptance tests

### Keyboard
- Navigate the tree without a controller.
- Open a file, edit text, save, and verify the backup.
- Use Ctrl+S, Ctrl+F, Ctrl+Z, Ctrl+Y, and tab shortcuts.
- Confirm shortcuts do not fire while typing into a text field.

### Mouse
- Move pointer and see a visible cursor.
- Select and open files; verify double-click behavior.
- Scroll long file lists and editor content with the wheel.
- Select text, use context menus, and resize panes.
- Verify pointer interaction does not steal text focus unexpectedly.

### Mixed devices
- Start navigation with DS4, continue with mouse, then type with keyboard.
- Verify selection, scroll, caret, tabs, and modal state are preserved across device changes.
- Confirm controller focus remains visible when returning to DS4.

No input mode is complete based on host compilation alone. Keyboard and mouse acceptance requires a PS4 build and testing with the actual devices attached.
